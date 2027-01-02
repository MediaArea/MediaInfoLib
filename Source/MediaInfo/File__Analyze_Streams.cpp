/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
// Pre-compilation
#include "MediaInfo/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Setup.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/File__MultipleParsing.h"
#include "MediaInfo/MediaInfo_Internal.h"
#include "MediaInfo/MediaInfo_Config.h"
#include "ThirdParty/TimeCode/TimeCode.h"
#include "ThirdParty/base64/base64.h"
#if defined(MEDIAINFO_FILE_YES)
#include "ZenLib/File.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/FileName.h"
#include "ZenLib/BitStream_LE.h"
#include <algorithm>
#include <cassert>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <set>
#include <type_traits>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

    //---------------------------------------------------------------------------
    extern MediaInfo_Config Config;
    const char* Mpegv_colour_primaries(int8u colour_primaries);
    const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
    const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
    //---------------------------------------------------------------------------

    //***************************************************************************
    // Others, specialized, parsing
    //***************************************************************************

    //---------------------------------------------------------------------------
    bool Location_Adapt(string& Value)
    {
        // Zero padding of degrees/minutes/seconds
        auto AddZeroDMS = [](string& Value, size_t& degree_pos) {
            degree_pos = Value.find("\xC2\xB0", degree_pos);
            if (degree_pos == string::npos) {
                return false;
            }
            ++degree_pos; // degree symbol is 2 bytes
            auto space_pos = Value.find(' ', degree_pos);
            bool Modified = false;

            auto minute_pos = Value.find('\'', degree_pos);
            if (minute_pos >= space_pos) {
                return false;
            }
            auto minute_dot_pos = Value.find('.', degree_pos);
            if (minute_dot_pos > minute_pos) {
                minute_dot_pos = minute_pos;
            }
            if (minute_dot_pos - degree_pos <= 2) {
                Value.insert(degree_pos + 1, 1, '0');
                minute_pos++;
                Modified = true;
            }

            auto second_pos = Value.find('"', minute_pos);
            if (second_pos >= space_pos) {
                return Modified;
            }
            auto second_dot_pos = Value.find('.', minute_pos);
            if (second_dot_pos > second_pos) {
                second_dot_pos = second_pos;
            }
            if (second_dot_pos - minute_pos <= 2) {
                Value.insert(minute_pos + 1, 1, '0');
                second_pos++;
                Modified = true;
            }

            return Modified;
            };
        size_t DMS_Pos = 0;
        bool Modified = false;
        Modified |= AddZeroDMS(Value, DMS_Pos); // Latitude
        DMS_Pos++;
        Modified |= AddZeroDMS(Value, DMS_Pos); // Longitude
        if (Modified) {
            return true;
        }

        // ISO6709 machine to human readable
        auto lat_sign_pos = Value.find_first_of("+-");
        auto lon_sign_pos = Value.find_first_of("+-", lat_sign_pos + 1);
        auto alt_sign_pos = Value.find_first_of("+-", lon_sign_pos + 1);
        auto slash_pos = Value.find('/');

        if (lat_sign_pos || lon_sign_pos == std::string::npos || slash_pos == std::string::npos)
            return false;

        auto lat_sign = Value[lat_sign_pos] == '+' ? 'N' : 'S';
        ++lat_sign_pos;
        while (Value[lat_sign_pos] == '0' && Value[lat_sign_pos + 1] >= '0' && Value[lat_sign_pos + 1] <= '9') {
            ++lat_sign_pos;
        }
        auto lat_without_sign = Value.substr(lat_sign_pos, lon_sign_pos - lat_sign_pos);
        auto lon_sign = Value[lon_sign_pos] == '+' ? 'E' : 'W';
        ++lon_sign_pos;
        while (Value[lon_sign_pos] == '0' && Value[lon_sign_pos + 1] >= '0' && Value[lon_sign_pos + 1] <= '9') {
            ++lon_sign_pos;
        }
        auto lon_without_sign = Value.substr(lon_sign_pos, (alt_sign_pos == std::string::npos ? slash_pos : alt_sign_pos) - lon_sign_pos);
        string alt;
        if (alt_sign_pos != std::string::npos) {
            if (Value[alt_sign_pos] == '+') {
                ++alt_sign_pos; // + sign is implicit
            }
            while (Value[alt_sign_pos] == '0' && Value[alt_sign_pos + 1] >= '0' && Value[alt_sign_pos + 1] <= '9') {
                ++alt_sign_pos;
            }
            alt = Value.substr(alt_sign_pos, slash_pos - alt_sign_pos);
            if (alt.find_first_of('.') != string::npos && alt.find_first_not_of("0.-") == string::npos) {
                alt.clear(); // It is unlikely a real one...
            }
        }
        Value.clear();
        if (lat_without_sign.find_first_not_of("0.") == string::npos && lon_without_sign.find_first_not_of("0.") == string::npos && alt.empty()) {
            return true; // It is unlikely a real one...
        }
        Value += lat_without_sign;
        Value += "\xC2\xB0";
        Value += lat_sign;
        Value += ' ';
        Value += lon_without_sign;
        Value += "\xC2\xB0";
        Value += lon_sign;
        if (!alt.empty()) {
            Value += ' ';
            Value += alt;
            if (alt.find("0123456789.") == string::npos) { // if no CRS identifier
                Value += 'm';
            }
        }
        return true;
    }

//---------------------------------------------------------------------------
static const float digit_to_precision[] = {
    0.5f,
    0.05f,
    0.005f,
    0.0005f,
    0.00005f,
    0.000005f,
    0.0000005f,
};
const size_t digit_to_precision_Size = sizeof(digit_to_precision) / sizeof(*digit_to_precision);
bool Location_Compare(const string& Current, const string& CompareTo, bool& Replace)
{
    auto Split = [](const string& Value, size_t& Start, size_t* Pos3, size_t* Size3) {
        auto degree_pos = Value.find("\xC2\xB0", Start);
        if (degree_pos == string::npos) {
            return true;
        }
        auto degree_dot_pos = Value.find('.', Start);
        if (degree_dot_pos > degree_pos) {
            degree_dot_pos = degree_pos;
        }
        else {
            degree_dot_pos++;
        }
        Pos3[0] = Start;
        Start = Value.find(' ', Start);
        if (Start == string::npos) {
            Start = Value.size();
        }

        auto minute_pos = Value.find('\'', degree_pos);
        if (minute_pos != string::npos) {
            return true; // Not supported
        }

        Size3[0] = degree_pos - degree_dot_pos;
        Pos3[1] = Start;
        Size3[1] = 0;
        Pos3[2] = Start;
        Size3[2] = 0;
        return false;
    };
    size_t Start0 = 0;
    bool Fail = false;
    size_t Pos[2][3][3];
    size_t Size[2][3][3]{};
    Fail |= Split(Current, Start0, Pos[0][0], Size[0][0]);
    Start0++;
    Fail |= Split(Current, Start0, Pos[0][1], Size[0][1]);
    size_t Start1 = 0;
    Fail |= Split(CompareTo, Start1, Pos[1][0], Size[1][0]);
    Start1++;
    Fail |= Split(CompareTo, Start1, Pos[1][1], Size[1][1]);
    if (Fail) {
        return false;
    }
    string OldLocale;
    auto OldLocale_Temp = setlocale(LC_NUMERIC, nullptr);
    if (OldLocale_Temp && (*OldLocale_Temp != 'C' || *(OldLocale_Temp + 1))) {
        OldLocale = OldLocale_Temp;
        setlocale(LC_NUMERIC, "C");
    }
    auto Current_Deg = strtof(Current.c_str() + Pos[0][0][0], nullptr);
    auto CompareTo_Deg = strtof(CompareTo.c_str() + Pos[0][0][0], nullptr);
    if (!OldLocale.empty()) {
        setlocale(LC_NUMERIC, OldLocale.c_str());
    }
    auto Diff_Deg = CompareTo_Deg - Current_Deg;
    size_t Precision_Deg = max(Size[0][0][0], Size[1][0][0]);
    if (Precision_Deg >= digit_to_precision_Size) {
        return false;
    }
    auto Delta_Deg = digit_to_precision[Precision_Deg];
    bool IsNOk = false;
    if (Diff_Deg > Delta_Deg || Diff_Deg < -Delta_Deg) {
        IsNOk = true;
    }
    if (!IsNOk) {
        Replace = true;
        return CompareTo.size() <= Current.size();
    }
    return false;
}

//---------------------------------------------------------------------------
static const char* add_dec_cache =
"00010203040506070809"
"10111213141516171819"
"20212223242526272829"
"30313233343536373839"
"40414243444546474849"
"50515253545556575859"
"60616263646566676869"
"70717273747576777879"
"80818283848586878889"
"90919293949596979899";
inline void add_dec_2chars(string& In, uint8_t Value)
{
    if (Value>=100)
    {
        auto Value100=div(Value, 100);
        Value=(uint8_t)Value100.rem;
        In+='0'+Value100.quot;
    }
    In.append(add_dec_cache+((size_t)Value<<1), 2);
}

//---------------------------------------------------------------------------
bool DateTime_Adapt_Finalize(string& Value_, string& Value, bool IsUtc)
{
    if (IsUtc)
        Value += " UTC";
    if (Value == Value_)
        return false;
    Value_ = Value;
    return true;
}
// Date beginning with the year, with other separators or without leading zeros, e.g. "2009.03.19 13:13:13.000", "2010: 6: 7 20:13:11" or "2010:9:11 13:25:0" in Exif
static void DateTime_Adapt_Separators(string& Value)
{
    static const struct
    {
        const char* Separators;
        char        Separator;
        int         Min;
        int         Max;
    }
    Parts[] =
    {
        { ":-./", '-', 1, 12 }, // Month
        { ":-./", '-', 1, 31 }, // Day
        { ":T"  , ' ', 0, 23 }, // Hours
        { ":."  , ':', 0, 59 }, // Minutes
        { ":."  , ':', 0, 60 }, // Seconds
    };
    const size_t Parts_Size = sizeof(Parts) / sizeof(Parts[0]);

    size_t Pos = Value.find_first_not_of("0123456789");
    if (Pos != 4)
        return;
    string Result(Value, 0, Pos);
    char Separator = '\0';
    size_t i = 0;
    for (; i < Parts_Size; i++)
    {
        size_t Next = Value.find_first_not_of(' ', Pos);
        if (Next == string::npos)
            break;
        if (Value[Next] && strchr(Parts[i].Separators, Value[Next]) && ((i != 1 && i != 4) || Value[Next] == Separator))
        {
            Separator = Value[Next];
            Next = Value.find_first_not_of(' ', Next + 1);
            if (Next == string::npos)
                return;
        }
        else if (i != 2 || Next == Pos) // There may be only spaces before the hours
            break;
        int Number = 0;
        size_t Digits = 0;
        for (; Next < Value.size() && Value[Next] >= '0' && Value[Next] <= '9' && Digits <= 2; Next++, Digits++)
            Number = Number * 10 + (Value[Next] - '0');
        if (!Digits || Digits > 2 || Number < Parts[i].Min || Number > Parts[i].Max)
            return;
        Result += Parts[i].Separator;
        Result += (char)('0' + Number / 10);
        Result += (char)('0' + Number % 10);
        Pos = Next;
    }
    if (i < 2 || i == 3) // Not a full date, or hours without minutes
        return;
    const size_t End = Value.find_last_not_of(' ') + 1;
    if (End > Pos)
        Result.append(Value, Pos, End - Pos); // Fraction, time zone
    Value = Result;
}
bool DateTime_Adapt(string& Value_)
{
    if (Value_.size() < 4)
        return false;
    if (Value_.find_first_not_of(" 0:-/.TZ") == string::npos)
    {
        Value_.clear(); // Not known, e.g. "0000:00:00 00:00:00" or "    :  :     :  :  " in Exif
        return true;
    }
    string Value(Value_);

    // UTC prefix
    bool IsUtc;
    if (Value.rfind("UTC ", 4) != string::npos)
    {
        Value.erase(0, 4);
        IsUtc = true;
    }
    else
        IsUtc = false;

    DateTime_Adapt_Separators(Value);

    // Unix style
    if (Value.size() < 5)
        return false;
    if (Value[4]!='-')
    {
        if (Value == "unknown")
        {
            Value_.clear();
            return true;
        }

        #if defined(_MSC_VER)
        try
        #endif
        #if !defined(__GNUC__) || __GNUC__>=5
        {
            tm t;
            string ValueT(Value);
            ValueT.erase(std::find_if(ValueT.rbegin(), ValueT.rend(), [](unsigned char ch) {return !std::isspace(ch); }).base(), ValueT.end()); // Trim from end
            stringstream Value2;
            Value2.imbue(locale("C"));
            int HasDateTime = 0;
            if (!HasDateTime)
            {
                t = {};
                Value2.str(Value);
                Value2.clear();
                Value2 >> get_time(&t, "%a %b %d %T %Y");
                if (!Value2.fail() && t.tm_year && t.tm_mday)
                    HasDateTime = 2; // Date and Time
            }
            if (!HasDateTime)
            {
                t = {};
                Value2.str(Value);
                Value2.clear();
                Value2 >> get_time(&t, "%a, %b %d, %Y %r");
                if (!Value2.fail() && t.tm_year && t.tm_mday)
                    HasDateTime = 2; // Date and Time
            }
            if (!HasDateTime)
            {
                t = {};
                Value2.str(Value);
                Value2.clear();
                Value2 >> get_time(&t, "%a, %b %d, %Y");
                if (!Value2.fail() && t.tm_year && t.tm_mday)
                    HasDateTime = 1; // Date only
            }
            if (!HasDateTime && Value.find_first_not_of("0123456789/") == string::npos)
            {
                size_t Slash0 = Value.find('/');
                if (Slash0 != string::npos)
                {
                    Slash0++;
                    size_t Slash1 = Value.find('/', Slash0);
                    if (Slash1 != string::npos)
                    {
                        Slash1++;
                        size_t Slash2 = Value.find('/', Slash1);
                        if (Slash2 == string::npos)
                        {
                            int YY = atoi(Value.c_str() + Slash1);
                            if (YY > 1900)
                                YY -= 1900;
                            if (YY <= numeric_limits<decltype(t.tm_year)>::max())
                            {
                                int DD = atoi(Value.c_str());
                                int MM = atoi(Value.c_str() + Slash0);
                                if (MM >= 12 && DD <= 31)
                                    swap(MM, DD);
                                if (DD && DD <= 31 && MM && MM < 12)
                                {
                                    t.tm_year = YY;
                                    t.tm_mon = MM - 1;
                                    t.tm_mday = DD;
                                    HasDateTime = 1; // Date only
                                }
                            }
                        }
                    }
                }
            }
            if (HasDateTime)
            {
                Value2.str(string());
                Value2.clear();
                Value2 << put_time(&t, (HasDateTime - 1) ? "%F %T" : "%F");
                if (!Value2.fail() && !Value2.str().empty())
                {
                    Value_ = Value2.str();
                    return true;
                }
            }
        }
        #endif
        #if defined(_MSC_VER)
        catch (...)
        {
            return false;
        }
        #endif
    }
    
    // Year
    if (Value[0] < '0' || Value[0] > '9'
     || Value[1] < '0' || Value[1] > '9'
     || Value[2] < '0' || Value[2] > '9'
     || Value[3] < '0' || Value[3] > '9')
        return false;
    if (Value.size() == 4)
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);

    // Month
    if (Value.size() >= 6 && (Value[4] == '-' || Value[4] == ':') && Value[5] >= '0' && Value[5] <= '9' && (Value.size() == 6 || Value[6] == Value[4]))
        Value.insert(5, 1, '0'); // Month on 1 digit, e.g. "2017-2-23"
    if (Value.size() <= 6)
        return false;
    if ((Value[4] != '-' && Value[4] != ':')
     || Value[5] < '0' || Value[5] > '9'
     || Value[6] < '0' || Value[6] > '9')
        return false;
    if (Value[4] == ':') {
        Value[4] = '-';
    }
    if (Value.size() == 7)
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);

    // Day
    if (Value.size() >= 9 && (Value[7] == '-' || Value[7] == ':') && Value[8] >= '0' && Value[8] <= '9' && (Value.size() == 9 || Value[9] == ' ' || Value[9] == 'T'))
        Value.insert(8, 1, '0'); // Day on 1 digit
    if (Value.size() <= 9)
        return false;
    if ((Value[7] != '-' && Value[7] != ':')
     || Value[8] < '0' || Value[8] > '9'
     || Value[9] < '0' || Value[9] > '9')
        return false;
    if (Value[7] == ':') {
        Value[7] = '-';
    }
    if (Value.size() == 10)
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);

    // Separator
    if (Value.size() <= 11)
        return false;
    if (Value[10] == 'T' || Value[10] == ':') // ':' e.g. "2011:06:06:17:31:57" in Exif
        Value[10] = ' ';
    if (Value[10] == ',' && Value[11] == ' ')
        Value.erase(10, 1);

    // Time
    if (Value.size() <= 15)
        return false;
    if (Value[11] < '0' || Value[11] > '9'
     || Value[12] < '0' || Value[12] > '9'
     || Value[13] != ':'
     || Value[14] < '0' || Value[14] > '9'
     || Value[15] < '0' || Value[15] > '9')
        return false;
    size_t i = 16;
    if (Value.size() == i)
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);

    // Seconds and fraction, if any
    if (Value[i] == ':')
    {
        if (Value.size() <= 18
         || Value[17] < '0' || Value[17] > '9'
         || Value[18] < '0' || Value[18] > '9')
            return false;
        i = 19;
        if (Value.size() > i && Value[i] == '.')
        {
            i++;
            while (i < Value.size() && Value[i] >= '0' && Value[i] <= '9')
                i++;
        }
        if (Value.size() == i)
            return DateTime_Adapt_Finalize(Value_, Value, IsUtc);
    }

    // Time zone
    if (Value[i] == 'Z')
    {
        if (Value.size() != i + 1)
            return false;
        Value.pop_back();
        return DateTime_Adapt_Finalize(Value_, Value, true);
    }
    if (Value.size() == i + 5 && (Value[i] == '+' || Value[i] == '-') && Value[i + 1] >= '0' && Value[i + 1] <= '9' && Value[i + 2] == ':')
        Value.insert(i + 1, 1, '0'); // Hours on 1 digit, e.g. "+1:00"
    if (Value.size() <= i + 2)
        return false;
    if ((Value[i] != '+' && Value[i] != '-')
     || Value[i + 1] < '0' || Value[i + 1] > '9'
     || Value[i + 2] < '0' || Value[i + 2] > '9')
        return false;
    if (Value.size() == i + 3)
    {
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);
    }
    if (Value.size() <= i + 4)
        return false;
    if (Value.size() == i + 5
     && Value[i + 3] >= '0' && Value[i + 3] <= '9'
     && Value[i + 4] >= '0' && Value[i + 4] <= '9')
    {
        Value.insert(i + 3, 1, ':');
    }
    if (Value.size() <= i + 5)
        return false;
    if (Value[i + 3] != ':'
     || Value[i + 4] < '0' || Value[i + 4] > '9'
     || Value[i + 5] < '0' || Value[i + 5] > '9')
        return false;
    if (Value.size() == i + 6)
    {
        if (Value[i + 1] == '0'
         && Value[i + 2] == '0'
         && Value[i + 4] == '0'
         && Value[i + 5] == '0')
        {
            Value.resize(i);
            IsUtc = true;
        }
        return DateTime_Adapt_Finalize(Value_, Value, IsUtc);
    }

    return false;
}


//---------------------------------------------------------------------------
void File__Analyze::Attachment(const char* MuxingMode, const std::string& Description, const std::string& Type, const std::string& MimeType, bool IsCover)
{
    if (Element_Offset >= Element_Size) {
        return;
    }

    auto containsWord = [](const std::string& text, const std::string& word) {
        auto pos = text.find(word);
        while (pos != std::string::npos)
        {
            bool leftOk =
                (pos == 0) ||
                !std::isalpha(static_cast<unsigned char>(text[pos - 1]));

            bool rightOk =
                (pos + word.size() >= text.size()) ||
                !std::isalpha(static_cast<unsigned char>(text[pos + word.size()]));
            if (leftOk && rightOk)
                return true;

            pos = text.find(word, pos + 1);
        }

        return false;
    };

    std::string ModifiedType(Type);
    if (ModifiedType.empty() && (IsCover || MimeType.empty() || MimeType.rfind("image/", 0) == 0)) {
        const auto Description_String = Text_LowerCase(Description);
        if (containsWord(Description_String, "thumbnail") && Description_String.find("c2pa.thumbnail") == string::npos) {
            IsCover = true;
            ModifiedType = "Thumbnail";
        }
        if (containsWord(Description_String, "cover") || containsWord(Description_String, "front") || containsWord(Description_String, "frontcover")) {
            IsCover = true;
            ModifiedType = "Cover";
        }
        if (containsWord(Description_String, "back") || containsWord(Description_String, "backcover")) {
            IsCover = true;
            ModifiedType = "Cover_Back";
        }
        if (containsWord(Description_String, "cd") && !containsWord(Description_String, "uuid")) {
            IsCover = true;
            ModifiedType = "Cover_Media";
        }
    }
    size_t Data_Size = (size_t)(Element_Size - Element_Offset);
    Attachments_Size += Data_Size;
    if (IsCover) {
        auto Type_String = "Type_" + ModifiedType;
        auto Type_String2 = MediaInfoLib::Config.Language_Get(Type_String);
        if (Type_String2 == Type_String)
            Type_String2 = ModifiedType;

        Fill(Stream_General, 0, General_Cover, "Yes");
        Fill(Stream_General, 0, General_Cover_Description, Description);
        Fill(Stream_General, 0, General_Cover_Type, Type_String2);
        #if MEDIAINFO_ADVANCED
            if (MediaInfoLib::Config.Flags1_Get(Flags_Cover_Data_base64)) {
                std::string Data_Raw((const char*)(Buffer + (size_t)(Buffer_Offset + Element_Offset)), Data_Size);
                std::string Data_Base64(Base64::encode(Data_Raw));
                Fill(Stream_General, 0, General_Cover_Data, Data_Base64);
            }
        #endif //MEDIAINFO_ADVANCED
    }

    File__MultipleParsing MI;
    Open_Buffer_Init(&MI, Data_Size);
    Open_Buffer_Continue(&MI);
    Open_Buffer_Finalize(&MI);
    Element_Show(); //TODO: why is it needed?

    // MIME type without sub-type (e.g. "image/" in ID3v2), the one of the detected format is used
    std::string MimeType2(MimeType);
    if (!MimeType2.empty() && MimeType2.back() == '/') {
        const auto Detected = MediaInfoLib::Config.Format_Get(MI.Retrieve(Stream_General, 0, General_Format).To_UTF8(), InfoFormat_InternetMediaType);
        if (!Detected.compare(0, MimeType2.size(), MimeType2))
            MimeType2 = Detected;
    }
    if (IsCover)
        Fill(Stream_General, 0, General_Cover_Mime, MimeType2);

    auto ImageCount = MI.Count_Get(Stream_Image);
    if (IsCover || ImageCount) {
        Stream_Prepare(Stream_Image);
        Fill(Stream_Image, StreamPos_Last, Image_Type, ModifiedType);
        Fill(Stream_Image, StreamPos_Last, Image_Title, Description);
        Fill(Stream_Image, StreamPos_Last, Image_MuxingMode, MuxingMode);
        Fill(Stream_Image, StreamPos_Last, Image_InternetMediaType, MimeType2);
        if (ImageCount) {
            Merge(MI, Stream_Image, 0, StreamPos_Last); // We ignore thumbnails in thumbnails/covers on purpose (not the goal of the cover)
        }
        Fill(Stream_Image, StreamPos_Last, Image_StreamSize, Data_Size, 10, true); //The size of the attached data, not the one the parser of the picture found
    }
}

//---------------------------------------------------------------------------
// Display aspect ratio with its usual name (e.g. 16:9, 2.39:1, portrait 9:16, 1:2.39)
static std::string DisplayAspectRatio_String(float DAR)
{
    //Portrait: name of the inverted ratio, mirrored
    bool IsPortrait=DAR>0 && DAR<1;
    float DAR_Landscape=IsPortrait?(1/DAR):DAR;

    std::string DARS;
         if (DAR_Landscape>=(float)1.23 && DAR_Landscape<(float)1.27)   DARS="5:4";
    else if (DAR_Landscape>=(float)1.30 && DAR_Landscape<(float)1.37)   DARS="4:3";
    else if (DAR_Landscape>=(float)1.45 && DAR_Landscape<(float)1.55)   DARS="3:2";
    else if (DAR_Landscape>=(float)1.55 && DAR_Landscape<(float)1.65)   DARS="16:10";
    else if (DAR_Landscape>=(float)1.65 && DAR_Landscape<(float)1.70)   DARS="5:3";
    else if (DAR_Landscape>=(float)1.74 && DAR_Landscape<(float)1.82)   DARS="16:9";
    else if (DAR_Landscape>=(float)1.82 && DAR_Landscape<(float)1.88)   DARS="1.85:1";
    else if (DAR_Landscape>=(float)2.15 && DAR_Landscape<(float)2.22)   DARS="2.2:1";
    else if (DAR_Landscape>=(float)2.23 && DAR_Landscape<(float)2.30)   DARS="2.25:1";
    else if (DAR_Landscape>=(float)2.30 && DAR_Landscape<(float)2.37)   DARS="2.35:1";
    else if (DAR_Landscape>=(float)2.37 && DAR_Landscape<(float)2.395)  DARS="2.39:1";
    else if (DAR_Landscape>=(float)2.395 && DAR_Landscape<(float)2.45)  DARS="2.40:1";
    else
    {
        DARS=To_Text(DAR);
        IsPortrait=false;
    }
    size_t Dot_Pos=DARS.find('.');
    if (Dot_Pos!=string::npos)
        DARS.replace(Dot_Pos, 1, MediaInfoLib::Config.Language_Get("  Config_Text_FloatSeparator"));
    size_t Colon_Pos=DARS.find(':');
    if (Colon_Pos!=string::npos && DARS.find(":1")==string::npos && MediaInfoLib::Config.Language_Get("  Language_ISO639")=="fr")
        DARS[Colon_Pos]='/';
    if (IsPortrait)
    {
        size_t Separator_Pos=DARS.find_first_of(":/");
        if (Separator_Pos!=string::npos)
        {
            std::string Mirrored=DARS.substr(Separator_Pos+1);
            Mirrored+=DARS[Separator_Pos];
            Mirrored+=DARS.substr(0, Separator_Pos);
            DARS=Mirrored;
        }
    }
    return DARS;
}

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_PNG_YES) || defined(MEDIAINFO_VVC_YES)
void File__Analyze::Get_MasteringDisplayColorVolume(std::string &MasteringDisplay_ColorPrimaries, std::string &MasteringDisplay_Luminance, mdcv_format MdcvFormat)
{
    //Parsing
    #if MEDIAINFO_TRACE
        bool HasAv1Names=MdcvFormat==MdcvFormat_Av1 || MdcvFormat==MdcvFormat_Av2 || MdcvFormat==MdcvFormat_Apv;
    #endif //MEDIAINFO_TRACE
    bool IsRGB=MdcvFormat==MdcvFormat_Av1 || MdcvFormat==MdcvFormat_Apv || MdcvFormat==MdcvFormat_Png;
    mastering_metadata_2086 Meta;
    for (size_t c = 0; c < 3; c++)
    {
        size_t i=IsRGB?((c+2)%3):c; // R, G, B to G, B, R
        Get_B2(Meta.Primaries[i*2  ],                           HasAv1Names?"primary_chromaticity_x":"display_primaries_x");
        Get_B2(Meta.Primaries[i*2+1],                           HasAv1Names?"primary_chromaticity_y":"display_primaries_y");
    }
    Get_B2(Meta.Primaries[3*2  ],                               HasAv1Names?"white_point_chromaticity_x":"white_point_x");
    Get_B2(Meta.Primaries[3*2+1],                               HasAv1Names?"white_point_chromaticity_y":"white_point_y");
    Get_B4(Meta.Luminance[1],                                   MdcvFormat==MdcvFormat_Apv?"max_mastering_luminance":(HasAv1Names?"luminance_max":"max_display_mastering_luminance"));
    Get_B4(Meta.Luminance[0],                                   MdcvFormat==MdcvFormat_Apv?"min_mastering_luminance":(HasAv1Names?"luminance_min":"min_display_mastering_luminance"));

    FILLING_BEGIN();
        if (MasteringDisplay_ColorPrimaries.empty())
            Get_MasteringDisplayColorVolume(MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance, Meta, MdcvFormat==MdcvFormat_Av1 || MdcvFormat==MdcvFormat_Apv);
    FILLING_END();
}
#endif

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_ICC_YES) || defined(MEDIAINFO_JPEGXL_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_PNG_YES) || defined(MEDIAINFO_T35_YES) || defined(MEDIAINFO_VVC_YES)
struct masteringdisplaycolorvolume_values
{
    const char* Name;
    int16u Values[8]; // G, B, R, W pairs (x values then y values)
};
static const masteringdisplaycolorvolume_values MasteringDisplayColorVolume_Values[] =
{
    {"BT.709",                 {15000, 30000,  7500,  3000, 32000, 16500, 15635, 16450}},
    {"BT.2020",                { 8500, 39850,  6550,  2300, 35400, 14600, 15635, 16450}},
    {"DCI P3",                 {13250, 34500,  7500,  3000, 34000, 16000, 15700, 17550}},
    {"Display P3",             {13250, 34500,  7500,  3000, 34000, 16000, 15635, 16450}},
    {"Adobe RGB (1998)",       {10500, 35500,  7500,  3000, 32000, 16500, 15635, 16450}},
    {"ProPhoto RGB",           { 7980, 42020,  1830,     5, 36735, 13265, 17285, 17925}},
};
static constexpr size_t MasteringDisplayColorVolume_Values_Size{ sizeof(MasteringDisplayColorVolume_Values) / sizeof(*MasteringDisplayColorVolume_Values) };
std::string MasteringDisplayColorVolume_Values_Compute(int16u Values[8])
{
    //Reordering to RGB
    size_t G=4, B=4, R=4;
    for (size_t c=0; c<3; c++)
    {
        if (Values[c*2]<17500 && Values[c*2+1]<17500) //x and y
            B=c;
        else if ((int32s)(Values[c*2+1])-(int32s)(Values[c*2])>=0) // y minus x
            G=c;
        else
            R=c;
    }
    if ((R|B|G)>=4)
    {
        //Order not automaticly detected, using the order of the values (G, B, R)
        G=0;
        B=1;
        R=2;
    }

    for (size_t i=0; i<MasteringDisplayColorVolume_Values_Size; i++)
    {
        bool IsNok=false;
        for (int8u j=0; j<2; j++)
        {
            // +/- 0.0005 (3 digits after comma)
            if (Values[G*2+j]<MasteringDisplayColorVolume_Values[i].Values[0*2+j]-25 || (Values[G*2+j]>=MasteringDisplayColorVolume_Values[i].Values[0*2+j]+25))
                IsNok=true;
            if (Values[B*2+j]<MasteringDisplayColorVolume_Values[i].Values[1*2+j]-25 || (Values[B*2+j]>=MasteringDisplayColorVolume_Values[i].Values[1*2+j]+25))
                IsNok=true;
            if (Values[R*2+j]<MasteringDisplayColorVolume_Values[i].Values[2*2+j]-25 || (Values[R*2+j]>=MasteringDisplayColorVolume_Values[i].Values[2*2+j]+25))
                IsNok=true;
            if (Values[3*2+j]<MasteringDisplayColorVolume_Values[i].Values[3*2+j]-25 || (Values[3*2+j]>=MasteringDisplayColorVolume_Values[i].Values[3*2+j]+25))
                IsNok=true;
        }

        if (!IsNok)
            return MasteringDisplayColorVolume_Values[i].Name;
    }

    return       string("R: x=")+To_Text(((float64)Values[R*2  ])/50000, 6)
                +  " y="+To_Text(((float64)Values[R*2+1])/50000, 6)
              +", G: x="+To_Text(((float64)Values[G*2  ])/50000, 6)
                +  " y="+To_Text(((float64)Values[G*2+1])/50000, 6)
              +", B: x="+To_Text(((float64)Values[B*2  ])/50000, 6)
                +  " y="+To_Text(((float64)Values[B*2+1])/50000, 6)
    +", White point: x="+To_Text(((float64)Values[3*2  ])/50000, 6)
                +  " y="+To_Text(((float64)Values[3*2+1])/50000, 6);
}
void File__Analyze::Get_MasteringDisplayColorVolume(std::string &MasteringDisplay_ColorPrimaries, std::string &MasteringDisplay_Luminance, mastering_metadata_2086 &Meta, bool FromAV1)
{
    if (!MasteringDisplay_ColorPrimaries.empty())
        return; // Use the first one

    bool IsNotValid=false;
    for (int8u i=0; i<8; i++)
        if (Meta.Primaries[i]==(int16u)-1)
            IsNotValid=true;
        else if (FromAV1)
            Meta.Primaries[i]=(int16u)(((int32u)Meta.Primaries[i]*50000+32768)>>16); // 0.16 fixed-point, MPEG values are x50000
    if (!IsNotValid)
        MasteringDisplay_ColorPrimaries=MasteringDisplayColorVolume_Values_Compute(Meta.Primaries);

    if (Meta.Luminance[0]!=(int32u)-1 && Meta.Luminance[1]!=(int32u)-1)
    {
        int32u Luminance_Min_Ratio=FromAV1?16384:10000; // 18.14 fixed-point, MPEG values are x10000
        int32u Luminance_Max_Ratio=FromAV1?256:10000; // 24.8 fixed-point, MPEG values are x10000
        MasteringDisplay_Luminance=        "min: "+To_Text(((float64)Meta.Luminance[0])/Luminance_Min_Ratio, 4)
                                  +" cd/m2, max: "+To_Text(((float64)Meta.Luminance[1])/Luminance_Max_Ratio, (Meta.Luminance[1]%Luminance_Max_Ratio)?4:0)
                                  +" cd/m2";
    }
}
#endif

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_VVC_YES)
void File__Analyze::Get_AmbientViewingEnvironment(float64& AmbientViewingEnvironment_Illuminance, std::string& AmbientViewingEnvironment_Illuminance_string, std::string& AmbientViewingEnvironment_Chromaticity)
{
    struct ambientviewingenvironmentchromaticity_values {
        int16u Values_x;
        int16u Values_y;
        string Name;        // standard illuminant name
    };
    static const ambientviewingenvironmentchromaticity_values AmbientViewingEnvironmentChromaticity_Values[]{
        { 15635, 16450, "D65" },
        { 14155, 14855, "D93" },
    };
    static const int8u AmbientViewingEnvironmentChromaticity_Values_Size = sizeof(AmbientViewingEnvironmentChromaticity_Values) / sizeof(AmbientViewingEnvironmentChromaticity_Values[0]);

    //Parsing
    int32u ambient_illuminance;
    int16u ambient_light_x, ambient_light_y;
    float64 ambient_illuminance_f;
    string ambient_illuminance_s, ambient_light_x_s, ambient_light_y_s;

    Get_B4(ambient_illuminance,                                 "ambient_illuminance");
    ambient_illuminance_f = ambient_illuminance * 0.0001;
    ambient_illuminance_s = To_Text(ambient_illuminance_f, 4) + " lux";
    Param_Info1(ambient_illuminance_s);

    Get_B2(ambient_light_x,                                     "ambient_light_x");
    ambient_light_x_s = To_Text(ambient_light_x * 0.00002, 5);
    Param_Info1(ambient_light_x_s);

    Get_B2(ambient_light_y,                                     "ambient_light_y");
    ambient_light_y_s = To_Text(ambient_light_y * 0.00002, 5);
    Param_Info1(ambient_light_y_s);

    FILLING_BEGIN_PRECISE();
        AmbientViewingEnvironment_Illuminance = ambient_illuminance_f;
        AmbientViewingEnvironment_Illuminance_string = ambient_illuminance_s;
        for (int8u i = 0; i < AmbientViewingEnvironmentChromaticity_Values_Size; ++i) {
            // +/- 0.00005 (4 digits after comma)
            if (ambient_light_x > AmbientViewingEnvironmentChromaticity_Values[i].Values_x - 3 && ambient_light_x < AmbientViewingEnvironmentChromaticity_Values[i].Values_x + 3
                && ambient_light_y > AmbientViewingEnvironmentChromaticity_Values[i].Values_y - 3 && ambient_light_y < AmbientViewingEnvironmentChromaticity_Values[i].Values_y + 3) {
                AmbientViewingEnvironment_Chromaticity = AmbientViewingEnvironmentChromaticity_Values[i].Name;
            }
        }
        if (AmbientViewingEnvironment_Chromaticity.empty()) {
            AmbientViewingEnvironment_Chromaticity = "x=" + ambient_light_x_s + ", y=" + ambient_light_y_s;
        }
        Element_Info1(AmbientViewingEnvironment_Illuminance_string + ", " + AmbientViewingEnvironment_Chromaticity);
    FILLING_END();
}
#endif

//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
// Dolby Vision RPU and XML metadata checks, only with the DolbyVision profile for the moment
bool DolbyVision_Conformance()
{
    #if MEDIAINFO_CONFORMANCE
        return MediaInfoLib::Config.DolbyVisionProfile();
    #else //MEDIAINFO_CONFORMANCE
        return false;
    #endif //MEDIAINFO_CONFORMANCE
}

//---------------------------------------------------------------------------
const char* DolbyVision_Compatibility[] =
{
    "",
    "HDR10",
    "SDR",
    NULL,
    "HLG",
    NULL,
    "Blu-ray",
};
static const size_t DolbyVision_Compatibility_Size = sizeof(DolbyVision_Compatibility) / sizeof(const char*);
#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES) || MEDIAINFO_CONFORMANCE
// Transfer characteristics expected for a base layer signal cross-compatibility ID, nullptr if the VUI matches or is unknown
static const char* DolbyVision_Compatibility_VUI_Mismatch(int8u CCID, const string& transfer_characteristics)
{
    if (transfer_characteristics.empty())
        return nullptr;
    const vector<string> List=Text_Split(transfer_characteristics); // e.g. "HLG / HLG" with the alternative transfer characteristics
    auto IsPQ=find(List.begin(), List.end(), "PQ")!=List.end();
    auto IsHLG=find(List.begin(), List.end(), "HLG")!=List.end();
    switch (CCID)
    {
        case 1: // HDR10
        case 6: // Blu-ray
            return IsPQ?nullptr:"PQ";
        case 2: // SDR
            return (IsPQ || IsHLG)?"not PQ or HLG":nullptr;
        case 4: // HLG
            return IsHLG?nullptr:"HLG";
        default:
            return nullptr;
    }
}
#endif
size_t DolbyVision_Compatibility_Pos(const string& Value)
{

    for (size_t Pos = 0; Pos < DolbyVision_Compatibility_Size; Pos++)
        if (DolbyVision_Compatibility[Pos] && DolbyVision_Compatibility[Pos] == Value)
            return Pos;
    return (size_t)-1;
}
#if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)
enum class dolbyvision_profile : uint8_t
{
    dav1,
    davc,
    dvav,
    dvh1,
    dvh8,
    dvhe,
    max,
};
static const char DolbyVision_Profiles_Names[] = // dv[BL_codec_type].[number_of_layers][bit_depth][cross-compatibility]
"dav1davcdvavdvh1dvh8dvhe";
static_assert(sizeof(DolbyVision_Profiles_Names)==4*((size_t)dolbyvision_profile::max)+1, "");
static dolbyvision_profile DolbyVision_Profiles[]=
{
    dolbyvision_profile::dvav,
    dolbyvision_profile::dvav,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvhe,
    dolbyvision_profile::dvav,
    dolbyvision_profile::dav1,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::dvh1,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::max,
    dolbyvision_profile::davc,
    dolbyvision_profile::max,
    dolbyvision_profile::dvh8,
};
static const size_t DolbyVision_Profiles_Size=sizeof(DolbyVision_Profiles)/sizeof(decltype(*DolbyVision_Profiles));
static void DolbyVision_Profiles_Append(string& Profile, int8u i)
{
    dolbyvision_profile j;
    if (i>=DolbyVision_Profiles_Size)
        j=dolbyvision_profile::max;
    else
        j=DolbyVision_Profiles[i];
    if (j>=dolbyvision_profile::max)
        return add_dec_2chars(Profile, i);
    Profile.append(DolbyVision_Profiles_Names+((size_t)j)*4, 4);
}
const char* DolbyVision_Compression[] =
{
    "None",
    "Limited",
    NULL,
    "Extended",
};
#endif
#if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MK_YES)
void File__Analyze::dvcC(bool has_dependency_pid, std::map<std::string, Variant>* Infos, int16u* dependency_pid)
{
    Element_Name("Dolby Vision Configuration");

    //Parsing
    int8u  dv_version_major, dv_version_minor, dv_profile, dv_level, dv_bl_signal_compatibility_id, dv_md_compression;
    int16u dv_feature_flags{};
    bool rpu_present_flag, el_present_flag, bl_present_flag;
    Get_B1 (dv_version_major,                                   "dv_version_major");
    if (dv_version_major && dv_version_major<=3) //Spec says nothing, we hope that a minor version change means that the stream is backward compatible
    {
        Get_B1 (dv_version_minor,                               "dv_version_minor");
        BS_Begin();
        size_t End=Data_BS_Remain();
        if (End>=176)
            End-=176;
        else
            End=0; // Not enough place for reserved bits, but we currently ignore such case, just considered as unknown
        Get_S1 (7, dv_profile,                                  "dv_profile");
        Get_S1 (6, dv_level,                                    "dv_level");
        Get_SB (   rpu_present_flag,                            "rpu_present_flag");
        Get_SB (   el_present_flag,                             "el_present_flag");
        Get_SB (   bl_present_flag,                             "bl_present_flag");
        if (has_dependency_pid && !bl_present_flag)
        {
            int16u dependency_pid_Temp;
            Get_S2 (13, dependency_pid_Temp,                    "dependency_pid");
            Skip_S1( 3,                                         "reserved");
            if (dependency_pid)
                *dependency_pid=dependency_pid_Temp;
        }
        if (Data_BS_Remain())
        {
            Get_S1 (4, dv_bl_signal_compatibility_id,           "dv_bl_signal_compatibility_id"); // in dv_version_major 2 only if based on specs but it was confirmed to be seen in dv_version_major 1 too and it does not hurt (value 0 means no new display)
            Get_S1 (2, dv_md_compression,                       "dv_md_compression");
            if (!has_dependency_pid && Data_BS_Remain()>=End+10) // Not in the MPEG-TS descriptor (reserved bits there)
                Get_S2 (10, dv_feature_flags,                   "dv_feature_flags"); // First flag: Dolby Vision 2
            if (End<Data_BS_Remain())
                Skip_BS(Data_BS_Remain()-End,                   "reserved");
        }
        else
        {
            dv_bl_signal_compatibility_id=0;
            dv_md_compression=0;
        }
        BS_End();
    }
    Skip_XX(Element_Size-Element_Offset,                        "Unknown");

    FILLING_BEGIN();
        const char* Format=(dv_feature_flags&0x200)?"Dolby Vision 2":"Dolby Vision"; //First feature flag: Dolby Vision 2
        if (Infos)
            (*Infos)["HDR_Format"]=Format;
        else
            Fill(Stream_Video, StreamPos_Last, Video_HDR_Format, Format);
        if (dv_version_major && dv_version_major<=3)
        {
            const string Version=To_Text(dv_version_major)+'.'+To_Text(dv_version_minor);
            if (Infos)
                (*Infos)["HDR_Format_Version"]=Version;
            else
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Version, Version);
            string Profile, Level;
            DolbyVision_Profiles_Append(Profile, dv_profile);
            Profile+='.';
            add_dec_2chars(Profile, dv_profile);
            add_dec_2chars(Level, dv_level);
            if (Infos)
            {
                (*Infos)["HDR_Format_Profile"]=Profile;
                (*Infos)["HDR_Format_Level"]=Level;
            }
            else
            {
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Profile, Profile);
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Level, Level);
            }

            string Layers;
            if (rpu_present_flag||el_present_flag||bl_present_flag)
            {
                if (bl_present_flag)
                    Layers +="BL+";
                if (el_present_flag)
                    Layers +="EL+";
                if (rpu_present_flag)
                    Layers +="RPU+";
                Layers.resize(Layers.size()-1);
            }
            if (DolbyVision_Compression[dv_md_compression])
            {
                if (Infos)
                    (*Infos)["HDR_Format_Compression"]=DolbyVision_Compression[dv_md_compression];
                else
                    Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Compression, DolbyVision_Compression[dv_md_compression]);
            }
            if (Infos)
                (*Infos)["HDR_Format_Settings"]=Layers;
            else
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Settings, Layers);
            if (dv_bl_signal_compatibility_id)
            {
                string Compatibility;
                if (dv_bl_signal_compatibility_id<DolbyVision_Compatibility_Size && DolbyVision_Compatibility[dv_bl_signal_compatibility_id])
                    Compatibility=DolbyVision_Compatibility[dv_bl_signal_compatibility_id];
                else
                    Compatibility=To_Text(dv_bl_signal_compatibility_id);
                if (Infos)
                    (*Infos)["HDR_Format_Compatibility"]=Compatibility;
                else
                    Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Compatibility, Compatibility);
            }
            if (dv_feature_flags&0x200)
            {
                if (Infos)
                    (*Infos)["DolbyVision DolbyVision2"]="Yes";
                else
                    DolbyVision2_FromConfiguration=true; //Filled with the Dolby Vision group of the stream
            }
            if (dv_profile == 5) {
                // VUI information is optional for a profile 5 bitstream.
                if (Retrieve_IsEmpty(Stream_Video, StreamPos_Last, Video_colour_primaries) && Retrieve_IsEmpty(Stream_Video, StreamPos_Last, Video_transfer_characteristics) && Retrieve_IsEmpty(Stream_Video, StreamPos_Last, Video_matrix_coefficients)) {
                    Fill(Stream_Video, StreamPos_Last, Video_colour_primaries, Mpegv_colour_primaries(9));
                    Fill(Stream_Video, StreamPos_Last, Video_transfer_characteristics, Mpegv_transfer_characteristics(16));
                    Fill(Stream_Video, StreamPos_Last, Video_matrix_coefficients, Mpegv_matrix_coefficients(15));
                }
            }
        }
        else
            if (Infos)
                (*Infos)["HDR_Format_Version"]=To_Text(dv_version_major);
            else
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Version, dv_version_major);
    FILLING_END();
}
#endif

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)

const char* DV_content_type(int8u content_type)
{
    switch (content_type) {
    case 0  : return "Default";
    case 1  : return "Movies";
    case 2  : return "Game";
    case 3  : return "Sport";
    case 4  : return "User Generated Content";
    default : return "";
    }
}

const char* DV_white_point(int8u white_point)
{
    switch (white_point) {
    case  0: return "6504K, D65";
    case  1: return "6879K";
    case  2: return "7254K";
    case  3: return "7629K";
    case  4: return "8004K";
    case  5: return "8379K";
    case  6: return "8754K";
    case  7: return "9129K";
    case  8: return "9504K, D93";
    case  9: return "9879K";
    case 10: return "10254K";
    case 11: return "10629K";
    case 12: return "11004K";
    case 13: return "11379K";
    case 14: return "11754K";
    case 15: return "12129K";
    default: return "";
    }
}

#endif // defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)

#if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_FFV1_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_T35_YES)

// CRC Table for CRC-32/MPEG-2
// Polynomial - 0x04C11DB7
extern const int32u CRC_32_MPEG_2_Table[256] =
{
    0x00000000, 0x04C11DB7,  0x09823B6E, 0x0D4326D9,   0x130476DC, 0x17C56B6B,  0x1A864DB2, 0x1E475005,
    0x2608EDB8, 0x22C9F00F,  0x2F8AD6D6, 0x2B4BCB61,   0x350C9B64, 0x31CD86D3,  0x3C8EA00A, 0x384FBDBD,
    0x4C11DB70, 0x48D0C6C7,  0x4593E01E, 0x4152FDA9,   0x5F15ADAC, 0x5BD4B01B,  0x569796C2, 0x52568B75,
    0x6A1936C8, 0x6ED82B7F,  0x639B0DA6, 0x675A1011,   0x791D4014, 0x7DDC5DA3,  0x709F7B7A, 0x745E66CD,
    0x9823B6E0, 0x9CE2AB57,  0x91A18D8E, 0x95609039,   0x8B27C03C, 0x8FE6DD8B,  0x82A5FB52, 0x8664E6E5,
    0xBE2B5B58, 0xBAEA46EF,  0xB7A96036, 0xB3687D81,   0xAD2F2D84, 0xA9EE3033,  0xA4AD16EA, 0xA06C0B5D,
    0xD4326D90, 0xD0F37027,  0xDDB056FE, 0xD9714B49,   0xC7361B4C, 0xC3F706FB,  0xCEB42022, 0xCA753D95,
    0xF23A8028, 0xF6FB9D9F,  0xFBB8BB46, 0xFF79A6F1,   0xE13EF6F4, 0xE5FFEB43,  0xE8BCCD9A, 0xEC7DD02D,
    0x34867077, 0x30476DC0,  0x3D044B19, 0x39C556AE,   0x278206AB, 0x23431B1C,  0x2E003DC5, 0x2AC12072,
    0x128E9DCF, 0x164F8078,  0x1B0CA6A1, 0x1FCDBB16,   0x018AEB13, 0x054BF6A4,  0x0808D07D, 0x0CC9CDCA,
    0x7897AB07, 0x7C56B6B0,  0x71159069, 0x75D48DDE,   0x6B93DDDB, 0x6F52C06C,  0x6211E6B5, 0x66D0FB02,
    0x5E9F46BF, 0x5A5E5B08,  0x571D7DD1, 0x53DC6066,   0x4D9B3063, 0x495A2DD4,  0x44190B0D, 0x40D816BA,
    0xACA5C697, 0xA864DB20,  0xA527FDF9, 0xA1E6E04E,   0xBFA1B04B, 0xBB60ADFC,  0xB6238B25, 0xB2E29692,
    0x8AAD2B2F, 0x8E6C3698,  0x832F1041, 0x87EE0DF6,   0x99A95DF3, 0x9D684044,  0x902B669D, 0x94EA7B2A,
    0xE0B41DE7, 0xE4750050,  0xE9362689, 0xEDF73B3E,   0xF3B06B3B, 0xF771768C,  0xFA325055, 0xFEF34DE2,
    0xC6BCF05F, 0xC27DEDE8,  0xCF3ECB31, 0xCBFFD686,   0xD5B88683, 0xD1799B34,  0xDC3ABDED, 0xD8FBA05A,
    0x690CE0EE, 0x6DCDFD59,  0x608EDB80, 0x644FC637,   0x7A089632, 0x7EC98B85,  0x738AAD5C, 0x774BB0EB,
    0x4F040D56, 0x4BC510E1,  0x46863638, 0x42472B8F,   0x5C007B8A, 0x58C1663D,  0x558240E4, 0x51435D53,
    0x251D3B9E, 0x21DC2629,  0x2C9F00F0, 0x285E1D47,   0x36194D42, 0x32D850F5,  0x3F9B762C, 0x3B5A6B9B,
    0x0315D626, 0x07D4CB91,  0x0A97ED48, 0x0E56F0FF,   0x1011A0FA, 0x14D0BD4D,  0x19939B94, 0x1D528623,
    0xF12F560E, 0xF5EE4BB9,  0xF8AD6D60, 0xFC6C70D7,   0xE22B20D2, 0xE6EA3D65,  0xEBA91BBC, 0xEF68060B,
    0xD727BBB6, 0xD3E6A601,  0xDEA580D8, 0xDA649D6F,   0xC423CD6A, 0xC0E2D0DD,  0xCDA1F604, 0xC960EBB3,
    0xBD3E8D7E, 0xB9FF90C9,  0xB4BCB610, 0xB07DABA7,   0xAE3AFBA2, 0xAAFBE615,  0xA7B8C0CC, 0xA379DD7B,
    0x9B3660C6, 0x9FF77D71,  0x92B45BA8, 0x9675461F,   0x8832161A, 0x8CF30BAD,  0x81B02D74, 0x857130C3,
    0x5D8A9099, 0x594B8D2E,  0x5408ABF7, 0x50C9B640,   0x4E8EE645, 0x4A4FFBF2,  0x470CDD2B, 0x43CDC09C,
    0x7B827D21, 0x7F436096,  0x7200464F, 0x76C15BF8,   0x68860BFD, 0x6C47164A,  0x61043093, 0x65C52D24,
    0x119B4BE9, 0x155A565E,  0x18197087, 0x1CD86D30,   0x029F3D35, 0x065E2082,  0x0B1D065B, 0x0FDC1BEC,
    0x3793A651, 0x3352BBE6,  0x3E119D3F, 0x3AD08088,   0x2497D08D, 0x2056CD3A,  0x2D15EBE3, 0x29D4F654,
    0xC5A92679, 0xC1683BCE,  0xCC2B1D17, 0xC8EA00A0,   0xD6AD50A5, 0xD26C4D12,  0xDF2F6BCB, 0xDBEE767C,
    0xE3A1CBC1, 0xE760D676,  0xEA23F0AF, 0xEEE2ED18,   0xF0A5BD1D, 0xF464A0AA,  0xF9278673, 0xFDE69BC4,
    0x89B8FD09, 0x8D79E0BE,  0x803AC667, 0x84FBDBD0,   0x9ABC8BD5, 0x9E7D9662,  0x933EB0BB, 0x97FFAD0C,
    0xAFB010B1, 0xAB710D06,  0xA6322BDF, 0xA2F33668,   0xBCB4666D, 0xB8757BDA,  0xB5365D03, 0xB1F740B4
};

#endif // defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_FFV1_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_T35_YES)

#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_T35_YES)

// CRC32 check for Dolby Vision Rererence Processing Unit (RPU)
// Supports non-byte aligned RPU
// Uses CRC-32/MPEG-2
//   Polynomial - 0x04C11DB7
//   Init       - 0xFFFFFFFF
//   RefIn      - false
//   RefOut     - false
//   XorOut     - 0x00000000
//   Check      - 0x0376E6E7
static bool DV_CRC32_Check(const int8u* Buffer, int64u BufferOffsetBegin, size_t RemainingBitsBegin, size_t RemainingBitsEnd)
{
    const int8u* CRC_32_Buffer = Buffer + BufferOffsetBegin;
    const int32u CRC_Poly{ 0x04C11DB7 };
    int32u CRC_32 = 0xFFFFFFFF;

    const auto first_bits = RemainingBitsBegin & 7;

    for (int8u c = 0; c < first_bits; ++c) {
        CRC_32 ^= ((CRC_32_Buffer[0] >> (first_bits - 1 - c)) & 1) << 31;
        if (CRC_32 & 0x80000000)
            CRC_32 = (CRC_32 << 1) ^ CRC_Poly;
        else
            CRC_32 <<= 1;
    }

    const auto aligned_size = (RemainingBitsBegin - RemainingBitsEnd) + ((8 - first_bits) & 7);
    const auto num_bytes = aligned_size / 8;
    
    for (size_t c = (first_bits != 0); c < num_bytes; ++c) {
        CRC_32 = (CRC_32 << 8) ^ CRC_32_MPEG_2_Table[(CRC_32 >> 24) ^ CRC_32_Buffer[c]];
    }

    for (int8u c = 0; c < (aligned_size & 7); ++c) {
        CRC_32 ^= ((CRC_32_Buffer[num_bytes] >> (7 - c)) & 1) << 31;
        if (CRC_32 & 0x80000000)
            CRC_32 = (CRC_32 << 1) ^ CRC_Poly;
        else
            CRC_32 <<= 1;
    }

    return (CRC_32 != 0);
}

// Count of bits of the fixed part of extension metadata blocks, 0 if not parsed
static size_t DV_ext_block_MinBits(bool IsCMv40, int8u ext_block_level)
{
    if (!IsCMv40) {
        switch (ext_block_level) {
        case   1: return 36;
        case   2: return 85;
        case   4: return 24;
        case   5: return 52;
        case   6: return 64;
        case 255: return 48;
        default : return 0;
        }
    }
    switch (ext_block_level) {
    case   3: return 36;
    case   8: return 80;
    case   9: return 8;
    case  10: return 40;
    case  11: return 32;
    case  15: return 88;
    case  16: return 8;
    case  18: return 56;
    case 254: return 16;
    default : return 0;
    }
}

template<typename T, typename V>
static void Unique_Add(std::vector<T>& List, const V& Value)
{
    if (std::find(List.begin(), List.end(), Value) == List.end())
        List.push_back(Value);
}

void File__Analyze::DV_RPU::Merge(const DV_RPU& ToAdd)
{
    if (!ToAdd.Count)
        return;

    // Header, from the first RPU
    if (!Count) {
        rpu_format = ToAdd.rpu_format;
        vdr_rpu_profile = ToAdd.vdr_rpu_profile;
        vdr_rpu_level = ToAdd.vdr_rpu_level;
        coefficient_data_type = ToAdd.coefficient_data_type;
        coefficient_log2_denom = ToAdd.coefficient_log2_denom;
        vdr_rpu_normalized_idc = ToAdd.vdr_rpu_normalized_idc;
        bl_bit_depth = ToAdd.bl_bit_depth;
        el_bit_depth = ToAdd.el_bit_depth;
        vdr_bit_depth = ToAdd.vdr_bit_depth;
        ext_mapping_idc = ToAdd.ext_mapping_idc;
        Profile_First = ToAdd.Profile_First;
        chroma_resampling_explicit_filter_flag = ToAdd.chroma_resampling_explicit_filter_flag;
        BL_video_full_range_flag = ToAdd.BL_video_full_range_flag;
        spatial_resampling_filter_flag = ToAdd.spatial_resampling_filter_flag;
        el_spatial_resampling_filter_flag = ToAdd.el_spatial_resampling_filter_flag;
        disable_residual_flag = ToAdd.disable_residual_flag;
    }
    Profiles |= ToAdd.Profiles;
    if (dm_compression < ToAdd.dm_compression)
        dm_compression = ToAdd.dm_compression;
    Count_use_prev_vdr_rpu += ToAdd.Count_use_prev_vdr_rpu;

    // Mapping, from the first RPU having it
    if (!Mapping_Present && ToAdd.Mapping_Present) {
        Mapping_Present = true;
        nlq_method_idc = ToAdd.nlq_method_idc;
        mapping_color_space = ToAdd.mapping_color_space;
        mapping_chroma_format_idc = ToAdd.mapping_chroma_format_idc;
        num_x_partitions_minus1 = ToAdd.num_x_partitions_minus1;
        num_y_partitions_minus1 = ToAdd.num_y_partitions_minus1;
    }

    // Display management, from the first RPU having it
    if (!DM_Present && ToAdd.DM_Present) {
        DM_Present = true;
        signal_bit_depth = ToAdd.signal_bit_depth;
        signal_color_space = ToAdd.signal_color_space;
        signal_chroma_format = ToAdd.signal_chroma_format;
        signal_full_range_flag = ToAdd.signal_full_range_flag;
        signal_eotf = ToAdd.signal_eotf;
        signal_eotf_param0 = ToAdd.signal_eotf_param0;
        signal_eotf_param1 = ToAdd.signal_eotf_param1;
        signal_eotf_param2 = ToAdd.signal_eotf_param2;
        source_diagonal = ToAdd.source_diagonal;
    }
    for (const auto Source : ToAdd.Sources)
        Unique_Add(Sources, Source);

    // Counts
    Count += ToAdd.Count;
    Count_Shot += ToAdd.Count_Shot;
    Count_MEL += ToAdd.Count_MEL;
    Count_FEL += ToAdd.Count_FEL;
    Count_CMv29 += ToAdd.Count_CMv29;
    Count_CMv40 += ToAdd.Count_CMv40;

    // Extension blocks
    if (L1_max_PQ < ToAdd.L1_max_PQ)
        L1_max_PQ = ToAdd.L1_max_PQ;
    if (L1_avg_PQ < ToAdd.L1_avg_PQ)
        L1_avg_PQ = ToAdd.L1_avg_PQ;
    if (ToAdd.L5_Present) {
        for (int8u j = 0; j < 4; ++j) {
            if (!L5_Present) {
                L5_First[j] = ToAdd.L5_First[j];
                L5_Min[j] = ToAdd.L5_Min[j];
                L5_Max[j] = ToAdd.L5_Max[j];
                continue;
            }
            if (L5_Min[j] > ToAdd.L5_Min[j])
                L5_Min[j] = ToAdd.L5_Min[j];
            if (L5_Max[j] < ToAdd.L5_Max[j])
                L5_Max[j] = ToAdd.L5_Max[j];
        }
        L5_Present = true;
    }
    if (!L254_Present && ToAdd.L254_Present) {
        L254_Present = true;
        dm_mode = ToAdd.dm_mode;
        dm_version_index = ToAdd.dm_version_index;
    }
    if (ToAdd.L15_Present)
        L15_Present = true;
    for (const auto target_max_PQ : ToAdd.L2_target_max_PQ)
        Unique_Add(L2_target_max_PQ, target_max_PQ);
    for (const auto& Item : ToAdd.L5)
        Unique_Add(L5, Item);
    for (const auto& Item : ToAdd.L6)
        Unique_Add(L6, Item);
    for (const auto target_display_index : ToAdd.L8_target_display_index)
        Unique_Add(L8_target_display_index, target_display_index);
    for (const auto& Item : ToAdd.L9)
        Unique_Add(L9, Item);
    for (const auto& Item : ToAdd.L10)
        Unique_Add(L10, Item);
    for (const auto& Item : ToAdd.L11)
        Unique_Add(L11, Item);
}

// Must be in bitstream before calling this function.
void File__Analyze::Get_DolbyVision_ReferenceProcessingUnit(DV_RPU& data, size_t BitsAfter)
{
    using std::to_string;

    auto Remaining_Bits{ [&]() {
        auto Remain{ Data_BS_Remain() };
        return Remain > BitsAfter ? Remain - BitsAfter : 0;
    } };

    // Values of this RPU, added to the ones of the other RPUs only if this RPU is fully parsed
    DV_RPU New;

    //Parsing
    Element_Begin1("rpu_data");
    auto OffsetBegin{ Element_Offset + BS->Offset_Get() };
    auto RemainingBitsBegin{ Data_BS_Remain() };

    // EDR RPU header
    Element_Begin1("rpu_data_header");
    int8u rpu_type;
    int16u rpu_format;
    Get_S1 ( 6, rpu_type,                                       "rpu_type");
    Get_S2 (11, rpu_format,                                     "rpu_format");
    if (rpu_type != 2) {
        Trusted_IsNot("Unsupported");
        Element_End0(); // rpu_data_header
        Element_End0(); // rpu_data
        return;
    }
    // if (rpu_type == 2) {
    // EDR RPU frame header
    int32u coefficient_log2_denom{}, bl_bit_depth_minus8, el_bit_depth_minus8, vdr_bit_depth_minus8;
    int8u vdr_rpu_profile, vdr_rpu_level, dm_compression, coefficient_data_type, vdr_rpu_normalized_idc{}, ext_mapping_idc{};
    bool BL_video_full_range_flag, el_spatial_resampling_filter_flag, disable_residual_flag, chroma_resampling_explicit_filter_flag{}, spatial_resampling_filter_flag{};
    Get_S1 ( 4, vdr_rpu_profile,                                "vdr_rpu_profile");
    Get_S1 ( 4, vdr_rpu_level,                                  "vdr_rpu_level");
    TESTELSE_SB_SKIP(                                           "vdr_seq_info_present_flag");
        // EDR RPU sequence header
        Get_SB (chroma_resampling_explicit_filter_flag,         "chroma_resampling_explicit_filter_flag");
        Get_S1 (2, coefficient_data_type,                       "coefficient_data_type");
        switch (coefficient_data_type) {
        case 0: //COEFF_FIXED
            Get_UE(coefficient_log2_denom,                      "coefficient_log2_denom");
            if (coefficient_log2_denom > 32) {
                Trusted_IsNot("coefficient_log2_denom is too large");
                Element_End0(); // vdr_seq_info_present_flag
                Element_End0(); // rpu_data_header
                Element_End0(); // rpu_data
                return;
            }
            break;
        case 1: //COEFF_FLOAT
            break;
        }
        Get_S1 (2, vdr_rpu_normalized_idc,                      "vdr_rpu_normalized_idc");
        Get_SB (BL_video_full_range_flag,                       "BL_video_full_range_flag");
        if ((rpu_format & 0x700) == 0) {
            // sequence header
            Get_UE (bl_bit_depth_minus8,                        "BL_bit_depth_minus8");
            Get_UE (el_bit_depth_minus8,                        "EL_bit_depth_minus8");
            ext_mapping_idc = (int8u)(el_bit_depth_minus8 >> 8); // ext_mapping_idc is in the upper bits
            el_bit_depth_minus8 &= 0xFF;
            Get_UE (vdr_bit_depth_minus8,                       "vdr_bit_depth_minus8");
            if (bl_bit_depth_minus8 > 8 || el_bit_depth_minus8 > 8 || vdr_bit_depth_minus8 > 8) {
                Trusted_IsNot("bit depth is too large");
                Element_End0(); // vdr_seq_info_present_flag
                Element_End0(); // rpu_data_header
                Element_End0(); // rpu_data
                return;
            }
            Get_SB (spatial_resampling_filter_flag,             "spatial_resampling_filter_flag");
            Get_S1 (3, dm_compression,                          "dm_compression");
            Get_SB (el_spatial_resampling_filter_flag,          "el_spatial_resampling_filter_flag");
            Get_SB (disable_residual_flag,                      "disable_residual_flag");
        }
        else {
            Trusted_IsNot("Unsupported");
            Element_End0(); // vdr_seq_info_present_flag
            Element_End0(); // rpu_data_header
            Element_End0(); // rpu_data
            return;
        }
    TESTELSE_SB_ELSE(                                           "vdr_seq_info_present");
        Trusted_IsNot("Unsupported");
        Element_End0(); // rpu_data_header
        Element_End0(); // rpu_data
        return;
    TESTELSE_SB_END();
    bool use_prev_vdr_rpu_flag, vdr_dm_metadata_present_flag;
    int8u isMEL{ 0xFF };
    Get_SB (vdr_dm_metadata_present_flag,                       "vdr_dm_metadata_present_flag");
    Get_SB (use_prev_vdr_rpu_flag,                              "use_prev_vdr_rpu_flag");
    if (use_prev_vdr_rpu_flag) {
        Skip_UE(                                                "prev_vdr_rpu_id");
    }
    else {
        int32u num_pivots_minus_2[3]{}, mapping_color_space, mapping_chroma_format_idc, num_x_partitions_minus1, num_y_partitions_minus1;
        Skip_UE(                                                "vdr_rpu_id");
        Get_UE (mapping_color_space,                            "mapping_color_space");
        Get_UE (mapping_chroma_format_idc,                      "mapping_chroma_format_idc");
        // pivot points for BL three components
        for (int8u cmp = 0; cmp < 3; ++cmp) {
            Get_UE(num_pivots_minus_2[cmp],                     ("num_pivots_minus_2[" + to_string(cmp) + "]").c_str());
            if (num_pivots_minus_2[cmp] > 7) {
                Trusted_IsNot("num_pivots_minus_2 is too large");
                Element_End0(); // rpu_data_header
                Element_End0(); // rpu_data
                return;
            }
            for (int32u pivot_idx = 0; pivot_idx < num_pivots_minus_2[cmp] + 2; ++pivot_idx) {
                Skip_BS(static_cast<size_t>(bl_bit_depth_minus8) + 8, ("pred_pivot_value[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
            }
        }
        auto use_nlq{ (rpu_format & 0x700) == 0 && !disable_residual_flag };
        int8u nlq_method_idc{};
        if (use_nlq) {
            // vl.x architecture EL specific
            Get_S1(3, nlq_method_idc,                           "nlq_method_idc");
            Skip_BS(static_cast<size_t>(bl_bit_depth_minus8) + 8, "nlq_pred_pivot_value[0]");
            Skip_BS(static_cast<size_t>(bl_bit_depth_minus8) + 8, "nlq_pred_pivot_value[1]");
        }
        Get_UE (num_x_partitions_minus1,                        "num_x_partitions_minus1");
        Get_UE (num_y_partitions_minus1,                        "num_y_partitions_minus1");
        New.Mapping_Present = true;
        New.mapping_color_space = mapping_color_space;
        New.mapping_chroma_format_idc = mapping_chroma_format_idc;
        New.nlq_method_idc = nlq_method_idc;
        New.num_x_partitions_minus1 = num_x_partitions_minus1;
        New.num_y_partitions_minus1 = num_y_partitions_minus1;
        // }
        Element_End0(); // rpu_data_header / EDR RPU header

        // if (rpu_type == 2) {
        // EDR RPU data
        Element_Begin1("vdr_rpu_data_payload");
        Element_Begin1("rpu_data_mapping");
        for (int8u cmp = 0; cmp < 3; ++cmp) {
            for (int32u pivot_idx = 0; pivot_idx < num_pivots_minus_2[cmp] + 1; ++pivot_idx) {
                Element_Begin1("rpu_data_mapping_param");
                int32u mapping_idc;
                Get_UE(mapping_idc,                             ("mapping_idc[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                switch (mapping_idc) {
                case 0: //MAPPING_POLYNOMIAL
                {
                    // Polynomial coefficients
                    int32u poly_order_minus1;
                    bool linear_interp_flag{};
                    Get_UE(poly_order_minus1,                   ("poly_order_minus1[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                    if (poly_order_minus1 > 1) {
                        Trusted_IsNot("poly_order_minus1 is too large");
                        Element_End0(); // rpu_data_mapping_param
                        Element_End0(); // rpu_data_mapping
                        Element_End0(); // vdr_rpu_data_payload
                        Element_End0(); // rpu_data
                        return;
                    }
                    if (poly_order_minus1 == 0)
                        Get_SB(linear_interp_flag,              ("linear_interp_flag[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                    if (poly_order_minus1 == 0 && linear_interp_flag) {
                        // Linear interpolation
                        if (coefficient_data_type == 0) {
                            Skip_UE(                            ("pred_linear_interp_value_int[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                            Skip_BS(coefficient_log2_denom,     ("pred_linear_interp_value[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                        }
                        else
                            Skip_S4(32,                         ("pred_linear_interp_value[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                        if (pivot_idx == num_pivots_minus_2[cmp]) {
                            if (coefficient_data_type == 0) {
                                Skip_UE(                        ("pred_linear_interp_value_int[" + to_string(cmp) + "][" + to_string(pivot_idx + 1) + "]").c_str());
                                Skip_BS(coefficient_log2_denom, ("pred_linear_interp_value[" + to_string(cmp) + "][" + to_string(pivot_idx + 1) + "]").c_str());
                            }
                            else
                                Skip_S4(32,                     ("pred_linear_interp_value[" + to_string(cmp) + "][" + to_string(pivot_idx + 1) + "]").c_str());
                        }
                    }
                    else {
                        // Non-linear
                        // the i-th order
                        for (int32u i = 0; i <= poly_order_minus1 + 1; ++i) {
                            if (coefficient_data_type == 0) {
                                Skip_SE(                        ("poly_coef_int[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "]").c_str());
                                Skip_BS(coefficient_log2_denom, ("poly_coef[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "]").c_str());
                            }
                            else
                                Skip_S4(32,                     ("poly_coef[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "]").c_str());
                        }
                    }
                    break;
                }
                case 1: //MAPPING_MMR
                {
                    // MR coefficients
                    int8u mmr_order_minus1;
                    Get_S1(2, mmr_order_minus1,                 ("mmr_order_minus1[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                    if (coefficient_data_type == 0) {
                        Skip_SE(                                ("mmr_constant_int[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                        Skip_BS(coefficient_log2_denom,         ("mmr_constant[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                    }
                    else
                        Skip_S4(32,                             ("mmr_constant[" + to_string(cmp) + "][" + to_string(pivot_idx) + "]").c_str());
                    // the i-th order
                    for (int8u i = 1; i <= mmr_order_minus1 + 1; ++i) {
                        // the j-th coefficients
                        for (int8u j = 0; j < 7; ++j) {
                            if (coefficient_data_type == 0) {
                                Skip_SE(                        ("mmr_coef_int[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "][" + to_string(j) + "]").c_str());
                                Skip_BS(coefficient_log2_denom, ("mmr_coef[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "][" + to_string(j) + "]").c_str());
                            }
                            else
                                Skip_S4(32,                     ("mmr_coef[" + to_string(cmp) + "][" + to_string(pivot_idx) + "][" + to_string(i) + "][" + to_string(j) + "]").c_str());
                        }
                    }
                    break;
                }
                }
                Element_End0(); // rpu_data_mapping_param
            }
        }
        Element_End0(); // rpu_data_mapping
        if (use_nlq) {
            Element_Begin1("rpu_data_nlq");
            isMEL = 1;
            // nlq_num_pivots_minus2 == 0 so no pivot_idx loop
            for (int8u cmp = 0; cmp < 3; ++cmp) {
                // Nonlinear Quantization Parameters
                Element_Begin1("rpu_data_nlq_param");
                int16u nlq_offset;
                int32u vdr_in_max_int{}, vdr_in_max{}, linear_deadzone_slope_int{}, linear_deadzone_slope{}, linear_deadzone_threshold_int{}, linear_deadzone_threshold{};
                Get_S2(static_cast<int8u>(el_bit_depth_minus8 + 8), nlq_offset, ("nlq_offset[0][" + to_string(cmp) + "]").c_str());
                if (coefficient_data_type == 0) {
                    Get_UE(vdr_in_max_int,                      ("vdr_in_max_int[0][" + to_string(cmp) + "]").c_str());
                    Get_S4(coefficient_log2_denom, vdr_in_max,  ("vdr_in_max[0][" + to_string(cmp) + "]").c_str());
                }
                else
                    Get_S4(32, vdr_in_max,                      ("vdr_in_max[0][" + to_string(cmp) + "]").c_str());
                switch (nlq_method_idc) {
                case 0: //NLQ_LINEAR_DZ
                    //  Linear dead zone coefficients
                    if (coefficient_data_type == 0) {
                        Get_UE(linear_deadzone_slope_int,       ("linear_deadzone_slope_int[0][" + to_string(cmp) + "]").c_str());
                        Get_S4(coefficient_log2_denom, linear_deadzone_slope, ("linear_deadzone_slope[0][" + to_string(cmp) + "]").c_str());
                    }
                    else
                        Get_S4(32, linear_deadzone_slope,       ("linear_deadzone_slope[0][" + to_string(cmp) + "]").c_str());
                    if (coefficient_data_type == 0) {
                        Get_UE(linear_deadzone_threshold_int,   ("linear_deadzone_threshold_int[0][" + to_string(cmp) + "]").c_str());
                        Get_S4(coefficient_log2_denom, linear_deadzone_threshold, ("linear_deadzone_threshold[0][" + to_string(cmp) + "]").c_str());
                    }
                    else
                        Get_S4(32, linear_deadzone_threshold,   ("linear_deadzone_threshold[0][" + to_string(cmp) + "]").c_str());
                    break;
                }
                if (coefficient_data_type == 0) {
                    if ((nlq_offset | vdr_in_max | linear_deadzone_slope_int | linear_deadzone_slope | linear_deadzone_threshold_int | linear_deadzone_threshold) != 0 || vdr_in_max_int != 1)
                        isMEL = 0;
                }
                else if ((nlq_offset | linear_deadzone_slope | linear_deadzone_threshold) != 0 || vdr_in_max != 0x3F800000) // 1.0 in IEEE 754 single precision
                    isMEL = 0;
                Element_End0(); // rpu_data_nlq_param
            }
            if (nlq_method_idc) {
                isMEL = 0xFF; // Unknown NLQ method, the MEL condition can not be checked
            }
            Element_End0(); // rpu_data_nlq
        }
        
    }
    // }
    Element_End0(); // vdr_rpu_data_payload

    // Display Management
    int32u scene_refresh_flag{};
    if (vdr_dm_metadata_present_flag) {
        Element_Begin1("vdr_dm_data_payload");
        Skip_UE(                                                "affected_dm_metadata_id");
        Skip_UE(                                                "current_dm_metadata_id");
        Get_UE (scene_refresh_flag,                             "scene_refresh_flag");
        if (dm_compression > 1) {
            Trusted_IsNot("Unsupported");
            Element_End0(); // vdr_dm_data_payload
            Element_End0(); // rpu_data
            return;
        }
        if (!dm_compression) {
            int32u signal_eotf_param2;
            int16u signal_eotf, signal_eotf_param0, signal_eotf_param1, source_min_PQ, source_max_PQ, source_diagonal;
            int8u signal_bit_depth, signal_color_space, signal_chroma_format, signal_full_range_flag;
            for (int8u i = 0; i < 9; ++i) {
                Skip_S2(16,                                     ("YCCtoRGB_coef" + to_string(i)).c_str());
            }
            for (int8u i = 0; i < 3; ++i) {
                Skip_S4(32,                                     ("YCCtoRGB_offset" + to_string(i)).c_str());
            }
            for (int8u i = 0; i < 9; ++i) {
                Skip_S2(16,                                     ("RGBtoLMS_coef" + to_string(i)).c_str());
            }
            Get_S2 (16, signal_eotf,                            "signal_eotf");
            Get_S2 (16, signal_eotf_param0,                     "signal_eotf_param0");
            Get_S2 (16, signal_eotf_param1,                     "signal_eotf_param1");
            Get_S4 (32, signal_eotf_param2,                     "signal_eotf_param2");
            Get_S1 ( 5, signal_bit_depth,                       "signal_bit_depth");
            Get_S1 ( 2, signal_color_space,                     "signal_color_space");
            Get_S1 ( 2, signal_chroma_format,                   "signal_chroma_format");
            Get_S1 ( 2, signal_full_range_flag,                 "signal_full_range_flag");
            Get_S2 (12, source_min_PQ,                          "source_min_PQ");
            Get_S2 (12, source_max_PQ,                          "source_max_PQ");
            Get_S2 (10, source_diagonal,                        "source_diagonal");
            New.DM_Present = true;
            New.signal_eotf = signal_eotf;
            New.signal_eotf_param0 = signal_eotf_param0;
            New.signal_eotf_param1 = signal_eotf_param1;
            New.signal_eotf_param2 = signal_eotf_param2;
            New.signal_bit_depth = signal_bit_depth;
            New.signal_color_space = signal_color_space;
            New.signal_chroma_format = signal_chroma_format;
            New.signal_full_range_flag = signal_full_range_flag;
            New.source_diagonal = source_diagonal;
            New.Sources.push_back((((int32u)source_min_PQ) << 16) | source_max_PQ);
        }

        // Extension blocks
        // ----------------------------------------------------------------------------------------
        
        // Content Mapping v2.9 (CMv2.9)
        New.Count_CMv29++;
        int32u num_ext_blocks;
        Get_UE(num_ext_blocks,                                  "num_ext_blocks");
        if (num_ext_blocks > 16) { // An arbitrary value as there is currently not so many extension blocks defined
            Trusted_IsNot("num_ext_blocks is larger than expected");
            Element_End0(); // vdr_dm_data_payload
            Element_End0(); // rpu_data
            return;
        }
        if (num_ext_blocks) {
            auto RemainingBitsEnd = Data_BS_Remain();
            auto size = RemainingBitsBegin - RemainingBitsEnd;
            Skip_BS((8 - (size & 7)) & 7,                       "dm_alignment_zero_bit");
            for (int32u i = 0; i < num_ext_blocks; ++i) {
                Element_Begin1("ext_metadata_block");
                int32u ext_block_length;
                int8u ext_block_level;
                Get_UE(ext_block_length,                        "ext_block_length");
                Get_S1(8, ext_block_level,                      "ext_block_level");
                if (ext_block_length > Remaining_Bits() / 8) {
                    Trusted_IsNot("ext_block_length is too large");
                    Element_End0(); // ext_metadata_block
                    Element_End0(); // vdr_dm_data_payload
                    Element_End0(); // rpu_data
                    return;
                }
                Element_Begin1("ext_block_payload");
                size_t ext_block_len_bits{ static_cast<size_t>(ext_block_length) * 8 };
                size_t ext_block_use_bits{ 0 };
                if (ext_block_len_bits < DV_ext_block_MinBits(false, ext_block_level)) {
                    Trusted_IsNot("ext_block_length is too small");
                    ext_block_level = 0; // Skipped as unknown
                }
                switch (ext_block_level) {
                case 1: // ANALYSIS METADATA (DYNAMIC)
                {
                    int16u max_PQ, avg_PQ;
                    Skip_S2(12,                                 "min_PQ");
                    Get_S2 (12, max_PQ,                         "max_PQ");
                    Get_S2 (12, avg_PQ,                         "avg_PQ");
                    ext_block_use_bits += 36;
                    if (New.L1_max_PQ < max_PQ)
                        New.L1_max_PQ = max_PQ;
                    if (New.L1_avg_PQ < avg_PQ)
                        New.L1_avg_PQ = avg_PQ;
                    break;
                }
                case 2: // PER-TARGET TRIM METADATA (DYNAMIC)
                {
                    int16u target_max_PQ;
                    Get_S2 (12, target_max_PQ,                  "target_max_PQ");
                    Skip_S2(12,                                 "trim_slope");
                    Skip_S2(12,                                 "trim_offset");
                    Skip_S2(12,                                 "trim_power");
                    Skip_S2(12,                                 "trim_chroma_weight");
                    Skip_S2(12,                                 "trim_saturation_gain");
                    Skip_S2(13,                                 "ms_weight");
                    ext_block_use_bits += 85;
                    Unique_Add(New.L2_target_max_PQ, target_max_PQ);
                    break;
                }
                case 4:
                    Skip_S2(12,                                 "anchor_pq");
                    Skip_S2(12,                                 "anchor_power");
                    ext_block_use_bits += 24;
                    break;
                case 5: // PER-SHOT ASPECT RATIO (DYNAMIC)
                {
                    int16u active_area[4];
                    Get_S2(13, active_area[0],                  "active_area_left_offset");
                    Get_S2(13, active_area[1],                  "active_area_right_offset");
                    Get_S2(13, active_area[2],                  "active_area_top_offset");
                    Get_S2(13, active_area[3],                  "active_area_bottom_offset");
                    ext_block_use_bits += 52;
                    for (int8u j = 0; j < 4; ++j) {
                        if (!New.L5_Present) {
                            New.L5_First[j] = active_area[j];
                            New.L5_Min[j] = active_area[j];
                            New.L5_Max[j] = active_area[j];
                        }
                        else if (New.L5_Min[j] > active_area[j])
                            New.L5_Min[j] = active_area[j];
                        else if (New.L5_Max[j] < active_area[j])
                            New.L5_Max[j] = active_area[j];
                    }
                    New.L5_Present = true;
                    DV_RPU::l5 L5;
                    memcpy(L5.Offsets, active_area, sizeof(active_area));
                    Unique_Add(New.L5, L5);
                    break;
                }
                case 6: // OPTIONAL HDR10 METADATA (STATIC)
                {
                    DV_RPU::l6 L6{};
                    int16u max_content_light_level, max_frame_average_light_level;
                    Get_S2(16, L6.max_display_mastering_luminance, "max_display_mastering_luminance");
                    Get_S2(16, L6.min_display_mastering_luminance, "min_display_mastering_luminance");
                    Get_S2(16, max_content_light_level,         "max_content_light_level");
                    Get_S2(16, max_frame_average_light_level,   "max_frame_average_light_level");
                    ext_block_use_bits += 64;
                    L6.max_content_light_level = max_content_light_level;
                    L6.max_frame_average_light_level = max_frame_average_light_level;
                    Unique_Add(New.L6, L6);
                    break;
                }
                case 255:
                    Skip_S1(8,                                  "dm_run_mode");
                    Skip_S1(8,                                  "dm_run_version");
                    Skip_S1(8,                                  "dm_debug0");
                    Skip_S1(8,                                  "dm_debug1");
                    Skip_S1(8,                                  "dm_debug2");
                    Skip_S1(8,                                  "dm_debug3");
                    ext_block_use_bits += 48;
                    break;
                default:
                    Skip_BS(ext_block_len_bits,                 "(Unknown)");
                    ext_block_use_bits += ext_block_len_bits;
                    break;
                }
                Skip_BS(ext_block_len_bits - ext_block_use_bits, "ext_dm_alignment_zero_bit");
                Element_End0(); // ext_block_payload
                Element_End0(); // ext_metadata_block
            }
        }

        // Content Mapping v4.0 (CMv4.0)
        if (Data_BS_Remain() >= BitsAfter + 56) {
            int32u num_ext_blocks2;
            Get_UE(num_ext_blocks2,                             "num_ext_blocks");
            if (num_ext_blocks2 > 16) { // An arbitrary value as there is currently not so many extension blocks defined
                Trusted_IsNot("num_ext_blocks is larger than expected");
                Element_End0(); // vdr_dm_data_payload
                Element_End0(); // rpu_data
                return;
            }
            if (num_ext_blocks2) {
                New.Count_CMv40++;
                auto RemainingBitsEnd = Data_BS_Remain();
                auto size = RemainingBitsBegin - RemainingBitsEnd;
                Skip_BS((8 - (size & 7)) & 7,                   "dm_alignment_zero_bit");
                for (int32u i = 0; i < num_ext_blocks2; ++i) {
                    Element_Begin1("ext_metadata_block");
                    int32u ext_block_length;
                    int8u ext_block_level;
                    Get_UE(ext_block_length,                    "ext_block_length");
                    Get_S1(8, ext_block_level,                  "ext_block_level");
                    if (ext_block_length > Remaining_Bits() / 8) {
                        Trusted_IsNot("ext_block_length is too large");
                        Element_End0(); // ext_metadata_block
                        Element_End0(); // vdr_dm_data_payload
                        Element_End0(); // rpu_data
                        return;
                    }
                    Element_Begin1("ext_block_payload");
                    size_t ext_block_len_bits{ static_cast<size_t>(ext_block_length) * 8 };
                    size_t ext_block_use_bits{ 0 };
                    if (ext_block_len_bits < DV_ext_block_MinBits(true, ext_block_level)) {
                        Trusted_IsNot("ext_block_length is too small");
                        ext_block_level = 0; // Skipped as unknown
                    }
                    switch (ext_block_level) {
                    case 3: // OFFSETS TO L1 (DYNAMIC)
                        Skip_S2(12,                             "min_pq_offset");
                        Skip_S2(12,                             "max_pq_offset");
                        Skip_S2(12,                             "avg_pq_offset");
                        ext_block_use_bits += 36;
                        break;
                    case 8: // PER-TARGET TRIM METADATA (DYNAMIC)
                    {
                        int8u target_display_index;
                        Get_S1 ( 8, target_display_index,       "target_display_index");
                        Skip_S2(12,                             "trim_slope");
                        Skip_S2(12,                             "trim_offset");
                        Skip_S2(12,                             "trim_power");
                        Skip_S2(12,                             "trim_chroma_weight");
                        Skip_S2(12,                             "trim_saturation_gain");
                        Skip_S2(12,                             "ms_weight");
                        ext_block_use_bits += 80;
                        if (ext_block_length > 11) {
                            Skip_S2(12,                         "target_mid_contrast");
                            ext_block_use_bits += 12;
                        }
                        if (ext_block_length > 12) {
                            Skip_S2(12,                         "clip_trim");
                            ext_block_use_bits += 12;
                        }
                        if (ext_block_length > 18) {
                            for (int8u i = 0; i < 6; ++i) {
                                Skip_S1(8,                      ("saturation_vector_field" + to_string(i)).c_str());
                            }
                            ext_block_use_bits += 48;
                        }
                        if (ext_block_length > 24) {
                            for (int8u i = 0; i < 6; ++i) {
                                Skip_S1(8,                      ("hue_vector_field" + to_string(i)).c_str());
                            }
                            ext_block_use_bits += 48;
                        }
                        Unique_Add(New.L8_target_display_index, target_display_index);
                        break;
                    }
                    case 9: // PER-SHOT SOURCE CONTENT PRIMARIES (DYNAMIC)
                    {
                        DV_RPU::l9 L9{};
                        Get_S1 (8, L9.source_primary_index,     "source_primary_index");
                        ext_block_use_bits += 8;
                        if (ext_block_length > 16) {
                            Get_S2(16, L9.Primaries[0],         "source_primary_red_x");
                            Get_S2(16, L9.Primaries[1],         "source_primary_red_y");
                            Get_S2(16, L9.Primaries[2],         "source_primary_green_x");
                            Get_S2(16, L9.Primaries[3],         "source_primary_green_y");
                            Get_S2(16, L9.Primaries[4],         "source_primary_blue_x");
                            Get_S2(16, L9.Primaries[5],         "source_primary_blue_y");
                            Get_S2(16, L9.Primaries[6],         "source_primary_white_x");
                            Get_S2(16, L9.Primaries[7],         "source_primary_white_y");
                            ext_block_use_bits += 128;
                            L9.Explicit = true;
                        }
                        Unique_Add(New.L9, L9);
                        break;
                    }
                    case 10:
                    {
                        DV_RPU::l10 L10{};
                        Get_S1 ( 8, L10.target_display_index,   "target_display_index");
                        Get_S2 (12, L10.target_max_PQ,          "target_max_pq");
                        Get_S2 (12, L10.target_min_PQ,          "target_min_pq");
                        Get_S1 ( 8, L10.target_primary_index,   "target_primary_index");
                        ext_block_use_bits += 40;
                        if (ext_block_length > 20) {
                            Skip_S2(16,                         "target_primary_red_x");
                            Skip_S2(16,                         "target_primary_red_y");
                            Skip_S2(16,                         "target_primary_green_x");
                            Skip_S2(16,                         "target_primary_green_y");
                            Skip_S2(16,                         "target_primary_blue_x");
                            Skip_S2(16,                         "target_primary_blue_y");
                            Skip_S2(16,                         "target_primary_white_x");
                            Skip_S2(16,                         "target_primary_white_y");
                            ext_block_use_bits += 128;
                        }
                        Unique_Add(New.L10, L10);
                        break;
                    }
                    case 11:
                    {   // Automatic Picture/Playback Optimization (APO) / Dolby Vision IQ - Content Type Metadata (L11)
                        DV_RPU::l11 L11{};
                        bool reference_mode_flag;
                        Skip_S1(4,                              "reserved");
                        Get_S1 (4, L11.content_type,            "content_type");            Param_Info1(DV_content_type(L11.content_type));
                        Skip_S1(3,                              "reserved");
                        Get_SB (reference_mode_flag,            "reference_mode_flag");
                        L11.reference_mode = reference_mode_flag;
                        Get_S1 (4, L11.white_point,             "white_point");             Param_Info1(DV_white_point(L11.white_point));
                        Skip_S2(16,                             "(Unknown)"); // Motion control metadata
                        ext_block_use_bits += 32;
                        Unique_Add(New.L11, L11);
                        break;
                    }
                    case 15: // Dolby Vision 2 consumer look metadata, syntax not public, its presence means Dolby Vision 2
                        New.L15_Present = true;
                        Skip_BS(ext_block_len_bits,             "(Not parsed)");
                        ext_block_use_bits += ext_block_len_bits;
                        break;
                    case 254: // CM version
                    {
                        int8u dm_mode, dm_version_index;
                        Get_S1 (8, dm_mode,                     "dm_mode");
                        Get_S1 (8, dm_version_index,            "dm_version_index");
                        ext_block_use_bits += 16;
                        if (!New.L254_Present) {
                            New.L254_Present = true;
                            New.dm_mode = dm_mode;
                            New.dm_version_index = dm_version_index;
                        }
                        break;
                    }
                    default:
                        Skip_BS(ext_block_len_bits,             "(Unknown)");
                        ext_block_use_bits += ext_block_len_bits;
                        break;
                    }
                    Skip_BS(ext_block_len_bits - ext_block_use_bits, "ext_dm_alignment_zero_bit");
                    Element_End0(); // ext_block_payload
                    Element_End0(); // ext_metadata_block
                }
            }
        }
        Element_End0(); // vdr_dm_data_payload
    }

    auto RemainingBitsEnd = Data_BS_Remain();
    auto size = RemainingBitsBegin - RemainingBitsEnd;
    Skip_BS((8 - (size & 7)) & 7,                               "rpu_alignment_zero_bit");
    if (Remaining_Bits() == 48) {
        // Some encoders add a zero byte before the CRC when the payload is already byte aligned
        int8u Padding;
        Peek_S1(8, Padding);
        if (!Padding) {
            Skip_S1(8,                                          "padding");
        }
    }
    Skip_S4(32,                                                 "rpu_data_crc32");
    auto CRC32_Check = DV_CRC32_Check(Buffer, Buffer_Offset + OffsetBegin, RemainingBitsBegin, Data_BS_Remain());
    Param_Info1(CRC32_Check ? "NOK" : "OK");
    Element_End0(); // rpu_data

    Element_Begin1("rbsp_trailing_bits");
    Mark_1();                                                   // rbsp_stop_one_bit
    for (int8u i = 0; i < 7; ++i) Mark_0();                     // rbsp_alignment_zero_bit
    Element_End0(); // rbsp_trailing_bits

    FILLING_BEGIN();
    if (CRC32_Check) {
        if (DolbyVision_Conformance())
            Fill_Conformance(conformance::DolbyVision_rpu_data_crc32_Mismatch, {}, {}, Stream_Video, 0);
        return;
    }
    int8u Profile{};
    switch (vdr_rpu_profile) {
    case 0:
        if (BL_video_full_range_flag)
            Profile = 5;
        break;
    case 1:
        if (el_spatial_resampling_filter_flag && !disable_residual_flag)
            Profile = vdr_bit_depth_minus8 == 4 ? 7 : 4;
        else
            Profile = 8;
        break;
    }
    New.rpu_format = rpu_format;
    New.vdr_rpu_profile = vdr_rpu_profile;
    New.vdr_rpu_level = vdr_rpu_level;
    New.coefficient_data_type = coefficient_data_type;
    New.coefficient_log2_denom = (int8u)coefficient_log2_denom;
    New.vdr_rpu_normalized_idc = vdr_rpu_normalized_idc;
    New.bl_bit_depth = (int8u)(bl_bit_depth_minus8 + 8);
    New.el_bit_depth = (int8u)(el_bit_depth_minus8 + 8);
    New.vdr_bit_depth = (int8u)(vdr_bit_depth_minus8 + 8);
    New.ext_mapping_idc = ext_mapping_idc;
    New.Profile_First = Profile;
    New.chroma_resampling_explicit_filter_flag = chroma_resampling_explicit_filter_flag;
    New.BL_video_full_range_flag = BL_video_full_range_flag;
    New.spatial_resampling_filter_flag = spatial_resampling_filter_flag;
    New.el_spatial_resampling_filter_flag = el_spatial_resampling_filter_flag;
    New.disable_residual_flag = disable_residual_flag;
    New.Profiles = (int16u)(1 << Profile);
    // Metadata compression, not in the first RPU (a random access point) so from all of them: dm_compression, or the reuse of the previous RPU
    New.dm_compression = dm_compression;
    if (use_prev_vdr_rpu_flag) {
        New.Count_use_prev_vdr_rpu++;
        if (!New.dm_compression)
            New.dm_compression = 1;
    }
    New.Count++;
    if (scene_refresh_flag)
        New.Count_Shot++;
    switch (isMEL) {
    case 0: New.Count_FEL++; break;
    case 1: New.Count_MEL++; break;
    }
    data.Merge(New);
    FILLING_END();
}

#endif // defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_T35_YES) || defined(MEDIAINFO_VVC_YES)
void File__Analyze::Fill_HDR(const hdr& HDR, size_t StreamPos)
{
    //Merge info about different HDR formats
    auto HDR_Format=HDR.find(Video_HDR_Format);
    if (HDR_Format!=HDR.end())
    {
        bitset<HdrFormat_Max> HDR_Present;
        size_t HDR_FirstFormatPos=(size_t)-1;
        for (size_t i=0; i<HdrFormat_Max; i++)
            if (!HDR_Format->second[i].empty())
            {
                if (HDR_FirstFormatPos==(size_t)-1)
                    HDR_FirstFormatPos=i;
                HDR_Present[i]=true;
            }
        bool LegacyStreamDisplay=MediaInfoLib::Config.LegacyStreamDisplay_Get();
        for (const auto& HDR_Item: HDR)
        {
            size_t i=HDR_FirstFormatPos;
            size_t HDR_FirstFieldNonEmpty=(size_t)-1;
            if (HDR_Item.first>Video_HDR_Format_Compatibility)
            {
                for (; i<HdrFormat_Max; i++)
                {
                    if (!HDR_Present[i])
                        continue;
                    if (HDR_FirstFieldNonEmpty==(size_t)-1 && !HDR_Item.second[i].empty())
                        HDR_FirstFieldNonEmpty=i;
                    if (!HDR_Item.second[i].empty() && HDR_FirstFieldNonEmpty<HdrFormat_Max && HDR_Item.second[i]!=HDR_Item.second[HDR_FirstFieldNonEmpty])
                        break;
                }
            }
            if (i==HdrFormat_Max && HDR_FirstFieldNonEmpty!=(size_t)-1)
                Fill(Stream_Video, StreamPos, HDR_Item.first, HDR_Item.second[HDR_FirstFieldNonEmpty]);
            else
            {
                vector<string> Value;
                if (i!=HdrFormat_Max)
                    for (i=HDR_FirstFormatPos; i<HdrFormat_Max; i++)
                    {
                        if (!LegacyStreamDisplay && HDR_FirstFormatPos!=HdrFormat_SmpteSt2086 && i>=HdrFormat_SmpteSt2086)
                            break;
                        if (!HDR_Present[i])
                            continue;
                        Value.push_back(HDR_Item.second[i]);
                    }
                const string Value_Flat = Text_Join(Value);
                if (!Value.empty() && Value_Flat.size() > (Value.size() - 1) * 3)
                    Fill(Stream_Video, StreamPos, HDR_Item.first, Value_Flat);
            }
        }
    }
}
#endif

//---------------------------------------------------------------------------
void File__Analyze::Fill_Orientation(stream_t StreamKind, size_t StreamPos, int8u Orientation, bool RotationIfZero)
{
    // Clockwise rotation then mirror, as HEIF writers convert the Exif orientation to irot and imir
    static const struct {
        int16s Rotation;
        char   Mirror; // H: left and right exchanged, V: top and bottom exchanged
    } Transforms[]=
    {
        {   0,  0  },
        {   0, 'H' },
        { 180,  0  },
        {   0, 'V' },
        {  90, 'H' },
        {  90,  0  },
        {  90, 'V' },
        { -90,  0  },
    };
    if (Orientation<1 || Orientation>8 || (StreamKind!=Stream_Video && StreamKind!=Stream_Image))
        return;
    const auto& Transform=Transforms[Orientation-1];
    const auto IsImage=StreamKind==Stream_Image;
    if (Transform.Rotation || RotationIfZero)
        Fill(StreamKind, StreamPos, IsImage?(size_t)Image_Rotation:(size_t)Video_Rotation, Transform.Rotation);
    if (Transform.Rotation)
        Fill(StreamKind, StreamPos, IsImage?(size_t)Image_Rotation_String:(size_t)Video_Rotation_String, To_Text(Transform.Rotation)+"\xC2\xB0"); //degree sign
    if (Transform.Mirror)
        Fill(StreamKind, StreamPos, IsImage?(size_t)Image_Mirror:(size_t)Video_Mirror, Transform.Mirror=='H'?"Horizontal":"Vertical");
}

//---------------------------------------------------------------------------
bool File__Analyze::Fill_HDR_Format(stream_t StreamKind, size_t StreamPos, const std::map<std::string, Variant>& Values, bool Before)
{
    static const char* Names[]={"HDR_Format", "HDR_Format_Version", "HDR_Format_Profile", "HDR_Format_Level", "HDR_Format_Settings", "HDR_Format_Compression", "HDR_Format_Compatibility"};
    vector<string> Formats=Text_Split(Retrieve_Value(StreamKind, StreamPos, Names[0]).To_UTF8());
    auto Formats_Count=Formats.size();

    //The same HDR format with the same values is not added again, e.g. same metadata in several places of the file
    for (size_t i=0; i<Formats_Count; i++)
    {
        auto IsSame=true;
        for (const auto Name : Names)
        {
            vector<string> List=Text_Split(Retrieve_Value(StreamKind, StreamPos, Name).To_UTF8());
            List.resize(Formats_Count);
            auto Value_New=Values.find(Name);
            if (List[i]!=(Value_New==Values.end()?string():Value_New->second.To_UTF8()))
            {
                IsSame=false;
                break;
            }
        }
        if (IsSame)
            return false;
    }

    for (const auto Name : Names)
    {
        vector<string> List=Text_Split(Retrieve_Value(StreamKind, StreamPos, Name).To_UTF8());
        List.resize(Formats_Count);
        auto Value_New=Values.find(Name);
        List.insert(Before?List.begin():List.end(), Value_New==Values.end()?string():Value_New->second.To_UTF8());
        auto Value=Text_Join(List);
        if (Value.size()>(List.size()-1)*3) //Not only separators
            Fill(StreamKind, StreamPos, Name, Value, true);
    }
    return true;
}

//---------------------------------------------------------------------------
string File__Analyze::DolbyVision_EL_Layers(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Variant>* Container)
{
    //Dolby Vision layers of a video stream, from the container configuration if any, else from the stream
    if (Container)
    {
        auto Info=Container->find("HDR_Format");
        if (Info!=Container->end() && DolbyVision_IsFormat(Info->second.To_UTF8()))
        {
            auto Settings=Container->find("HDR_Format_Settings");
            if (Settings!=Container->end())
                return Settings->second.To_UTF8();
        }
    }
    const auto Formats=Text_Split(Source.Retrieve_Value(Stream_Video, Source_Pos, Video_HDR_Format).To_UTF8());
    const auto Settings=Text_Split(Source.Retrieve_Value(Stream_Video, Source_Pos, Video_HDR_Format_Settings).To_UTF8());
    auto Pos=DolbyVision_FormatPos(Formats);
    if (Pos==Error || Pos>=Settings.size())
        return string();
    return Settings[Pos];
}

//---------------------------------------------------------------------------
bool File__Analyze::DolbyVision_EL_IsAlone(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Variant>* Container)
{
    //Dolby Vision enhancement layer without the base layer (e.g. in its own PID or track)
    const auto Layers=Text_Split(DolbyVision_EL_Layers(Source, Source_Pos, Container), '+');
    return Text_Find(Layers, "BL")==Error && (Text_Find(Layers, "EL")!=Error || Text_Find(Layers, "MEL")!=Error || Text_Find(Layers, "FEL")!=Error);
}

//---------------------------------------------------------------------------
void File__Analyze::DolbyVision_EL_Merge(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Variant>* Container, size_t StreamPos)
{
    //HDR format, the Dolby Vision configuration from the container has priority, the RPU adds what is not in the configuration
    static const char* Names[]={"HDR_Format", "HDR_Format_Version", "HDR_Format_Profile", "HDR_Format_Level", "HDR_Format_Settings", "HDR_Format_Compression", "HDR_Format_Compatibility"};
    vector<string> Formats=Text_Split(Source.Retrieve_Value(Stream_Video, Source_Pos, Video_HDR_Format).To_UTF8());
    auto Stream_DolbyVision=DolbyVision_FormatPos(Formats);
    auto Container_IsDolbyVision=false;
    if (Container)
    {
        auto Info=Container->find("HDR_Format");
        Container_IsDolbyVision=Info!=Container->end() && DolbyVision_IsFormat(Info->second.To_UTF8());
    }
    std::map<std::string, Variant> HDR;
    string Stream_Layers;
    for (const auto Name : Names)
    {
        string Stream_Value;
        if (Stream_DolbyVision!=Error)
        {
            vector<string> List=Text_Split(Source.Retrieve_Value(Stream_Video, Source_Pos, Name).To_UTF8());
            if (Stream_DolbyVision<List.size())
                Stream_Value=List[Stream_DolbyVision];
        }
        if (!strcmp(Name, "HDR_Format_Settings"))
            Stream_Layers=Stream_Value;
        if (Container_IsDolbyVision)
        {
            auto Container_Value=Container->find(Name);
            if (Container_Value!=Container->end() && !Container_Value->second.empty() && (strcmp(Name, "HDR_Format") || Stream_Value!="Dolby Vision 2")) //Dolby Vision 2 is kept if signaled by one of the sources
                Stream_Value=Container_Value->second.To_UTF8();
        }
        HDR[Name]=Variant(Stream_Value);
    }
    if (!DolbyVision_IsFormat(HDR["HDR_Format"].To_UTF8()))
        return;

    //Layers, enhancement layer type from the RPU, with the base layer
    auto Layers=Text_Split(HDR["HDR_Format_Settings"].To_UTF8(), '+');
    const auto Layers_RPU=Text_Split(Stream_Layers, '+');
    auto EL_Pos=Text_Find(Layers, "EL");
    if (EL_Pos!=Error)
        for (const auto& Layer : Layers_RPU)
            if (Layer=="MEL" || Layer=="FEL")
                Layers[EL_Pos]=Layer;
    if (Text_Find(Layers, "BL")==Error)
        Layers.insert(Layers.begin(), "BL");
    HDR["HDR_Format_Settings"]=Variant(Text_Join(Layers, "+"));
    Fill_HDR_Format(Stream_Video, StreamPos, HDR);

    //Dolby Vision details, conformance of the enhancement layer added to the one of the base layer
    auto Count=Source.Count_Get(Stream_Video, Source_Pos);
    for (size_t i=0; i<Count; i++)
    {
        const string Name=Source.Retrieve(Stream_Video, Source_Pos, i, Info_Name).To_UTF8();
        string Value=Source.Retrieve_Value(Stream_Video, Source_Pos, i).To_UTF8();
        const string Options=Source.Retrieve(Stream_Video, Source_Pos, i, Info_Options).To_UTF8();
        if (Name=="DolbyVision" || !Name.rfind("DolbyVision ", 0))
        {
            Fill(Stream_Video, StreamPos, Name.c_str(), Value, true);
            Fill_SetOptions(Stream_Video, StreamPos, Name.c_str(), Options.c_str());
        }
        else if (!Name.rfind("ConformanceErrors", 0) || !Name.rfind("ConformanceWarnings", 0) || !Name.rfind("ConformanceInfos", 0))
        {
            string Current=Retrieve_Value(Stream_Video, StreamPos, Name.c_str()).To_UTF8();
            if (Name.find(' ')==string::npos)
                Value=To_Text(Variant(Current).To_int64u()+Variant(Value).To_int64u()); //Count of items
            else if (!Current.empty() && Current!=Value)
                Value=Current+" / "+Value;
            Fill(Stream_Video, StreamPos, Name.c_str(), Value, true);
            if (!Options.empty())
                Fill_SetOptions(Stream_Video, StreamPos, Name.c_str(), Options.c_str());
        }
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::DolbyVision_Metadata_Check(File__Analyze& Video, size_t Video_Pos, File__Analyze& Metadata, size_t Metadata_Pos, size_t StreamPos)
{
    if (!DolbyVision_Conformance() || Metadata.Retrieve_Value(Stream_Video, Metadata_Pos, Video_HDR_Format).To_UTF8().find("Dolby Vision Metadata")==string::npos)
        return;

    //Values about the image, not about its coding: the metadata describes the mastering signal (RGB) and the video may be coded differently (e.g. YUV),
    //so color space, matrix coefficients, chroma subsampling and bit depth are not compared, and color range only with the same color space
    struct item
    {
        const char*         Name;
        const char*         Text;
        float64             Tolerance; //0 for the same text, else maximum difference between the numbers (relative if negative)
        conformance::id     Id;
    };
    static const item Items[]=
    {
        { "FrameRate"                       , "frame rate"                          , -0.0005, conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "FrameCount"                      , "frame count"                         , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "DisplayAspectRatio"              , "aspect ratio"                        , 0.01   , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "colour_primaries"                , "color primaries"                     , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "transfer_characteristics"        , "transfer characteristics"            , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "colour_range"                    , "color range"                         , 0      , conformance::DolbyVision_MetadataLightLevelOrRange_MismatchVideo },
        { "MasteringDisplay_ColorPrimaries" , "mastering display color primaries"   , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "MasteringDisplay_Luminance_Min"  , "mastering display minimum luminance" , -0.01  , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "MasteringDisplay_Luminance_Max"  , "mastering display maximum luminance" , -0.01  , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "MaxCLL"                          , "MaxCLL"                              , 1      , conformance::DolbyVision_MetadataLightLevelOrRange_MismatchVideo },
        { "MaxFALL"                         , "MaxFALL"                             , 1      , conformance::DolbyVision_MetadataLightLevelOrRange_MismatchVideo },
        { "DolbyVision CMVersion"           , "CM version"                          , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo }, //Dolby Vision metadata also in the video
        { "DolbyVision MasteringDisplay_ID" , "mastering display ID"                , 0      , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "DolbyVision MaxCLL_Level6"       , "Level 6 MaxCLL"                      , 0.01   , conformance::DolbyVision_MetadataValue_MismatchVideo },
        { "DolbyVision MaxFALL_Level6"      , "Level 6 MaxFALL"                     , 0.01   , conformance::DolbyVision_MetadataValue_MismatchVideo },
    };
    const auto& ColorSpace_Video=Video.Retrieve(Stream_Video, Video_Pos, Video_ColorSpace);
    const auto& ColorSpace_Metadata=Metadata.Retrieve(Stream_Video, Metadata_Pos, Video_ColorSpace);
    const auto Video_HasLevel6=!Video.Retrieve_IsEmpty(Stream_Video, Video_Pos, "DolbyVision MaxCLL_Level6");

    for (const auto& Item : Items)
    {
        if (!strcmp(Item.Name, "colour_range") && (ColorSpace_Video.empty() || ColorSpace_Video!=ColorSpace_Metadata))
            continue;
        if (Video_HasLevel6 && (!strcmp(Item.Name, "MaxCLL") || !strcmp(Item.Name, "MaxFALL")))
            continue; //Compared with Level 6 of the Dolby Vision metadata in the video
        const auto& Video_Value=Video.Retrieve(Stream_Video, Video_Pos, Item.Name);
        const auto& Metadata_Value=Metadata.Retrieve(Stream_Video, Metadata_Pos, Item.Name);
        if (Video_Value.empty() || Metadata_Value.empty())
            continue;
        bool IsSame;
        if (Item.Tolerance)
        {
            const auto Video_Number=Video_Value.To_float64();
            const auto Metadata_Number=Metadata_Value.To_float64();
            const auto Tolerance=Item.Tolerance>0?Item.Tolerance:(-Item.Tolerance*Video_Number);
            IsSame=Metadata_Number>=Video_Number-Tolerance && Metadata_Number<=Video_Number+Tolerance;
        }
        else
            IsSame=Video_Value.To_UTF8()==Metadata_Value.To_UTF8();
        if (!IsSame)
        {
            string Name(strncmp(Item.Name, "DolbyVision ", 12)?Item.Name:(Item.Name+12));
            if (Name.back()>='0' && Name.back()<='9')
                Name+='_';
            Fill_Conformance(Item.Id, {{"name", Name}, {"item", Item.Text}, {"actual", Metadata_Value.To_UTF8()}, {"expected", Video_Value.To_UTF8()}}, {}, Stream_Video, StreamPos, (int64u)-1); //About the whole stream
        }
    }
}
#endif //MEDIAINFO_CONFORMANCE

#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
static const float64 DV_PQ_m1=2610.0/16384;
static const float64 DV_PQ_m2=2523.0/4096*128;
static const float64 DV_PQ_c1=3424.0/4096;
static const float64 DV_PQ_c2=2413.0/4096*32;
static const float64 DV_PQ_c3=2392.0/4096*32;
static float64 DV_PQ_ToNits(float64 PQ)
{
    auto Ep=pow(PQ, 1/DV_PQ_m2);
    auto Num=Ep-DV_PQ_c1;
    if (Num<0)
        Num=0;
    return pow(Num/(DV_PQ_c2-DV_PQ_c3*Ep), 1/DV_PQ_m1)*10000;
}
static float64 DV_Nits_ToPQ(float64 Nits)
{
    auto Ym=pow(Nits/10000, DV_PQ_m1);
    return pow((DV_PQ_c1+DV_PQ_c2*Ym)/(1+DV_PQ_c3*Ym), DV_PQ_m2);
}
int16u File__Analyze::DolbyVision_Nits_ToPQ12(float64 Nits)
{
    if (Nits<=0)
        return 0;
    if (Nits>=10000)
        return 4095;
    return (int16u)float64_int64s(DV_Nits_ToPQ(Nits)*4095);
}
// Simplest luminance value having the same 12-bit PQ code, e.g. 1000 instead of 1001.42 (code 3079)
// For declared values (mastering display, target displays), also 1 code away as encoders do not always round the same way, e.g. 4000 instead of 4008.77 (code 3697, 4000 is 3696.03)
static float64 DV_PQ12_ToNits(int16u Code, bool IsMeasured=false)
{
    if (!Code)
        return 0;
    auto Nits=DV_PQ_ToNits(((float64)Code)/4095);
    auto Magnitude=floor(log10(Nits));
    int Tolerance=IsMeasured?0:1;
    for (int Digits=1; Digits<=6; Digits++)
    {
        auto Scale=pow(10.0, Digits-1-Magnitude);
        auto Candidate=round(Nits*Scale)/Scale;
        auto Candidate_Code=float64_int64s(DV_Nits_ToPQ(Candidate)*4095);
        if (Candidate_Code>=Code-Tolerance && Candidate_Code<=Code+Tolerance)
            return Candidate;
    }
    return Nits;
}
static std::string DV_Nits_String(float64 Nits)
{
    if (Nits==floor(Nits))
        return To_Text(Nits, 0);
    auto Value=To_Text(Nits, 4);
    while (Value.back()=='0')
        Value.pop_back();
    return Value;
}
static std::string DV_Luminance_String(float64 Min, float64 Max)
{
    return "min: "+To_Text(Min, 4)+" cd/m2, max: "+DV_Nits_String(Max)+" cd/m2";
}
static std::string DV_Primaries_String(const File__Analyze::DV_RPU::l9& L9)
{
    if (L9.Explicit)
    {
        int16u Values[8]; // MPEG units
        static const int8u Order[8]={2, 3, 4, 5, 0, 1, 6, 7}; // Red, green, blue, white to green, blue, red, white
        for (int8u i=0; i<8; i++)
        {
            int32s Value=(int16s)L9.Primaries[Order[i]];
            if (Value<0)
                Value=0;
            Values[i]=(int16u)((Value*50000+16383)/32767);
        }
        return MasteringDisplayColorVolume_Values_Compute(Values);
    }
    switch (L9.source_primary_index)
    {
        case 0: return Mpegv_colour_primaries(12); // Display P3
        case 1: return Mpegv_colour_primaries(1);
        case 2: return Mpegv_colour_primaries(9);
        case 3: return Mpegv_colour_primaries(6);
        case 4: return Mpegv_colour_primaries(5);
        case 5: return Mpegv_colour_primaries(11);
        case 6: return "ACES";
        case 7: return "S-Gamut";
        case 8: return "S-Gamut3.Cine";
        default: return "Index "+To_Text(L9.source_primary_index);
    }
}
static std::string DV_Display_String(const File__Analyze::DV_RPU::display& Display)
{
    // As the names of the predefined displays (e.g. "100-nit, BT.709, BT.1886, Full"), with the minimum luminance first, every display defined in the metadata is full range
    std::string Name;
    if (Display.Luminance_Max)
        Name=DV_Nits_String(Display.Luminance_Min)+' '+DV_Nits_String(Display.Luminance_Max)+"-nit";
    if (!Display.Gamut.empty())
        Name+=(Name.empty()?std::string():std::string(", "))+Display.Gamut;
    if (!Display.Transfer.empty())
        Name+=(Name.empty()?std::string():std::string(", "))+Display.Transfer;
    if (!Name.empty())
        Name+=", Full";
    return Name;
}
// Predefined displays, same IDs in the RPU (target_display_index) and in the XML metadata (ID)
struct dv_display
{
    int8u ID;
    int16u Nits;
    const char* Name;
};
static const dv_display DV_MasteringDisplays[]=
{
    {  7, 4000, "4000-nit, P3, D65, ST.2084, Full" },
    { 20, 1000, "1000-nit, P3, D65, ST.2084, Full" },
    { 21, 1000, "1000-nit, BT.2020, D65, ST.2084, Full" },
};
static const dv_display DV_TargetDisplays[]=
{
    {  1,  100, "100-nit, BT.709, BT.1886, Full" },
    { 16,   48, nullptr },
    { 18,   48, nullptr },
    { 21,   48, nullptr },
    { 24,  300, nullptr },
    { 25,  300, nullptr },
    { 27,  600, "600-nit, P3, D65, ST.2084, Full" },
    { 28,  600, "600-nit, BT.2020, ST.2084, Full" },
    { 37, 2000, "2000-nit, P3, D65, ST.2084, Full" },
    { 38, 2000, "2000-nit, BT.2020, D65, ST.2084, Full" },
    { 42,  108, nullptr },
    { 48, 1000, "1000-nit, P3, D65, ST.2084, Full" },
    { 49, 1000, "1000-nit, BT.2020, ST.2084, Full" },
};
template<size_t Size>
static const dv_display* DV_Display_Get(const dv_display (&Displays)[Size], int32u ID)
{
    for (const auto& Display : Displays)
        if (Display.ID==ID)
            return &Display;
    return nullptr;
}

//---------------------------------------------------------------------------
void File__Analyze::DolbyVision_Streams_Fill(DV_RPU& Data, dv_source Source, size_t StreamPos)
{
    auto IsRPU=Source!=DV_Source_XML;
    if (IsRPU && !Data.Count)
        return;
    if (Data.IsFilled)
        return;
    Data.IsFilled=true;

    const auto Value_Or_Number=[](const char* Value, int32u Number) {
        return Value?string(Value):To_Text(Number);
    };

    // Profile and layers
    auto Profile=Data.Profile_Forced?Data.Profile_Forced:(Source==DV_Source_AV1?(int8u)10:(Source==DV_Source_AV2?(int8u)0:Data.Profile_First)); //No profile is defined for AV2
    auto HasEL=Source==DV_Source_HEVC && (Data.rpu_format&0x700)==0 && !Data.disable_residual_flag;
    const char* EL_Type=Data.Count_FEL?"FEL":(Data.Count_MEL?"MEL":nullptr);
    float64 Source_Max=Data.Sources.empty()?0:DV_PQ12_ToNits((int16u)Data.Sources.front());

    if (IsRPU)
    {
        // HDR format, inserted before the other HDR formats of the stream, Dolby Vision 2 when Level 15 is present
        std::map<string, Variant> HDR;
        HDR["HDR_Format"]=Data.L15_Present?"Dolby Vision 2":"Dolby Vision";
        if (Profile)
        {
            string Profile_String;
            DolbyVision_Profiles_Append(Profile_String, Profile);
            Profile_String+='.';
            add_dec_2chars(Profile_String, Profile);
            HDR["HDR_Format_Profile"]=Text_FromUTF8(Profile_String);
        }
        string Layers(HasEL && !Data.Count_EL?"":"BL+"); // No enhancement layer NAL unit with the RPUs: the stream is the enhancement layer, the base layer is in another stream
        DolbyVision_EL_IsHalfResolution=HasEL && !Data.Count_EL && Data.el_spatial_resampling_filter_flag;
        if (HasEL)
        {
            Layers+=EL_Type?EL_Type:"EL";
            Layers+='+';
        }
        Layers+="RPU";
        HDR["HDR_Format_Settings"]=Text_FromUTF8(Layers);
        if (Data.dm_compression<sizeof(DolbyVision_Compression)/sizeof(*DolbyVision_Compression) && DolbyVision_Compression[Data.dm_compression])
            HDR["HDR_Format_Compression"]=DolbyVision_Compression[Data.dm_compression];
        auto CCID_RPU=Data.ext_mapping_idc>>5; // Base layer signal cross-compatibility ID in the upper bits of ext_mapping_idc when it is set: 1 HDR10, 2 SDR, 4 HLG, 7 none
        if (CCID_RPU==1 || CCID_RPU==2 || CCID_RPU==4)
        {
            HDR["HDR_Format_Compatibility"]=DolbyVision_Compatibility[CCID_RPU];
            if (DolbyVision_Conformance() && (Source==DV_Source_HEVC || Source==DV_Source_AVC))
                if (const char* Expected=DolbyVision_Compatibility_VUI_Mismatch(CCID_RPU, Retrieve_Value(Stream_Video, StreamPos, Video_transfer_characteristics).To_UTF8()))
                    Fill_Conformance(conformance::DolbyVision_ext_mapping_idc_MismatchTransferCharacteristics, {{"compatibility", DolbyVision_Compatibility[CCID_RPU]}, {"format", Source==DV_Source_AVC?"AVC":"HEVC"}, {"actual", Retrieve_Value(Stream_Video, StreamPos, Video_transfer_characteristics).To_UTF8()}, {"expected", Expected}}, {}, Stream_Video, StreamPos);
        }
        Fill_HDR_Format(Stream_Video, StreamPos, HDR);

        // Mastering display, per HDR format if the other HDR formats have different values, else only if there is no other value
        string MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance;
        if (!Data.L9.empty())
            MasteringDisplay_ColorPrimaries=DV_Primaries_String(Data.L9.front());
        if (!Data.Sources.empty())
            MasteringDisplay_Luminance=DV_Luminance_String(DV_PQ12_ToNits((int16u)(Data.Sources.front()>>16)), Source_Max);
        const auto MasteringDisplay_Fill=[&](video Parameter, const string& Value) {
            const auto Current=Retrieve_Value(Stream_Video, StreamPos, Parameter).To_UTF8();
            if (Current.find(" / ")!=string::npos)
                Fill(Stream_Video, StreamPos, Parameter, Value+" / "+Current, true);
            else if (Current.empty() && !Value.empty())
                Fill(Stream_Video, StreamPos, Parameter, Value);
        };
        MasteringDisplay_Fill(Video_MasteringDisplay_ColorPrimaries, MasteringDisplay_ColorPrimaries);
        MasteringDisplay_Fill(Video_MasteringDisplay_Luminance, MasteringDisplay_Luminance);

        // Active area
        if (Data.L5_Present && (Data.L5_First[0] || Data.L5_First[1] || Data.L5_First[2] || Data.L5_First[3]) && Retrieve_IsEmpty(Stream_Video, StreamPos, Video_Active_Width) && Retrieve_IsEmpty(Stream_Video, StreamPos, Video_Active_Height))
        {
            auto Width=Retrieve_Value(Stream_Video, StreamPos, Video_Width).To_int64u();
            auto Height=Retrieve_Value(Stream_Video, StreamPos, Video_Height).To_int64u();
            auto Crop_Width=(int64u)Data.L5_First[0]+Data.L5_First[1];
            auto Crop_Height=(int64u)Data.L5_First[2]+Data.L5_First[3];
            if (Width>Crop_Width && Height>Crop_Height)
            {
                Width-=Crop_Width;
                Height-=Crop_Height;
                Fill(Stream_Video, StreamPos, Video_Active_Width, Width);
                Fill(Stream_Video, StreamPos, Video_Active_Height, Height);
                auto PixelAspectRatio=Retrieve_Value(Stream_Video, StreamPos, Video_PixelAspectRatio).To_float64();
                if (!PixelAspectRatio)
                    PixelAspectRatio=1;
                Fill(Stream_Video, StreamPos, Video_Active_DisplayAspectRatio, ((float64)Width)/Height*PixelAspectRatio, 3);
            }
        }

        // Conformance, same checks as with XML metadata
        if (DolbyVision_Conformance() && Data.Count_CMv40 && !Data.L254_Present)
            Fill_Conformance(conformance::DolbyVision_Level254_Missing, {}, {}, Stream_Video, StreamPos);
    }

    // Details, the heading of the group has no value of its own
    vector<string> Profiles;
    if (Data.Profile_Forced || Source==DV_Source_AV1)
        Profiles.push_back(To_Text(Profile));
    else if (Source!=DV_Source_AV2)
        for (int8u i=1; i<16; i++)
            if (Data.Profiles&(1<<i))
                Profiles.push_back(To_Text(i));
    const dv_display* MasteringDisplay=nullptr;
    if (!Data.MasteringDisplay_ID.empty())
        MasteringDisplay=DV_Display_Get(DV_MasteringDisplays, Variant::From_Text(Data.MasteringDisplay_ID).To_int8u());
    string MasteringDisplay_Name=MasteringDisplay?string(MasteringDisplay->Name):Data.MasteringDisplay_Name;
    Fill(Stream_Video, StreamPos, "DolbyVision", "Yes");
    if (!Profiles.empty())
        Fill(Stream_Video, StreamPos, "DolbyVision Profile", Text_Join(Profiles));
    if (HasEL && EL_Type)
    {
        if (Data.Count_MEL && Data.Count_FEL)
            Fill(Stream_Video, StreamPos, "DolbyVision EnhancementLayer", "MEL ("+to_string(Data.Count_MEL)+") / FEL ("+to_string(Data.Count_FEL)+')');
        else
            Fill(Stream_Video, StreamPos, "DolbyVision EnhancementLayer", EL_Type);
    }
    if (IsRPU)
    {
        string BitDepth=to_string(Data.bl_bit_depth)+" (BL) / ";
        if (HasEL)
            BitDepth+=to_string(Data.el_bit_depth)+" (EL) / ";
        BitDepth+=to_string(Data.vdr_bit_depth)+" bits (VDR)";
        Fill(Stream_Video, StreamPos, "DolbyVision BitDepth", BitDepth);
        Fill(Stream_Video, StreamPos, "DolbyVision BaseLayer_ColorRange", Data.BL_video_full_range_flag?"Full":"Limited");
    }

    // Dolby Vision 2, from the configuration (dv_feature_flags) or the RPU (Level 15)
    if (Data.L15_Present)
        Fill(Stream_Video, StreamPos, "DolbyVision DolbyVision2", "Yes", Unlimited, true, true);

    // Content mapping and display management versions
    auto CMVersion=Data.CMVersion;
    if (CMVersion.empty() && Data.Count_CMv29)
        CMVersion=(!Data.Count_CMv40?"2.9":(Data.Count_CMv40==Data.Count_CMv29?"4.0":"2.9 / 4.0"));
    if (!CMVersion.empty())
        Fill(Stream_Video, StreamPos, "DolbyVision CMVersion", CMVersion);
    if (!Data.TrimVersion.empty())
        Fill(Stream_Video, StreamPos, "DolbyVision TrimVersion", Data.TrimVersion);
    if (Data.L254_Present)
        Fill(Stream_Video, StreamPos, "DolbyVision DMVersion", Value_Or_Number(Data.dm_version_index==2?"4.0":nullptr, Data.dm_version_index)); // Display management version from its index, 2 is version 4.0 (the only known value)

    // Mastering display
    if (!MasteringDisplay_Name.empty())
        Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_Name", MasteringDisplay_Name);
    if (!Data.MasteringDisplay_ID.empty())
        Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_ID", Data.MasteringDisplay_ID);
    if (!Data.L9.empty())
    {
        vector<string> List;
        for (const auto& L9 : Data.L9)
        {
            auto Value=DV_Primaries_String(L9);
            if (find(List.begin(), List.end(), Value)==List.end())
                List.push_back(Value);
        }
        Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_ColorPrimaries", Text_Join(List));
    }
    if (!Data.Sources.empty())
    {
        vector<string> List;
        for (auto Source_Item : Data.Sources)
            List.push_back(DV_Luminance_String(DV_PQ12_ToNits((int16u)(Source_Item>>16)), DV_PQ12_ToNits((int16u)Source_Item)));
        Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_Luminance", Text_Join(List));
    }
    if (Data.source_diagonal)
    {
        Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_Diagonal", to_string(Data.source_diagonal)+" inches");
        Fill_SetOptions(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_Diagonal", "N NT");
    }

    // Intended color volume (XML version 6), with the mastering display
    if (!Data.L0.empty())
    {
        vector<string> ColorPrimaries, Luminance;
        for (const auto& L0 : Data.L0)
        {
            if (!L0.Gamut.empty() && find(ColorPrimaries.begin(), ColorPrimaries.end(), L0.Gamut)==ColorPrimaries.end())
                ColorPrimaries.push_back(L0.Gamut);
            if (L0.Luminance_Max)
            {
                auto Luminance_Value=DV_Luminance_String(L0.Luminance_Min, L0.Luminance_Max);
                if (find(Luminance.begin(), Luminance.end(), Luminance_Value)==Luminance.end())
                    Luminance.push_back(Luminance_Value);
            }
        }
        if (!ColorPrimaries.empty())
            Fill(Stream_Video, StreamPos, "DolbyVision IntendedColorVolume_ColorPrimaries", Text_Join(ColorPrimaries));
        if (!Luminance.empty())
            Fill(Stream_Video, StreamPos, "DolbyVision IntendedColorVolume_Luminance", Text_Join(Luminance));
    }

    // Target displays: CM 2.9 targets of the Level 2 trims, CM 4.0 targets of the Level 8 trims, anchor target and SDR definition (XML version 6)
    // Names of the predefined displays if known, else from their definition in the metadata
    {
        const auto Definition_Get=[&](int32u ID)->const DV_RPU::display* {
            for (const auto& Display : Data.TargetDisplays)
                if (Display.ID==ID)
                    return &Display;
            return nullptr;
        };
        const auto Target_Nits=[&](int32u ID)->float64 {
            for (const auto& L10 : Data.L10)
                if (L10.target_display_index==ID)
                    return DV_PQ12_ToNits(L10.target_max_PQ);
            if (const auto* Definition=Definition_Get(ID))
                return Definition->Luminance_Max;
            const auto* Predefined=DV_Display_Get(DV_TargetDisplays, ID);
            return Predefined?Predefined->Nits:0;
        };
        const auto Target_Name=[&](int32u ID)->string {
            const auto* Predefined=DV_Display_Get(DV_TargetDisplays, ID);
            if (Predefined && Predefined->Name)
                return Text_FromUTF8(Predefined->Name);
            if (const auto* Definition=Definition_Get(ID))
                return Definition->Name.empty()?DV_Display_String(*Definition):Definition->Name;
            auto Nits=Target_Nits(ID);
            return Nits?(DV_Nits_String(Nits)+"-nit"):("Target display "+To_Text(ID));
        };
        typedef vector<pair<float64, string> > targets;
        const auto Target_Add=[](targets& Targets, float64 Nits, const string& Name) {
            for (const auto& Target : Targets)
                if (Target.second==Name)
                    return;
            Targets.emplace_back(Nits, Name);
        };
        const auto Targets_Fill=[&](const char* Parameter, targets& Targets) {
            stable_sort(Targets.begin(), Targets.end(), [](const pair<float64, string>& a, const pair<float64, string>& b) { return a.first<b.first; });
            vector<string> List;
            for (const auto& Target : Targets)
                List.push_back(Target.second);
            if (!List.empty())
                Fill(Stream_Video, StreamPos, Parameter, Text_Join(List));
        };
        targets Targets_CM40;
        for (auto ID : Data.L8_target_display_index)
            Target_Add(Targets_CM40, Target_Nits(ID), Target_Name(ID));
        targets Targets_CM29;
        for (auto ID : Data.L2_target_display_index)
            Target_Add(Targets_CM29, Target_Nits(ID), Target_Name(ID));
        for (auto target_max_PQ : Data.L2_target_max_PQ)
        {
            // Only the peak luminance in the RPU, the name of the CM 4.0 target with the same peak luminance if any
            auto Nits=DV_PQ12_ToNits(target_max_PQ);
            string Name;
            for (const auto& Target : Targets_CM40)
                if (Target.first==Nits)
                    Name=Target.second;
            Target_Add(Targets_CM29, Nits, Name.empty()?(DV_Nits_String(Nits)+"-nit"):Name);
        }
        Targets_Fill("DolbyVision TargetDisplays_CM29", Targets_CM29);
        Targets_Fill("DolbyVision TargetDisplays_CM40", Targets_CM40);
        if (DolbyVision_Conformance())
            for (auto ID : Data.L2_target_display_index)
                if (ID!=1 && ID!=27 && ID!=28 && ID!=38 && ID!=39 && ID!=48 && ID!=49) // The CM 2.9 targets
                    Fill_Conformance(conformance::DolbyVision_Level2TargetID_NotPermitted, {{"actual", ID}}, {}, Stream_Video, StreamPos);
        if (Targets_CM29.empty() && Targets_CM40.empty() && !Data.TargetDisplays.empty())
        {
            // Declared targets without the trims using them (e.g. global data alone), listed without their purpose
            targets Targets;
            for (const auto& Display : Data.TargetDisplays)
                Target_Add(Targets, Display.Luminance_Max, Target_Name(Display.ID));
            Targets_Fill("DolbyVision TargetDisplays", Targets);
        }
        const auto Displays_Fill=[&](const char* Parameter, const vector<DV_RPU::display>& Displays, bool IsAnchorTarget) {
            vector<string> List;
            for (const auto& Display_Item : Displays)
            {
                auto Display=Display_Item;
                if (Display.Name.empty())
                {
                    // The anchor target and the SDR definition are the Level 10 target with the same ID, only the transfer function of the SDR definition may differ (gamma instead of PQ)
                    // The anchor target has no transfer function in the XML: the one of the Level 10 target if its gamut and luminance match, else PQ
                    if (const auto* Definition=Definition_Get(Display.ID))
                    {
                        if (Display.Gamut.empty())
                            Display.Gamut=Definition->Gamut;
                        if (!Display.Luminance_Max)
                        {
                            Display.Luminance_Min=Definition->Luminance_Min;
                            Display.Luminance_Max=Definition->Luminance_Max;
                        }
                        if (Display.Transfer.empty() && IsAnchorTarget && Definition->Luminance_Max==Display.Luminance_Max && Definition->Gamut==Display.Gamut)
                            Display.Transfer=Definition->Transfer;
                    }
                    if (Display.Transfer.empty() && IsAnchorTarget)
                        Display.Transfer="ST.2084";
                }
                auto Name=Display.Name.empty()?DV_Display_String(Display):Display.Name;
                if (!Name.empty() && find(List.begin(), List.end(), Name)==List.end())
                    List.push_back(Name);
            }
            if (!List.empty())
                Fill(Stream_Video, StreamPos, Parameter, Text_Join(List));
        };
        Displays_Fill("DolbyVision AnchorTarget", Data.AnchorTargets, true);
        Displays_Fill("DolbyVision SDRDefinition", Data.SDRDefinitions, false);
    }

    // Creation profile and creative environment (XML version 6)
    if (!Data.CreationProfiles.empty())
    {
        vector<string> List;
        for (const auto& CreationProfile : Data.CreationProfiles)
            if (find(List.begin(), List.end(), CreationProfile)==List.end())
                List.push_back(CreationProfile);
        Fill(Stream_Video, StreamPos, "DolbyVision CreationProfile", Text_Join(List));
    }
    if (!Data.CreativeEnvironments.empty())
    {
        vector<string> List;
        for (const auto& CreativeEnvironment : Data.CreativeEnvironments)
        {
            string Value;
            if (CreativeEnvironment.first>=0)
                Value+="Surround luminance PQ: "+DV_Nits_String(CreativeEnvironment.first);
            if (CreativeEnvironment.second>=0)
            {
                if (!Value.empty())
                    Value+=", s";
                else
                    Value+='S';
                Value+="tep out of black PQ: "+DV_Nits_String(CreativeEnvironment.second);
            }
            if (!Value.empty() && find(List.begin(), List.end(), Value)==List.end())
                List.push_back(Value);
        }
        if (!List.empty())
            Fill(Stream_Video, StreamPos, "DolbyVision CreativeEnvironment", Text_Join(List));
    }

    // Light levels
    const auto LightLevel_Fill=[&](const char* Parameter, const vector<float64>& Values) {
        // Numeric value for XML/JSON, value with measure for text
        vector<string> List;
        for (auto Value : Values)
        {
            auto Value_String=MediaInfoLib::Config.Language_Get(DV_Nits_String(Value), " cd/m2");
            if (find(List.begin(), List.end(), Value_String)==List.end())
                List.push_back(Value_String);
        }
        auto Name=string("DolbyVision ")+Parameter;
        Fill(Stream_Video, StreamPos, Name.c_str(), DV_Nits_String(Values.front()));
        Fill_SetOptions(Stream_Video, StreamPos, Name.c_str(), "N NFY");
        Name+="/String";
        Fill(Stream_Video, StreamPos, Name.c_str(), Text_Join(List));
        Fill_SetOptions(Stream_Video, StreamPos, Name.c_str(), "Y NTN");
    };
    if (!Data.L6.empty())
    {
        // Declared light levels (0 means unknown), all the values found as they may change during the stream
        vector<float64> MaxCLLs, MaxFALLs;
        for (const auto& L6 : Data.L6)
        {
            if (L6.max_content_light_level)
                MaxCLLs.push_back(L6.max_content_light_level);
            if (L6.max_frame_average_light_level)
                MaxFALLs.push_back(L6.max_frame_average_light_level);
        }
        if (!MaxCLLs.empty())
            LightLevel_Fill("MaxCLL_Level6", MaxCLLs);
        if (!MaxFALLs.empty())
            LightLevel_Fill("MaxFALL_Level6", MaxFALLs);
        vector<string> Luminance;
        for (const auto& L6 : Data.L6)
        {
            if (L6.max_display_mastering_luminance)
            {
                auto Luminance_Value=DV_Luminance_String(((float64)L6.min_display_mastering_luminance)/10000, L6.max_display_mastering_luminance);
                if (find(Luminance.begin(), Luminance.end(), Luminance_Value)==Luminance.end())
                    Luminance.push_back(Luminance_Value);
            }
        }
        if (!Luminance.empty())
            Fill(Stream_Video, StreamPos, "DolbyVision MasteringDisplay_Luminance_HDR10", Text_Join(Luminance));
    }

    // Active area
    if (Data.L5_Present && (Data.L5_Max[0] || Data.L5_Max[1] || Data.L5_Max[2] || Data.L5_Max[3])) // Not displayed if 0 everywhere (full frame)
    {
        static const char* const Sides[4]={ "left", "right", "top", "bottom" };
        static const int8u Order[4]={ 2, 3, 0, 1 };
        string ActiveArea;
        for (auto i : Order)
        {
            if (!ActiveArea.empty())
                ActiveArea+=", ";
            ActiveArea+=Sides[i];
            ActiveArea+=": ";
            ActiveArea+=to_string(Data.L5_Min[i]);
            if (Data.L5_Max[i]!=Data.L5_Min[i])
                ActiveArea+='-'+to_string(Data.L5_Max[i]);
        }
        Fill(Stream_Video, StreamPos, "DolbyVision ActiveArea", ActiveArea);
    }
    {
        auto AspectRatios=Data.Active_DisplayAspectRatios;
        if (!Data.L5.empty())
        {
            auto Width=Retrieve_Value(Stream_Video, StreamPos, Video_Width).To_int64u();
            auto Height=Retrieve_Value(Stream_Video, StreamPos, Video_Height).To_int64u();
            auto PixelAspectRatio=Retrieve_Value(Stream_Video, StreamPos, Video_PixelAspectRatio).To_float64();
            if (!PixelAspectRatio)
                PixelAspectRatio=1;
            for (const auto& L5 : Data.L5)
            {
                auto Crop_Width=(int64u)L5.Offsets[0]+L5.Offsets[1];
                auto Crop_Height=(int64u)L5.Offsets[2]+L5.Offsets[3];
                if (Width>Crop_Width && Height>Crop_Height)
                    AspectRatios.push_back(((float64)(Width-Crop_Width))/(Height-Crop_Height)*PixelAspectRatio);
            }
        }
        sort(AspectRatios.begin(), AspectRatios.end());
        // Numeric value for XML/JSON, value with its usual name for text
        vector<string> List, List_String;
        for (auto AspectRatio : AspectRatios)
        {
            auto Value=To_Text(AspectRatio, 3);
            if (find(List.begin(), List.end(), Value)==List.end())
                List.push_back(Value);
            auto Value_String=DisplayAspectRatio_String((float)AspectRatio);
            if (find(List_String.begin(), List_String.end(), Value_String)==List_String.end())
                List_String.push_back(Value_String);
        }
        if (!List.empty())
        {
            Fill(Stream_Video, StreamPos, "DolbyVision Active_DisplayAspectRatio", Text_Join(List));
            Fill_SetOptions(Stream_Video, StreamPos, "DolbyVision Active_DisplayAspectRatio", "N NFY");
            Fill(Stream_Video, StreamPos, "DolbyVision Active_DisplayAspectRatio/String", Text_Join(List_String));
            Fill_SetOptions(Stream_Video, StreamPos, "DolbyVision Active_DisplayAspectRatio/String", "Y NTN");
        }
    }

    // Content type
    if (!Data.L11.empty())
    {
        vector<string> ContentType, WhitePoint;
        for (const auto& L11 : Data.L11)
        {
            const char* ContentType_Name=DV_content_type(L11.content_type);
            auto ContentType_Value=Value_Or_Number(*ContentType_Name?ContentType_Name:nullptr, L11.content_type);
            if (find(ContentType.begin(), ContentType.end(), ContentType_Value)==ContentType.end())
                ContentType.push_back(ContentType_Value);
            const char* WhitePoint_Name=DV_white_point(L11.white_point);
            auto WhitePoint_Value=Value_Or_Number(*WhitePoint_Name?WhitePoint_Name:nullptr, L11.white_point);
            if (find(WhitePoint.begin(), WhitePoint.end(), WhitePoint_Value)==WhitePoint.end())
                WhitePoint.push_back(WhitePoint_Value);
        }
        Fill(Stream_Video, StreamPos, "DolbyVision Content_Type", Text_Join(ContentType));
        Fill(Stream_Video, StreamPos, "DolbyVision WhitePoint", Text_Join(WhitePoint));
    }

    // De-judder strength (Level 11x, XML version 6): the knob from 0 to 12 is the RPU value minus 1, the XML value is the RPU value divided by 13 except at the ends
    if (!Data.L11x.empty())
    {
        vector<string> List;
        for (auto L11x : Data.L11x)
        {
            string Value;
            if (L11x<0)
                Value="Off"; // -1 in the XML, 0 in the RPU
            else if (L11x>1.5)
                Value="True max"; // 2 in the XML, 15 in the RPU
            else
            {
                auto RPU_Value=float64_int64s(L11x*13)+1; // 0 to 0.8462 for the knob 0 to 11 (RPU value 1 to 12), 0.9231 for the RPU value 13 without knob, 1 for the knob 12 (RPU value 14, max with offset)
                if (RPU_Value==13)
                    Value="RPU value 13";
                else
                    Value=To_Text(RPU_Value==14?12:(RPU_Value-1));
            }
            if (find(List.begin(), List.end(), Value)==List.end())
                List.push_back(Value);
        }
        Fill(Stream_Video, StreamPos, "DolbyVision DeJudderStrength", Text_Join(List));
    }

    // Values for the whole stream, always available with XML metadata, only when the whole stream is parsed with the RPU
    if (!IsRPU || Config->ParseSpeed>=1.0)
    {
        if (Data.L1_max_PQ)
        {
            LightLevel_Fill("MaxCLL_Analysis", { DV_PQ12_ToNits(Data.L1_max_PQ, true) });
            LightLevel_Fill("MaxFALL_Analysis", { DV_PQ12_ToNits(Data.L1_avg_PQ, true) });
        }
        if (Data.Count_Shot || (IsRPU && Data.Count_CMv29))
            Fill(Stream_Video, StreamPos, "DolbyVision ShotCount", Data.Count_Shot);
    }
}

#endif // defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_PNG_YES) || defined(MEDIAINFO_VVC_YES)
void File__Analyze::Get_LightLevel(std::string &MaxCLL, std::string &MaxFALL, int32u Divisor)
{
    //Parsing
    if (Divisor-1)
    {
        int32u maximum_content_light_level, maximum_frame_average_light_level;
        Get_B4 (maximum_content_light_level,                    "maximum_content_light_level");
        Get_B4 (maximum_frame_average_light_level,              "maximum_frame_average_light_level");

        auto Decimals=to_string(Divisor).size()-1;
        if (maximum_content_light_level)
            MaxCLL=To_Text(((float32)maximum_content_light_level)/Divisor, (int8u)Decimals);
        if (maximum_frame_average_light_level)
            MaxFALL=To_Text(((float32)maximum_frame_average_light_level)/Divisor, (int8u)Decimals);
    }
    else
    {
        int16u maximum_content_light_level, maximum_frame_average_light_level;
        Get_B2 (maximum_content_light_level,                    "maximum_content_light_level");
        Get_B2 (maximum_frame_average_light_level,              "maximum_frame_average_light_level");

        if (maximum_content_light_level)
            MaxCLL=To_Text(maximum_content_light_level);
        if (maximum_frame_average_light_level)
            MaxFALL=To_Text(maximum_frame_average_light_level);
    }
}
#endif

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_T35_YES)
void File__Analyze::Get_SMPTE_ST_2094_40(int8u& application_version, bool& IsHDRplus, bool& tone_mapping_flag)
{
    Get_B1 (application_version,                                "application_version");
    if (application_version<=1)
    {
        int32u targeted_system_display_maximum_luminance, maxscl[4]{}, distribution_maxrgb_percentiles[16]{};
        int16u fraction_bright_pixels;
        int8u num_distribution_maxrgb_percentiles, distribution_maxrgb_percentages[16]{}, num_windows, num_bezier_curve_anchors;
        bool targeted_system_display_actual_peak_luminance_flag, mastering_display_actual_peak_luminance_flag, color_saturation_mapping_flag;
        BS_Begin();
        Get_S1 ( 2, num_windows,                                "num_windows");

        for (int8u w=1; w<num_windows; w++)
        {
            Element_Begin1("window");
            Skip_S2(16,                                         "window_upper_left_corner_x");
            Skip_S2(16,                                         "window_upper_left_corner_y");
            Skip_S2(16,                                         "window_lower_right_corner_x");
            Skip_S2(16,                                         "window_lower_right_corner_y");
            Skip_S2(16,                                         "center_of_ellipse_x");
            Skip_S2(16,                                         "center_of_ellipse_y");
            Skip_S1( 8,                                         "rotation_angle");
            Skip_S2(16,                                         "semimajor_axis_internal_ellipse");
            Skip_S2(16,                                         "semimajor_axis_external_ellipse");
            Skip_S2(16,                                         "semiminor_axis_external_ellipse");
            Skip_SB(                                            "overlap_process_option");
            Element_End0();
        }

        Get_S4 (27, targeted_system_display_maximum_luminance,  "targeted_system_display_maximum_luminance");
        TEST_SB_GET (targeted_system_display_actual_peak_luminance_flag, "targeted_system_display_actual_peak_luminance_flag");
            int8u num_rows_targeted_system_display_actual_peak_luminance, num_cols_targeted_system_display_actual_peak_luminance;
            Get_S1(5, num_rows_targeted_system_display_actual_peak_luminance, "num_rows_targeted_system_display_actual_peak_luminance");
            Get_S1(5, num_cols_targeted_system_display_actual_peak_luminance, "num_cols_targeted_system_display_actual_peak_luminance");
            for(int8u i=0; i<num_rows_targeted_system_display_actual_peak_luminance; i++)
                for(int8u j=0; j<num_cols_targeted_system_display_actual_peak_luminance; j++)
                    Skip_S1(4,                                   "targeted_system_display_actual_peak_luminance");
        TEST_SB_END();

        for (int8u w=0; w<num_windows; w++)
        {
            Element_Begin1("window");
            for(int8u i=0; i<3; i++)
            {
                Get_S3 (17, maxscl[i],                          "maxscl");          Param_Info2(To_Text(((float)maxscl[i])/10, 1), " cd/m2");
            }
            Get_S3 (17, maxscl[3],                              "average_maxrgb");  Param_Info2(To_Text(((float)maxscl[3])/10, 1), " cd/m2");

            Get_S1(4, num_distribution_maxrgb_percentiles,      "num_distribution_maxrgb_percentiles");
            for (int8u i=0; i< num_distribution_maxrgb_percentiles; i++)
            {
                Element_Begin1(                                 "distribution_maxrgb");
                Get_S1 ( 7, distribution_maxrgb_percentages[i], "distribution_maxrgb_percentages");
                Get_S3 (17, distribution_maxrgb_percentiles[i], "distribution_maxrgb_percentiles");
                Element_Info1(distribution_maxrgb_percentages[i]);
                Element_Info1(distribution_maxrgb_percentiles[i]);
                Element_End0();
            }
            Get_S2 (10, fraction_bright_pixels,                 "fraction_bright_pixels");
            Element_End0();
        }

        TEST_SB_GET (mastering_display_actual_peak_luminance_flag, "mastering_display_actual_peak_luminance_flag");
            int8u num_rows_mastering_display_actual_peak_luminance, num_cols_mastering_display_actual_peak_luminance;
            Get_S1(5, num_rows_mastering_display_actual_peak_luminance, "num_rows_mastering_display_actual_peak_luminance");
            Get_S1(5, num_cols_mastering_display_actual_peak_luminance, "num_cols_mastering_display_actual_peak_luminance");
            for(int8u i=0; i< num_rows_mastering_display_actual_peak_luminance; i++)
                for(int8u j=0; j< num_cols_mastering_display_actual_peak_luminance; j++)
                    Skip_S1(4,                                   "mastering_display_actual_peak_luminance");
        TEST_SB_END();

        for (int8u w=0; w<num_windows; w++)
        {
            Element_Begin1("window");
            TEST_SB_GET (tone_mapping_flag,                     "tone_mapping_flag");
                Skip_S2(12,                                     "knee_point_x");
                Skip_S2(12,                                     "knee_point_y");
                Get_S1(4, num_bezier_curve_anchors,             "num_bezier_curve_anchors");
                for (int8u i = 0; i < num_bezier_curve_anchors; i++)
                    Skip_S2(10,                                 "bezier_curve_anchor");
            TEST_SB_END();
            Element_End0();
        }
        TEST_SB_GET (color_saturation_mapping_flag,             "color_saturation_mapping_flag");
            Info_S1(6, color_saturation_weight,                 "color_saturation_weight"); Param_Info1(((float)color_saturation_weight)/8);
        TEST_SB_END();
        BS_End();

        FILLING_BEGIN();
            IsHDRplus=true;
            if (num_windows!=1 || targeted_system_display_actual_peak_luminance_flag || num_distribution_maxrgb_percentiles!=9 || fraction_bright_pixels || mastering_display_actual_peak_luminance_flag || (distribution_maxrgb_percentages[2]>100 && distribution_maxrgb_percentages[2]!=0xFF) || (!tone_mapping_flag && targeted_system_display_maximum_luminance) || (tone_mapping_flag && num_bezier_curve_anchors>9) || color_saturation_mapping_flag)
                IsHDRplus=false;
            for(int8u i=0; i<4; i++)
                if (maxscl[i]>100000)
                    IsHDRplus=false;
            if (IsHDRplus)
                for(int8u i=0; i<9; i++)
                {
                    static const int8u distribution_maxrgb_percentages_List[9]={1, 5, 10, 25, 50, 75, 90, 95, 99};
                    if (distribution_maxrgb_percentages[i]!=distribution_maxrgb_percentages_List[i])
                        IsHDRplus=false;
                    if (distribution_maxrgb_percentiles[i]>100000)
                        IsHDRplus=false;
                }
        FILLING_END();
    }
}
#endif

//***************************************************************************
// Preparation des streams
//***************************************************************************

//---------------------------------------------------------------------------
size_t File__Analyze::Stream_Prepare (stream_t KindOfStream, size_t StreamPos)
{
    //Integrity
    if (KindOfStream<0 || KindOfStream>Stream_Max)
        return Error;

    //Clear
    if (KindOfStream==Stream_Max)
    {
        StreamKind_Last=Stream_Max;
        StreamPos_Last=(size_t)-1;
        return 0;
    }

    if (StreamPos>=Count_Get(KindOfStream))
    {
        //Add a stream
        (*Stream)[KindOfStream].push_back(Variant::Table(MediaInfoLib::Config.Info_Get(KindOfStream).size()));
        (*Stream_More)[KindOfStream].resize((*Stream_More)[KindOfStream].size()+1);
        StreamKind_Last=KindOfStream;
        StreamPos_Last=(*Stream)[KindOfStream].size()-1;
    }
    else
    {
        //Insert a stream
        (*Stream)[KindOfStream].insert((*Stream)[KindOfStream].begin()+StreamPos, Variant::Table(MediaInfoLib::Config.Info_Get(KindOfStream).size()));
        (*Stream_More)[KindOfStream].insert((*Stream_More)[KindOfStream].begin()+StreamPos, Variant());
        if (StreamPos<Stream_More_Index[KindOfStream].size())
            Stream_More_Index[KindOfStream].insert(Stream_More_Index[KindOfStream].begin()+StreamPos, stream_more_index());
        StreamKind_Last=KindOfStream;
        StreamPos_Last=StreamPos;
    }

    //Filling basic info
    Fill(StreamKind_Last, StreamPos_Last, (size_t)General_Count, Count_Get(StreamKind_Last, StreamPos_Last));
    Fill(StreamKind_Last, StreamPos_Last, General_StreamKind, MediaInfoLib::Config.Info_Get(StreamKind_Last, General_StreamKind, Info_Text));
    Fill(StreamKind_Last, StreamPos_Last, General_StreamKind_String, MediaInfoLib::Config.Language_Get(MediaInfoLib::Config.Info_Get(StreamKind_Last, General_StreamKind, Info_Text)), true);
    size_t Count=Count_Get(StreamKind_Last);
    for (size_t Pos=Count==2?0:StreamPos_Last; Pos<Count; Pos++) //Only the shifted streams, or all streams if the position is no longer alone
    {
        Fill(StreamKind_Last, Pos, General_StreamKindID, Pos, 10, true);
        if (Count>1)
            Fill(StreamKind_Last, Pos, General_StreamKindPos, Pos+1, 10, true);
        else
            Clear(StreamKind_Last, Pos, General_StreamKindPos);
    }

    //Filling Lists & Counts
    if (!IsSub && KindOfStream!=Stream_General)
    {
        const string StreamKind_Text=Retrieve_Value(KindOfStream, 0, General_StreamKind).To_UTF8();
        Fill(Stream_General, 0, (StreamKind_Text+"Count").c_str(), Count_Get(KindOfStream), 10, true);
    }

    //File name and dates
    if (!IsSub && KindOfStream==Stream_General && File_Name.size()>0)
    {
        //File name
        if (File_Name.find(__T("://"))==string::npos)
        {
            Fill (Stream_General, 0, General_CompleteName, Variant(File_Name));
            Fill (Stream_General, 0, General_FolderName, Variant(FileName::Path_Get(File_Name)));
            Fill (Stream_General, 0, General_FileName, Variant(FileName::Name_Get(File_Name)));
            Fill (Stream_General, 0, General_FileExtension, Variant(FileName::Extension_Get(File_Name)));
        }
        else
        {
            Ztring FileName_Modified=File_Name;
            size_t Begin=FileName_Modified.find(__T(':'), 6);
            size_t End=FileName_Modified.find(__T('@'));
            if (Begin!=string::npos && End!=string::npos && Begin<End)
                FileName_Modified.erase(Begin, End-Begin);
            Fill (Stream_General, 0, General_CompleteName, Variant(FileName_Modified));
            size_t Query=FileName_Modified.find(__T('?'));
            if (Query!=string::npos)
                FileName_Modified.erase(Query);
            size_t FileName_Modified_PathSeparatorOffset=FileName_Modified.find_last_of(__T("/\\"));
            if (FileName_Modified_PathSeparatorOffset!=string::npos)
            {
                Fill (Stream_General, 0, General_FolderName, Variant(FileName_Modified.substr(0, FileName_Modified_PathSeparatorOffset)));
                size_t FileName_Modified_ExtensionSeparatorOffset=FileName_Modified.find_last_of(__T('.'));
                if (FileName_Modified_ExtensionSeparatorOffset!=string::npos && FileName_Modified_ExtensionSeparatorOffset>FileName_Modified_PathSeparatorOffset)
                {
                    Fill (Stream_General, 0, General_FileName, Variant(FileName_Modified.substr(FileName_Modified_PathSeparatorOffset+1, FileName_Modified_ExtensionSeparatorOffset-(FileName_Modified_PathSeparatorOffset+1))));
                    Fill (Stream_General, 0, General_FileExtension, Variant(FileName_Modified.substr(FileName_Modified_ExtensionSeparatorOffset+1)));
                }
                else
                    Fill (Stream_General, 0, General_FileName, Variant(FileName_Modified.substr(FileName_Modified_PathSeparatorOffset+1)));
            }
        }
        if (Retrieve_IsEmpty(Stream_General, 0, General_FileExtension))
            Fill(Stream_General, 0, General_FileNameExtension, Retrieve(Stream_General, 0, General_FileName));
        else
        {
            string Name;
            Retrieve(Stream_General, 0, General_FileName).Append(Name); //Also the bytes which are not valid
            Name+='.';
            Retrieve(Stream_General, 0, General_FileExtension).Append(Name);
            Fill(Stream_General, 0, General_FileNameExtension, Variant(Name));
        }

        //File dates
        #if defined(MEDIAINFO_FILE_YES)
        File F(File_Name);
        Fill (Stream_General, 0, General_File_Created_Date, Variant(F.Created_Get()));
        Fill (Stream_General, 0, General_File_Created_Date_Local, Variant(F.Created_Local_Get()));
        Fill (Stream_General, 0, General_File_Modified_Date, Variant(F.Modified_Get()));
        Fill (Stream_General, 0, General_File_Modified_Date_Local, Variant(F.Modified_Local_Get()));
        #endif //defined(MEDIAINFO_FILE_YES)
    }

    //Kept apart, a parser may replace them with values read in the file (Inform_HideEnvironment); empty without file name, not left from a previous file
    if (!IsSub && KindOfStream==Stream_General)
    {
        Config->File_Environment_CompleteName_Set(Retrieve(Stream_General, 0, General_CompleteName));
        text_list Dates;
        for (size_t Parameter=General_File_Created_Date; Parameter<=General_File_Modified_Date_Local; Parameter++)
            Dates.push_back(Retrieve(Stream_General, 0, Parameter).To_UTF8());
        Config->File_Environment_Dates_Set(Dates);
    }

    //File size
    if (((!IsSub || !File_Name.empty()) && KindOfStream==Stream_General && File_Size!=(int64u)-1))
        Fill (Stream_General, 0, General_FileSize, File_Size);

    //Fill with already ready data
    stream_t Fill_Temp_StreamKind=(Fill_Temp[StreamKind_Last].empty()?Stream_Max:StreamKind_Last);
    for (size_t Pos=0; Pos<Fill_Temp[Fill_Temp_StreamKind].size(); Pos++)
        if (Fill_Temp[Fill_Temp_StreamKind][Pos].Parameter.find_first_not_of("0123456789")==string::npos)
            Fill(StreamKind_Last, StreamPos_Last, (size_t)strtoul(Fill_Temp[Fill_Temp_StreamKind][Pos].Parameter.c_str(), nullptr, 10), Fill_Temp[Fill_Temp_StreamKind][Pos].Value);
        else
        {
            Fill(StreamKind_Last, StreamPos_Last, Fill_Temp[Fill_Temp_StreamKind][Pos].Parameter.c_str(), Fill_Temp[Fill_Temp_StreamKind][Pos].Value);
            #if MEDIAINFO_DEMUX
                if (!Retrieve_IsEmpty(KindOfStream, StreamPos_Last, "Demux_InitBytes"))
                    Fill_SetOptions(KindOfStream, StreamPos_Last, "Demux_InitBytes", "N NT");
            #endif //MEDIAINFO_DEMUX
            map<string, string>::iterator Fill_Temp_Option=Fill_Temp_Options[Fill_Temp_StreamKind].find(Fill_Temp[Fill_Temp_StreamKind][Pos].Parameter);
            if (Fill_Temp_Option!=Fill_Temp_Options[Fill_Temp_StreamKind].end())
                Fill_SetOptions(KindOfStream, StreamPos_Last, Fill_Temp_Option->first.c_str(), Fill_Temp_Option->second.c_str());
            #if MEDIAINFO_CONFORMANCE
                const auto Fill_Temp_Data=Fill_Temp_Conformance[Fill_Temp_StreamKind].find(Fill_Temp[Fill_Temp_StreamKind][Pos].Parameter);
                if (Fill_Temp_Data!=Fill_Temp_Conformance[Fill_Temp_StreamKind].end())
                    Fill_SetConformance(KindOfStream, StreamPos_Last, Fill_Temp_Data->first.c_str(), Fill_Temp_Data->second, true);
            #endif //MEDIAINFO_CONFORMANCE
        }
    Fill_Temp[Fill_Temp_StreamKind].clear();
    Fill_Temp_Options[Fill_Temp_StreamKind].clear();
    #if MEDIAINFO_CONFORMANCE
        Fill_Temp_Conformance[Fill_Temp_StreamKind].clear();
    #endif //MEDIAINFO_CONFORMANCE

    return StreamPos_Last; //The position in the stream count
}

size_t File__Analyze::Stream_Erase (stream_t KindOfStream, size_t StreamPos)
{
    //Integrity
    if (KindOfStream>Stream_Max || StreamPos>=Count_Get(KindOfStream))
        return Error;

    //Filling Lists & Counts
    if (!IsSub && KindOfStream!=Stream_General)
    {
        const string StreamKind_Text=Retrieve_Value(KindOfStream, 0, General_StreamKind).To_UTF8();
        vector<string> Temp=Text_Split(Retrieve_Value(Stream_General, 0, (StreamKind_Text+"_Codec_List").c_str()).To_UTF8());
        if (StreamPos<Temp.size())
            Temp.erase(Temp.begin()+StreamPos);
        Fill(Stream_General, 0, (StreamKind_Text+"_Codec_List").c_str(), Text_Join(Temp), true);
        Temp=Text_Split(Retrieve_Value(Stream_General, 0, (StreamKind_Text+"_Language_List").c_str()).To_UTF8());
        if (StreamPos<Temp.size())
            Temp.erase(Temp.begin()+StreamPos);
        Fill(Stream_General, 0, (StreamKind_Text+"_Language_List").c_str(), Text_Join(Temp), true);
        Temp=Text_Split(Retrieve_Value(Stream_General, 0, (StreamKind_Text+"_Format_List").c_str()).To_UTF8());
        if (StreamPos<Temp.size())
            Temp.erase(Temp.begin()+StreamPos);
        Fill(Stream_General, 0, (StreamKind_Text+"_Format_List").c_str(), Text_Join(Temp), true);
        Temp=Text_Split(Retrieve_Value(Stream_General, 0, (StreamKind_Text+"_Format_WithHint_List").c_str()).To_UTF8());
        if (StreamPos<Temp.size())
            Temp.erase(Temp.begin()+StreamPos);
        Fill(Stream_General, 0, (StreamKind_Text+"_Format_WithHint_List").c_str(), Text_Join(Temp), true);

        Fill(Stream_General, 0, (StreamKind_Text+"Count").c_str(), Count_Get(KindOfStream)-1, 10, true);
    }

    //Insert a stream
    (*Stream)[KindOfStream].erase((*Stream)[KindOfStream].begin()+StreamPos);
    (*Stream_More)[KindOfStream].erase((*Stream_More)[KindOfStream].begin()+StreamPos);
    if (StreamPos<Stream_More_Index[KindOfStream].size())
        Stream_More_Index[KindOfStream].erase(Stream_More_Index[KindOfStream].begin()+StreamPos);

    //Filling basic info
    size_t Count=Count_Get(KindOfStream);
    for (size_t Pos=Count==1?0:StreamPos; Pos<Count; Pos++) //Only the shifted streams, or all streams if the position is no longer needed
    {
        Fill(KindOfStream, Pos, General_StreamKindID, Pos, 10, true);
        if (Count>1)
            Fill(KindOfStream, Pos, General_StreamKindPos, Pos+1, 10, true);
        else
            Clear(KindOfStream, Pos, General_StreamKindPos);
    }

    StreamKind_Last=Stream_Max;
    StreamPos_Last=(size_t)-1;

    return (*Stream)[KindOfStream].size()-1; //The position in the stream count
}


//***************************************************************************
// Filling
//***************************************************************************

//---------------------------------------------------------------------------
size_t ShowSource_IsInList(video Value)
{
    size_t Offset = 0;
    switch (Value)
    {
        case Video_MaxCLL:
        case Video_MaxFALL:
            Offset++;
            [[fallthrough]];
        case Video_colour_description_present:
        case Video_colour_range:
        case Video_colour_primaries:
        case Video_matrix_coefficients:
        case Video_transfer_characteristics:
        case Video_MasteringDisplay_ColorPrimaries:
        case Video_MasteringDisplay_Luminance:
            Offset++;
            [[fallthrough]];
        default:;
    }

    return Offset;
}

//---------------------------------------------------------------------------
// Value of a Fill(), as a text or as a number; the text of a number is made only if something needs it
struct File__Analyze::fill_value
{
    const std::string*  Text;
    const Variant*      Number;
    std::string         Buffer;

    fill_value(const std::string& Text_) : Text(&Text_), Number(nullptr) {}
    fill_value(const Variant& Number_) : Text(nullptr), Number(&Number_) {}
    const std::string& operator()()
    {
        if (Number && !Text)
        {
            Number->Append(Buffer);
            Text=&Buffer;
        }
        return *Text;
    }
    bool empty() const {return !Number && Text->empty();}
    Variant Stored() const {return Number?*Number:Variant::From_Text(*Text);}
    int64s  To_int64s() const {return Stored().To_int64s();}
    int64u  To_int64u() const {return Stored().To_int64u();}
    float32 To_float32() const {return Stored().To_float32();}
    bool operator==(const char* S) const {return Number?*Number==S:!Text->compare(S);}

    //One more value in a field, which has at least one value
    void Add_To(Variant& Item)
    {
        const std::string Separator=MediaInfoLib::Config.TagSeparator_Get();
        if (Separator!=" / ")
        {
            //The text of a list is always with the default separator
            std::string Whole;
            Item.Append(Whole);
            Whole+=Separator;
            Whole+=operator()();
            Item=Variant::From_Text(Whole);
            return;
        }
        if (Item.Type()!=Variant::Type_List)
        {
            Variant List=Variant::List();
            List.push_back(std::move(Item));
            Item=std::move(List);
        }
        Item.push_back(Stored());
    }
};

//---------------------------------------------------------------------------
// The values of a field with several values, separated by " / "
static std::vector<Variant> Values_Split(const Variant& Value)
{
    std::vector<Variant> ToReturn;
    if (Value.IsNumber())
    {
        ToReturn.push_back(Value);
        return ToReturn;
    }
    if (Value.Type()==Variant::Type_List)
    {
        for (size_t Pos=0; Pos<Value.size() && Value[Pos].IsNumber(); Pos++)
            ToReturn.push_back(Value[Pos]);
        if (ToReturn.size()==Value.size())
            return ToReturn;
        ToReturn.clear(); //An item which is a text may have several values
    }
    const auto List=Text_Split(Value.To_UTF8());
    ToReturn.reserve(List.size());
    for (size_t Pos=0; Pos<List.size(); Pos++)
        ToReturn.push_back(Variant::From_Text(List[Pos]));
    return ToReturn;
}

//---------------------------------------------------------------------------
// The lowest value which is not 0, nothing if there is none
static Variant Values_Lowest(const Variant& Value)
{
    Variant ToReturn;
    float64 Lowest=DBL_MAX;
    for (const auto& Item : Values_Split(Value))
    {
        const float64 Item_Value=Item.To_float64();
        if (Item_Value && Item_Value<Lowest)
        {
            Lowest=Item_Value;
            ToReturn=Item;
        }
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
// Parameters of General whose text is adapted before its storage
enum fill_general
{
    Fill_General_None,
    Fill_General_Description,
    Fill_General_Date,
    Fill_General_Location,
};
static fill_general Fill_General_Kind(size_t Parameter)
{
    switch (Parameter)
    {
        case General_Description:
            return Fill_General_Description;
        case General_Duration_Start:
        case General_Duration_End:
        case General_Released_Date :
        case General_Original_Released_Date :
        case General_Recorded_Date :
        case General_Encoded_Date :
        case General_Tagged_Date :
        case General_Written_Date :
        case General_Mastered_Date:
        case General_Encoded_Library_Date :
        case General_File_Created_Date:
        case General_File_Created_Date_Local:
        case General_File_Modified_Date :
        case General_File_Modified_Date_Local:
        case General_Added_Date:
        case General_Played_First_Date:
        case General_Played_Last_Date:
            return Fill_General_Date;
        case General_Recorded_Location:
            return Fill_General_Location;
        default:
            return Fill_General_None;
    }
}

//---------------------------------------------------------------------------
// Parameters whose value is compared to the one already there
static bool Fill_IsCompared(stream_t StreamKind, size_t Parameter)
{
    bool Compare=false;
    switch (StreamKind)
    {
    case Stream_General:
        switch (Parameter)
        {
        case General_Title:
        case General_Performer:
        case General_Encoded_Application:
        case General_Encoded_Application_CompanyName:
        case General_Encoded_Application_Name:
        case General_Encoded_Application_Version:
        case General_Encoded_Library:
        case General_Encoded_Library_CompanyName:
        case General_Encoded_Library_Name:
        case General_Encoded_Library_Version:
        case General_Encoded_OperatingSystem:
        case General_Encoded_OperatingSystem_CompanyName:
        case General_Encoded_OperatingSystem_Name:
        case General_Encoded_OperatingSystem_Version:
        case General_Encoded_Hardware:
        case General_Encoded_Hardware_CompanyName:
        case General_Encoded_Hardware_Name:
        case General_Encoded_Hardware_Model:
        case General_Encoded_Hardware_Version:
        case General_Copyright:
        case General_Comment:
        case General_Description:
            Compare = true;
        }
        break;
    case Stream_Video:
        switch (Parameter)
        {
        case Video_Title:
            Compare = true;
        }
        break;
    case Stream_Audio:
        switch (Parameter)
        {
        case Audio_Title:
            Compare = true;
        }
        break;
    case Stream_Text:
        switch (Parameter)
        {
        case Text_Title:
            Compare = true;
        }
        break;
    case Stream_Image:
        switch (Parameter)
        {
        case Image_Title:
            Compare = true;
        }
        break;
    case Stream_Other:
        switch (Parameter)
        {
        case Other_Title:
            Compare = true;
        }
        break;
    default:
        break;
    }
    return Compare;
}

//---------------------------------------------------------------------------
static bool Fill_IsDeprecated(stream_t StreamKind, size_t Parameter)
{
    return !MediaInfoLib::Config.Legacy_Get() && MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Info)=="Deprecated";
}

//---------------------------------------------------------------------------
// Each end of line is replaced, then the one at the end is removed
static std::string CarriageReturn_Replace(std::string Value, const std::string& Replacement)
{
    static const char* const EndOfLines[]={"\r\n", "\r", "\n"};
    for (const auto EndOfLine : EndOfLines)
    {
        const size_t EndOfLine_Size=strlen(EndOfLine);
        for (size_t Pos=0; (Pos=Value.find(EndOfLine, Pos))!=string::npos; Pos+=Replacement.size())
            Value.replace(Pos, EndOfLine_Size, Replacement);
    }
    if (Value.size()>=Replacement.size() && !Value.compare(Value.size()-Replacement.size(), Replacement.size(), Replacement))
        Value.resize(Value.size()-Replacement.size());
    return Value;
}

//---------------------------------------------------------------------------
// Text as it is stored: UTF-8, a lone surrogate (e.g. a byte of a file name which is not valid) is kept as 3 bytes
#ifdef WINDOWS
static std::string Text_Stored(const Ztring& Value)
{
    #if defined(UNICODE) || defined (_UNICODE)
        std::string ToReturn;
        if (!Value.empty())
        {
            ToReturn.resize(Variant::UTF8_Size(Value.c_str(), Value.size()));
            Variant::UTF8_Write(Value.c_str(), Value.size(), &ToReturn[0]);
        }
        return ToReturn;
    #else
        return Value;
    #endif
}
#endif //WINDOWS

//---------------------------------------------------------------------------
// Bytes of the character if it is valid as it is (no overlong sequence, no surrogate, no value after U+10FFFF), else 0
static inline size_t UTF8_Char_IsValid(const unsigned char* S, size_t Size)
{
    if (S[0]<0x80)
        return 1;
    if (S[0]<0xC2 || S[0]>0xF4)
        return 0;
    const size_t Char_Size=S[0]<0xE0?2:(S[0]<0xF0?3:4);
    if (Char_Size>Size)
        return 0;
    for (size_t Pos=1; Pos<Char_Size; Pos++)
        if ((S[Pos]&0xC0)!=0x80)
            return 0;
    if ((S[0]==0xE0 && S[1]<0xA0) || (S[0]==0xED && S[1]>=0xA0) || (S[0]==0xF0 && S[1]<0x90) || (S[0]==0xF4 && S[1]>=0x90))
        return 0;
    return Char_Size;
}

//---------------------------------------------------------------------------
// The end of the text (or a zero byte) is in the middle of a UTF-8 character
static bool UTF8_Char_IsCut(const unsigned char* S, size_t Size)
{
    if (!Size || S[0]<0xC2 || S[0]>0xF4)
        return false;
    const size_t Char_Size=S[0]<0xE0?2:(S[0]<0xF0?3:4);
    for (size_t Pos=1; Pos<Char_Size; Pos++)
    {
        if (Pos>=Size || !S[Pos])
            return true;
        if ((S[Pos]&0xC0)!=0x80)
            return false;
    }
    return false;
}

//---------------------------------------------------------------------------
static inline void Text_Append(std::string& Text, int32u Character)
{
    if (Character<0x80)
        Text+=(char)Character;
    else if (Character<0x800)
    {
        Text+=(char)(0xC0|(Character>>6));
        Text+=(char)(0x80|(Character&0x3F));
    }
    else if (Character<0x10000)
    {
        Text+=(char)(0xE0|(Character>>12));
        Text+=(char)(0x80|((Character>>6)&0x3F));
        Text+=(char)(0x80|(Character&0x3F));
    }
    else
    {
        Text+=(char)(0xF0|(Character>>18));
        Text+=(char)(0x80|((Character>>12)&0x3F));
        Text+=(char)(0x80|((Character>>6)&0x3F));
        Text+=(char)(0x80|(Character&0x3F));
    }
}

//---------------------------------------------------------------------------
// Same as Ztring::From_UTF8(): an overlong sequence is the character, a value after U+10FFFF is U+FFFD, else a sequence which is not valid means an empty text
static std::string UTF8_Repair(const unsigned char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size; )
    {
        int32u Character=Value[Pos];
        size_t Char_Size;
        if (Character<0x80)
            Char_Size=1;
        else if ((Character&0xE0)==0xC0)
        {
            Char_Size=2;
            Character&=0x1F;
        }
        else if ((Character&0xF0)==0xE0)
        {
            Char_Size=3;
            Character&=0x0F;
        }
        else if ((Character&0xF8)==0xF0)
        {
            Char_Size=4;
            Character&=0x07;
        }
        else
            return std::string();
        if (Char_Size>Value_Size-Pos)
            return std::string();
        for (size_t i=1; i<Char_Size; i++)
        {
            if ((Value[Pos+i]&0xC0)!=0x80)
                return std::string();
            Character=(Character<<6)|(Value[Pos+i]&0x3F);
        }
        Text_Append(ToReturn, Character>0x10FFFF?0xFFFD:Character);
        Pos+=Char_Size;
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromUTF8 (const char* Value, size_t Value_Size)
{
    if (!Value)
        return std::string();
    if (Value_Size==Unlimited)
        Value_Size=strlen(Value);
    else if (const void* Zero=Value_Size?memchr(Value, '\0', Value_Size):nullptr)
        Value_Size=(const char*)Zero-Value; //Up to the first zero byte, as Ztring does
    for (size_t Pos=0; Pos<Value_Size; )
    {
        const size_t Char_Size=UTF8_Char_IsValid((const unsigned char*)Value+Pos, Value_Size-Pos);
        if (!Char_Size)
            return UTF8_Repair((const unsigned char*)Value, Value_Size); //Rare
        Pos+=Char_Size;
    }
    return std::string(Value, Value_Size);
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromISO_8859_1 (const char* Value, size_t Value_Size)
{
    if (Value_Size==Unlimited)
        Value_Size=strlen(Value);
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size && Value[Pos]; Pos++) //Up to the first zero byte, as Ztring does
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        if (Character<0x80)
            ToReturn+=(char)Character;
        else
        {
            ToReturn+=(char)(0xC0|(Character>>6));
            ToReturn+=(char)(0x80|(Character&0x3F));
        }
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
// Text of a format which does not tell the encoding: UTF-8 if it is valid UTF-8, a text with another encoding and characters which are not
// ASCII is rarely so, else the code page on Windows and ISO-8859-1 on the other platforms
std::string File__Analyze::Text_FromLocal (const char* Value, size_t Value_Size)
{
    size_t Pos=0;
    bool HasMultiByte=false;
    while (Pos<Value_Size && Value[Pos]) //Up to the first zero byte
    {
        const size_t Char_Size=UTF8_Char_IsValid((const unsigned char*)Value+Pos, Value_Size-Pos);
        if (!Char_Size)
            break;
        if (Char_Size>1)
            HasMultiByte=true;
        Pos+=Char_Size;
    }
    if (Pos>=Value_Size || !Value[Pos])
        return std::string(Value, Pos);
    if (HasMultiByte && UTF8_Char_IsCut((const unsigned char*)Value+Pos, Value_Size-Pos))
        return std::string(Value, Pos); //The field was too small for the text (e.g. 30 bytes with ID3v1), without the cut character

    #ifdef WINDOWS
        return Text_Stored(Ztring().From_Local(Value, Value_Size)); //The code page is known only by the system
    #else //WINDOWS
        return Text_FromISO_8859_1(Value, Value_Size); //The most commonly used charset before UTF-8
    #endif //WINDOWS
}

//---------------------------------------------------------------------------
// Text of a format which should have only ASCII: UTF-8 if it is valid UTF-8, else ISO-8859-1 if most of the characters are ASCII (e.g. with a
// copyright sign), else nothing because it is another encoding or not a text
std::string File__Analyze::Text_FromAscii (const char* Value, size_t Value_Size)
{
    std::string ToReturn=Text_FromUTF8(Value, Value_Size);
    if (!ToReturn.empty())
        return ToReturn;
    size_t Size=0, NotAscii=0;
    for (; Size<Value_Size && Value[Size]; Size++) //Up to the first zero byte
    {
        const unsigned char Character=(unsigned char)Value[Size];
        if (Character>=0x80)
            NotAscii++;
        else if (Character<0x20 && Character!='\t' && Character!='\n' && Character!='\r')
            return ToReturn;
    }
    if (NotAscii<(Size+1)/2)
        ToReturn=Text_FromISO_8859_1(Value, Size);
    return ToReturn;
}

//---------------------------------------------------------------------------
static const int16u ISO_8859_2_Table[]=
{
    0x00A0, 0x0104, 0x02D8, 0x0141, 0x00A4, 0x013D, 0x015A, 0x00A7, //A0
    0x00A8, 0x0160, 0x015E, 0x0164, 0x0179, 0x00AD, 0x017D, 0x017B, //A8
    0x00B0, 0x0105, 0x02DB, 0x0142, 0x00B4, 0x013E, 0x015B, 0x02C7, //B0
    0x00B8, 0x0161, 0x015F, 0x0165, 0x017A, 0x02DD, 0x017E, 0x017C, //B8
    0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7, //C0
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E, //C8
    0x0110, 0x0143, 0x0147, 0x00D3, 0x00D4, 0x0150, 0x00D6, 0x00D7, //D0
    0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF, //D8
    0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7, //E0
    0x010D, 0x00E9, 0x0119, 0x00EB, 0x011B, 0x00ED, 0x00EE, 0x010F, //E8
    0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7, //F0
    0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9, //F8
};
std::string File__Analyze::Text_FromISO_8859_2 (const char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size && Value[Pos]; Pos++) //Up to the first zero byte, as Ztring does
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        Text_Append(ToReturn, Character<0xA0?Character:ISO_8859_2_Table[Character-0xA0]);
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromISO_8859_5 (const char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size; Pos++)
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        switch (Character)
        {
            case 0x00 : break;
            case 0xAD : Text_Append(ToReturn, 0x00AD); break;
            case 0xF0 : Text_Append(ToReturn, 0x2116); break;
            case 0xFD : Text_Append(ToReturn, 0x00A7); break;
            default   : Text_Append(ToReturn, (Character<=0xA0?0x0000:0x0360)+Character);
        }
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromISO_8859_9 (const char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size; Pos++)
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        switch (Character)
        {
            case 0x00 : break;
            case 0xD0 : Text_Append(ToReturn, 0x011E); break;
            case 0xDD : Text_Append(ToReturn, 0x0130); break;
            case 0xDE : Text_Append(ToReturn, 0x015E); break;
            case 0xF0 : Text_Append(ToReturn, 0x011F); break;
            case 0xFD : Text_Append(ToReturn, 0x0131); break;
            case 0xFE : Text_Append(ToReturn, 0x015F); break;
            default   : Text_Append(ToReturn, Character);
        }
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
extern const wchar_t ISO_6937_2_Tables[];
static const int16u ISO_6937_2_Table[]= //The character, or the combining diacritical mark for C1 to CF
{
    0x00A0, 0x00A1, 0x00A2, 0x00A3, 0x00A4, 0x00A5, 0x00A6, 0x00A7, //A0
    0x00A8, 0x2018, 0x201C, 0x00AB, 0x2190, 0x2191, 0x2192, 0x2193, //A8
    0x00B0, 0x00B1, 0x00B2, 0x00B3, 0x00D7, 0x00B5, 0x00B6, 0x00B7, //B0
    0x00F7, 0x2019, 0x201D, 0x00BB, 0x00BC, 0x00BD, 0x00BE, 0x00BF, //B8
    0x0000, 0x0300, 0x0301, 0x0302, 0x0303, 0x0304, 0x0306, 0x0307, //C0
    0x0308, 0x0000, 0x030A, 0x0327, 0x0000, 0x030B, 0x0328, 0x030C, //C8
    0x2015, 0x00B9, 0x00AE, 0x00A9, 0x2122, 0x266A, 0x00AC, 0x00A6, //D0
    0x0000, 0x0000, 0x0000, 0x0000, 0x215B, 0x215C, 0x215D, 0x215E, //D8
    0x2126, 0x00C6, 0x0110, 0x00AA, 0x0126, 0x0000, 0x0132, 0x013F, //E0
    0x0141, 0x00D8, 0x0152, 0x00BA, 0x00DE, 0x0166, 0x014A, 0x0149, //E8
    0x0138, 0x00E6, 0x0111, 0x00F0, 0x0127, 0x0131, 0x0133, 0x0140, //F0
    0x0142, 0x00F8, 0x0153, 0x0153, 0x00FE, 0x00FE, 0x014B, 0x00AD, //F8
};
std::string File__Analyze::Text_FromISO_6937_2 (const char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size; Pos++)
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        const int32u Unicode=Character<0xA0?Character:ISO_6937_2_Table[Character-0xA0];
        if (!Unicode)
            continue;
        if (Character>0xC0 && Character<=0xCF)
        {
            //The diacritical mark is before the letter
            Pos++;
            if (Pos>=Value_Size)
                break;
            const unsigned char Letter=(unsigned char)Value[Pos];
            if (Letter>=0x40 && Letter<=0x7F)
                Text_Append(ToReturn, (int32u)ISO_6937_2_Tables[(Character-0xC0)*0x40+(Letter-0x40)]);
            else
            {
                Text_Append(ToReturn, Letter);
                Text_Append(ToReturn, Unicode);
            }
        }
        else
            Text_Append(ToReturn, Unicode);
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
extern const int16u Text_MacRoman[128];
std::string File__Analyze::Text_FromMacRoman (const char* Value, size_t Value_Size)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size);
    for (size_t Pos=0; Pos<Value_Size && Value[Pos]; Pos++) //Up to the first zero byte, as Ztring does
    {
        const unsigned char Character=(unsigned char)Value[Pos];
        Text_Append(ToReturn, Character<0x80?Character:Text_MacRoman[Character-0x80]);
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
static std::string Text_FromUTF16_Decode (const char* Value, size_t Value_Size, bool IsBigEndian)
{
    std::string ToReturn;
    ToReturn.reserve(Value_Size/2);
    Value_Size&=~(size_t)1;
    const unsigned char* Unit=(const unsigned char*)Value;
    #define UTF16_UNIT(_POS) ((int32u)(IsBigEndian?((Unit[_POS]<<8)|Unit[_POS+1]):((Unit[_POS+1]<<8)|Unit[_POS])))
    for (size_t Pos=0; Pos<Value_Size; Pos+=2)
    {
        int32u Character=UTF16_UNIT(Pos);
        if (!Character)
            break; //Up to the first zero character, as Ztring does
        if (Character>=0xD800 && Character<0xE000)
        {
            const int32u Next=Character<0xDC00 && Pos+2<Value_Size?UTF16_UNIT(Pos+2):0;
            if (Next>=0xDC00 && Next<0xE000)
            {
                Character=0x10000+((Character-0xD800)<<10)+(Next-0xDC00);
                Pos+=2;
            }
            else
                Character=0xFFFD; //Surrogate which is not in a pair
        }
        Text_Append(ToReturn, Character);
    }
    #undef UTF16_UNIT
    return ToReturn;
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromUTF16BE (const char* Value, size_t Value_Size)
{
    return Text_FromUTF16_Decode(Value, Value_Size, true);
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromUTF16LE (const char* Value, size_t Value_Size)
{
    return Text_FromUTF16_Decode(Value, Value_Size, false);
}

//---------------------------------------------------------------------------
std::string File__Analyze::Text_FromUTF16 (const char* Value, size_t Value_Size)
{
    if (Value_Size>=2)
    {
        if ((unsigned char)Value[0]==0xFE && (unsigned char)Value[1]==0xFF)
            return Text_FromUTF16BE(Value+2, Value_Size-2);
        if ((unsigned char)Value[0]==0xFF && (unsigned char)Value[1]==0xFE)
            return Text_FromUTF16LE(Value+2, Value_Size-2);
    }
    return Text_FromUTF16LE(Value, Value_Size); //Not sure, default
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Text (stream_t StreamKind, size_t StreamPos, size_t Parameter, const std::string &Value, bool Replace)
{
    // Sanitize
    if (Value.size()>=3 && (unsigned char)Value[0]==0xEF)
    {
        //Check inverted bytes from UTF BOM (U+FFFE)
        if ((unsigned char)Value[1]==0xBF && (unsigned char)Value[2]==0xBE)
        {
            std::wstring Value2;
            Variant(Value).Append(Value2);
            for (size_t i=0; i<Value2.size(); i++)
                Value2[i]=(wchar_t)((Value2[i]<<8 & 0xFFFF) | ((Value2[i]>>8) & 0xFF)); // Swap
            std::string Swapped;
            Variant(Value2).Append(Swapped);
            return Fill_Text(StreamKind, StreamPos, Parameter, Swapped, Replace); // Then the BOMs are removed
        }

        size_t Value_NotBOM_Pos=0;
        while (Value.size()-Value_NotBOM_Pos>=3 // Avoid deep recursivity
         && (unsigned char)Value[Value_NotBOM_Pos  ]==0xEF
         && (unsigned char)Value[Value_NotBOM_Pos+1]==0xBB
         && (unsigned char)Value[Value_NotBOM_Pos+2]==0xBF
            )
            Value_NotBOM_Pos+=3;
        if (Value_NotBOM_Pos)
            return Fill_Text(StreamKind, StreamPos, Parameter, Value.substr(Value_NotBOM_Pos), Replace);
    }

    // Replace bad characters
    const auto BadChar_Size = [&Value](size_t Pos) -> size_t {
        const auto c = (unsigned char)Value[Pos];
        if ((c < 0x20 && c != 0x09 && c != 0x0A && c != 0x0D) || c == 0x7F) // C0 Keep TAB, LF, CR, DEL
            return 1;
        if (c == 0xC2 && Pos + 1 < Value.size() && (unsigned char)Value[Pos + 1] >= 0x80 && (unsigned char)Value[Pos + 1] < 0xA0) // C1
            return 2;
        return 0;
    };
    size_t BadChar_Pos = 0;
    while (BadChar_Pos < Value.size() && !BadChar_Size(BadChar_Pos))
        BadChar_Pos++;
    if (BadChar_Pos < Value.size()) {
        std::string Cleaned(Value, 0, BadChar_Pos);
        while (BadChar_Pos < Value.size()) {
            if (const auto Size = BadChar_Size(BadChar_Pos)) {
                Cleaned += "\xEF\xBF\xBD"; // U+FFFD
                BadChar_Pos += Size;
            }
            else
                Cleaned += Value[BadChar_Pos++];
        }
        return Fill_Text(StreamKind, StreamPos, Parameter, Cleaned, Replace);
    }

    // Ignore useless values
    if (Value == "N/A") {
        return;
    }

    // Analysis of some metadata
    if (StreamKind==Stream_General)
    {
        switch (Fill_General_Kind(Parameter))
        {
            case Fill_General_Description:
                if (Value.size()==38 && Value.rfind("ISAN ", 0)==0)
                    return Fill_Text(Stream_General, StreamPos, General_ISAN, Value.substr(5), Replace);
                break;
            case Fill_General_Date:
            {
                    string Value2(Value);
                    if (DateTime_Adapt(Value2))
                    {
                        if (Value2.empty())
                            return;
                        return Fill_Text(Stream_General, StreamPos, Parameter, Value2, Replace);
                    }
                }
                break;
            case Fill_General_Location:
                {
                string Value2(Value);
                if (Location_Adapt(Value2)) {
                    if (Value2.empty()) {
                        return;
                    }
                    string Target = Retrieve_Value(Stream_General, StreamPos, Parameter).To_UTF8();
                    if (Location_Compare(Target, Value2, Replace)) {
                        return;
                    }
                    return Fill_Text(Stream_General, StreamPos, Parameter, Value2, Replace);
                }
                }
                break;
            default:;
        }
    }

    //MergedStreams
    if (FillAllMergedStreams && Parameter!=(size_t)-1)
    {
        for (size_t i=0; i<=Generic_ServiceProvider; i++) //Last item of generic
            if (Fill_Parameter(StreamKind, (generic)i)==Parameter)
            {
                generic Parameter2=(generic)i;
                FillAllMergedStreams=false;
                string ID=Retrieve_Value(StreamKind, StreamPos, General_ID).To_UTF8(); //TODO: find a better to catch content from same stream
                auto ID_Dash_Pos=ID.find("-");
                if (ID_Dash_Pos!=string::npos)
                    ID.resize(ID_Dash_Pos);
                for (size_t StreamKind2=Stream_Video; StreamKind2<Stream_Max; StreamKind2++)
                    for (size_t StreamPos2=0; StreamPos2<(*Stream)[StreamKind2].size(); StreamPos2++)
                    {
                        string ID2=Retrieve_Value((stream_t)StreamKind2, StreamPos2, General_ID).To_UTF8();
                        auto ID2_Dash_Pos=ID2.find("-");
                        if (ID2_Dash_Pos!=string::npos && ID2.substr(ID2_Dash_Pos)!="-Material")
                            ID2.resize(ID2_Dash_Pos);
                        if (ID2==ID)
                        {
                            size_t Parameter3=Fill_Parameter((stream_t)StreamKind2, Parameter2);
                            if (Parameter3!=(size_t)-1 && (Replace || (StreamKind2==StreamKind && StreamPos2==StreamPos) || Retrieve_IsEmpty((stream_t)StreamKind2, StreamPos2, Parameter3))) //Without replacement, the other streams keep their value (e.g. a stream of another package with the same ID)
                                Fill_Text((stream_t)StreamKind2, StreamPos2, Parameter3, Value, Replace);
                        }
                    }
                FillAllMergedStreams=true;
                return;
            }

        //Parameter without generic equivalent, only this stream is filled
        FillAllMergedStreams=false;
        Fill_Text(StreamKind, StreamPos, Parameter, Value, Replace);
        FillAllMergedStreams=true;
        return;
    }

    //Integrity
    if (StreamKind>Stream_Max || Parameter==(size_t)-1)
        return;

    //Remove deprecated fields
    if (Fill_IsDeprecated(StreamKind, Parameter))
        return;

    // Handling sources
    Fill_Source(StreamKind, StreamPos, Parameter);

    //Format_Profile split (see similar code in MediaInfo_Inform.cpp, dedicated to MIXML)
    #if MEDIAINFO_ADVANCED
        if (Parameter==Fill_Parameter(StreamKind, Generic_Format_Profile) && MediaInfoLib::Config.Format_Profile_Split_Get())
        {
            size_t SeparatorPos=Value.find('@');
            if (SeparatorPos!=string::npos && Value.find(" / ")==string::npos) //TODO: better support of compatibility modes (e.g. "Multiview") and sequences (e.g. different profiles in different files "BCS@L3 / BCS@L2 / BCS@L3")
            {
                std::string Value2(Value);
                std::string Format_Profile_More=Value2.substr(SeparatorPos+1);
                Value2.erase(SeparatorPos);
                if (Format_Profile_More.size()>=2 && Format_Profile_More[0]=='L' && Format_Profile_More[1]>='0' && Format_Profile_More[1]<='9')
                    Format_Profile_More.erase(0, 1);
                size_t SeparatorPos=Format_Profile_More.find('@');
                Fill_Text(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Profile), Value2, Replace);
                if (SeparatorPos!=string::npos)
                {
                    Fill_Text(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Level), Format_Profile_More.substr(0, SeparatorPos), false);
                    Fill_Text(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Tier), Format_Profile_More.substr(SeparatorPos+1), false);
                }
                else
                {
                    Fill_Text(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Level), Format_Profile_More, false);
                }
                return;
            }
        }
    #endif //MEDIAINFO_ADVANCED

    //Handling values with \r\n inside
    if (Value.find_first_of("\r\n")!=string::npos)
    {
        const std::string CarriageReturnReplace=MediaInfoLib::Config.CarriageReturnReplace_Get();
        if (!CarriageReturnReplace.empty())
        {
            Fill_Text(StreamKind, StreamPos, Parameter, CarriageReturn_Replace(Value, CarriageReturnReplace), Replace);
            return;
        }
    }

    //Handle Value before StreamKind
    if (StreamKind==Stream_Max || StreamPos>=(*Stream)[StreamKind].size())
    {
        Fill_Temp_Add(StreamKind, std::to_string(Parameter), Variant::From_Text(Value), Replace);
        return; //No streams
    }

    //Some defaults
    if (Parameter==Fill_Parameter(StreamKind, Generic_Format_Commercial))
        Replace=true;
    if (Parameter==Fill_Parameter(StreamKind, Generic_Format_Commercial_IfAny))
        Replace=true;

    if (!Replace && Value.empty())
        return;
    if (Replace && Value.empty())
    {
        Clear(StreamKind, StreamPos, Parameter);
        if (!IsSub && StreamKind==Stream_General && MediaInfoLib::Config.Legacy_Get())
            switch (Parameter)
            {
                case General_Format_Info:       Clear(Stream_General, 0, General_Codec_Info); break;
                case General_Format_Url:        Clear(Stream_General, 0, General_Codec_Url); break;
                case General_Format_Extensions: Clear(Stream_General, 0, General_Codec_Extensions); break;
                case General_Format_Settings:   Clear(Stream_General, 0, General_Codec_Settings); break;
            }
        return;
    }

    auto StreamKind_MaxParameterPos=MediaInfoLib::Config.Info_Get(StreamKind).size();
    const bool IsMore=Parameter>=StreamKind_MaxParameterPos;
    const Variant& Current=IsMore?(*Stream_More)[StreamKind][StreamPos][Parameter-StreamKind_MaxParameterPos][Info_Text]:(*Stream)[StreamKind][StreamPos][Parameter];
    bool Compare=Fill_IsCompared(StreamKind, Parameter);
    if (Compare)
    {
        std::string Target;
        Current.Append(Target);
        const auto Value_Begin=Value.find_first_not_of("\n\r\v\t ");
        if (Value_Begin==string::npos)
            return;
        const auto Value_End=Value.find_last_not_of("\n\r\v\t ")+1;
        if (Value_Begin || Value_End!=Value.size())
            return Fill_Text(StreamKind, StreamPos, Parameter, Value.substr(Value_Begin, Value_End-Value_Begin), Replace);
        if (!Target.empty() && Target.size() < Value.size() && Value.rfind(Target, 0) != string::npos)
            Replace = true;
        else
            Compare = Target.size() >= Value.size() && !Target.rfind(Value, 0);
    }
    std::string Format_Previous;
    if (Replace && Parameter==Fill_Parameter(StreamKind, Generic_Format))
        Format_Previous=Current.To_UTF8();
    fill_value Value_After(Value);
    Variant& Target_Item=IsMore?(*Stream_More)[StreamKind][StreamPos](Parameter-StreamKind_MaxParameterPos)(Info_Text):(*Stream)[StreamKind][StreamPos](Parameter); //The value is not empty here
    if (Target_Item.empty() || Replace)
        Target_Item=Value_After.Stored(); //First value
    else if (!Compare)
        Value_After.Add_To(Target_Item);
    Status[IsUpdated]=true;

    //Inform_HideEnvironment: a date filled after Stream_Prepare kept the file system ones apart (e.g. read in a MediaInfo XML file) is no longer from the file system, even with the same value
    if (!IsSub && StreamKind==Stream_General && !StreamPos && Parameter>=General_File_Created_Date && Parameter<=General_File_Modified_Date_Local)
        Config->File_Environment_Date_Clear(Parameter-General_File_Created_Date);

    Fill_After(StreamKind, StreamPos, Parameter, Value_After, Replace, Format_Previous);
}

//---------------------------------------------------------------------------
// Number stored without its text if nothing needs this text
void File__Analyze::Fill_Number (stream_t StreamKind, size_t StreamPos, size_t Parameter, const Variant& Number, bool Replace)
{
    //Cases where the text of the value is handled, or where the value is kept for later
    if ((Number.Type()!=Variant::Type_Int && Number.Type()!=Variant::Type_Decimal && Number.Type()!=Variant::Type_Fraction)
     || (Number.Memory() && Number.Type()!=Variant::Type_Fraction) //Out of the value itself: an integer of 19 digits or more is a text when it is read from a text
     || FillAllMergedStreams
     || StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size()
     || Parameter>=MediaInfoLib::Config.Info_Get(StreamKind).size()
     || (StreamKind==Stream_General && Fill_General_Kind(Parameter)!=Fill_General_None)
     || Fill_IsCompared(StreamKind, Parameter)
     || Parameter==Fill_Parameter(StreamKind, Generic_Format)
     || Parameter==Fill_Parameter(StreamKind, Generic_Format_Profile)
     || Parameter==Fill_Parameter(StreamKind, Generic_Format_Commercial)
     || Parameter==Fill_Parameter(StreamKind, Generic_Format_Commercial_IfAny))
    {
        //A fraction is not converted to a text while the stream is not created
        if (Number.Type()==Variant::Type_Fraction && !FillAllMergedStreams && Parameter!=(size_t)-1 && StreamKind<=Stream_Max && (StreamKind==Stream_Max || StreamPos>=(*Stream)[StreamKind].size()))
        {
            if (!Fill_IsDeprecated(StreamKind, Parameter))
                Fill_Temp_Add(StreamKind, std::to_string(Parameter), Number, Replace);
            return;
        }
        std::string Text;
        Number.Append(Text);
        return Fill_Text(StreamKind, StreamPos, Parameter, Text, Replace);
    }

    if (Fill_IsDeprecated(StreamKind, Parameter))
        return;
    Fill_Source(StreamKind, StreamPos, Parameter);

    fill_value Value(Number);
    Variant& Target_Item=(*Stream)[StreamKind][StreamPos](Parameter);
    if (Target_Item.empty() || Replace)
        Target_Item=Number; //First value
    else
        Value.Add_To(Target_Item);
    Status[IsUpdated]=true;

    Fill_After(StreamKind, StreamPos, Parameter, Value, Replace, string());
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Temp_Add (stream_t StreamKind, const std::string& Parameter, const Variant& Value, bool Replace)
{
    size_t StreamKindS=(size_t)StreamKind;
    if (StreamKind>=0 && StreamKind!=Stream_Max)
    {
        //Stream kind is found, moving content
        for (size_t Pos=0; Pos<Fill_Temp[Stream_Max].size(); Pos++)
            Fill_Temp[StreamKind].push_back(Fill_Temp[Stream_Max][Pos]);
        Fill_Temp[Stream_Max].clear();
    }
    else
    {
        //Stream kind is not found, checking if it was found previously
        for (StreamKindS=(size_t)Stream_General+1; StreamKindS<(size_t)Stream_Max; StreamKindS++)
            if (!Fill_Temp[StreamKindS].empty())
                break;
    }

    if (Replace)
    {
        for (size_t Pos=0; Pos<Fill_Temp[StreamKindS].size(); Pos++)
            if (Fill_Temp[StreamKindS][Pos].Parameter==Parameter)
            {
                Fill_Temp[StreamKindS][Pos].Value=Value;
                return;
            }
    }
    fill_temp_item NewList;
    NewList.Parameter=Parameter;
    NewList.Value=Value;
    Fill_Temp[StreamKindS].push_back(NewList);
}

//---------------------------------------------------------------------------
const Variant* File__Analyze::Fill_Temp_Find (stream_t StreamKind, const std::string& Parameter)
{
    for (size_t Pos=0; Pos<Fill_Temp[StreamKind].size(); Pos++)
        if (Fill_Temp[StreamKind][Pos].Parameter==Parameter)
            return &Fill_Temp[StreamKind][Pos].Value;
    return nullptr;
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Value (stream_t StreamKind, size_t StreamPos, size_t Parameter, const Variant& Value, bool Replace)
{
    if (Value.IsNumber())
    {
        if (StreamKind!=Stream_General && Parameter==Fill_Parameter(StreamKind, Generic_FrameRate)) //FrameRate_Num and FrameRate_Den are only in the stream
            FrameRate_NumDen_Fill(StreamKind, StreamPos, Value.To_float64(), Replace, Value.Type()!=Variant::Type_Decimal); //A stored decimal number may be e.g. 24000/1001 after rounding
        return Fill_Number(StreamKind, StreamPos, Parameter, Value, Replace);
    }
    std::string Text;
    Value.Append(Text);
    Fill_Text(StreamKind, StreamPos, Parameter, Text, Replace);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Value (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Variant& Value, bool Replace)
{
    if (Value.IsNumber())
        return Fill_Number(StreamKind, StreamPos, Parameter, Value, Replace);
    std::string Text;
    Value.Append(Text);
    Fill_Text(StreamKind, StreamPos, Parameter, Text, Replace);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Same (stream_t StreamKind, size_t StreamPos, size_t Parameter, fill_value& Value, bool Replace)
{
    if (Value.Number)
        Fill_Number(StreamKind, StreamPos, Parameter, *Value.Number, Replace);
    else
        Fill_Text(StreamKind, StreamPos, Parameter, Value(), Replace);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Source (stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    const char* SourceValue[StreamSource_Max] =
    {
        "Container",
        "Stream",
        "ContainerExtra",
    };
    assert(sizeof(SourceValue)==StreamSource_Max*sizeof(const char*));
    if (StreamKind==Stream_Video && StreamSource>=0 && StreamSource<StreamSource_Max)
    {
        auto ShowSource_Offset=ShowSource_IsInList((video)Parameter);
        if (ShowSource_Offset && Retrieve_IsEmpty(Stream_Video, StreamPos, Parameter+ShowSource_Offset))
            Fill(Stream_Video, StreamPos, Parameter+ShowSource_Offset, SourceValue[StreamSource]);
    }
}

//---------------------------------------------------------------------------
// Handling of a value after its storage
void File__Analyze::Fill_After (stream_t StreamKind, size_t StreamPos, size_t Parameter, fill_value& Value, bool Replace, const std::string& Format_Previous)
{
    //Deprecated
    if (Parameter==Fill_Parameter(StreamKind, Generic_BitDepth))
        Fill_Number(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Resolution), Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_BitDepth)), true);
    if (StreamKind==Stream_Video && Parameter==Video_ChromaSubsampling)
        Fill(Stream_Video, StreamPos, Video_Colorimetry, Value(), Replace);

    switch (StreamKind)
    {
        case Stream_Video:
                            switch (Parameter)
                            {
                                case Video_Width:   if (StreamSource==IsStream) Fill_Same(Stream_Video, StreamPos, Video_Sampled_Width, Value); break;
                                case Video_Height:  if (StreamSource==IsStream) Fill_Same(Stream_Video, StreamPos, Video_Sampled_Height, Value); break;
                                case Video_DisplayAspectRatio:  DisplayAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width, Video_Height, Video_PixelAspectRatio, Video_DisplayAspectRatio); break;
                                case Video_Active_DisplayAspectRatio:  DisplayAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Active_Width, Video_Active_Height, Video_PixelAspectRatio, Video_Active_DisplayAspectRatio); break;
                                case Video_PixelAspectRatio:    PixelAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width, Video_Height, Video_PixelAspectRatio, Video_DisplayAspectRatio);   break;
                                case Video_DisplayAspectRatio_CleanAperture:  DisplayAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width_CleanAperture, Video_Height_CleanAperture, Video_PixelAspectRatio_CleanAperture, Video_DisplayAspectRatio_CleanAperture); break;
                                case Video_PixelAspectRatio_CleanAperture:    PixelAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width_CleanAperture, Video_Height_CleanAperture, Video_PixelAspectRatio_CleanAperture, Video_DisplayAspectRatio_CleanAperture);   break;
                                case Video_DisplayAspectRatio_Original:  DisplayAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width_Original, Video_Height_Original, Video_PixelAspectRatio_Original, Video_DisplayAspectRatio_Original); break;
                                case Video_PixelAspectRatio_Original:    PixelAspectRatio_Fill(Value, Stream_Video, StreamPos, Video_Width_Original, Video_Height_Original, Video_PixelAspectRatio_Original, Video_DisplayAspectRatio_Original);   break;
                            }
                            break;
        case Stream_Audio:
                            switch (Parameter)
                            {
                                case Audio_SamplesPerFrame:
                                case Audio_SamplingRate:
                                    if (Retrieve_IsEmpty(Stream_Audio, StreamPos, Audio_FrameRate))
                                    {
                                        // Using the lowest valid ones (e.g. AAC doubles sampling rate but the legacy sampling rate is the real frame)
                                        const Variant SamplesPerFrame=Values_Lowest(Retrieve_Value(Stream_Audio, StreamPos, Audio_SamplesPerFrame));
                                        const Variant SamplingRate=Values_Lowest(Retrieve_Value(Stream_Audio, StreamPos, Audio_SamplingRate));
                                        if (!SamplesPerFrame.empty() && !SamplingRate.empty() && SamplesPerFrame.To_float64()!=SamplingRate.To_float64())
                                            Fill(Stream_Audio, StreamPos, Audio_FrameRate, SamplingRate/SamplesPerFrame);
                                    }
                            }
                            break;
        case Stream_Text:
                            switch (Parameter)
                            {
                                case Text_DisplayAspectRatio:  DisplayAspectRatio_Fill(Value, Stream_Text, StreamPos, Text_Width, Text_Height, -1, Text_DisplayAspectRatio); break;
                                case Text_DisplayAspectRatio_Original:  DisplayAspectRatio_Fill(Value, Stream_Text, StreamPos, -1, -1, -1, Text_DisplayAspectRatio_Original); break;
                            }
                            break;
        case Stream_Image:
                            switch (Parameter)
                            {
                                case Image_DisplayAspectRatio:  DisplayAspectRatio_Fill(Value, Stream_Image, StreamPos, Image_Width, Image_Height, Image_PixelAspectRatio, Image_DisplayAspectRatio); break;
                                case Image_Active_DisplayAspectRatio:  DisplayAspectRatio_Fill(Value, Stream_Image, StreamPos, Image_Active_Width, Image_Active_Height, Image_PixelAspectRatio, Image_Active_DisplayAspectRatio); break;
                                case Image_PixelAspectRatio:    PixelAspectRatio_Fill(Value, Stream_Image, StreamPos, Image_Width, Image_Height, Image_PixelAspectRatio, Image_DisplayAspectRatio);   break;
                                case Image_DisplayAspectRatio_Original:  DisplayAspectRatio_Fill(Value, Stream_Image, StreamPos, Image_Width_Original, Image_Height_Original, Image_PixelAspectRatio_Original, Image_DisplayAspectRatio_Original); break;
                                case Image_PixelAspectRatio_Original:    PixelAspectRatio_Fill(Value, Stream_Image, StreamPos, Image_Width_Original, Image_Height_Original, Image_PixelAspectRatio_Original, Image_DisplayAspectRatio_Original);   break;
                            }
                            break;
        default:
                            // TODO;
                            break;
    }

    //Commercial name
    if (Parameter==Fill_Parameter(StreamKind, Generic_Format))
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Commercial), Value());
    if (Parameter==Fill_Parameter(StreamKind, Generic_Format_Commercial_IfAny))
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Commercial), Value(), true);

    if (Parameter==Fill_Parameter(StreamKind, Generic_TimeCode_FirstFrame) && Value().size()>=11)
    {
        const char C=Value()[8];
        switch (C)
        {
            case ':':
            case ';':
                Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_TimeCode_DropFrame), C==';'?"Yes":"No", Unlimited, true, Replace);
                break;
        }
    }

    if (!IsSub)
    {
        //General Format
        if (Parameter==Fill_Parameter(StreamKind, Generic_Format) && Retrieve_IsEmpty(Stream_General, 0, General_Format) && !Value().empty() && Count_Get(Stream_Video)+Count_Get(Stream_Audio)+Count_Get(Stream_Text)+Count_Get(Stream_Other)+Count_Get(Stream_Image)==1)
            Fill(Stream_General, 0, General_Format, Value()); //If not already filled, we are filling with the stream format

        //ID
        if (Parameter==General_ID)
            Fill_Same(StreamKind, StreamPos, General_ID_String, Value, Replace);

        //Format
        if (Parameter==Fill_Parameter(StreamKind, Generic_Format))
        {
            const auto Fill_FromFormat=[&](generic Generic, infoformat_t InfoFormat) {
                const size_t Parameter_FromFormat=Fill_Parameter(StreamKind, Generic);
                const Variant Current=Retrieve_Value(StreamKind, StreamPos, Parameter_FromFormat);
                const string FromFormat=MediaInfoLib::Config.Format_Get(Retrieve_Value(StreamKind, StreamPos, Parameter).To_UTF8(), InfoFormat);
                if (Current.empty() || (Replace && !FromFormat.empty()) || Current==MediaInfoLib::Config.Format_Get(Format_Previous, InfoFormat)) // Last test: value of the replaced format, removed if the new format has none
                    Fill(StreamKind, StreamPos, Parameter_FromFormat, FromFormat, true);
            };
            Fill_FromFormat(Generic_Format_Info, InfoFormat_Info);
            Fill_FromFormat(Generic_Format_Url, InfoFormat_Url);
            if (StreamKind!=Stream_Menu)
            {
                Fill_FromFormat(Generic_InternetMediaType, InfoFormat_InternetMediaType);
                Fill_FromFormat(Generic_Compression_Mode, InfoFormat_Compression_Mode);
            }
            if (StreamKind==Stream_General)
            {
                Fill(Stream_General, 0, General_Format_Extensions, MediaInfoLib::Config.Format_Get(Text_FromUTF8(Value()), InfoFormat_Extensions), true);
                Fill(Stream_General, 0, General_Format_String, Value(), true);
                Fill(Stream_General, 0, General_Codec, Value(), true);
                Fill(Stream_General, 0, General_Codec_String, Value(), true);
            }
        }
        if (MediaInfoLib::Config.Legacy_Get())
        {
        if (StreamKind==Stream_General && Parameter==General_Format_Info)
            (*Stream)[Stream_General][0].Set(General_Codec_Info, Variant::From_Text(Value()));
        if (StreamKind==Stream_General && Parameter==General_Format_Url)
            (*Stream)[Stream_General][0].Set(General_Codec_Url, Variant::From_Text(Value()));
        if (StreamKind==Stream_General && Parameter==General_Format_Extensions)
            (*Stream)[Stream_General][0].Set(General_Codec_Extensions, Variant::From_Text(Value()));
        if (StreamKind==Stream_General && Parameter==General_Format_Settings)
            (*Stream)[Stream_General][0].Set(General_Codec_Settings, Variant::From_Text(Value()));

        //Codec
        if (Parameter==Fill_Parameter(StreamKind, Generic_Codec))
        {
            const string C1=MediaInfoLib::Config.Codec_Get(Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec)).To_UTF8(), InfoCodec_Name, (stream_t)StreamKind);
            if (C1.empty())
                Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec_String), Value(), true);
            else
            {
                Variant D=Retrieve_Value(StreamKind, StreamPos, "Codec/Family");
                Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec_String), C1, true);
                Fill(StreamKind, StreamPos, "Codec/Family", MediaInfoLib::Config.Codec_Get(Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec)).To_UTF8(), InfoCodec_KindofCodec, StreamKind), true);
                string B=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec)).To_UTF8();
                string C=MediaInfoLib::Config.Codec_Get(B, InfoCodec_KindofCodec, StreamKind);
                Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec_Info)  , MediaInfoLib::Config.Codec_Get(Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec)).To_UTF8(), InfoCodec_Description, StreamKind), true);
                Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec_Url)   , MediaInfoLib::Config.Codec_Get(Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Codec)).To_UTF8(), InfoCodec_Url,         StreamKind), true);
            }
        }
        }

        //CodecID_Description
        if (Parameter==Fill_Parameter(StreamKind, Generic_CodecID_Info) && Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID_Description))==Value())
            Clear(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID_Description));

        //BitRate from BitRate_Nominal
        if ((Parameter==Fill_Parameter(StreamKind, Generic_BitRate)
          || Parameter==Fill_Parameter(StreamKind, Generic_BitRate_Nominal))
        #if MEDIAINFO_ADVANCED
         && Config->File_MergeBitRateInfo_Get()
        #endif //MEDIAINFO_ADVANCED
         )
        {
            float32 BitRate=Retrieve_Value(StreamKind, StreamPos, "BitRate");
            float32 BitRate_Nominal=Retrieve_Value(StreamKind, StreamPos, "BitRate_Nominal");
            const float64 StreamSize=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_StreamSize)).To_float64();
            const float64 StreamSize_FromBitRate=BitRate*Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Duration)).To_float64()/8000;
            const float64 Tolerance=(StreamSize_FromBitRate>StreamSize*0.995 && StreamSize_FromBitRate<StreamSize*1.005)?0.005:0.05; //If the bit rate corresponds to the stream size, it is not an estimation and only the rounding differences are ignored
            if (BitRate_Nominal>BitRate*(1-Tolerance) && BitRate_Nominal<BitRate*(1+Tolerance))
            {
                const Variant Temp=Retrieve_Value(StreamKind, StreamPos, "BitRate_Nominal");
                Clear(StreamKind, StreamPos, "BitRate_Nominal");
                Fill_Number(StreamKind, StreamPos, "BitRate", Temp, true);
            }
        }

        //BitRate from BitRate_Maximum
        if ((Parameter==Fill_Parameter(StreamKind, Generic_BitRate)
          || Parameter==Fill_Parameter(StreamKind, Generic_BitRate_Maximum))
        #if MEDIAINFO_ADVANCED
         && Config->File_MergeBitRateInfo_Get()
        #endif //MEDIAINFO_ADVANCED
        )
        {
            float32 BitRate=Retrieve_Value(StreamKind, StreamPos, "BitRate");
            float32 BitRate_Maximum=Retrieve_Value(StreamKind, StreamPos, "BitRate_Maximum");
            if (BitRate>BitRate_Maximum*0.99 && BitRate<BitRate_Maximum*1.01)
            {
                const Variant Temp=Retrieve_Value(StreamKind, StreamPos, "BitRate_Maximum");
                Clear(StreamKind, StreamPos, "BitRate_Maximum");
                Fill_Number(StreamKind, StreamPos, "BitRate", Temp, true);
            }
        }

        //File size
        if (StreamKind==Stream_General && Parameter==General_FileSize)
        {
            int64u File_Size_Save=File_Size;
            File_Size=Value.To_int64u();
            for (size_t Kind=Stream_Video; Kind<Stream_Menu; Kind++)
                for (size_t Pos=0; Pos<Count_Get((stream_t)Kind); Pos++)
                    FileSize_FileSize123((stream_t)Kind, Pos, Fill_Parameter((stream_t)Kind, Generic_StreamSize));
            File_Size=File_Size_Save;
        }

        //Delay/Video
        if (StreamKind==Stream_Video && StreamPos==0 && Parameter==Video_Delay)
        {
            for (size_t Pos=0; Pos<Count_Get(Stream_Audio); Pos++)
                if (!Retrieve_IsEmpty(Stream_Audio, Pos, Audio_Delay))
                {
                    Fill(Stream_Audio, Pos, Audio_Video_Delay, Retrieve_Value(Stream_Audio, Pos, Audio_Delay).To_int64s()-Value.To_int64s(), 10, true);
                    if (Retrieve_Value(Stream_Audio, Pos, Audio_Video_Delay).To_int64u()==0)
                        for (size_t Param_Pos=Audio_Video_Delay+1; Param_Pos<=Audio_Video_Delay+4; Param_Pos++)
                            (*Stream)[Stream_Audio][Pos].Clear(Param_Pos);
                }
            for (size_t Pos=0; Pos<Count_Get(Stream_Text); Pos++)
                if (!Retrieve_IsEmpty(Stream_Text, Pos, Text_Delay))
                {
                    Fill(Stream_Text, Pos, Text_Video_Delay, Retrieve_Value(Stream_Text, Pos, Text_Delay).To_int64s()-Value.To_int64s(), 10, true);
                    if (Retrieve_Value(Stream_Text, Pos, Text_Video_Delay).To_int64u()==0)
                        for (size_t Param_Pos=Text_Video_Delay+1; Param_Pos<=Text_Video_Delay+4; Param_Pos++)
                            (*Stream)[Stream_Text][Pos].Clear(Param_Pos);
                }
        }
        if (StreamKind==Stream_Audio && Parameter==Audio_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Audio, StreamPos, Audio_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            if (Replace)
                Clear(Stream_Audio, StreamPos, Audio_Video_Delay);
            const auto AudioDelay=Values_Split(Retrieve_Value(Stream_Audio, StreamPos, Audio_Delay));
            const auto VideoDelay=Values_Split(Retrieve_Value(Stream_Video, 0, Video_Delay));
            if (!AudioDelay.empty() && !VideoDelay.empty() && AudioDelay.size() <= VideoDelay.size())
            {
                Fill(Stream_Audio, StreamPos, Audio_Video_Delay, AudioDelay.back().To_int64s()-VideoDelay.back().To_int64s(), 10);
                if (VideoDelay.size()==1 && Retrieve_Value(Stream_Audio, StreamPos, Audio_Video_Delay).To_int64u()==0)
                    for (size_t Pos=Audio_Video_Delay+1; Pos<=Audio_Video_Delay+4; Pos++)
                        (*Stream)[Stream_Audio][StreamPos].Clear(Pos);
            }
        }
        if (StreamKind==Stream_Text && Parameter==Text_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Text, StreamPos, Text_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            size_t StreamID_Int=(size_t)Variant(Text_SubString(Retrieve_Value(Stream_Text, StreamPos, "MuxingMode_MoreInfo").To_UTF8(), "Muxed in Video #", string())).To_int64u();
            if (StreamID_Int)
                StreamID_Int--;
            Fill(Stream_Text, StreamPos, Text_Video_Delay, Value.To_int64s()-Retrieve_Value(Stream_Video, StreamID_Int, Video_Delay).To_int64s(), 10, true);
            if (Retrieve_Value(Stream_Text, StreamPos, Text_Video_Delay).To_int64u()==0)
                for (size_t Pos=Text_Video_Delay+1; Pos<=Text_Video_Delay+4; Pos++)
                    (*Stream)[Stream_Text][StreamPos].Clear(Pos);
        }
        if (StreamKind==Stream_Other && Parameter==Other_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Other, StreamPos, Other_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            if (Replace)
                Clear(Stream_Other, StreamPos, Other_Video_Delay);
            const auto OtherDelay=Values_Split(Retrieve_Value(Stream_Other, StreamPos, Other_Delay));
            const auto VideoDelay=Values_Split(Retrieve_Value(Stream_Video, 0, Video_Delay));
            if (!OtherDelay.empty() && !VideoDelay.empty() && OtherDelay.size() <= VideoDelay.size())
            {
                Fill(Stream_Other, StreamPos, Other_Video_Delay, OtherDelay.back().To_int64s()-VideoDelay.back().To_int64s(), 10);
                if (VideoDelay.size()==1 && Retrieve_Value(Stream_Other, StreamPos, Other_Video_Delay).To_int64u()==0)
                    for (size_t Pos=Other_Video_Delay+1; Pos<=Other_Video_Delay+4; Pos++)
                        (*Stream)[Stream_Other][StreamPos].Clear(Pos);
            }
        }

        //Delay/Video0
        if (StreamKind==Stream_Video && StreamPos==0 && Parameter==Video_Delay)
        {
            for (size_t Pos=0; Pos<Count_Get(Stream_Audio); Pos++)
                if (!Retrieve_IsEmpty(Stream_Audio, Pos, Audio_Delay))
                {
                    Fill(Stream_Audio, Pos, Audio_Video0_Delay, Retrieve_Value(Stream_Audio, Pos, Audio_Delay).To_int64s()-Value.To_int64s(), 10, true);
                    if (Retrieve_Value(Stream_Audio, Pos, Audio_Video0_Delay).To_int64u()==0)
                        for (size_t Param_Pos=Audio_Video0_Delay+1; Param_Pos<=Audio_Video0_Delay+4; Param_Pos++)
                            (*Stream)[Stream_Audio][Pos].Clear(Param_Pos);
                }
            for (size_t Pos=0; Pos<Count_Get(Stream_Text); Pos++)
                if (!Retrieve_IsEmpty(Stream_Text, Pos, Text_Delay))
                {
                    Fill(Stream_Text, Pos, Text_Video0_Delay, Retrieve_Value(Stream_Text, Pos, Text_Delay).To_int64s()-Value.To_int64s(), 10, true);
                    if (Retrieve_Value(Stream_Text, Pos, Text_Video0_Delay).To_int64u()==0)
                        for (size_t Param_Pos=Text_Video0_Delay+1; Param_Pos<=Text_Video0_Delay+4; Param_Pos++)
                            (*Stream)[Stream_Text][Pos].Clear(Param_Pos);
                }
        }
        if (StreamKind==Stream_Audio && Parameter==Audio_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Audio, StreamPos, Audio_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            if (Replace)
                Clear(Stream_Audio, StreamPos, Audio_Video0_Delay);
            const auto AudioDelay=Values_Split(Retrieve_Value(Stream_Audio, StreamPos, Audio_Delay));
            const auto VideoDelay=Values_Split(Retrieve_Value(Stream_Video, 0, Video_Delay));
            if (!AudioDelay.empty() && !VideoDelay.empty() && AudioDelay.size() <= VideoDelay.size())
            {
                Fill(Stream_Audio, StreamPos, Audio_Video0_Delay, AudioDelay.back().To_int64s() - VideoDelay.back().To_int64s(), 10);
                if (VideoDelay.size()==1 && Retrieve_Value(Stream_Audio, StreamPos, Audio_Video0_Delay).To_int64u()==0)
                    for (size_t Pos=Audio_Video0_Delay+1; Pos<=Audio_Video0_Delay+4; Pos++)
                        (*Stream)[Stream_Audio][StreamPos].Clear(Pos);
            }
        }
        if (StreamKind==Stream_Text && Parameter==Text_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Text, StreamPos, Text_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            size_t StreamID_Int=(size_t)Variant(Text_SubString(Retrieve_Value(Stream_Text, StreamPos, "MuxingMode_MoreInfo").To_UTF8(), "Muxed in Video #", string())).To_int64u();
            if (StreamID_Int)
                StreamID_Int--;
            Fill(Stream_Text, StreamPos, Text_Video0_Delay, Value.To_int64s()-Retrieve_Value(Stream_Video, StreamID_Int, Video_Delay).To_int64s(), 10, true);
            if (Retrieve_Value(Stream_Text, StreamPos, Text_Video0_Delay).To_int64u()==0)
                for (size_t Pos=Text_Video0_Delay+1; Pos<=Text_Video0_Delay+4; Pos++)
                    (*Stream)[Stream_Text][StreamPos].Clear(Pos);
        }
        if (StreamKind==Stream_Other && Parameter==Text_Delay && Count_Get(Stream_Video) && !Retrieve_IsEmpty(Stream_Other, StreamPos, Text_Delay) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Delay))
        {
            size_t StreamID_Int=(size_t)Variant(Text_SubString(Retrieve_Value(Stream_Other, StreamPos, "MuxingMode_MoreInfo").To_UTF8(), "Muxed in Video #", string())).To_int64u();
            if (StreamID_Int)
                StreamID_Int--;
            Fill(Stream_Other, StreamPos, Text_Video0_Delay, Value.To_int64s()-Retrieve_Value(Stream_Video, StreamID_Int, Video_Delay).To_int64s(), 10, true);
            if (Retrieve_Value(Stream_Other, StreamPos, Text_Video0_Delay).To_int64u()==0)
                for (size_t Pos=Text_Video0_Delay+1; Pos<=Text_Video0_Delay+4; Pos++)
                    (*Stream)[Stream_Other][StreamPos].Clear(Pos);
        }

        //Language
        //-Find 2-digit language
        if (Parameter==Fill_Parameter(StreamKind, Generic_Language))
        {
            //Removing old strings
            Clear(StreamKind, StreamPos, Parameter+1); //String
            Clear(StreamKind, StreamPos, Parameter+2); //String1
            Clear(StreamKind, StreamPos, Parameter+3); //String2
            Clear(StreamKind, StreamPos, Parameter+4); //String3
            Clear(StreamKind, StreamPos, Parameter+5); //String4

            vector<vector<string> > Languages;
            string Languages_Raw=(*Stream)[StreamKind][StreamPos][Parameter].To_UTF8();
            Languages_Raw.erase(remove(Languages_Raw.begin(), Languages_Raw.end(), '"'), Languages_Raw.end()); //Never in a language
            for (const auto& Item : Text_Split(Languages_Raw))
                Languages.push_back(Text_Split(Item, '-'));

            //Canonizing
            for (size_t Pos=0; Pos<Languages.size(); Pos++)
            {
                string Language_Orig;

                //Removing undefined languages
                if (Languages[Pos].size()>=1)
                {
                    Language_Orig=Languages[Pos][0];
                    Languages[Pos][0]=Text_LowerCase(Languages[Pos][0]);
                    if ((Text_Length(Languages[Pos][0])==3 && (Languages[Pos][0]=="mis"
                                                      || Languages[Pos][0]=="und"
                                                      || Languages[Pos][0]=="???"
                                                      || Languages[Pos][0]=="   "))
                     || (Languages[Pos][0].size()==2 && Languages[Pos][0]=="  "))
                        Languages[Pos].clear();
                }

                //Finding ISO-639-1 from ISO-639-2 or translated name
                if (Languages[Pos].size()>=1)
                {
                    if (Text_Length(Languages[Pos][0])==3 && !MediaInfoLib::Config.Iso639_1_Get(Languages[Pos][0]).empty())
                        Languages[Pos][0]=MediaInfoLib::Config.Iso639_1_Get(Languages[Pos][0]);
                    if (Text_Length(Languages[Pos][0])>3 && !MediaInfoLib::Config.Iso639_Find(Languages[Pos][0]).empty())
                        Languages[Pos][0]=MediaInfoLib::Config.Iso639_Find(Languages[Pos][0]);
                    if (Text_Length(Languages[Pos][0])>3)
                        Languages[Pos][0]=Language_Orig; //We failed to detect language, using the original version
                }
            }

            string Languages_Text;
            for (size_t Pos=0; Pos<Languages.size(); Pos++)
            {
                if (Pos)
                    Languages_Text+=" / ";
                Languages_Text+=Text_Join(Languages[Pos], "-");
            }
            if (Languages_Text!=Value() && Languages_Text!=Retrieve_Value(StreamKind, StreamPos, Parameter).To_UTF8())
                Fill(StreamKind, StreamPos, Parameter, Languages_Text, true);
            else
            {
                vector<string> Language1;
                vector<string> Language2;
                vector<string> Language3;
                vector<string> Language4;

                for (size_t Pos=0; Pos<Languages.size(); Pos++)
                {
                    if (Languages[Pos].size()>=1)
                    {
                        string Language_Translated;
                        if (Languages[Pos].size()==2)
                            Language_Translated=MediaInfoLib::Config.Language_Get("Language_"+Text_Join(Languages[Pos], "-")); //Testing in case the langauge file has the complex form
                        if (Language_Translated.find("Language_")==0)
                            Language_Translated.clear(); //No translation found
                        if (Language_Translated.empty())
                        {
                            const auto Language=Text_Join(Languages[Pos], "-");
                            for (const auto C : Language)
                                if (((unsigned char)C>=0x80 || !isalnum((unsigned char)C)) && C!='-')
                                {
                                    Language_Translated=Language;
                                    break;
                                }
                        }
                        if (Language_Translated.empty())
                        {
                        Language_Translated=MediaInfoLib::Config.Language_Get("Language_"+Languages[Pos][0]);
                        if (Language_Translated.find("Language_")==0)
                            Language_Translated=Languages[Pos][0]; //No translation found
                        if (Languages[Pos].size()>=2)
                        {
                            if (Languages[Pos].size()==2)
                            {
                                Language_Translated+=" (";
                                if (Languages[Pos][1].size()==2 && Languages[Pos][1][0]>='a' && Languages[Pos][1][0]<='z' && Languages[Pos][1][1]>='a' && Languages[Pos][1][1]<='z')
                                    Language_Translated+=Text_UpperCase(Languages[Pos][1]); //Fix some files with countries in lowercase
                                else
                                    Language_Translated+=Languages[Pos][1];
                                Language_Translated+=")";
                            }
                            else
                                for (size_t Pos2=1; Pos2<Languages[Pos].size(); Pos2++)
                                {
                                    Language_Translated+='-'; //As the original string
                                    Language_Translated+=Languages[Pos][Pos2];
                                }
                        }
                        }
                        Language1.push_back(Language_Translated);
                        if (Languages[Pos][0].size()==2)
                        {
                            Language2.push_back(Languages[Pos][0]);
                            Language4.push_back(Text_Join(Languages[Pos], "-"));
                        }
                        else
                        {
                            Language2.push_back(string());
                            Language4.push_back(string());
                        }
                        if (Text_Length(Languages[Pos][0])==3)
                            Language3.push_back(Languages[Pos][0]);
                        else if (!MediaInfoLib::Config.Iso639_2_Get(Languages[Pos][0]).empty())
                            Language3.push_back(MediaInfoLib::Config.Iso639_2_Get(Languages[Pos][0]));
                        else
                            Language3.push_back(string());
                    }
                    else
                    {
                        Language1.push_back(string());
                        Language2.push_back(string());
                        Language3.push_back(string());
                        Language4.push_back(string());
                    }
                }

                Fill(StreamKind, StreamPos, Parameter+2, Text_Join(Language1)); //String1
                Fill(StreamKind, StreamPos, Parameter+3, Text_Join(Language2)); //String2
                Fill(StreamKind, StreamPos, Parameter+4, Text_Join(Language3)); //String3
                Fill(StreamKind, StreamPos, Parameter+5, Text_Join(Language4)); //String4
                Fill(StreamKind, StreamPos, Parameter+1, Retrieve_Value(StreamKind, StreamPos, Parameter+2)); //String
            }
        }

        //ServiceName / ServiceProvider
        if (Parameter==Fill_Parameter(StreamKind, Generic_ServiceName)
         || Parameter==Fill_Parameter(StreamKind, Generic_ServiceProvider))
        {
            string Temp=Retrieve_Value(StreamKind, StreamPos, Parameter).To_UTF8();
            const size_t Colon=Temp.find(':');
            if (Temp.find(" - ")==string::npos && (Colon==2 || Colon==3))
            {
                Temp.erase(0, Colon+1);
                (*Stream)[StreamKind][StreamPos].Set(Parameter, Variant::From_Text(Temp));
            }
        }

        //FrameRate Nominal
        if (StreamKind==Stream_Video && (Parameter==Video_FrameRate || Parameter==Video_FrameRate_Nominal))
        {
            float32 FrameRate=Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate);
            float32 FrameRate_Nominal=Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Nominal);
            if (FrameRate_Nominal>FrameRate*0.9995 && FrameRate_Nominal<FrameRate*1.0005)
            {
                const Variant Temp=Retrieve_Value(StreamKind, StreamPos, Video_FrameRate_Nominal);
                Clear(StreamKind, StreamPos, Video_FrameRate_Nominal);
                if (Parameter==Video_FrameRate)
                    Fill_Number(StreamKind, StreamPos, Parameter, Temp, true);
            }
        }

        //Well known framerate values
        if (StreamKind==Stream_Video && (Parameter==Video_FrameRate || Parameter==Video_FrameRate_Nominal || Parameter==Video_FrameRate_Original)
         && Retrieve_IsEmpty(Stream_Video, StreamPos, Video_FrameRate_Original_Num)) // Ignoring when there is a num/den with discrepency between container and raw stream
        {
            Video_FrameRate_Rounding(Stream_Video, StreamPos, Parameter);
            if (Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Nominal).Text_IsSame(Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate)))
                Clear(Stream_Video, StreamPos, Video_FrameRate_Nominal);
            if (Parameter!=Video_FrameRate_Original && Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Original).Text_IsSame(Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate)))
                Clear(Stream_Video, StreamPos, Video_FrameRate_Original);
        }

        //Bits/(Pixel*Frame)
        if (StreamKind==Stream_Video && (Parameter==Video_BitRate || Parameter==Video_BitRate_Nominal || Parameter==Video_Width || Parameter==Video_Height || Parameter==Video_FrameRate))
        {
            Variant BitRate=Retrieve_Value(Stream_Video, StreamPos, Video_BitRate);
            if (!BitRate.To_float64())
                BitRate=Retrieve_Value(Stream_Video, StreamPos, Video_BitRate_Nominal);
            if (BitRate.To_float64())
                Fill(Stream_Video, StreamPos, Video_Bits__Pixel_Frame_, (BitRate/(Retrieve_Value(Stream_Video, StreamPos, Video_Width)*Retrieve_Value(Stream_Video, StreamPos, Video_Height)*Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate))).Rounded(3), true);
        }

        //Well known bitrate values
        if (StreamKind==Stream_Video && (Parameter==Video_BitRate || Parameter==Video_BitRate_Nominal))
            Video_BitRate_Rounding(StreamPos, (video)Parameter);
        if (StreamKind==Stream_Audio && (Parameter==Audio_BitRate || Parameter==Audio_BitRate_Nominal))
            Audio_BitRate_Rounding(StreamPos, (audio)Parameter);
    }
}

//---------------------------------------------------------------------------
// Numerator and denominator of a frame rate; returns the exact frame rate if the float is the one of x/1.001, else nothing
Variant File__Analyze::FrameRate_NumDen_Fill (stream_t StreamKind, size_t StreamPos, float64 Value, bool Replace, bool IsExact)
{
    Variant ToReturn;
    size_t FrameRate_Num=Fill_Parameter(StreamKind, Generic_FrameRate_Num);
    size_t FrameRate_Den=Fill_Parameter(StreamKind, Generic_FrameRate_Den);

    Clear(StreamKind, StreamPos, FrameRate_Num);
    Clear(StreamKind, StreamPos, FrameRate_Den);

    if (Value && Value>=-2147483648.0 && Value<=2147483647.0) // Else not a frame rate (e.g. NaN), and out of the range of the conversions below
    {
        const auto Value_Rounded=float64_int64s(Value); // If 0, the value is close to 0 and both 1.001 detections would match it
        if (Value_Rounded
         && Value_Rounded - Value*1.001000 > -0.000002
         && Value_Rounded - Value*1.001000 < +0.000002) // Detection of precise 1.001 (e.g. 24000/1001) taking into account precision of 64-bit float
        {
            Fill(StreamKind, StreamPos, FrameRate_Num, Value*1001,  0, Replace);
            Fill(StreamKind, StreamPos, FrameRate_Den,       1001, 10, Replace);
            ToReturn=Variant::Fraction(Value_Rounded*1000, 1001);
        }
        else if (IsExact
              && Value_Rounded
              && Value_Rounded - Value*1.001001 > -0.000002
              && Value_Rounded - Value*1.001001 < +0.000002) // Detection of rounded 1.001 (e.g. 23976/1000) taking into account precision of 64-bit float
        {
            Fill(StreamKind, StreamPos, FrameRate_Num,  Value*1000,  0, Replace);
            Fill(StreamKind, StreamPos, FrameRate_Den,        1000, 10, Replace);
        }
        if (!(Value - (int)Value)) // Detection of integer values
        {
            Fill(StreamKind, StreamPos, FrameRate_Num, (int)Value, 10, Replace);
            Fill(StreamKind, StreamPos, FrameRate_Den,          1, 10, Replace);
        }
    }

    return ToReturn;
}

//---------------------------------------------------------------------------
// Ratio of 2 small integers with this value, e.g. 16/9 for 1.7777778 (precision of a float32), empty if there is none
static Variant AspectRatio_FromFloat(float64 Value, int8u AfterComma)
{
    if (!(Value>=0.01 && Value<=100))
        return Variant();
    for (int32u Den=1; Den<=128; Den++)
    {
        const float64 Num=std::floor(Value*Den+0.5);
        if (Num && std::fabs(Num-Value*Den)<=Num*0.0000002)
            return Variant::Fraction((int64s)Num, Den, AfterComma);
    }
    return Variant();
}
void File__Analyze::Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, float64 Value, int8u AfterComma, bool Replace)
{
    if ((StreamKind==Stream_Video && (Parameter==Video_PixelAspectRatio || Parameter==Video_DisplayAspectRatio))
     || (StreamKind==Stream_Image && (Parameter==Image_PixelAspectRatio || Parameter==Image_DisplayAspectRatio)))
    {
        const Variant Exact=AspectRatio_FromFloat(Value, AfterComma);
        if (!Exact.empty())
            return Fill_Number(StreamKind, StreamPos, Parameter, Exact, Replace);
    }
    if (Parameter==Fill_Parameter(StreamKind, Generic_FrameRate))
    {
        const Variant Exact=FrameRate_NumDen_Fill(StreamKind, StreamPos, Value, Replace);
        if (!Exact.empty())
            return Fill_Number(StreamKind, StreamPos, Parameter, Variant::Fraction(Exact.Num(), Exact.Den(), AfterComma), Replace);
    }

    const Variant Number(Value, AfterComma);
    if (Number.Type()==Variant::Type_Int || Number.Type()==Variant::Type_Decimal)
        Fill_Number(StreamKind, StreamPos, Parameter, Number, Replace);
    else
    {
        std::string Text;
        Number.Append(Text);
        Fill_Text(StreamKind, StreamPos, Parameter, Text, Replace);
    }
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Dup(stream_t StreamKind, size_t StreamPos, const char* Parameter, const Variant& Value, bool Replace)
{
    if (!Value.Text_IsSame(Retrieve_Value(StreamKind, StreamPos, Parameter)))
        Fill(StreamKind, StreamPos, Parameter, Value, Replace);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Measure(stream_t StreamKind, size_t StreamPos, const char* Parameter, const std::string& Value, const char* Measure, bool Replace)
{
    string Parameter_String(Parameter);
    Parameter_String+="/String";
    Fill(StreamKind, StreamPos, Parameter, Value, Replace);
    Fill_SetOptions(StreamKind, StreamPos, Parameter, "N NFY");
    Fill(StreamKind, StreamPos, Parameter_String.c_str(), MediaInfoLib::Config.Language_Get(Value, string(Measure)), Replace);
    Fill_SetOptions(StreamKind, StreamPos, Parameter_String.c_str(), "Y NFN");
}

//---------------------------------------------------------------------------
// Line of an extra parameter with a value
static Variant Stream_More_Line(const char* Name, Variant Value, const string& Name_Text)
{
    Variant Line;
    Line.resize(max(max(Info_Name, Info_Text),max(Info_Options,Info_Name_Text))+1);
    Line(Info_Name)=Variant(Name);
    Line(Info_Text)=std::move(Value);
    Line(Info_Options)=Variant("Y NT");
    Line(Info_Name_Text)=Variant(Name_Text);
    return Line;
}

//---------------------------------------------------------------------------
// The name of an extra parameter begins with this prefix, which is the whole name or is followed by a space
static bool Stream_More_Name_HasPrefix(const Variant& Name, const char* Prefix, size_t Prefix_Size)
{
    size_t Name_Size;
    const char* Name_Bytes=Name.Data(Name_Size);
    return Name_Size>=Prefix_Size && (!Prefix_Size || !memcmp(Name_Bytes, Prefix, Prefix_Size)) && (Name_Size==Prefix_Size || Name_Bytes[Prefix_Size]==' ');
}

//---------------------------------------------------------------------------
static bool Stream_More_Name_IsEqual(const Variant& Name, const char* ToCompare, size_t ToCompare_Size)
{
    size_t Name_Size;
    const char* Name_Bytes=Name.Data(Name_Size);
    return Name_Size==ToCompare_Size && (!Name_Size || !memcmp(Name_Bytes, ToCompare, Name_Size));
}

//---------------------------------------------------------------------------
// Text as it is stored, in UTF-8: no conversion if there are only ASCII characters, else the text is in Buffer (ISO-8859-1 if it is not valid UTF-8)
static const char* Stored_Text(const char* Text, string& Buffer)
{
    const char* Char=Text;
    while (*Char && !(*Char&0x80))
        Char++;
    if (!*Char)
        return Text;
    const size_t Text_Size=(Char-Text)+strlen(Char);
    Buffer=File__Analyze::Text_FromUTF8(Text, Text_Size);
    if (Buffer.empty())
        Buffer=File__Analyze::Text_FromISO_8859_1(Text, Text_Size);
    return Buffer.c_str();
}
static std::string Stored_Name(const char* Name)
{
    std::string Buffer;
    return Stored_Text(Name, Buffer);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Text (stream_t StreamKind, size_t StreamPos, const char* Parameter, const std::string &Value, bool Replace)
{
    //Integrity
    if (StreamKind>Stream_Max || Parameter==NULL || Parameter[0]=='\0')
        return;

    //Handling values with \r\n inside
    if (Value.find_first_of("\r\n")!=string::npos)
    {
        const std::string CarriageReturnReplace=MediaInfoLib::Config.CarriageReturnReplace_Get();
        if (!CarriageReturnReplace.empty())
        {
            Fill_Text(StreamKind, StreamPos, Parameter, CarriageReturn_Replace(Value, CarriageReturnReplace), Replace);
            return;
        }
    }

    // Ignore useless values
    if (Value == "N/A") {
        return;
    }

    //Handle Value before StreamKind
    if (StreamKind==Stream_Max || StreamPos>=(*Stream)[StreamKind].size())
    {
        Fill_Temp_Add(StreamKind, Stored_Name(Parameter), Variant::From_Text(Value), Replace);
        return; //No streams
    }

    //Handling of well known parameters
    const size_t Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Pos!=Error)
    {
        Fill_Text(StreamKind, StreamPos, Pos, Value, Replace);
        return;
    }

    //Handling of unknown parameters
    fill_value Value_More(Value);
    Fill_More(StreamKind, StreamPos, Parameter, Value_More, Replace);
}

//---------------------------------------------------------------------------
// Number stored without its text if nothing needs this text
void File__Analyze::Fill_Number (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Variant& Number, bool Replace)
{
    //Cases where the value is kept for later, or where it is stored as a text
    if ((Number.Type()!=Variant::Type_Int && Number.Type()!=Variant::Type_Decimal && Number.Type()!=Variant::Type_Fraction)
     || (Number.Memory() && Number.Type()!=Variant::Type_Fraction) //Out of the value itself: an integer of 19 digits or more is a text when it is read from a text
     || Parameter==NULL
     || Parameter[0]=='\0'
     || StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size())
    {
        //A fraction is not converted to a text while the stream is not created
        if (Number.Type()==Variant::Type_Fraction && Parameter && Parameter[0] && StreamKind<=Stream_Max && (StreamKind==Stream_Max || StreamPos>=(*Stream)[StreamKind].size()))
        {
            Fill_Temp_Add(StreamKind, Stored_Name(Parameter), Number, Replace);
            return;
        }
        std::string Text;
        Number.Append(Text);
        return Fill_Text(StreamKind, StreamPos, Parameter, Text, Replace);
    }

    const size_t Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Pos!=Error)
        return Fill_Number(StreamKind, StreamPos, Pos, Number, Replace);

    fill_value Value(Number);
    Fill_More(StreamKind, StreamPos, Parameter, Value, Replace);
}

//---------------------------------------------------------------------------
// Value of an extra parameter
void File__Analyze::Fill_More (stream_t StreamKind, size_t StreamPos, const char* Parameter, fill_value& Value, bool Replace)
{
    if (StreamKind==Stream_Other && !strcmp(Parameter, "Codec"))
        return; // "Codec" does not exist in "Other"

    string Name_Buffer;
    const char* Name=Stored_Text(Parameter, Name_Buffer);
    const size_t Target=Stream_More_Find(StreamKind, StreamPos, Name);
    if (Value.empty())
    {
        if (Replace && Target!=(size_t)-1)
            Stream_More_Erase(StreamKind, StreamPos, Target); //Empty value --> remove the line
    }
    else if (Target==(size_t)-1)
    {
        // After the last line of the same group ("A B" for "A B C") if there is one, else at the end
        const char* Space=strrchr(Name, ' ');
        const auto Group=Space?Stream_More_Index_Find(StreamKind, StreamPos, Name, Space-Name):nullptr;
        const size_t Pos=Group?(size_t)Group->Last+1:(*Stream_More)[StreamKind][StreamPos].size();
        Stream_More_Insert(StreamKind, StreamPos, Pos, Stream_More_Line(Name, Value.Stored(), MediaInfoLib::Config.Language_Get(Name)));
        if (Group)
            return;
    }
    else
    {
        Variant& Item=(*Stream_More)[StreamKind][StreamPos](Target)(Info_Text);
        if (Item.empty() || Replace)
            Item=Value.Stored();
        else
            Value.Add_To(Item);
    }
    Fill(StreamKind, StreamPos, (size_t)General_Count, Count_Get(StreamKind, StreamPos), 10, true);
}

//---------------------------------------------------------------------------
void File__Analyze::Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const std::vector<std::string> &Value, const std::vector<std::string> &Id, bool Replace)
{
    //Test if not empty
    size_t Value_Size=Value.size();
    size_t i=0;
    for (; i<Value_Size; i++)
        if (!Value[i].empty())
            break;
    if (i==Value_Size)
        return;

    if (Value.size()!=Id.size())
    {
        Fill(StreamKind, StreamPos, Parameter, Text_Join(Value), Replace);
        return;
    }

    std::vector<std::string> List;
    for (size_t i=0; i<Value.size(); i++)
        if (!Value[i].empty()) // Only if there is a content
            List.push_back(Id[i].empty()?Value[i]:(Value[i]+" ("+Id[i]+')'));
    Fill(StreamKind, StreamPos, Parameter, Text_Join(List), Replace);
}

//---------------------------------------------------------------------------
// Same as Get(StreamKind, StreamPos, Name).empty() but using the index for unknown parameters
bool File__Analyze::Stream_More_IsEmpty(stream_t StreamKind, size_t StreamPos, const char* Name)
{
    if (MediaInfoLib::Config.Info_Find(StreamKind, Name)!=Error)
        return Retrieve_IsEmpty(StreamKind, StreamPos, Name);
    auto& Stream_More_Item=(*Stream_More)[StreamKind][StreamPos];
    const auto Target=Stream_More_Find(StreamKind, StreamPos, Name);
    return Target==(size_t)-1 || Stream_More_Item[Target][Info_Text].empty();
}

//---------------------------------------------------------------------------
File__Analyze::stream_more_index& File__Analyze::Stream_More_Index_Get(stream_t StreamKind, size_t StreamPos)
{
    auto& Indexes=Stream_More_Index[StreamKind];
    if (StreamPos>=Indexes.size())
        Indexes.resize(StreamPos+1);
    return Indexes[StreamPos];
}

//---------------------------------------------------------------------------
// Hash of a name, which is also computed for its beginnings when all its characters are handled in their order (FNV-1a)
static const int32u Stream_More_Hash_Init=0x811C9DC5;
static inline int32u Stream_More_Hash(int32u Hash, char Character)
{
    return (Hash^(int8u)Character)*0x01000193;
}

//---------------------------------------------------------------------------
// Item with this name, NULL if there is none (Slot is then its place in the hash table)
// IsCoherent becomes false if the list was perhaps modified without the index
File__Analyze::stream_more_index::name* File__Analyze::stream_more_index::Find(const Variant& List, const char* Name, size_t Name_Size, int32u Hash, size_t& Slot, bool& IsCoherent)
{
    if (Table.empty())
        return nullptr;
    const size_t Mask=Table.size()-1;
    for (Slot=Hash&Mask; Table[Slot]; Slot=(Slot+1)&Mask)
    {
        name& Item=Names[Table[Slot]-1];
        if (Item.Hash!=Hash || Item.Size!=Name_Size || Item.Last<0)
            continue;
        if (Stream_More_Name_HasPrefix(List[Item.Last][Info_Name], Name, Name_Size))
            return &Item;
        IsCoherent=false;
    }
    return nullptr;
}

//---------------------------------------------------------------------------
// Place for one more name in the hash table, at least half of it is empty
void File__Analyze::stream_more_index::Grow()
{
    if ((Names.size()+1)*2<=Table.size())
        return;

    Names.erase(std::remove_if(Names.begin(), Names.end(), [](const name& Item) {return Item.Last<0;}), Names.end());
    size_t Table_Size=32;
    while (Table_Size<(Names.size()+1)*2)
        Table_Size*=2;
    Table.assign(Table_Size, 0);
    for (size_t Pos=0; Pos<Names.size(); Pos++)
    {
        size_t Slot=Names[Pos].Hash&(Table_Size-1);
        while (Table[Slot])
            Slot=(Slot+1)&(Table_Size-1);
        Table[Slot]=(int32u)(Pos+1);
    }
}

//---------------------------------------------------------------------------
// The name of the line at Pos and the beginnings of this name are added
void File__Analyze::stream_more_index::Add(const Variant& List, size_t Pos)
{
    const Variant& Line=List[Pos];
    size_t Name_Size;
    const char* Name=Line[Info_Name].Data(Name_Size);
    int32u Hash=Stream_More_Hash_Init;
    for (size_t i=0;; i++)
    {
        const bool IsWhole=i==Name_Size;
        if (IsWhole || Name[i]==' ')
        {
            Grow();
            size_t Slot=0;
            bool IsCoherent=true;
            name* Item=Find(List, Name, i, Hash, Slot, IsCoherent);
            if (!Item)
            {
                Names.push_back({Hash, (int32u)i, -1, -1});
                Table[Slot]=(int32u)Names.size();
                Item=&Names.back();
            }
            if (IsWhole && Line.size() && (Item->First<0 || Item->First>(int32s)Pos))
                Item->First=(int32s)Pos; // First one is kept
            if (Item->Last<(int32s)Pos)
                Item->Last=(int32s)Pos;
            if (IsWhole)
                return;
        }
        Hash=Stream_More_Hash(Hash, Name[i]);
    }
}

//---------------------------------------------------------------------------
// The line at Pos will be erased, false if it is not coherent with the index
bool File__Analyze::stream_more_index::Remove(const Variant& List, size_t Pos)
{
    size_t Name_Size;
    const char* Name=List[Pos][Info_Name].Data(Name_Size);
    int32u Hash=Stream_More_Hash_Init;
    for (size_t i=0;; i++)
    {
        const bool IsWhole=i==Name_Size;
        if (IsWhole || Name[i]==' ')
        {
            size_t Slot=0;
            bool IsCoherent=true;
            name* Item=Find(List, Name, i, Hash, Slot, IsCoherent);
            if (!Item || !IsCoherent)
                return false;
            if (Item->First==(int32s)Pos)
            {
                // Next line with the same name becomes the first one
                Item->First=-1;
                for (int32s Next=(int32s)Pos+1; Next<=Item->Last && Item->First<0; Next++)
                    if (List[Next].size() && Stream_More_Name_IsEqual(List[Next][Info_Name], Name, i))
                        Item->First=Next;
            }
            if (Item->Last==(int32s)Pos)
            {
                do
                    Item->Last--;
                while (Item->Last>=0 && !Stream_More_Name_HasPrefix(List[Item->Last][Info_Name], Name, i));
            }
            if (IsWhole)
                break;
        }
        Hash=Stream_More_Hash(Hash, Name[i]);
    }
    for (auto& Item : Names)
    {
        Item.First-=Item.First>(int32s)Pos;
        Item.Last-=Item.Last>(int32s)Pos;
    }
    return true;
}

//---------------------------------------------------------------------------
// Positions for this name or this beginning of names, NULL if there is none; the index is rebuilt if the list changed outside of Fill()
const File__Analyze::stream_more_index::name* File__Analyze::Stream_More_Index_Find(stream_t StreamKind, size_t StreamPos, const char* Name, size_t Name_Size)
{
    const Variant& List=(*Stream_More)[StreamKind][StreamPos];
    const size_t List_Size=List.size();
    if (!List_Size)
        return nullptr;
    int32u Hash=Stream_More_Hash_Init;
    for (size_t i=0; i<Name_Size; i++)
        Hash=Stream_More_Hash(Hash, Name[i]);
    auto& Index=Stream_More_Index_Get(StreamKind, StreamPos);
    for (;;)
    {
        const bool IsRebuilt=Index.Data!=&List[0] || Index.Size!=List_Size;
        if (IsRebuilt)
        {
            Index.Data=&List[0];
            Index.Size=List_Size;
            Index.Names.clear();
            Index.Table.clear();
            for (size_t Pos=0; Pos<List_Size; Pos++)
                Index.Add(List, Pos);
        }

        size_t Slot=0;
        bool IsCoherent=true;
        const auto Item=Index.Find(List, Name, Name_Size, Hash, Slot, IsCoherent);
        if (IsRebuilt || (IsCoherent && (!Item || Item->First<0 || Stream_More_Name_IsEqual(List[Item->First][Info_Name], Name, Name_Size))))
            return Item;

        // Not coherent, list was modified elsewhere
        Index.Size=(size_t)-1;
    }
}

//---------------------------------------------------------------------------
// Position of the first line with this name
size_t File__Analyze::Stream_More_Find(stream_t StreamKind, size_t StreamPos, const char* Name)
{
    const auto Item=Stream_More_Index_Find(StreamKind, StreamPos, Name, strlen(Name));
    return !Item || Item->First<0?(size_t)-1:(size_t)Item->First;
}

//---------------------------------------------------------------------------
// Line inserted at Pos, the index is rebuilt later if it was not coherent with the list before the insertion
void File__Analyze::Stream_More_Insert(stream_t StreamKind, size_t StreamPos, size_t Pos, Variant&& Line)
{
    Variant& List=(*Stream_More)[StreamKind][StreamPos];
    auto& Index=Stream_More_Index_Get(StreamKind, StreamPos);
    const size_t List_Size=List.size();
    const bool IsCoherent=Index.Size==List_Size && (!List_Size || Index.Data==&List[0]);
    if (Pos<List_Size)
        List.insert(Pos, std::move(Line));
    else
        List.push_back(std::move(Line));
    if (!IsCoherent)
    {
        Index.Size=(size_t)-1;
        return;
    }
    if (Pos<List_Size)
        for (auto& Item : Index.Names)
        {
            Item.First+=Item.First>=(int32s)Pos;
            Item.Last+=Item.Last>=(int32s)Pos;
        }
    Index.Add(List, Pos);
    Index.Data=&List[0];
    Index.Size++;
}

//---------------------------------------------------------------------------
// Line erased at Pos, the index is rebuilt later if it was not coherent with the list before the erasure
void File__Analyze::Stream_More_Erase(stream_t StreamKind, size_t StreamPos, size_t Pos)
{
    Variant& List=(*Stream_More)[StreamKind][StreamPos];
    auto& Index=Stream_More_Index_Get(StreamKind, StreamPos);
    const bool IsCoherent=Index.Size==List.size() && Index.Data==&List[0] && Index.Remove(List, Pos);
    List.erase(Pos);
    if (!IsCoherent)
    {
        Index.Size=(size_t)-1;
        return;
    }
    Index.Data=List.size()?&List[0]:nullptr;
    Index.Size--;
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_SetOptions(stream_t StreamKind, size_t StreamPos, const char* Parameter, const char* Options)
{
    //Integrity
    if (StreamKind>Stream_Max || Parameter==NULL || Parameter[0]=='\0')
        return;

    //Handle Value before StreamKind
    if (StreamKind>=0 && (StreamKind==Stream_Max || StreamPos>=(*Stream)[StreamKind].size()))
    {
        Fill_Temp_Options[StreamKind][Parameter]=Options;
        return; //No streams
    }

    //Handling of well known parameters
    size_t Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Pos!=Error)
    {
        //We can not change that
        return;
    }

    auto& Stream_More_Item=(*Stream_More)[StreamKind][StreamPos];
    string Name_Buffer, Options_Buffer;
    const char* Name=Stored_Text(Parameter, Name_Buffer);
    const auto Target=Stream_More_Find(StreamKind, StreamPos, Name);
    if (Target!=(size_t)-1)
        Stream_More_Item(Target)(Info_Options)=Variant(Stored_Text(Options, Options_Buffer));
    else
    {
        Variant Line;
        Line(Info_Options)=Variant(Stored_Text(Options, Options_Buffer));
        Line(Info_Name)=Variant(Name);
        Stream_More_Insert(StreamKind, StreamPos, Stream_More_Item.size(), std::move(Line));
    }
}

//---------------------------------------------------------------------------
// Personal rating, e.g. "4 stars (196/255, MusicBee)" whatever the format (ID3v2 POPM, Vorbis comment, XMP, Exif)
void File__Analyze::Fill_Rating(stream_t StreamKind, size_t StreamPos, float64 Stars, const std::string& Value, int16u Scale, const std::string& Source)
{
    if (Stars<=0 || Value.empty() || !Scale)
        return;

    //Display
    Stars=float64_int64s(Stars*2)/2.0; //Half stars at most
    const auto Stars_String=To_Text(Stars, Stars==(int64s)Stars?0:1);
    auto Details=Value+'/'+To_Text(Scale);
    if (!Source.empty())
        Details+=", "+Source;
    const auto Display=MediaInfoLib::Config.Language_Get(Stars_String, std::string(" star"))+" ("+Details+')';
    if (Retrieve_Value(StreamKind, StreamPos, "Rating").To_UTF8().find(Display)!=string::npos)
        return; //Same rating in another metadata block of the file
    Fill(StreamKind, StreamPos, "Rating", Display);

    //Values
    Fill(StreamKind, StreamPos, "Rating/5Stars", Stars_String);
    Fill(StreamKind, StreamPos, "Rating/Numerator", Value);
    Fill(StreamKind, StreamPos, "Rating/Denominator", Scale);
    if (!Source.empty())
        Fill(StreamKind, StreamPos, "Rating/Source", Source);
    Fill_SetOptions(StreamKind, StreamPos, "Rating/5Stars", "N NFY");
    Fill_SetOptions(StreamKind, StreamPos, "Rating/Numerator", "N NFY");
    Fill_SetOptions(StreamKind, StreamPos, "Rating/Denominator", "N NIY");
    if (!Source.empty())
        Fill_SetOptions(StreamKind, StreamPos, "Rating/Source", "N NTY");
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Fill_SetConformance(stream_t StreamKind, size_t StreamPos, const char* Parameter, const string& Data, bool Replace)
{
    //Integrity
    if (StreamKind>=Stream_Max || Parameter==NULL || Parameter[0]=='\0' || (Data.empty() && !Replace))
        return;

    //Field filled before its stream exists
    if (StreamPos>=(*Stream)[StreamKind].size())
    {
        auto& Item=Fill_Temp_Conformance[StreamKind][Parameter];
        if (Replace || Item.empty())
            Item=Data;
        else
        {
            Item+='\x1D';
            Item+=Data;
        }
        return;
    }

    //Structured data is in a column after the public ones, one item per message of the field
    auto& Stream_More_Item=(*Stream_More)[StreamKind][StreamPos];
    string Name_Buffer;
    const auto Target=Stream_More_Find(StreamKind, StreamPos, Stored_Text(Parameter, Name_Buffer));
    if (Target==(size_t)-1)
        return;
    Variant& Line=Stream_More_Item(Target);
    if (Line.size()<=Info_Max)
    {
        if (Data.empty())
            return;
        Line.resize(Info_Max+1);
    }
    Variant& Item=Line(Info_Max);
    if (Replace || Item.empty())
        Item=Variant(Text_FromUTF8(Data));
    else
    {
        string Text=Item.To_UTF8();
        Text+='\x1D';
        Text+=Text_FromUTF8(Data);
        Item=Variant(Text);
    }
}

//---------------------------------------------------------------------------
string File__Analyze::Retrieve_Conformance(stream_t StreamKind, size_t StreamPos, const char* Parameter)
{
    //Integrity
    if (StreamKind>=Stream_Max || StreamPos>=(*Stream)[StreamKind].size() || Parameter==NULL)
        return {};

    const auto& Stream_More_Item=(*Stream_More)[StreamKind][StreamPos];
    string Name_Buffer;
    const auto Target=Stream_More_Find(StreamKind, StreamPos, Stored_Text(Parameter, Name_Buffer));
    if (Target==(size_t)-1 || Stream_More_Item[Target].size()<=Info_Max)
        return {};
    return Stream_More_Item[Target][Info_Max].To_UTF8();
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
Variant File__Analyze::Retrieve (stream_t StreamKind, size_t StreamPos, size_t Parameter, info_t KindOfInfo)
{
    if (KindOfInfo==Info_Text)
        return Retrieve_Value(StreamKind, StreamPos, Parameter);
    if (StreamKind>=Stream_Max || StreamPos>=(*Stream)[StreamKind].size())
        return Variant();
    const size_t Parameter_Max=MediaInfoLib::Config.Info_Get(StreamKind).size();
    if (Parameter<Parameter_Max)
        return Variant(MediaInfoLib::Config.Info_Get(StreamKind, Parameter, KindOfInfo));
    Parameter-=Parameter_Max;
    const auto& Lines=(*Stream_More)[StreamKind][StreamPos];
    if (Parameter>=Lines.size() || (size_t)KindOfInfo>=Lines[Parameter].size())
        return Variant();
    return Lines[Parameter][KindOfInfo];
}

//---------------------------------------------------------------------------
Variant File__Analyze::Retrieve (stream_t StreamKind, size_t StreamPos, const char* Parameter, info_t KindOfInfo)
{
    if (KindOfInfo==Info_Text)
        return Retrieve_Value(StreamKind, StreamPos, Parameter);
    if (StreamKind>=Stream_Max || Parameter==NULL || Parameter[0]=='\0')
        return Variant();
    return Variant(MediaInfoLib::Config.Info_Get(StreamKind, Parameter, KindOfInfo));
}

//---------------------------------------------------------------------------
// Value as it is stored (a number is not converted to a text), by copy: a Fill() may move the stored one
const Variant* File__Analyze::Retrieve_Find (stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size())
        return nullptr;
    const size_t Parameter_Max=MediaInfoLib::Config.Info_Get(StreamKind).size();
    if (Parameter>=Parameter_Max)
    {
        Parameter-=Parameter_Max;
        if (Parameter>=(*Stream_More)[StreamKind][StreamPos].size())
            return nullptr;
        return &(*Stream_More)[StreamKind][StreamPos][Parameter][Info_Text];
    }
    return &(*Stream)[StreamKind][StreamPos][Parameter];
}

//---------------------------------------------------------------------------
const Variant* File__Analyze::Retrieve_Find (stream_t StreamKind, size_t StreamPos, const char* Parameter)
{
    if (StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size())
        return nullptr;
    size_t Parameter_Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Parameter_Pos==Error)
    {
        string Name_Buffer;
        Parameter_Pos=Stream_More_Find(StreamKind, StreamPos, Stored_Text(Parameter, Name_Buffer));
        if (Parameter_Pos==Error)
            return nullptr;
        return &(*Stream_More)[StreamKind][StreamPos][Parameter_Pos][Info_Text];
    }
    return &(*Stream)[StreamKind][StreamPos][Parameter_Pos];
}

//---------------------------------------------------------------------------
Variant File__Analyze::Retrieve_Value (stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    //Value filled before the stream is created
    if (StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size()
     || Parameter>=MediaInfoLib::Config.Info_Get(StreamKind).size()+(*Stream_More)[StreamKind][StreamPos].size())
    {
        if ((size_t)StreamKind<sizeof(Fill_Temp)/sizeof(*Fill_Temp))
        {
            if (const Variant* Value=Fill_Temp_Find(StreamKind, std::to_string(Parameter)))
                return *Value;
        }
        return Variant();
    }

    const Variant* Item=Retrieve_Find(StreamKind, StreamPos, Parameter);
    return Item?*Item:Variant();
}

//---------------------------------------------------------------------------
Variant File__Analyze::Retrieve_Value (stream_t StreamKind, size_t StreamPos, const char* Parameter)
{
    if (StreamKind>=Stream_Max
     || Parameter==NULL
     || Parameter[0]=='\0')
        return Variant();

    //Value filled before the stream is created
    if (StreamPos==(*Stream)[StreamKind].size() && !Fill_Temp[StreamKind].empty() && MediaInfoLib::Config.Info_Find(StreamKind, Parameter)==Error)
    {
        if (const Variant* Value=Fill_Temp_Find(StreamKind, Stored_Name(Parameter)))
            return *Value;
        return Variant();
    }

    const Variant* Item=Retrieve_Find(StreamKind, StreamPos, Parameter);
    return Item?*Item:Variant();
}

//---------------------------------------------------------------------------
// Presence of a value, without a copy of it (for a standard parameter, it is not even read)
bool File__Analyze::Retrieve_IsEmpty (stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (StreamKind>=Stream_Max || StreamPos>=(*Stream)[StreamKind].size())
        return Retrieve_Value(StreamKind, StreamPos, Parameter).empty(); //It may be filled before the stream is created
    if (Parameter<MediaInfoLib::Config.Info_Get(StreamKind).size())
        return !(*Stream)[StreamKind][StreamPos].Has(Parameter);
    const Variant* Item=Retrieve_Find(StreamKind, StreamPos, Parameter);
    return !Item || Item->empty();
}

//---------------------------------------------------------------------------
bool File__Analyze::Retrieve_IsEmpty (stream_t StreamKind, size_t StreamPos, const char* Parameter)
{
    if (StreamKind>=Stream_Max || StreamPos>=(*Stream)[StreamKind].size())
        return Retrieve_Value(StreamKind, StreamPos, Parameter).empty(); //It may be filled before the stream is created
    if (Parameter==NULL
     || Parameter[0]=='\0')
        return true;
    const size_t Parameter_Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Parameter_Pos!=Error)
        return !(*Stream)[StreamKind][StreamPos].Has(Parameter_Pos);
    const Variant* Item=Retrieve_Find(StreamKind, StreamPos, Parameter);
    return !Item || Item->empty();
}

//---------------------------------------------------------------------------
void File__Analyze::Clear (stream_t StreamKind, size_t StreamPos, const char* Parameter)
{
    //Integrity
    if (StreamKind>=Stream_Max || StreamKind<Stream_General
     || Parameter==NULL
     || Parameter[0]=='\0')
        return;

    if (StreamPos>=(*Stream)[StreamKind].size())
    {
        const std::string Parameter_String=Stored_Name(Parameter);
        for (size_t Pos=0; Pos<Fill_Temp[StreamKind].size(); Pos++)
            if (Fill_Temp[StreamKind][Pos].Parameter==Parameter_String)
            {
                Fill_Temp[StreamKind].erase(Fill_Temp[StreamKind].begin() + Pos);
                Pos--;
            }
        return;
    }
    size_t Parameter_Pos=MediaInfoLib::Config.Info_Find(StreamKind, Parameter);
    if (Parameter_Pos==Error)
    {
        string Name_Buffer;
        Parameter_Pos=Stream_More_Find(StreamKind, StreamPos, Stored_Text(Parameter, Name_Buffer));
        if (Parameter_Pos==Error)
            return;
        (*Stream_More)[StreamKind][StreamPos](Parameter_Pos)(Info_Text).clear();
        return;
    }

    Clear(StreamKind, StreamPos, Parameter_Pos);
}

//---------------------------------------------------------------------------
void File__Analyze::Clear (stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    //Integrity
    if (StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size())
        return;

    //Normal
    if (Parameter<MediaInfoLib::Config.Info_Get(StreamKind).size())
    {
        //Is something available?
        if (Parameter>=(*Stream)[StreamKind][StreamPos].size())
            return; //Was never filled, no nead to clear it

        //Clearing
        (*Stream)[StreamKind][StreamPos].Clear(Parameter);

        //Human readable
        if (MediaInfoLib::Config.ReadByHuman_Get())
        {
            //Strings
            const std::string &List_Measure_Value=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure);
                 if (List_Measure_Value==" byte")
            {
                const std::string &Temp=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Name);
                size_t List_Size=Temp.find("StreamSize")==string::npos?5:7; //for /String5, with percentage, and proportion
                for (size_t Pos=Parameter+1; Pos<=Parameter+List_Size; Pos++)
                    (*Stream)[StreamKind][StreamPos].Clear(Pos);
            }
            else if (List_Measure_Value==" bps" || List_Measure_Value==" Hz")
            {
                (*Stream)[StreamKind][StreamPos].Clear(Parameter+1);
            }
            else if (List_Measure_Value==" ms")
            {
                for (size_t Pos=Parameter+1; Pos<=Parameter+6; Pos++)
                    (*Stream)[StreamKind][StreamPos].Clear(Pos);
            }
            else if (List_Measure_Value=="Yes")
            {
                (*Stream)[StreamKind][StreamPos].Clear(Parameter+1);
            }
            else if (!List_Measure_Value.empty())
            {
                (*Stream)[StreamKind][StreamPos].Clear(Parameter+1);
            }
            else if (Parameter+1<(*Stream)[StreamKind][StreamPos].size() && MediaInfoLib::Config.Info_Get(StreamKind, Parameter+1, Info_Name).find("/String")!=string::npos)
            {
                (*Stream)[StreamKind][StreamPos].Clear(Parameter+1);
            }
        }

        return;
    }

    //More
    Parameter-=MediaInfoLib::Config.Info_Get(StreamKind).size(); //For having Stream_More position
    if (Parameter<(*Stream_More)[StreamKind][StreamPos].size())
    {
        (*Stream_More)[StreamKind][StreamPos].erase(Parameter);
        return;
    }
}

//---------------------------------------------------------------------------
void File__Analyze::Clear (stream_t StreamKind, size_t StreamPos)
{
    //Integrity
    if (StreamKind>=Stream_Max
     || StreamPos>=(*Stream)[StreamKind].size())
        return;

    (*Stream)[StreamKind].erase((*Stream)[StreamKind].begin()+StreamPos);
}

//---------------------------------------------------------------------------
void File__Analyze::Clear (stream_t StreamKind)
{
    //Integrity
    if (StreamKind>=Stream_Max)
        return;

    (*Stream)[StreamKind].clear();
}

//---------------------------------------------------------------------------
void File__Analyze::Fill_Flush()
{
    Stream_Prepare(Stream_Max); //clear filling
    for (size_t StreamKind=(size_t)Stream_General; StreamKind<(size_t)Stream_Max+1; StreamKind++) // +1 because Fill_Temp[Stream_Max] is used when StreamKind is unknown
    {
        Fill_Temp[StreamKind].clear();
        Fill_Temp_Options[StreamKind].clear();
    }
}

//---------------------------------------------------------------------------
size_t File__Analyze::Merge(MediaInfo_Internal &ToAdd, bool)
{
    size_t Count=0;
    for (size_t StreamKind=(size_t)Stream_General; StreamKind<(size_t)Stream_Max; StreamKind++)
    {
        size_t StreamPos_Count=ToAdd.Count_Get((stream_t)StreamKind);
        for (size_t StreamPos=0; StreamPos<StreamPos_Count; StreamPos++)
        {
            //Prepare a new stream
            if (StreamPos>=Count_Get((stream_t)StreamKind))
                Stream_Prepare((stream_t)StreamKind);

            //Merge
            size_t Pos_Count=ToAdd.Count_Get((stream_t)StreamKind, StreamPos);
            for (size_t Pos=0; Pos<Pos_Count; Pos++)
            {
                if (StreamKind!=Stream_General
                 || !(Pos==General_CompleteName
                   || Pos==General_CompleteName_Last
                   || Pos==General_FolderName
                   || Pos==General_FileName
                   || Pos==General_FileExtension
                   || Pos==General_File_Created_Date
                   || Pos==General_Format
                   || Pos==General_Format_String
                   || Pos==General_Format_Extensions
                   || Pos==General_Format_Info
                   || Pos==General_Codec
                   || Pos==General_Codec_String
                   || Pos==General_Codec_Extensions
                   || Pos==General_FileSize
                   || Pos==General_FileSize_String
                   || Pos==General_FileSize_String1
                   || Pos==General_FileSize_String2
                   || Pos==General_FileSize_String3
                   || Pos==General_FileSize_String4
                   || Pos==General_File_Created_Date_Local
                   || Pos==General_File_Modified_Date
                   || Pos==General_File_Modified_Date_Local))
                {
                    Fill((stream_t)StreamKind, StreamPos, ToAdd.Retrieve((stream_t)StreamKind, StreamPos, Pos, Info_Name).To_UTF8().c_str(), ToAdd.Retrieve((stream_t)StreamKind, StreamPos, Pos).To_UTF8(), true);
                    #if MEDIAINFO_CONFORMANCE
                        Merge_Conformance_Data(ToAdd, (stream_t)StreamKind, StreamPos, StreamPos, Pos);
                    #endif //MEDIAINFO_CONFORMANCE
                }
            }

            Count++;
        }
    }

    return Count;
}

//---------------------------------------------------------------------------
size_t File__Analyze::Merge(MediaInfo_Internal &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, bool)
{
    size_t Pos_Count=ToAdd.Count_Get(StreamKind, StreamPos_From);
    for (size_t Pos=General_Inform; Pos<Pos_Count; Pos++)
        if (!ToAdd.Retrieve(StreamKind, StreamPos_From, Pos).empty())
        {
            Fill(StreamKind, StreamPos_To, ToAdd.Retrieve(StreamKind, StreamPos_From, Pos, Info_Name).To_UTF8().c_str(), ToAdd.Retrieve(StreamKind, StreamPos_From, Pos).To_UTF8(), true);
            #if MEDIAINFO_CONFORMANCE
                Merge_Conformance_Data(ToAdd, StreamKind, StreamPos_From, StreamPos_To, Pos);
            #endif //MEDIAINFO_CONFORMANCE
        }

    return 1;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Merge_Conformance_Data(MediaInfo_Internal &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, size_t Pos)
{
    //Structured data of a conformance field, not available with the public functions of the merged file
    const auto Info_Size=MediaInfoLib::Config.Info_Get(StreamKind).size();
    if (Pos<Info_Size || (size_t)StreamKind>=ToAdd.Stream_More.size() || StreamPos_From>=ToAdd.Stream_More[StreamKind].size() || Pos-Info_Size>=ToAdd.Stream_More[StreamKind][StreamPos_From].size())
        return;
    const auto& Line=ToAdd.Stream_More[StreamKind][StreamPos_From][Pos-Info_Size];
    if (Line.size()>Info_Max && !Line[Info_Max].empty())
        Fill_SetConformance(StreamKind, StreamPos_To, Line[Info_Name].To_UTF8().c_str(), Line[Info_Max].To_UTF8(), true);
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
size_t File__Analyze::Merge(File__Analyze &ToAdd, bool Erase)
{
    size_t Count=0;
    for (size_t StreamKind=(size_t)Stream_General+1; StreamKind<(size_t)Stream_Max; StreamKind++)
        for (size_t StreamPos=0; StreamPos<(*ToAdd.Stream)[StreamKind].size(); StreamPos++)
        {
            //Prepare a new stream
            Stream_Prepare((stream_t)StreamKind);

            //Merge
            Merge(ToAdd, (stream_t)StreamKind, StreamPos, StreamPos_Last, Erase);

            Count++;
        }
    return Count;
}

//---------------------------------------------------------------------------
extern string HighestFormat(stream_t StreamKind, size_t Parameter, const Variant& Info, bool &ShouldReturn);
static bool Audio_Format_HasExtension(const Variant& Info)
{
    //Additional features as shown (e.g. "XLL X" for DTS), without the profile of the base format (e.g. "LC" for AAC)
    bool ShouldReturn=false;
    vector<string> AdditionalFeatures=Text_Split(HighestFormat(Stream_Audio, Audio_Format_AdditionalFeatures, Info, ShouldReturn), ' ');
    for (const auto& AdditionalFeature : AdditionalFeatures)
        if (!AdditionalFeature.empty() && AdditionalFeature!="LC" && AdditionalFeature!="LTP" && AdditionalFeature!="Main" && AdditionalFeature!="SSR")
            return true;
    return false;
}

//---------------------------------------------------------------------------
size_t File__Analyze::Merge(File__Analyze &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, bool Erase)
{
    //Integrity
    if (StreamKind>=Stream_Max || !ToAdd.Stream || StreamPos_From>=(*ToAdd.Stream)[StreamKind].size())
        return 0;

    //Destination
    while (StreamPos_To>=(*Stream)[StreamKind].size())
        Stream_Prepare(StreamKind);

    //Specific stuff
    Variant PixelAspectRatio_Temp, DisplayAspectRatio_Temp, FrameRate_Temp;
    Variant Width_Temp, Height_Temp, FrameRate_Num_Temp, FrameRate_Den_Temp, FrameRate_Mode_Temp, ScanType_Temp, ScanOrder_Temp, Delay_Temp, Delay_DropFrame_Temp, Delay_Source_Temp, Delay_Settings_Temp, Source_Temp, Source_Kind_Temp, Source_Info_Temp;
    std::string HDR_Temp[Video_HDR_Format_Compatibility-Video_HDR_Format+1], Channels_Temp[4], ColorSpace_Temp;
    if (StreamKind==Stream_Video)
    {
        Width_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_Width);
        Height_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_Height);
        PixelAspectRatio_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_PixelAspectRatio); //We want to keep the PixelAspectRatio_Temp of the video stream
        DisplayAspectRatio_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_DisplayAspectRatio); //We want to keep the DisplayAspectRatio_Temp of the video stream
        FrameRate_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate); //We want to keep the FrameRate of AVI 120 fps
        FrameRate_Num_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Num);
        FrameRate_Den_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Den);
        FrameRate_Mode_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Mode); //We want to keep the FrameRate_Mode of AVI 120 fps
        ScanType_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanType);
        ScanOrder_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanOrder);
        ColorSpace_Temp=Retrieve_Value(Stream_Video, StreamPos_To, Video_ColorSpace).To_UTF8();
        for (size_t i=Video_HDR_Format; i<=Video_HDR_Format_Compatibility; i++)
            HDR_Temp[i-Video_HDR_Format]=Retrieve_Value(Stream_Video, StreamPos_To, i).To_UTF8();
    }
    if (StreamKind==Stream_Image)
    {
        for (size_t i=Image_HDR_Format; i<=Image_HDR_Format_Compatibility; i++)
            HDR_Temp[i-Image_HDR_Format]=Retrieve_Value(Stream_Image, StreamPos_To, i).To_UTF8();
    }
    if (StreamKind==Stream_Audio)
    {
        Channels_Temp[0]=Retrieve_Value(Stream_Audio, StreamPos_To, Audio_Channel_s_).To_UTF8();
        Channels_Temp[2]=Retrieve_Value(Stream_Audio, StreamPos_To, Audio_ChannelPositions).To_UTF8();
        Channels_Temp[3]=Retrieve_Value(Stream_Audio, StreamPos_To, Audio_ChannelPositions_String2).To_UTF8();
        Channels_Temp[1]=Retrieve_Value(Stream_Audio, StreamPos_To, Audio_ChannelLayout).To_UTF8();
    }
    if (StreamKind==Stream_Text)
    {
        FrameRate_Temp=Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate);
        FrameRate_Num_Temp=Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Num);
        FrameRate_Den_Temp=Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Den);
        FrameRate_Mode_Temp=Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Mode);
    }
    if (StreamKind==Stream_Image)
    {
        ColorSpace_Temp=Retrieve_Value(Stream_Image, StreamPos_To, Image_ColorSpace).To_UTF8();
    }
    if (ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Fill_Parameter(StreamKind, Generic_Delay_Source))=="Container")
    {
        Fill(StreamKind, StreamPos_To, "Delay_Original", Retrieve_Value(StreamKind, StreamPos_To, "Delay"), true);
        Clear(StreamKind, StreamPos_To, "Delay");
        Fill(StreamKind, StreamPos_To, "Delay_Original_DropFrame", Retrieve_Value(StreamKind, StreamPos_To, "Delay_DropFrame"), true);
        Clear(StreamKind, StreamPos_To, "Delay_DropFrame");
        Fill(StreamKind, StreamPos_To, "Delay_Original_Source", Retrieve_Value(StreamKind, StreamPos_To, "Delay_Source"), true);
        Clear(StreamKind, StreamPos_To, "Delay_Source");
        if (!ToAdd.Retrieve_IsEmpty(StreamKind, StreamPos_To, "Format")) //Exception: MPEG-4 TimeCode, settings are in the MPEG-4 header
        {
            Fill(StreamKind, StreamPos_To, "Delay_Original_Settings", Retrieve_Value(StreamKind, StreamPos_To, "Delay_Settings"), true);
            Clear(StreamKind, StreamPos_To, "Delay_Settings");
        }
    }
    else
    {
        Delay_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Delay"); //We want to keep the Delay from the stream
        Delay_Settings_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Delay_Settings"); //We want to keep the Delay_Settings from the stream
        Delay_DropFrame_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Delay_DropFrame"); //We want to keep the Delay_Source from the stream
        Delay_Source_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Delay_Source"); //We want to keep the Delay_Source from the stream
    }
    Source_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Source");
    Source_Kind_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Source_Kind");
    Source_Info_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Source_Info");
    string BitRate_Temp=Retrieve_Value(StreamKind, StreamPos_To, "BitRate").To_UTF8();
    string BitRate_Maximum_Temp=Retrieve_Value(StreamKind, StreamPos_To, "BitRate_Maximum").To_UTF8();
    string CodecID_Temp=Retrieve_Value(StreamKind, StreamPos_To, "CodecID").To_UTF8();
    string Title_Temp=Retrieve_Value(StreamKind, StreamPos_To, "Title").To_UTF8();
    const Variant MultiView_Layout_Temp=Retrieve_Value(StreamKind, StreamPos_To, "MultiView_Layout"); //We want to keep the MultiView_Layout of the container

    //Merging
    size_t Size=ToAdd.Count_Get(StreamKind, StreamPos_From);
    size_t Size_NotExtra=MediaInfoLib::Config.Info_Get(StreamKind).size();
    const auto StreamSize_Pos=Fill_Parameter(StreamKind, Generic_StreamSize);
    if (Retrieve_IsEmpty(StreamKind, StreamPos_To, StreamSize_Pos) && !ToAdd.Retrieve_IsEmpty(StreamKind, StreamPos_From, StreamSize_Pos))
        Fill(StreamKind, StreamPos_To, StreamSize_Pos, ToAdd.Retrieve(StreamKind, StreamPos_From, StreamSize_Pos)); //Before the bit rates, compared with it
    size_t Size_Extra_To=Count_Get(StreamKind, StreamPos_To)-Size_NotExtra; //The merged extra fields are added after them
    for (size_t Pos=General_Inform; Pos<Size; Pos++)
    {
        const string ToFill_Value=ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos).To_UTF8();
        if (StreamKind==Stream_Video && ShowSource_IsInList((video)Pos))
        {
            auto ShowSource_Offset=ShowSource_IsInList((video)Pos);
            auto Pos1=Pos+ShowSource_Offset;
            const string ToFill_FromContainer=Retrieve_Value(StreamKind, StreamPos_To, Pos).To_UTF8();
            if (!ToAdd.Retrieve_IsEmpty(StreamKind, StreamPos_From, Pos1))
            {
                if (!Retrieve_IsEmpty(StreamKind, StreamPos_To, Pos1))
                {
                    if (ToFill_Value==ToFill_FromContainer)
                    {
                        if (!Retrieve_Value(StreamKind, StreamPos_To, Pos1).Text_IsSame(ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos1)))
                            Fill(StreamKind, StreamPos_To, Pos1, Retrieve_Value(StreamKind, StreamPos_To, Pos1).To_UTF8()+MediaInfoLib::Config.TagSeparator_Get()+ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos1).To_UTF8(), true);
                    }
                    else
                    {
                        auto Pos2=Pos==Video_MasteringDisplay_Luminance?(size_t)Video_MasteringDisplay_Luminance_Original:(Pos1+1);
                        auto Pos3=Pos2+ShowSource_Offset; //Same distance as between the value and its source
                        Fill(StreamKind, StreamPos_To, Pos3, ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos1));
                        Fill(StreamKind, StreamPos_To, Pos2, ToFill_Value);
                    }
                }
                else
                {
                    Fill(StreamKind, StreamPos_To, Pos1, ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos1));
                    Fill(StreamKind, StreamPos_To, Pos, ToFill_Value);
                }
            }
        }
        else if (StreamKind==Stream_Video && Pos>1 && (ShowSource_IsInList((video)(Pos-1))==1 || ShowSource_IsInList((video)(Pos-2))==2))
        {
            //Ignore
        }
        else if (StreamKind==Stream_Video && (Pos==Video_MasteringDisplay_Luminance_Min || Pos==Video_MasteringDisplay_Luminance_Max))
        {
            //Ignore, filled from the value which is kept
        }
        else if (!ToFill_Value.empty() && (Erase || (Pos < Size_NotExtra && Retrieve_IsEmpty(StreamKind, StreamPos_To, Pos)) || (Pos >= Size_NotExtra && Stream_More_IsEmpty(StreamKind, StreamPos_To, ToAdd.Retrieve(StreamKind, StreamPos_From, Pos, Info_Name).To_UTF8().c_str()))))
        {
            if (StreamKind==Stream_Menu && (Pos==Menu_Chapters_Pos_Begin || Pos==Menu_Chapters_Pos_End))
                Fill(StreamKind, StreamPos_To, Pos, ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos).To_int64u()+Size_Extra_To, 10, true);
            else if (Pos<Size_NotExtra)
                Fill(StreamKind, StreamPos_To, Pos, ToAdd.Retrieve_Value(StreamKind, StreamPos_From, Pos), true); //Not the text, a fraction is kept
            else
            {
                const auto Name=ToAdd.Retrieve(StreamKind, StreamPos_From, Pos, Info_Name).To_UTF8();
                Fill(StreamKind, StreamPos_To, Name.c_str(), ToFill_Value, true);
                Fill_SetOptions(StreamKind, StreamPos_To, Name.c_str(), ToAdd.Retrieve(StreamKind, StreamPos_From, Pos, Info_Options).To_UTF8().c_str());
                #if MEDIAINFO_CONFORMANCE
                    const auto& ToAdd_Line=(*ToAdd.Stream_More)[StreamKind][StreamPos_From][Pos-MediaInfoLib::Config.Info_Get(StreamKind).size()];
                    if (ToAdd_Line.size()>Info_Max && !ToAdd_Line[Info_Max].empty())
                        Fill_SetConformance(StreamKind, StreamPos_To, Name.c_str(), ToAdd_Line[Info_Max].To_UTF8(), true);
                #endif //MEDIAINFO_CONFORMANCE
            }
        }
    }

    //Specific stuff
    if (StreamKind==Stream_Video)
    {
        const Variant PixelAspectRatio_Original=Retrieve_Value(Stream_Video, StreamPos_To, Video_PixelAspectRatio);
        const Variant DisplayAspectRatio_Original=Retrieve_Value(Stream_Video, StreamPos_To, Video_DisplayAspectRatio);

        if (!Width_Temp.empty() && !Width_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_Width))
            && !(Retrieve_Value(Stream_Video, StreamPos_To, Video_Format)=="DV" && Width_Temp == "1920" && (Retrieve_Value(Stream_Video, StreamPos_Last, Video_Width)=="1280" || Retrieve_Value(Stream_Video, StreamPos_Last, Video_Width)=="1440"))) // Exception: DVCPRO HD is really 1440 but lot of containers fill the width value with the marketing width 1920, we ignore it
        {
            Fill(Stream_Video, StreamPos_To, Video_Width_Original, (*Stream)[Stream_Video][StreamPos_To][Video_Width].To_UTF8(), true);
            Fill(Stream_Video, StreamPos_To, Video_Width, Width_Temp, true);
        }
        if (!Height_Temp.empty() && !Height_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_Height)))
        {
            Fill(Stream_Video, StreamPos_To, Video_Height_Original, (*Stream)[Stream_Video][StreamPos_To][Video_Height].To_UTF8(), true);
            Fill(Stream_Video, StreamPos_To, Video_Height, Height_Temp, true);
        }
        if (!MultiView_Layout_Temp.empty())
            Fill(Stream_Video, StreamPos_To, Video_MultiView_Layout, MultiView_Layout_Temp, true);
        if (!PixelAspectRatio_Temp.empty() && !PixelAspectRatio_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_PixelAspectRatio)))
        {
            Fill(Stream_Video, StreamPos_To, Video_PixelAspectRatio_Original, PixelAspectRatio_Original, true);
            Fill(Stream_Video, StreamPos_To, Video_PixelAspectRatio, PixelAspectRatio_Temp, true);
        }
        if (!DisplayAspectRatio_Temp.empty() && !DisplayAspectRatio_Temp.Text_IsSame(DisplayAspectRatio_Original))
        {
            Fill(Stream_Video, StreamPos_To, Video_DisplayAspectRatio_Original, DisplayAspectRatio_Original, true);
            Fill(Stream_Video, StreamPos_To, Video_DisplayAspectRatio, DisplayAspectRatio_Temp, true);
        }
        if (!FrameRate_Temp.empty())
        {
            const Variant FramesPerContainerBlock=Retrieve_Value(Stream_Video, StreamPos_To, "FramesPerContainerBlock");
            if (!FramesPerContainerBlock.empty())
                FrameRate_Temp=FrameRate_Temp*FramesPerContainerBlock;
        }
        const auto FrameRate_IsRounding=[&]() //Same frame rate in another form, e.g. 30000/1001 and 29970/1000
        {
            if (!FrameRate_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate)))
                return false;
            const auto Num=FrameRate_Num_Temp.To_float64(), Den=FrameRate_Den_Temp.To_float64();
            const auto Num_Stream=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Num).To_float64(), Den_Stream=Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Den).To_float64();
            if (!Num || !Den || !Num_Stream || !Den_Stream)
                return false;
            const auto FrameRate=Num/Den, FrameRate_Stream=Num_Stream/Den_Stream;
            return FrameRate>FrameRate_Stream*0.99999 && FrameRate<FrameRate_Stream*1.00001; //1/1000 rounding of a 1/1001 rate is 1/1000000
        };
        if (((!FrameRate_Temp.empty() && !FrameRate_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate)))
          || (!FrameRate_Num_Temp.empty() && !FrameRate_Num_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Num)))
          || (!FrameRate_Den_Temp.empty() && !FrameRate_Den_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Den))))
         && !FrameRate_IsRounding())
        {
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Original, ToAdd.Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate), true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Original_Num, ToAdd.Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Num), true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Original_Den, ToAdd.Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Den), true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate, FrameRate_Temp, true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Num, FrameRate_Num_Temp, true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Den, FrameRate_Den_Temp, true);
        }
        else if (!FrameRate_Num_Temp.empty() && FrameRate_IsRounding())
        {
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Num, FrameRate_Num_Temp, true); //Container value
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Den, FrameRate_Den_Temp, true);
        }
        if (!FrameRate_Mode_Temp.empty() && !FrameRate_Mode_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_FrameRate_Mode)))
        {
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Mode_Original, (*Stream)[Stream_Video][StreamPos_To][Video_FrameRate_Mode].To_UTF8(), true);
            Fill(Stream_Video, StreamPos_To, Video_FrameRate_Mode, FrameRate_Mode_Temp, true);
        }
        if (!ScanType_Temp.empty() && (!ScanType_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanType)) && !(ScanType_Temp=="Interlaced" && Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanType)=="MBAFF")))
        {
            Fill(Stream_Video, StreamPos_To, Video_ScanType_Original, (*Stream)[Stream_Video][StreamPos_To][Video_ScanType].To_UTF8(), true);
            Fill(Stream_Video, StreamPos_To, Video_ScanType, ScanType_Temp, true);
        }
        if (Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanType_Original)!="Progressive" && ((!ScanOrder_Temp.empty() && !ScanOrder_Temp.Text_IsSame(Retrieve_Value(Stream_Video, StreamPos_To, Video_ScanOrder))) || !Retrieve_IsEmpty(Stream_Video, StreamPos_To, Video_ScanType_Original)))
        {
            Fill(Stream_Video, StreamPos_To, Video_ScanOrder_Original, (*Stream)[Stream_Video][StreamPos_To][Video_ScanOrder].To_UTF8(), true);
            if (ScanOrder_Temp.empty())
            {
                Clear(Stream_Video, StreamPos_To, Video_ScanOrder);
                Clear(Stream_Video, StreamPos_To, Video_ScanOrder_String);
            }
            else
                Fill(Stream_Video, StreamPos_To, Video_ScanOrder, ScanOrder_Temp, true);
        }
        if (!ColorSpace_Temp.empty() && ColorSpace_Temp!=Retrieve_Value(Stream_Video, StreamPos_To, Video_ColorSpace).To_UTF8() && ColorSpace_Temp.rfind(Retrieve_Value(Stream_Video, StreamPos_To, Video_ColorSpace).To_UTF8(), 0) && Retrieve_Value(Stream_Video, StreamPos_To, Video_ColorSpace).To_UTF8().rfind(ColorSpace_Temp, 0)) // e.g. RGB ICC for RGBA
        {
            Fill(Stream_Video, StreamPos_To, "ColorSpace_Original", Retrieve_Value(StreamKind, StreamPos_To, Video_ColorSpace), true);
            Fill(Stream_Video, StreamPos_To, Video_ColorSpace, ColorSpace_Temp, true);
        }
        std::string HDR_ToAdd[Video_HDR_Format_Compatibility-Video_HDR_Format+1];
        for (size_t i=Video_HDR_Format; i<=Video_HDR_Format_Compatibility; i++)
            HDR_ToAdd[i-Video_HDR_Format]=ToAdd.Retrieve_Value(Stream_Video, StreamPos_From, i).To_UTF8();
        Merge_HDR(StreamPos_To, HDR_Temp, HDR_ToAdd, ToAdd.Retrieve_Value(Stream_Video, StreamPos_From, Video_colour_range).To_UTF8(), ToAdd.Retrieve_Value(Stream_Video, StreamPos_From, Video_matrix_coefficients).To_UTF8(), ToAdd.Retrieve_Value(Stream_Video, StreamPos_From, Video_transfer_characteristics).To_UTF8());
    }
    if (StreamKind==Stream_Image && !HDR_Temp[0].empty() && !ToAdd.Retrieve_IsEmpty(Stream_Image, StreamPos_From, Image_HDR_Format))
    {
        //The HDR formats of the image are kept, the ones of the added stream (e.g. from an ICC profile) are added before them, as the dynamic metadata of a PNG haTM chunk is before the static metadata of a PNG mDCV chunk whatever the order of the chunks
        std::map<std::string, Variant> HDR_ToAdd;
        for (size_t i=Image_HDR_Format; i<=Image_HDR_Format_Compatibility; i++)
        {
            if (i!=Image_HDR_Format_String && i!=Image_HDR_Format_Commercial)
            {
                const auto& Value=ToAdd.Retrieve(Stream_Image, StreamPos_From, i);
                if (!Value.empty())
                    HDR_ToAdd[MediaInfoLib::Config.Info_Get(Stream_Image, i, Info_Name)]=Value;
            }
            Fill(Stream_Image, StreamPos_To, i, HDR_Temp[i-Image_HDR_Format], true);
        }
        Fill_HDR_Format(Stream_Image, StreamPos_To, HDR_ToAdd);
    }
    if (StreamKind==Stream_Audio)
    {
        bool IsOkGlobal=true;
        static audio AudioField[4]={ Audio_Channel_s_, Audio_ChannelLayout, Audio_ChannelPositions, Audio_ChannelPositions_String2 };
        for (size_t i=0; i<4; i++)
            if (!Channels_Temp[i].empty())
            {
                //Test with legacy streams information
                bool IsOk=(Channels_Temp[i]==Retrieve_Value(Stream_Audio, StreamPos_To, AudioField[i]).To_UTF8());
                if (!IsOk)
                {
                    for (const auto& Item : Text_Split(Retrieve_Value(Stream_Audio, StreamPos_To, AudioField[i]).To_UTF8()))
                        if (Channels_Temp[i]==Item)
                            IsOk=true;
                }

                //Special case with AES3: wrong container information is accepted
                if (!IsOk && Retrieve_Value(Stream_Audio, StreamPos_To, Audio_MuxingMode).Text_Contains("SMPTE ST 337"))
                    IsOk=true;

                if (!IsOk)
                    IsOkGlobal=false;
            }

        //Special case with an extension of the format: the container may not see the channels added by the extension (e.g. the channels of DTS:X after the bed, the ones of XLL or XXCH after the core of DTS, the one of PS for AAC), more channels in the stream are accepted
        if (!IsOkGlobal && !Channels_Temp[0].empty()
         && Retrieve_Value(Stream_Audio, StreamPos_To, Audio_Channel_s_).To_int64u()>Variant(Channels_Temp[0]).To_int64u()
         && Audio_Format_HasExtension((*ToAdd.Stream)[Stream_Audio][StreamPos_From]))
            IsOkGlobal=true;

        if (!IsOkGlobal)
            for (size_t i=0; i<4; i++)
                if (Channels_Temp[i]!=(*Stream)[Stream_Audio][StreamPos_To][AudioField[i]].To_UTF8())
                {
                    string Original=Retrieve(Stream_Audio, StreamPos_To, AudioField[i], Info_Name).To_UTF8();
                    size_t Original_Insert=Original.find('/');
                    if (Original_Insert==(size_t)-1)
                        Original_Insert=Original.size();
                    Original.insert(Original_Insert, "_Original");
                    Fill(Stream_Audio, StreamPos_To, Original.c_str(), (*Stream)[Stream_Audio][StreamPos_To][AudioField[i]].To_UTF8(), true);
                    Fill_SetOptions(Stream_Audio, StreamPos_To, Original.c_str(), Retrieve(Stream_Audio, StreamPos_To, AudioField[i], Info_Options).To_UTF8().c_str());
                    Fill(Stream_Audio, StreamPos_To, AudioField[i], Channels_Temp[i], true);
                }
    }
    if (StreamKind==Stream_Text)
    {
        if (!FrameRate_Temp.empty())
        {
            const Variant FramesPerContainerBlock=Retrieve_Value(Stream_Text, StreamPos_To, "FramesPerContainerBlock");
            if (!FramesPerContainerBlock.empty())
                FrameRate_Temp=FrameRate_Temp*FramesPerContainerBlock;
        }
        if ((!FrameRate_Temp.empty() && !FrameRate_Temp.Text_IsSame(Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate)))
         || (!FrameRate_Num_Temp.empty() && !FrameRate_Num_Temp.Text_IsSame(Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Num)))
         || (!FrameRate_Den_Temp.empty() && !FrameRate_Den_Temp.Text_IsSame(Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Den))))
        {
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Original, ToAdd.Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate), true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Original_Num, ToAdd.Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Num), true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Original_Den, ToAdd.Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Den), true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate, FrameRate_Temp, true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Num, FrameRate_Num_Temp, true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Den, FrameRate_Den_Temp, true);
        }
        if (!FrameRate_Mode_Temp.empty() && !FrameRate_Mode_Temp.Text_IsSame(Retrieve_Value(Stream_Text, StreamPos_To, Text_FrameRate_Mode)))
        {
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Mode_Original, (*Stream)[Stream_Text][StreamPos_To][Text_FrameRate_Mode].To_UTF8(), true);
            Fill(Stream_Text, StreamPos_To, Text_FrameRate_Mode, FrameRate_Mode_Temp, true);
        }
    }
    if (StreamKind==Stream_Image)
    {
        if (!ColorSpace_Temp.empty() && ColorSpace_Temp!=Retrieve_Value(Stream_Image, StreamPos_To, Image_ColorSpace).To_UTF8() && ColorSpace_Temp.rfind(Retrieve_Value(Stream_Image, StreamPos_To, Image_ColorSpace).To_UTF8(), 0) && Retrieve_Value(Stream_Image, StreamPos_To, Image_ColorSpace).To_UTF8().rfind(ColorSpace_Temp, 0)) // e.g. RGB ICC for RGBA
        {
            Fill(Stream_Image, StreamPos_To, "ColorSpace_Original", Retrieve_Value(StreamKind, StreamPos_To, Image_ColorSpace), true);
            Fill(Stream_Image, StreamPos_To, Image_ColorSpace, ColorSpace_Temp, true);
        }
        const auto ColorSpace_ICC=Retrieve_Value(Stream_Image, StreamPos_To, "ColorSpace_ICC").To_UTF8();
        if (!ColorSpace_Temp.empty() && ColorSpace_Temp!=ColorSpace_ICC && (!ColorSpace_Temp.rfind(ColorSpace_ICC, 0) || !ColorSpace_ICC.rfind(ColorSpace_Temp, 0))) // e.g. RGB ICC for RGBA
        {
            Clear(Stream_Image, StreamPos_To, "ColorSpace_ICC");
        }
    }
    if (!Delay_Source_Temp.empty() && !Delay_Source_Temp.Text_IsSame(Retrieve_Value(StreamKind, StreamPos_To, "Delay_Source")))
    {
        Fill(StreamKind, StreamPos_To, "Delay_Original", Retrieve_Value(StreamKind, StreamPos_To, "Delay"), true);
        Fill(StreamKind, StreamPos_To, "Delay", Delay_Temp, true);
        Fill(StreamKind, StreamPos_To, "Delay_Original_Settings", Retrieve_Value(StreamKind, StreamPos_To, "Delay_Settings"), true);
        Fill(StreamKind, StreamPos_To, "Delay_Settings", Delay_Settings_Temp, true);
        Fill(StreamKind, StreamPos_To, "Delay_Original_DropFrame", Retrieve_Value(StreamKind, StreamPos_To, "Delay_DropFrame"), true);
        Fill(StreamKind, StreamPos_To, "Delay_DropFrame", Delay_DropFrame_Temp, true);
        Fill(StreamKind, StreamPos_To, "Delay_Original_Source", Retrieve_Value(StreamKind, StreamPos_To, "Delay_Source"), true);
        Fill(StreamKind, StreamPos_To, "Delay_Source", Delay_Source_Temp, true);
    }
    if (!Source_Temp.empty() && !Source_Temp.Text_IsSame(Retrieve_Value(StreamKind, StreamPos_To, "Source")))
    {
        Fill(StreamKind, StreamPos_To, "Source_Original", Retrieve_Value(StreamKind, StreamPos_To, "Source").To_UTF8(), true);
        Fill(StreamKind, StreamPos_To, "Source", Source_Temp, true);
        Fill(StreamKind, StreamPos_To, "Source_Original_Kind", Retrieve_Value(StreamKind, StreamPos_To, "Source_Kind").To_UTF8(), true);
        Fill(StreamKind, StreamPos_To, "Source_Kind", Source_Info_Temp, true);
        Fill(StreamKind, StreamPos_To, "Source_Original_Info", Retrieve_Value(StreamKind, StreamPos_To, "Source_Info").To_UTF8(), true);
        Fill(StreamKind, StreamPos_To, "Source_Info", Source_Info_Temp, true);
    }
    if (!BitRate_Temp.empty() && BitRate_Temp.find(" / ") == string::npos && Retrieve_Value(StreamKind, StreamPos_To, "BitRate").To_UTF8().find("Unknown") != string::npos)
    {
        string Temp=Retrieve_Value(StreamKind, StreamPos_To, "BitRate").To_UTF8();
        Text_Replace_All(Temp, "Unknown", BitRate_Temp);
        Fill(StreamKind, StreamPos_To, "BitRate", Temp, true);
    }
    if (!BitRate_Maximum_Temp.empty() && BitRate_Maximum_Temp.find(" / ")==string::npos)
    {
        //Both are upper limits, the smallest one is kept
        const string& BitRate_Maximum_New=Retrieve_Value(StreamKind, StreamPos_To, "BitRate_Maximum").To_UTF8();
        if (!BitRate_Maximum_New.empty() && BitRate_Maximum_New.find(" / ")==string::npos && Variant(BitRate_Maximum_Temp).To_float64()>0 && Variant(BitRate_Maximum_Temp).To_float64()<Variant(BitRate_Maximum_New).To_float64())
            Fill(StreamKind, StreamPos_To, "BitRate_Maximum", BitRate_Maximum_Temp, true);
    }
    const string& CodecID_New =ToAdd.Retrieve_Value(StreamKind, StreamPos_From, "CodecID").To_UTF8();
    if (!CodecID_Temp.empty() && !CodecID_New.empty() && CodecID_Temp!=CodecID_New && (Config->File_IsReferenced_Get() ^ !ToAdd.Config->File_IsReferenced_Get())) //TODO: better handling of merges, avoiding duplicate merges so we can remeove hack CodecID_Temp!=CodecID_New
    {
        Fill(StreamKind, StreamPos_To, "CodecID", CodecID_Temp+'-'+ToAdd.Retrieve_Value(StreamKind, StreamPos_From, "CodecID").To_UTF8(), true);
    }
    const string& Title_New=ToAdd.Retrieve_Value(StreamKind, StreamPos_From, "Title").To_UTF8();
    if (StreamKind!=Stream_General && !Title_Temp.empty() && !Title_New.empty() && Title_Temp!=Title_New)
    {
        Title_Temp+=" - ";
        if (Title_New.compare(0, Title_Temp.size(), Title_Temp)) //For a master file with title referencing a essence file with title and stream title, we check that master file title is not the essence file title (not same due to stream title)
            Fill(StreamKind, StreamPos_To, "Title", Title_Temp+Title_New, true);
    }

    Fill(StreamKind, StreamPos_To, (size_t)General_Count, Count_Get(StreamKind, StreamPos_To), 10, true);
    return 1;
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::Merge_HDR(size_t StreamPos_To, const std::string* Container, const std::string* ToAdd, const std::string& ToAdd_colour_range, const std::string& ToAdd_matrix_coefficients, const std::string& ToAdd_transfer_characteristics)
{
    auto Container_Formats=Text_Split(Container[0]);
    auto Stream_Formats=Text_Split(ToAdd[0]);
    auto Container_DolbyVision=DolbyVision_FormatPos(Container_Formats);
    auto Stream_DolbyVision=DolbyVision_FormatPos(Stream_Formats);
    if (!Container[0].empty() && !ToAdd[0].empty())
    {
        //The container has priority, the stream adds the values and the HDR formats which are not in the container
        vector<string> Container_Values[Video_HDR_Format_Compatibility-Video_HDR_Format+1], Stream_Values[Video_HDR_Format_Compatibility-Video_HDR_Format+1];
        for (size_t i=Video_HDR_Format; i<=Video_HDR_Format_Compatibility; i++)
        {
            auto& Container_Value=Container_Values[i-Video_HDR_Format];
            auto& Stream_Value=Stream_Values[i-Video_HDR_Format];
            Container_Value=Text_Split(Container[i-Video_HDR_Format]);
            Stream_Value=Text_Split(ToAdd[i-Video_HDR_Format]);
            Container_Value.resize(Container_Formats.size());
            Stream_Value.resize(Stream_Formats.size());
        }
        if (Container_DolbyVision!=Error && Stream_DolbyVision!=Error && Container_Formats[Container_DolbyVision]!=Stream_Formats[Stream_DolbyVision])
        {
            //Dolby Vision 2 signaled by the configuration (dv_feature_flags) or by the RPU (Level 15), same format name on both sides
            Container_Formats[Container_DolbyVision]=Stream_Formats[Stream_DolbyVision]="Dolby Vision 2";
            Container_Values[0][Container_DolbyVision]=Stream_Values[0][Stream_DolbyVision]="Dolby Vision 2";
        }

        if (Container_DolbyVision!=Error && Stream_DolbyVision!=Error)
        {
            //Dolby Vision in both container configuration and stream RPU, the configuration has priority and the RPU adds what is not in the configuration
            const auto Profile_Number=[](const string& Profile) {
                auto Dot=Profile.find('.');
                return Dot==string::npos?string():To_Text(Variant(Profile.substr(Dot+1)).To_int8u());
            };
            const auto Container_Profile=Profile_Number(Container_Values[Video_HDR_Format_Profile-Video_HDR_Format][Container_DolbyVision]);
            if (!Container_Profile.empty())
                Fill(Stream_Video, StreamPos_To, "DolbyVision Profile", Container_Profile, true); //The profile of the configuration, the one deduced from the RPU is only a signature (e.g. 5 for MV-HEVC profile 20)
            if (DolbyVision2_FromConfiguration)
                Fill(Stream_Video, StreamPos_To, "DolbyVision DolbyVision2", "Yes", Unlimited, true, true);
            #if MEDIAINFO_CONFORMANCE
                const auto Layers_HasEL=[](const string& Layers) {
                    const auto List=Text_Split(Layers, '+');
                    return Text_Find(List, "EL")!=Error || Text_Find(List, "MEL")!=Error || Text_Find(List, "FEL")!=Error;
                };
                const auto Stream_Profile=Profile_Number(Stream_Values[Video_HDR_Format_Profile-Video_HDR_Format][Stream_DolbyVision]);
                string Container_Profile_RPU; //Profile with the signature expected in the RPU, empty if unknown
                switch (Variant(Container_Profile).To_int8u())
                {
                    case  4:
                    case  5:
                    case  7:
                    case  8:
                    case 10: Container_Profile_RPU=Container_Profile; break;
                    case 20: Container_Profile_RPU=Container_Values[Video_HDR_Format_Compatibility-Video_HDR_Format][Container_DolbyVision].empty()?"5":"8"; break; //MV-HEVC, the RPU has the signature of the single view equivalent
                    default:;
                }
                if (DolbyVision_Conformance() && !Container_Profile_RPU.empty() && !Stream_Profile.empty() && Container_Profile_RPU!=Stream_Profile && Container_Profile!=Stream_Profile) //The stream profile is from the codec (e.g. 20 from MV-HEVC) or the RPU signature
                    Fill_Conformance(conformance::DolbyVision_dv_profile_MismatchRPU, {{"actual", Container_Profile}, {"expected", Stream_Profile}}, {}, Stream_Video, StreamPos_To);
                const auto& Container_Layers=Container_Values[Video_HDR_Format_Settings-Video_HDR_Format][Container_DolbyVision];
                const auto& Stream_Layers=Stream_Values[Video_HDR_Format_Settings-Video_HDR_Format][Stream_DolbyVision];
                if (DolbyVision_Conformance() && !Container_Layers.empty() && !Stream_Layers.empty() && Layers_HasEL(Container_Layers)!=Layers_HasEL(Stream_Layers))
                    Fill_Conformance(conformance::DolbyVision_el_present_flag_MismatchRPU, {{"actual", Layers_HasEL(Container_Layers)?'1':'0'}, {"expected", Layers_HasEL(Stream_Layers)?'1':'0'}}, {}, Stream_Video, StreamPos_To);
                const auto& Container_Compression=Container_Values[Video_HDR_Format_Compression-Video_HDR_Format][Container_DolbyVision];
                const auto& Stream_Compression=Stream_Values[Video_HDR_Format_Compression-Video_HDR_Format][Stream_DolbyVision];
                if (DolbyVision_Conformance() && !Container_Compression.empty() && !Stream_Compression.empty() && Container_Compression!=Stream_Compression)
                    Fill_Conformance(conformance::DolbyVision_dv_md_compression_MismatchRPU, {{"actual", Container_Compression}, {"expected", Stream_Compression}}, {}, Stream_Video, StreamPos_To);
            #endif //MEDIAINFO_CONFORMANCE

            for (size_t i=Video_HDR_Format; i<=Video_HDR_Format_Compatibility; i++)
            {
                if (i==Video_HDR_Format_String || i==Video_HDR_Format_Commercial)
                    continue;
                auto& Container_DolbyVision_Value=Container_Values[i-Video_HDR_Format][Container_DolbyVision];
                const auto& Stream_DolbyVision_Value=Stream_Values[i-Video_HDR_Format][Stream_DolbyVision];
                if (i==Video_HDR_Format_Settings && !Container_DolbyVision_Value.empty() && !Stream_DolbyVision_Value.empty())
                {
                    //Enhancement layer type is known only from the RPU
                    auto Container_Layers=Text_Split(Container_DolbyVision_Value, '+');
                    const auto Stream_Layers=Text_Split(Stream_DolbyVision_Value, '+');
                    auto EL_Pos=Text_Find(Container_Layers, "EL");
                    if (EL_Pos!=Error)
                        for (const auto& Stream_Layer : Stream_Layers)
                            if (Stream_Layer=="MEL" || Stream_Layer=="FEL")
                                Container_Layers[EL_Pos]=Stream_Layer;
                    Container_DolbyVision_Value=Text_Join(Container_Layers, "+");
                }
            }
        }

        for (size_t i=Video_HDR_Format; i<=Video_HDR_Format_Compatibility; i++)
        {
            if (i==Video_HDR_Format_String || i==Video_HDR_Format_Commercial)
                continue;
            auto& Container_Value=Container_Values[i-Video_HDR_Format];
            const auto& Stream_Value=Stream_Values[i-Video_HDR_Format];
            for (size_t j=0; j<Container_Formats.size(); j++)
            {
                auto Stream_Pos=Text_Find(Stream_Formats, Container_Formats[j]);
                if (Stream_Pos!=Error && Container_Value[j].empty())
                    Container_Value[j]=Stream_Value[Stream_Pos]; //Value not in the container
            }
            for (size_t j=0; j<Stream_Formats.size(); j++)
                if (Text_Find(Container_Formats, Stream_Formats[j])==Error)
                    Container_Value.push_back(Stream_Value[j]); //HDR format not in the container
            auto Value=Text_Join(Container_Value);
            if (Value.size()>(Container_Value.size()-1)*3)
                Fill(Stream_Video, StreamPos_To, i, Value, true);
        }
    }
    #if MEDIAINFO_CONFORMANCE
        if (Container_DolbyVision!=Error)
        {
            vector<string> Container_Profiles=Text_Split(Container[Video_HDR_Format_Profile-Video_HDR_Format]);
            Container_Profiles.resize(Container_Formats.size());
            const auto& Container_Profile=Container_Profiles[Container_DolbyVision];
            const auto Container_Profile_Is=[&](const char* Suffix) {
                return Container_Profile.size()>=3 && !Container_Profile.compare(Container_Profile.size()-3, 3, Suffix);
            };
            vector<string> Container_Compatibilities=Text_Split(Container[Video_HDR_Format_Compatibility-Video_HDR_Format]);
            Container_Compatibilities.resize(Container_Formats.size());
            const auto& Container_Compatibility=Container_Compatibilities[Container_DolbyVision];
            const char* Profile_NoCompatibility=Container_Profile_Is(".05")?"5":((Container_Profile_Is(".20") && Container_Compatibility.empty())?"20":nullptr); //Profile 20 without compatibility has the VUI of profile 5
            if (Profile_NoCompatibility)
            {
                //Profile 5 VUI is either 1,2,2,2,0 or 1,9,16,15,0, profile 20 VUI is 1,9,16,15,2 with matrix_coeffs 2 tolerated (Dolby Vision Profiles and Levels v1.4) (video_full_range_flag, colour_primaries, transfer_characteristics, matrix_coeffs, chroma_sample_loc_type)
                if (ToAdd_colour_range=="Limited")
                    Fill_Conformance(conformance::DolbyVision_dv_profile_NotPermittedVideoFullRangeFlag, {{"dv_profile", Profile_NoCompatibility}, {"actual", 0}, {"expected", 1}}, {}, Stream_Video, StreamPos_To);
                if (!ToAdd_matrix_coefficients.empty() && ToAdd_matrix_coefficients!="IPT-PQ-C2")
                    Fill_Conformance(conformance::DolbyVision_dv_profile_NotPermittedMatrixCoeffs, {{"dv_profile", Profile_NoCompatibility}, {"actual", ToAdd_matrix_coefficients}, {"expected", "IPT-PQ-C2"}}, {}, Stream_Video, StreamPos_To);
            }
            if (!Container_Compatibility.empty() && DolbyVision_Conformance())
            {
                //The base layer signal compatibility of the configuration against the VUI
                for (size_t i=0; i<DolbyVision_Compatibility_Size; i++)
                    if (DolbyVision_Compatibility[i] && Container_Compatibility==DolbyVision_Compatibility[i])
                        if (const char* Expected=DolbyVision_Compatibility_VUI_Mismatch((int8u)i, ToAdd_transfer_characteristics))
                            Fill_Conformance(conformance::DolbyVision_dv_bl_signal_compatibility_id_MismatchTransferCharacteristics, {{"dv_bl_signal_compatibility_id", Container_Compatibility}, {"actual", ToAdd_transfer_characteristics}, {"expected", Expected}}, {}, Stream_Video, StreamPos_To);
            }
        }
    #else //MEDIAINFO_CONFORMANCE
        (void)ToAdd_colour_range;
        (void)ToAdd_matrix_coefficients;
        (void)ToAdd_transfer_characteristics;
    #endif //MEDIAINFO_CONFORMANCE
}

//---------------------------------------------------------------------------
float64 File__Analyze::Video_FrameRate_Rounded(float64 FrameRate)
{
    float64 FrameRate_Sav=FrameRate;

         if (FrameRate> 9.990 && FrameRate<=10.010) FrameRate=10.000;
    else if (FrameRate>11.984 && FrameRate<=11.994) FrameRate=11.988;
    else if (FrameRate>11.994 && FrameRate<=12.010) FrameRate=12.000;
    else if (FrameRate>14.980 && FrameRate<=14.990) FrameRate=14.985;
    else if (FrameRate>14.990 && FrameRate<=15.010) FrameRate=15.000;
    else if (FrameRate>23.952 && FrameRate<=23.988) FrameRate=23.976;
    else if (FrameRate>23.988 && FrameRate<=24.024) FrameRate=24.000;
    else if (FrameRate>24.975 && FrameRate<=25.025) FrameRate=25.000;
    else if (FrameRate>29.940 && FrameRate<=29.985) FrameRate=29.970;
    else if (FrameRate>29.970 && FrameRate<=30.030) FrameRate=30.000;
    else if (FrameRate>23.952*2 && FrameRate<=23.988*2) FrameRate=23.976*2;
    else if (FrameRate>23.988*2 && FrameRate<=24.024*2) FrameRate=24.000*2;
    else if (FrameRate>24.975*2 && FrameRate<=25.025*2) FrameRate=25.000*2;
    else if (FrameRate>29.940*2 && FrameRate<=29.985*2) FrameRate=29.970*2;
    else if (FrameRate>29.970*2 && FrameRate<=30.030*2) FrameRate=30.000*2;

    if (std::fabs(FrameRate-FrameRate_Sav)>=0.000999999)
        return FrameRate;
    else
        return FrameRate_Sav;
}

//---------------------------------------------------------------------------
void File__Analyze::Video_FrameRate_Rounding(stream_t StreamKind, size_t Pos, size_t Parameter)
{
    Variant Value=Retrieve_Value(StreamKind, Pos, Parameter);
    if (Value.Type()==Variant::Type_Fraction)
        Value=Value.Rounded(Value.Decimals()); //The well known values are detected from the value which is shown
    float64 FrameRate=Video_FrameRate_Rounded(Value.To_float64());
    float64 FrameRate_Sav=Value.To_float64();

    if (FrameRate!=FrameRate_Sav)
        Fill(StreamKind, Pos, Parameter, FrameRate, 3, true);
}

//---------------------------------------------------------------------------
void File__Analyze::Video_BitRate_Rounding(size_t Pos, video Parameter)
{
    if (Video_BitRate_Rounding_Disabled)
        return;

    const Variant Format=Retrieve_Value(Stream_Video, Pos, Video_Format);
    int32u BitRate=Retrieve_Value(Stream_Video, Pos, Parameter);
    int32u BitRate_Sav=BitRate;
    if (Format=="AVC")
    {
        if (BitRate>= 54942720 && BitRate<= 57185280) BitRate= 56064000; //AVC-INTRA50
        if (BitRate>=111390720 && BitRate<=115937280) BitRate=113664000; //AVC-INTRA100
    }

    if (BitRate!=BitRate_Sav)
        Fill(Stream_Video, Pos, Parameter, BitRate, 0, true);
}

//---------------------------------------------------------------------------
void File__Analyze::Audio_BitRate_Rounding(size_t Pos, audio Parameter)
{
    const string Format=Retrieve_Value(Stream_Audio, Pos, Audio_Format).To_UTF8();
    int32u BitRate=Retrieve_Value(Stream_Audio, Pos, Parameter);
    int32u BitRate_Sav=BitRate;
    if (Format.find("MPEG")==0)
    {
        if (BitRate>=   7500 && BitRate<=   8500) BitRate=   8000;
        if (BitRate>=  15000 && BitRate<=  17000) BitRate=  16000;
        if (BitRate>=  23000 && BitRate<=  25000) BitRate=  24000;
        if (BitRate>=  31000 && BitRate<=  33000) BitRate=  32000;
        if (BitRate>=  38000 && BitRate<=  42000) BitRate=  40000;
        if (BitRate>=  46000 && BitRate<=  50000) BitRate=  48000;
        if (BitRate>=  54000 && BitRate<=  58000) BitRate=  56000;
        if (BitRate>=  62720 && BitRate<=  65280) BitRate=  64000;
        if (BitRate>=  78400 && BitRate<=  81600) BitRate=  80000;
        if (BitRate>=  94080 && BitRate<=  97920) BitRate=  96000;
        if (BitRate>= 109760 && BitRate<= 114240) BitRate= 112000;
        if (BitRate>= 125440 && BitRate<= 130560) BitRate= 128000;
        if (BitRate>= 156800 && BitRate<= 163200) BitRate= 160000;
        if (BitRate>= 188160 && BitRate<= 195840) BitRate= 192000;
        if (BitRate>= 219520 && BitRate<= 228480) BitRate= 224000;
        if (BitRate>= 219520 && BitRate<= 228480) BitRate= 224000;
        if (BitRate>= 250880 && BitRate<= 261120) BitRate= 256000;
        if (BitRate>= 282240 && BitRate<= 293760) BitRate= 288000;
        if (BitRate>= 313600 && BitRate<= 326400) BitRate= 320000;
        if (BitRate>= 344960 && BitRate<= 359040) BitRate= 352000;
        if (BitRate>= 376320 && BitRate<= 391680) BitRate= 384000;
        if (BitRate>= 407680 && BitRate<= 424320) BitRate= 416000;
        if (BitRate>= 439040 && BitRate<= 456960) BitRate= 448000;
        if (Retrieve_Value(Stream_Audio, Pos, "BitRate_Mode")=="VBR")
            BitRate=BitRate_Sav; //If VBR, we want the exact value
    }

    else if (Format.find("AC3")==0)
    {
        if (BitRate>=  31000 && BitRate<=  33000) BitRate=  32000;
        if (BitRate>=  39000 && BitRate<=  41000) BitRate=  40000;
        if (BitRate>=  46000 && BitRate<=  50000) BitRate=  48000;
        if (BitRate>=  54000 && BitRate<=  58000) BitRate=  56000;
        if (BitRate>=  62720 && BitRate<=  65280) BitRate=  64000;
        if (BitRate>=  78400 && BitRate<=  81600) BitRate=  80000;
        if (BitRate>=  94080 && BitRate<=  97920) BitRate=  96000;
        if (BitRate>= 109760 && BitRate<= 114240) BitRate= 112000;
        if (BitRate>= 125440 && BitRate<= 130560) BitRate= 128000;
        if (BitRate>= 156800 && BitRate<= 163200) BitRate= 160000;
        if (BitRate>= 188160 && BitRate<= 195840) BitRate= 192000;
        if (BitRate>= 219520 && BitRate<= 228480) BitRate= 224000;
        if (BitRate>= 250880 && BitRate<= 261120) BitRate= 256000;
        if (BitRate>= 313600 && BitRate<= 326400) BitRate= 320000;
        if (BitRate>= 376320 && BitRate<= 391680) BitRate= 384000;
        if (BitRate>= 439040 && BitRate<= 456960) BitRate= 448000;
        if (BitRate>= 501760 && BitRate<= 522240) BitRate= 512000;
        if (BitRate>= 564480 && BitRate<= 587520) BitRate= 576000;
        if (BitRate>= 627200 && BitRate<= 652800) BitRate= 640000;
    }

    else if (Format.find("AAC")==0)
    {
        if (BitRate>=  46000 && BitRate<=  50000) BitRate=  48000;
        if (BitRate>=  64827 && BitRate<=  67473) BitRate=  66150;
        if (BitRate>=  70560 && BitRate<=  73440) BitRate=  72000;
        if (BitRate>=  94080 && BitRate<=  97920) BitRate=  96000;
        if (BitRate>= 129654 && BitRate<= 134946) BitRate= 132300;
        if (BitRate>= 141120 && BitRate<= 146880) BitRate= 144000;
        if (BitRate>= 188160 && BitRate<= 195840) BitRate= 192000;
        if (BitRate>= 259308 && BitRate<= 269892) BitRate= 264600;
        if (BitRate>= 282240 && BitRate<= 293760) BitRate= 288000;
        if (BitRate>= 345744 && BitRate<= 359856) BitRate= 352800;
        if (BitRate>= 376320 && BitRate<= 391680) BitRate= 384000;
        if (BitRate>= 518616 && BitRate<= 539784) BitRate= 529200;
        if (BitRate>= 564480 && BitRate<= 587520) BitRate= 576000;
        if (BitRate>= 648270 && BitRate<= 674730) BitRate= 661500;
    }

    else if (Format=="PCM" || Format=="Qdesign 2")
    {
        if (BitRate>=  62720 && BitRate<=  65280) BitRate=  64000;
        if (BitRate>=  86436 && BitRate<=  89964) BitRate=  88200;
        if (BitRate>= 125440 && BitRate<= 130560) BitRate= 128000;
        if (BitRate>= 172872 && BitRate<= 179928) BitRate= 176400;
        if (BitRate>= 188160 && BitRate<= 195840) BitRate= 192000;
        if (BitRate>= 250880 && BitRate<= 261120) BitRate= 256000;
        if (BitRate>= 345744 && BitRate<= 359856) BitRate= 352800;
        if (BitRate>= 376320 && BitRate<= 391680) BitRate= 384000;
        if (BitRate>= 501760 && BitRate<= 522240) BitRate= 512000;
        if (BitRate>= 691488 && BitRate<= 719712) BitRate= 705600;
        if (BitRate>= 752640 && BitRate<= 783360) BitRate= 768000;
        if (BitRate>=1003520 && BitRate<=1044480) BitRate=1024000;
        if (BitRate>=1128960 && BitRate<=1175040) BitRate=1152000;
        if (BitRate>=1382976 && BitRate<=1439424) BitRate=1411200;
        if (BitRate>=1505280 && BitRate<=1566720) BitRate=1536000;
        if (BitRate>=4515840 && BitRate<=4700160) BitRate=4608000;
        if (BitRate>=6021120 && BitRate<=6266880) BitRate=6144000;
    }

    else if (Format.find("ADPCM")==0
          || Format.find("U-Law")==0)
    {
        if (BitRate>=  42000 && BitRate<=  46000) BitRate=  44100;
        if (BitRate>=  62720 && BitRate<=  65280) BitRate=  64000;
        if (BitRate>=  86436 && BitRate<=  89964) BitRate=  88200;
        if (BitRate>= 125440 && BitRate<= 130560) BitRate= 128000;
        if (BitRate>= 172872 && BitRate<= 179928) BitRate= 176400;
        if (BitRate>= 188160 && BitRate<= 195840) BitRate= 192000;
        if (BitRate>= 250880 && BitRate<= 261120) BitRate= 256000;
        if (BitRate>= 345744 && BitRate<= 359856) BitRate= 352800;
        if (BitRate>= 376320 && BitRate<= 391680) BitRate= 384000;
    }

    if (BitRate!=BitRate_Sav)
        Fill(Stream_Audio, Pos, Parameter, BitRate, 0, true);
}

//---------------------------------------------------------------------------
static const char* const Tags_Format_Names[]=
{
    "ID3v2",
    "APE",
    "Lyrics3",
    "ID3v1",
    "XMP",
    "Exif",
    "IPTC",
    "Photoshop",
};
static_assert(sizeof(Tags_Format_Names)/sizeof(*Tags_Format_Names)==File__Analyze::Tags_Max, "");

//---------------------------------------------------------------------------
static string Tags_Genre(const string& Value)
{
    //Name of a genre given as a number of the ID3v1 list
    if (Value.empty() || Value.size()>=4 || Value[0]<'0' || Value[0]>'9')
        return Value;
    string Name("Genre_");
    Name.append(3-Value.size(), '0');
    Name+=Value;
    return MediaInfoLib::Config.Language_Get(Name);
}

//---------------------------------------------------------------------------
static string Tags_Comparable(const string& Name, const string& Value)
{
    //Same content in another form: list of values in another order or with a value several times, name of the genre or text in upper or lower case, number without leading zeros
    if (Name=="Performer" && Value.find("; ")!=string::npos)
    {
        //List of the artists of Exif, e.g. "Camera owner, John Smith; Photographer, Michael Brown"
        string List(Value);
        Text_Replace_All(List, "; ", " / ");
        return Tags_Comparable(Name, List);
    }
    if (Name=="Keywords" && Value.find_first_of(",;")!=string::npos)
    {
        //Keywords separated by a comma or a semicolon (e.g. "a;b" written by Windows in Exif)
        string List;
        for (size_t Begin=0;;)
        {
            const size_t End=Value.find_first_of(",;", Begin);
            string Item=Value.substr(Begin, End==string::npos?string::npos:(End-Begin));
            Item=Text_Trim(Item);
            if (!Item.empty())
            {
                if (!List.empty())
                    List+=" / ";
                List+=Item;
            }
            if (End==string::npos)
                break;
            Begin=End+1;
        }
        return Tags_Comparable(Name, List);
    }
    if (Value.find(" / ")!=string::npos)
    {
        vector<string> List=Text_Split(Value);
        for (string& Item : List)
            Item=Tags_Comparable(Name, Item);
        sort(List.begin(), List.end());
        List.erase(unique(List.begin(), List.end()), List.end());
        return Text_Join(List);
    }
    if (Name=="Genre")
    {
        return Text_LowerCase(Tags_Genre(Value));
    }
    size_t Zeros=0;
    while (Zeros+1<Value.size() && Value[Zeros]=='0')
        Zeros++;
    if (Zeros && Value.find_first_not_of("0123456789")==string::npos)
        return Value.substr(Zeros);
    return Text_LowerCase(Value);
}

//---------------------------------------------------------------------------
static bool Tags_HasByteFrom(const string& Value, int8u Min)
{
    //In UTF-8, a character after U+007F has a byte from 0x80 and a character after U+00FF has a byte from 0xC4
    for (const char Byte : Value)
        if ((int8u)Byte>=Min)
            return true;
    return false;
}

//---------------------------------------------------------------------------
static size_t Tags_Size_Max(File__Analyze::tags_format Format, const string& Name)
{
    //Size from which a content may be cut by the format, 0 if there is no such limit: in characters for ID3v1,
    //in bytes for IPTC (3 bytes less than the size of the data set, a character of several bytes may not fit)
    switch (Format)
    {
        case File__Analyze::Tags_Id3v1 :
            return 28;
        case File__Analyze::Tags_Iim :
            if (Name=="Performer" || Name=="City" || Name=="Sublocation" || Name=="State" || Name=="CreatorJobTitle" || Name=="JobId" || Name=="Credit" || Name=="Source" || Name=="DescriptionWriter")
                return 29;
            if (Name=="Title" || Name=="Country")
                return 61;
            if (Name=="Headline" || Name=="Instructions")
                return 253;
            if (Name=="Description")
                return 1997;
            return 0;
        default :
            return 0;
    }
}

//---------------------------------------------------------------------------
static bool Tags_Fraction_IsRounded(const string& Long, size_t Long_Pos, const string& Short, size_t Short_Pos, size_t Digits)
{
    //The digits of the short fraction of second are the ones of the long one rounded, e.g. "663" for "662983"
    if (!Digits || Long_Pos+Digits>=Long.size() || Long[Long_Pos+Digits]<'0' || Long[Long_Pos+Digits]>'9')
        return false;
    string Rounded=Long.substr(Long_Pos, Digits);
    if (Long[Long_Pos+Digits]>='5')
    {
        size_t Pos=Digits;
        while (Pos && Rounded[Pos-1]=='9')
            Rounded[--Pos]='0';
        if (!Pos)
            return false; //Up to the next second, not handled
        Rounded[Pos-1]++;
    }
    return !Short.compare(Short_Pos, Digits, Rounded);
}

//---------------------------------------------------------------------------
static bool Tags_Date_FractionAsMilliseconds(const string& Xmp, const string& Exif)
{
    //Same date and time up to the seconds, and the 3 digits of the fraction of second of XMP are the digits of the one of Exif without their trailing zeros
    //read as a count of milliseconds, e.g. ".066" for ".66" or ".001" for ".10", an error of some tools converting Exif to XMP
    if (Xmp.size()<23 || Exif.size()<21 || Xmp.compare(0, 19, Exif, 0, 19) || Xmp[19]!='.' || Exif[19]!='.')
        return false;
    const size_t Xmp_End=min(Xmp.find_first_not_of("0123456789", 20), Xmp.size());
    const size_t Exif_End=min(Exif.find_first_not_of("0123456789", 20), Exif.size());
    if (Xmp_End!=23 || Exif_End==20)
        return false;
    string Digits=Exif.substr(20, Exif_End-20);
    while (Digits.size()>1 && Digits.back()=='0')
        Digits.pop_back();
    if (Digits.size()>3)
        return false;
    string AsMilliseconds;
    AsMilliseconds.append(3-Digits.size(), '0');
    AsMilliseconds+=Digits;
    string AsFraction=Exif.substr(20, Exif_End-20);
    AsFraction.append(3, '0');
    AsFraction.resize(3);
    if (Xmp.compare(20, 3, AsMilliseconds) || AsMilliseconds==AsFraction)
        return false; //Not this error, or the right fraction too
    const string Xmp_Zone=Xmp.substr(23);
    const string Exif_Zone=Exif.substr(Exif_End);
    return Xmp_Zone.empty() || Exif_Zone.empty() || Xmp_Zone==Exif_Zone;
}

//---------------------------------------------------------------------------
static bool Tags_Date_Merge(const string& Date1, const string& Date2, string& Merged, string* Zone_Guessed=nullptr)
{
    //"YYYY", "YYYY-MM", "YYYY-MM-DD", "YYYY-MM-DD hh:mm" or "YYYY-MM-DD hh:mm:ss", then the fraction of second if any, then " UTC" or an offset as "+hh:mm" if any.
    //2 dates are the same date when what is in both is the same (the same instant when both have a time zone), what is only in one of them is a detail: time, seconds, more digits in the fraction of second (cut or rounded in the other one), time zone.
    //Merged is then the first date, so in its time zone, with the details of the second date
    //A date in UTC is also the same date as a date without time zone shifted by a time zone (up to 1 second), a copy of it converted to UTC by a tool with the time zone of the computer: Merged is then the date without time zone, with this time zone, which is deduced (in Zone_Guessed)
    struct date
    {
        size_t Base_Size=0; //Date and time, up to the seconds
        size_t Fraction_Size=0; //With the dot
        bool HasZone=false;
        bool IsUtc=false;
        int64s Minutes=0; //UTC with a time zone, else as if the date is in UTC, only with a time
    };
    const auto Parse=[](const string& Date, date& Parsed)
    {
        const auto Number=[&Date](size_t Pos) { return (int64s)(Date[Pos]-'0')*10+(Date[Pos+1]-'0'); };
        static const char Mask[]="dddd-dd-dd dd:dd:dd";
        size_t Pos=0;
        while (Pos<sizeof(Mask)-1 && Pos<Date.size() && (Mask[Pos]=='d'?(Date[Pos]>='0' && Date[Pos]<='9'):(Date[Pos]==(char)Mask[Pos])))
            Pos++;
        if (Pos!=4 && Pos!=7 && Pos!=10 && Pos!=16 && Pos!=19)
            return false;
        Parsed.Base_Size=Pos;
        if (Pos==19 && Pos<Date.size() && Date[Pos]=='.')
        {
            const size_t End=min(Date.find_first_not_of("0123456789", Pos+1), Date.size());
            if (End==Pos+1)
                return false;
            Parsed.Fraction_Size=End-Pos;
            Pos=End;
        }
        if (Parsed.Base_Size<16)
            return Pos==Date.size();
        int64s Offset=0;
        if (Pos<Date.size())
        {
            if (Date.compare(Pos, string::npos, " UTC"))
            {
                if (Date.size()!=Pos+6 || (Date[Pos]!='+' && Date[Pos]!='-') || Date[Pos+3]!=':' || Date.find_first_not_of("0123456789", Pos+1)!=Pos+3 || Date.find_first_not_of("0123456789", Pos+4)!=string::npos)
                    return false;
                Offset=Number(Pos+1)*60+Number(Pos+4);
                if (Date[Pos]=='-')
                    Offset=-Offset;
            }
            Parsed.HasZone=true;
            Parsed.IsUtc=!Offset;
        }
        const int64s Month=Number(5);
        const int64s Year=Number(0)*100+Number(2)-(Month<=2);
        const int64s Era=(Year>=0?Year:Year-399)/400;
        const int64s YearOfEra=Year-Era*400;
        const int64s Days=Era*146097+YearOfEra*365+YearOfEra/4-YearOfEra/100+(153*(Month+(Month>2?-3:9))+2)/5+Number(8); //In the Gregorian calendar, the day 0 does not matter
        Parsed.Minutes=(Days*24+Number(11))*60+Number(14)-Offset;
        return true;
    };
    date Parsed1, Parsed2;
    if (!Parse(Date1, Parsed1) || !Parse(Date2, Parsed2))
        return false;

    //Date and time, the seconds are compared as they are because the offset of a time zone is in minutes
    const size_t Base_Size=min(Parsed1.Base_Size, Parsed2.Base_Size);
    int64s Shift=0; //Of the date without time zone from the date in UTC
    bool Seconds_AreNotSame=false;
    if (Parsed1.HasZone && Parsed2.HasZone)
    {
        if (Parsed1.Minutes!=Parsed2.Minutes || (Base_Size==19 && Date1.compare(16, 3, Date2, 16, 3)))
            return false;
    }
    else if (Date1.compare(0, Base_Size, Date2, 0, Base_Size))
    {
        //A date without time zone and a date in UTC, both with seconds: the same date when the difference is a time zone (a multiple of 15 minutes, from -12:00 to +14:00), up to 1 second (2 dates written one after the other by the same tool)
        const date& Utc=Parsed1.HasZone?Parsed1:Parsed2;
        const date& Local=Parsed1.HasZone?Parsed2:Parsed1;
        if (!Utc.IsUtc || Utc.Base_Size!=19 || Local.Base_Size!=19)
            return false;
        const auto Seconds=[](const string& Date) { return (int64s)(Date[17]-'0')*10+(Date[18]-'0'); };
        const int64s Difference=(Local.Minutes-Utc.Minutes)*60+Seconds(Parsed1.HasZone?Date2:Date1)-Seconds(Parsed1.HasZone?Date1:Date2);
        Shift=(Difference+(Difference<0?-450:450))/900*15; //Nearest multiple of 15 minutes
        if (!Shift || Shift<-12*60 || Shift>14*60 || Difference-Shift*60<-1 || Difference-Shift*60>1)
            return false;
        Seconds_AreNotSame=Difference!=Shift*60;
    }

    //Fraction of second, not comparable when the seconds are not the same
    const size_t Fraction_Size=min(Parsed1.Fraction_Size, Parsed2.Fraction_Size);
    if (!Seconds_AreNotSame && Date1.compare(Parsed1.Base_Size, Fraction_Size, Date2, Parsed2.Base_Size, Fraction_Size))
    {
        const bool Date1_IsLong=Parsed1.Fraction_Size>Parsed2.Fraction_Size;
        if (Fraction_Size<2 || !(Date1_IsLong?Tags_Fraction_IsRounded(Date1, Parsed1.Base_Size+1, Date2, Parsed2.Base_Size+1, Fraction_Size-1):Tags_Fraction_IsRounded(Date2, Parsed2.Base_Size+1, Date1, Parsed1.Base_Size+1, Fraction_Size-1)))
            return false;
    }

    if (Shift)
    {
        //The date without time zone, with the time zone
        Merged.assign(Parsed1.HasZone?Date2:Date1, 0, 19);
        if (Seconds_AreNotSame)
            Merged.append(Parsed1.HasZone?Date2:Date1, 19, (Parsed1.HasZone?Parsed2:Parsed1).Fraction_Size);
        else if (Parsed1.Fraction_Size<Parsed2.Fraction_Size)
            Merged.append(Date2, Parsed2.Base_Size, Parsed2.Fraction_Size);
        else
            Merged.append(Date1, Parsed1.Base_Size, Parsed1.Fraction_Size);
        const int64s Shift_Abs=Shift<0?-Shift:Shift;
        const int64s Hours=Shift_Abs/60;
        const int64s Minutes=Shift_Abs%60;
        const char Zone[]={Shift<0?'-':'+', (char)('0'+Hours/10), (char)('0'+Hours%10), ':', (char)('0'+Minutes/10), (char)('0'+Minutes%10), '\0'};
        Merged+=Zone;
        if (Zone_Guessed)
            *Zone_Guessed=Zone;
        return true;
    }

    Merged.assign(Date1, 0, Parsed1.Base_Size);
    if (Parsed1.Base_Size<Parsed2.Base_Size)
        Merged.append(Date2, Parsed1.Base_Size, Parsed2.Base_Size-Parsed1.Base_Size);
    if (Parsed1.Fraction_Size<Parsed2.Fraction_Size)
        Merged.append(Date2, Parsed2.Base_Size, Parsed2.Fraction_Size);
    else
        Merged.append(Date1, Parsed1.Base_Size, Parsed1.Fraction_Size);
    if (Parsed1.HasZone)
        Merged.append(Date1, Parsed1.Base_Size+Parsed1.Fraction_Size, string::npos);
    else
        Merged.append(Date2, Parsed2.Base_Size+Parsed2.Fraction_Size, string::npos);
    return true;
}

//---------------------------------------------------------------------------
static int64s Tags_Date_Days(const string& Date)
{
    //Count of days of a date ("YYYY", "YYYY-MM" or "YYYY-MM-DD", then anything), up to the end of the year or of the month when the day is not known, -1 if it is not a date
    const auto IsNumber=[&Date](size_t Pos, size_t Size) { return Date.size()>=Pos+Size && Date.find_first_not_of("0123456789", Pos)>=Pos+Size; };
    const auto Number=[&Date](size_t Pos, size_t Size) { int64s Value=0; for (size_t i=Pos; i<Pos+Size; i++) Value=Value*10+(Date[i]-'0'); return Value; };
    if (!IsNumber(0, 4) || (Date.size()>4 && (Date[4]!='-' || !IsNumber(5, 2) || (Date.size()>7 && (Date[7]!='-' || !IsNumber(8, 2))))))
        return -1;
    const int64s Month=Date.size()>4?Number(5, 2):12;
    const int64s Day=Date.size()>7?Number(8, 2):31;
    if (!Month || Month>12)
        return -1;
    const int64s Year=Number(0, 4)-(Month<=2);
    const int64s Era=(Year>=0?Year:Year-399)/400;
    const int64s YearOfEra=Year-Era*400;
    return Era*146097+YearOfEra*365+YearOfEra/4-YearOfEra/100+(153*(Month+(Month>2?-3:9))+2)/5+Day; //In the Gregorian calendar, the day 0 does not matter
}

//---------------------------------------------------------------------------
static bool Tags_Date_IsMoreRecent(const string& Date1, const string& Date2)
{
    //Date and time "YYYY-MM-DD hh:mm:ss" up to what is in both, compared as they are because a date has not always a time zone (a time zone which is not the same is often a wrong offset written by a tool for the same time);
    //when only one has a time zone (e.g. the date in UTC of PNG and the date in local time of Exif), only when the difference is more than the one of 2 time zones (from -12:00 to +14:00); not more recent when what is in both is the same
    const int64s Days1=Tags_Date_Days(Date1);
    const int64s Days2=Tags_Date_Days(Date2);
    if (Days1<0 || Days2<0)
        return false;
    static const char Mask[]="dddd-dd-dd dd:dd:dd";
    size_t Size=0;
    while (Size<sizeof(Mask)-1 && Size<Date1.size() && Size<Date2.size() && (Mask[Size]=='d'?(Date1[Size]>='0' && Date1[Size]<='9' && Date2[Size]>='0' && Date2[Size]<='9'):(Date1[Size]==(char)Mask[Size] && Date2[Size]==(char)Mask[Size])))
        Size++;
    const auto HasZone=[](const string& Date)
    {
        if (Date.size()>=20 && !Date.compare(Date.size()-4, 4, " UTC"))
            return true;
        const size_t Pos=Date.size()-6;
        return Date.size()>=22 && (Date[Pos]=='+' || Date[Pos]=='-') && Date[Pos+3]==':' && Date.find_first_not_of("0123456789", Pos+1)==Pos+3 && Date.find_first_not_of("0123456789", Pos+4)==string::npos;
    };
    if (HasZone(Date1)!=HasZone(Date2))
    {
        const auto Number=[](const string& Date, size_t Pos) { return (int64s)(Date[Pos]-'0')*10+(Date[Pos+1]-'0'); };
        const int64s Difference=Size>=16?(((Days1-Days2)*24+Number(Date1, 11)-Number(Date2, 11))*60+Number(Date1, 14)-Number(Date2, 14)):(Days1-Days2)*24*60; //In minutes
        if (Difference>=-26*60 && Difference<=26*60)
            return false;
    }
    return Date1.compare(0, Size, Date2, 0, Size)>0;
}

//---------------------------------------------------------------------------
static bool Tags_Date_Difference(const string& Date1, const string& Date2, int64s& Difference)
{
    //Difference in seconds between 2 dates with a time up to the seconds and a time zone, false if one of them has not them
    const auto Instant=[](const string& Date, int64s& Seconds)
    {
        const int64s Days=Tags_Date_Days(Date);
        if (Days<0 || Date.size()<19 || Date[10]!=' ' || Date[13]!=':' || Date[16]!=':')
            return false;
        for (const size_t Pos : { 11, 12, 14, 15, 17, 18 })
            if (Date[Pos]<'0' || Date[Pos]>'9')
                return false;
        size_t End=19;
        if (End<Date.size() && Date[End]=='.')
            End=min(Date.find_first_not_of("0123456789", End+1), Date.size());
        int64s Offset;
        if (!Date.compare(End, string::npos, " UTC"))
            Offset=0;
        else if (Date.size()==End+6 && (Date[End]=='+' || Date[End]=='-') && Date[End+3]==':' && Date.find_first_not_of("0123456789", End+1)==End+3 && Date.find_first_not_of("0123456789", End+4)==string::npos)
        {
            Offset=((Date[End+1]-'0')*10+(Date[End+2]-'0'))*60+(Date[End+4]-'0')*10+(Date[End+5]-'0');
            if (Date[End]=='-')
                Offset=-Offset;
        }
        else
            return false;
        const auto Number=[&Date](size_t Pos) { return (int64s)(Date[Pos]-'0')*10+(Date[Pos+1]-'0'); };
        Seconds=((Days*24+Number(11))*60+Number(14)-Offset)*60+Number(17);
        return true;
    };
    int64s Seconds1, Seconds2;
    if (!Instant(Date1, Seconds1) || !Instant(Date2, Seconds2))
        return false;
    Difference=Seconds1>Seconds2?Seconds1-Seconds2:Seconds2-Seconds1;
    return true;
}

//---------------------------------------------------------------------------
static bool Tags_IsPicasa(const string& Value)
{
    //Name of Picasa, with its version if any (e.g. "Picasa 3.0")
    return !Value.compare(0, 6, "Picasa") && (Value.size()==6 || (Value.size()>7 && Value[6]==' ' && Value.find_first_not_of("0123456789.", 7)==string::npos));
}

//---------------------------------------------------------------------------
void File__Analyze::Merge_Tags(File__Analyze &ToAdd, tags_format Format)
{
    ToAdd.Streams_Finish_Tags(); //Tags in these tags, not yet merged if their parser is not finished
    if (!ToAdd.Count_Get(Stream_General))
        return;

    const auto Add=[this](const tags_item& Item, size_t Size)
    {
        //Several blocks in the same format: the first one has priority
        for (size_t Pos=0; Pos<Size; Pos++)
            if (Tags_ToMerge[Pos].Format==Item.Format && Tags_ToMerge[Pos].Name==Item.Name)
                return;
        Tags_ToMerge.push_back(Item);
        Tags_ToMerge.back().IsFilled=false;
    };

    //Content of these tags, without the content from tags in these tags
    set<string> FromTags;
    for (const tags_item& Item : ToAdd.Tags_ToMerge)
        if (Item.IsFilled)
            FromTags.insert(Item.Name);
    const size_t Items_Size=Tags_ToMerge.size();
    const size_t Size=ToAdd.Count_Get(Stream_General, 0);
    const size_t Size_NotExtra=MediaInfoLib::Config.Info_Get(Stream_General).size();
    for (size_t Pos=General_Format+1; Pos<Size; Pos++)
    {
        const string& Value=ToAdd.Retrieve_Value(Stream_General, 0, Pos).To_UTF8();
        if (Value.empty())
            continue;
        tags_item Item;
        Item.Format=Format;
        Item.Name=ToAdd.Retrieve(Stream_General, 0, Pos, Info_Name).To_UTF8();
        if (FromTags.find(Item.Name)!=FromTags.end())
            continue;
        if (Pos>=Size_NotExtra)
            Item.Options=ToAdd.Retrieve(Stream_General, 0, Pos, Info_Options).To_UTF8();
        Item.Value=Value;
        Add(Item, Items_Size);
    }

    //Tags in these tags, in their own format
    const size_t Items_Size_WithContent=Tags_ToMerge.size();
    for (const tags_item& Item : ToAdd.Tags_ToMerge)
        Add(Item, Item.Format==Format?Items_Size_WithContent:Items_Size);
}

//---------------------------------------------------------------------------
static void Tags_Application_Add(vector<string>& List, const string& Value)
{
    //Product of an application, without the operating system at the end: its version (the first word beginning with a digit, or a version in parentheses) and the words of its name (in lower case and sorted, without the details after the version)
    //e.g. "23.5" and "adobe photoshop" for "Adobe Photoshop 23.5 (20220817.m.1861 1a0a147) (Macintosh)", "10.0" and "adobe classic lightroom photoshop" for "Adobe Photoshop Lightroom 10.0 Classic", "7.0" and "adobe cs5 indesign" for "Adobe InDesign CS5 (7.0)"
    struct product
    {
        string Version;
        string Version_Prefixed; //Version with a prefix, also after the version (e.g. "01.00" for "NIKON Z 30 Ver.01.00", whose version is "30")
        vector<string> Names;
        size_t Size; //Of the application without the operating system
        bool HasVersionPrefix=false; //e.g. "Ver.1.20"
    };
    const auto IsDigit=[](Char Value) {return Value>='0' && Value<='9';};
    const auto Product=[&IsDigit](const string& Application)
    {
        static const char* const OperatingSystems[]={" (Android)", " (Macintosh)", " (Windows)"};
        product Result;
        Result.Size=Application.size();
        for (const char* OperatingSystem : OperatingSystems)
        {
            const size_t OperatingSystem_Size=char_traits<char>::length(OperatingSystem);
            if (Application.size()>OperatingSystem_Size && !Application.compare(Application.size()-OperatingSystem_Size, OperatingSystem_Size, OperatingSystem))
            {
                Result.Size-=OperatingSystem_Size;
                break;
            }
        }
        for (size_t Pos=Application.find_first_not_of(' '); Pos<Result.Size;)
        {
            const size_t End=min(Application.find(' ', Pos), Result.Size);
            string Word=Application.substr(Pos, End-Pos);
            Pos=Application.find_first_not_of(' ', End);

            //Version with a prefix, e.g. "Ver.1.20", "V1.0", "Ver. 1.00", "Ver.T2.10.gb"
            size_t Prefix=0;
            if ((Word[0]=='V' || Word[0]=='v') && Word.size()>=3 && (Word[1]=='E' || Word[1]=='e') && (Word[2]=='R' || Word[2]=='r'))
                Prefix=3;
            else if (Word[0]=='V' || Word[0]=='v')
                Prefix=1;
            if (Prefix && Prefix<Word.size() && Word[Prefix]=='.')
                Prefix++;
            const bool IsPrefixed=Prefix && (Prefix==Word.size() || IsDigit(Word[Prefix]) || Prefix==4);
            if (IsPrefixed && Prefix<Word.size())
                Result.Version_Prefixed=Word.substr(Prefix);

            if (Result.Version.empty())
            {
                if (IsPrefixed)
                {
                    Result.HasVersionPrefix=true;
                    if (Prefix<Word.size())
                        Result.Version=Word.substr(Prefix);
                    continue;
                }

                if (IsDigit(Word[0]))
                {
                    Result.Version=Word;
                    continue;
                }
                if (Word.size()>2 && Word[0]=='(' && IsDigit(Word[1]) && Word[Word.size()-1]==')')
                {
                    Result.Version=Word.substr(1, Word.size()-2);
                    continue;
                }
            }
            else if (Word[0]=='(' || Word.find_first_of("0123456789")!=string::npos)
                continue; //Details of the version, e.g. a build number
            Word=Text_LowerCase(Word);
            Result.Names.push_back(Word);
        }
        sort(Result.Names.begin(), Result.Names.end());
        return Result;
    };

    //Same product: same name with the same version or with a version having less details (e.g. "2.10" and "2.10.30"), same version with a name in another form (e.g. "Adobe InDesign CS5 (7.0)" and "Adobe InDesign 7.0"), or a firmware with only its version (e.g. "Ver.1.20" and "NIKON D4S Ver.1.20")
    const auto IsSameProduct=[](const product& Product1, const product& Product2)
    {
        if (Product1.Names.empty() || Product2.Names.empty())
        {
            //A firmware with only its version: the same version, also after a number of the name (e.g. "Ver.01.00" and "NIKON Z 30 Ver.01.00")
            const product& Firmware=Product1.Names.empty()?Product1:Product2;
            const product& Other=Product1.Names.empty()?Product2:Product1;
            return Firmware.HasVersionPrefix && !Firmware.Version.empty() && (Firmware.Version==Other.Version || Firmware.Version==Other.Version_Prefixed);
        }
        if (Product1.Names!=Product2.Names)
        {
            if (Product1.Version.empty() || Product1.Version!=Product2.Version)
                return false;
            const auto WithoutDigits=[](const vector<string>& Names)
            {
                vector<string> Result;
                for (const string& Name : Names)
                    if (Name.find_first_of("0123456789")==string::npos)
                        Result.push_back(Name);
                return Result;
            };
            const vector<string> Names1=WithoutDigits(Product1.Names);
            return !Names1.empty() && Names1==WithoutDigits(Product2.Names);
        }
        const bool Version1_IsLonger=Product1.Version.size()>Product2.Version.size();
        const string& Short=Version1_IsLonger?Product2.Version:Product1.Version;
        const string& Long=Version1_IsLonger?Product1.Version:Product2.Version;
        return !Long.compare(0, Short.size(), Short) && (Short.empty() || Long.size()==Short.size() || Long[Short.size()]=='.');
    };

    string Application(Value);
    Application=Text_Trim(Application);
    if (Application.empty())
        return;
    const product Application_Product=Product(Application);
    for (string& Item : List)
    {
        if (Item==Application)
            return;

        //Same product on the same operating system: kept once, with the most details (a firmware with only its version is kept, so it is named from the hardware as when it is alone)
        const product Item_Product=Product(Item);
        if (!IsSameProduct(Application_Product, Item_Product))
            continue;
        const bool Application_HasOperatingSystem=Application_Product.Size<Application.size();
        const bool Item_HasOperatingSystem=Item_Product.Size<Item.size();
        if (Application_HasOperatingSystem && Item_HasOperatingSystem && Application.compare(Application_Product.Size, string::npos, Item, Item_Product.Size, string::npos))
            continue; //Another operating system
        if (Item_Product.Names.empty())
            return;
        if (Application_Product.Names.empty())
            Item=Application;
        else if (Application_Product.Version.size()>Item_Product.Version.size() || (Application_Product.Version.size()==Item_Product.Version.size() && Application_Product.Size>Item_Product.Size))
        {
            //More details in this one, with the operating system of the other one if it has none
            const string OperatingSystem=(!Application_HasOperatingSystem && Item_HasOperatingSystem)?Item.substr(Item_Product.Size):string();
            Item=Application+OperatingSystem;
        }
        else if (Application_HasOperatingSystem && !Item_HasOperatingSystem)
            Item+=Application.substr(Application_Product.Size);
        return;
    }
    List.push_back(Application);
}

//---------------------------------------------------------------------------
void File__Analyze::Streams_Finish_Tags()
{
    if (Tags_ToMerge.empty())
        return;
    if (!Count_Get(Stream_General))
        Stream_Prepare(Stream_General);

    auto Truncated=[](const string& Value)
    {
        string Text(Value);
        if (Text.size()>64)
        {
            size_t Size=61;
            while (Size && (Text[Size]&0xC0)==0x80)
                Size--; //Not in the middle of a character
            Text.resize(Size);
            Text+="...";
        }
        return Text;
    };
    auto Tags_Mismatch_Args=[&Truncated](const string& Format_Name, const string& Name, const string& Expected_Format_Name, const string& Actual, const string& Expected)
    {
        //A sub-field ending with a digit gets a "_", the digit is not an index
        auto SubField=[](string Value)
        {
            if (!Value.empty() && Value.back()>='0' && Value.back()<='9')
                Value+='_';
            return Value;
        };
        conformance::args Args{{"format_field", SubField(Format_Name)}, {"name_field", SubField(Name)}, {"format", Format_Name}, {"name", Name}};
        if (!Expected_Format_Name.empty())
            Args.push_back({"expected_format", Expected_Format_Name});
        Args.push_back({"actual", Truncated(Actual)});
        Args.push_back({"expected", Truncated(Expected)});
        return Args;
    };

    auto Duration_Seconds=[this]()
    {
        //Duration of the file, from the streams when the one of the file is not yet known
        float64 Duration=Retrieve_Value(Stream_General, 0, General_Duration);
        for (const stream_t StreamKind : { Stream_Video, Stream_Audio, Stream_Text, Stream_Other })
            for (size_t StreamPos=0; StreamPos<Count_Get(StreamKind); StreamPos++)
                Duration=max(Duration, Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Duration)).To_float64());
        return float64_int64s(Duration/1000, false);
    };

    static const size_t Titles[]={General_Title, General_Title_More, General_Title_Url, General_Movie, General_Movie_More, General_Movie_Url, General_Movie_Country, General_Track, General_Track_More, General_Track_Url};
    const size_t Titles_Size=sizeof(Titles)/sizeof(*Titles);
    map<string, tags_format> Sources; //Format a parameter is filled from, a parameter which is not there is filled from the container

    //Writing application with XMP: the one of the container, the last tool of the history of XMP, the one of Exif, then the creator tool of XMP, which is the first known tool
    //All are kept, the last tool which wrote the file first, and a tool given several times is kept once (with the most details); a firmware of a camera is handled by the curation
    bool Applications_AreMerged=false;
    if (!IsSub) //Else merged by the parser these tags are given to
    {
        tags_item* Xmp_Last=nullptr;
        tags_item* Xmp_Creator=nullptr;
        tags_item* Exif=nullptr;
        for (tags_item& Item : Tags_ToMerge)
        {
            if (Item.Format==Tags_Xmp && Item.Name=="Encoded_Application_Last")
                Xmp_Last=&Item;
            else if (Item.Format==Tags_Xmp && Item.Name=="Encoded_Application")
                Xmp_Creator=&Item;
            else if (Item.Format==Tags_Exif && Item.Name=="Encoded_Application")
                Exif=&Item;
        }
        if (Xmp_Last || Xmp_Creator)
        {
            vector<string> List;
            Tags_Application_Add(List, Retrieve_Value(Stream_General, 0, General_Encoded_Application).To_UTF8());
            if (Xmp_Last)
                Tags_Application_Add(List, Xmp_Last->Value);
            if (Exif)
                Tags_Application_Add(List, Exif->Value);
            if (Xmp_Creator)
                Tags_Application_Add(List, Xmp_Creator->Value);
            string Applications;
            for (const string& Application : List)
            {
                if (!Applications.empty())
                    Applications+=" / ";
                Applications+=Application;
            }
            if (!Applications.empty())
                Fill(Stream_General, 0, General_Encoded_Application, Applications, true);
            for (tags_item* Item : { Xmp_Last, Xmp_Creator, Exif })
                if (Item)
                    Item->IsFilled=true;
            Applications_AreMerged=true;
        }
    }

    //A scanner writes the date of the scan as the date of the original and as the date of the digitization: when another tag format has an older date of the original
    //(e.g. the date of the photo in IPTC), the date of the original of these tags is only the date of the digitization
    vector<const tags_item*> Digitizations;
    {
        int64s Original_Days=-1;
        for (const tags_item& Item : Tags_ToMerge)
            if (Item.Name=="Recorded_Date")
            {
                const int64s Days=Tags_Date_Days(Item.Value);
                if (Days>=0 && (Original_Days<0 || Days<Original_Days))
                    Original_Days=Days;
            }
        for (const tags_item& Item : Tags_ToMerge)
            if (Item.Name=="Recorded_Date" && Tags_Date_Days(Item.Value)>Original_Days+1) //More than 1 day, not a difference of time zone
                for (const tags_item& Digitization : Tags_ToMerge)
                {
                    string Merged;
                    if (Digitization.Format==Item.Format && Digitization.Name=="Mastered_Date" && Tags_Date_Merge(Item.Value, Digitization.Value, Merged))
                        Digitizations.push_back(&Item);
                }
    }

    const auto File_Offset_Save=File_Offset;
    File_Offset=(int64u)-1-(Buffer_Offset+Element_Offset); //The conformance errors are about several parts of the file, no offset is provided
    string Picasa; //Name of Picasa written as author
    for (size_t Format=0; Format<Tags_Max; Format++)
    {
        if (!IsSub)
        {
            //A title may be the name of a track or of a movie, it is then from the same tags
            bool WasEmpty[Titles_Size];
            for (size_t Pos=0; Pos<Titles_Size; Pos++)
                WasEmpty[Pos]=Retrieve_IsEmpty(Stream_General, 0, Titles[Pos]);
            Tags();
            for (size_t Pos=0; Format && Pos<Titles_Size; Pos++)
                if (WasEmpty[Pos] && !Retrieve_IsEmpty(Stream_General, 0, Titles[Pos]))
                    Sources[MediaInfoLib::Config.Info_Get(Stream_General, Titles[Pos], Info_Name)]=(tags_format)(Format-1);
        }
        for (tags_item& Item : Tags_ToMerge)
        {
            if (Item.Format!=Format)
                continue;
            const char* Name=Item.Name.c_str();
            if (Item.Name=="Encoded_Application_Last" || (Applications_AreMerged && Item.Name=="Encoded_Application" && (Format==Tags_Xmp || Format==Tags_Exif)))
                continue; //Already merged

            //A parameter about another parameter (e.g. "Rating/5Stars" about "Rating") is from the same tags as this other parameter
            if (!Item.Options.empty())
            {
                const size_t Separator=Item.Name.rfind('/');
                if (Separator!=string::npos)
                {
                    const string Parent=Item.Name.substr(0, Separator);
                    const auto Parent_Source=Sources.find(Parent);
                    if (!Retrieve_IsEmpty(Stream_General, 0, Parent.c_str()) && (Parent_Source==Sources.end() || Parent_Source->second!=Format))
                        continue;
                }
            }
            if (std::find(Digitizations.begin(), Digitizations.end(), &Item)!=Digitizations.end())
                continue; //Date of the digitization, see above
            if (Item.Name=="Performer" && Tags_IsPicasa(Item.Value))
            {
                //Picasa writes its name as author (by-line of IPTC, artist of Exif, creator of XMP), it is the tool and not the creator of the content, see below
                if (Picasa.size()<Item.Value.size())
                    Picasa=Item.Value; //With its version if any
                Item.IsFilled=true;
                continue;
            }

            const string Current=Retrieve_Value(Stream_General, 0, Name).To_UTF8();
            if (Current.empty())
            {
                Fill(Stream_General, 0, Name, Item.Value);
                if (!Item.Options.empty())
                    Fill_SetOptions(Stream_General, 0, Name, Item.Options.c_str());
                Sources[Item.Name]=Item.Format;
                Item.IsFilled=true;
                continue;
            }
            if (Current==Item.Value || Tags_Comparable(Item.Name, Current)==Tags_Comparable(Item.Name, Item.Value))
                continue;

            //A content which is the start of the other one is the same content for a date (it has less details) and for a field with a maximal size in its format (ID3v1, IPTC), the longer content is then used
            const auto Source=Sources.find(Item.Name);
            const bool Current_IsShort=Current.size()<Item.Value.size();
            const string& Short=Current_IsShort?Current:Item.Value;
            const string& Long=Current_IsShort?Item.Value:Current;
            const bool IsDate=Item.Name.size()>5 && !Item.Name.compare(Item.Name.size()-5, 5, "_Date");
            if (IsDate && Format==Tags_Exif && Source!=Sources.end() && Source->second==Tags_Xmp && Tags_Date_FractionAsMilliseconds(Current, Item.Value))
            {
                //The fraction of second of XMP is the one of Exif read as a count of milliseconds, an error of the tool converting Exif to XMP: Exif has priority and XMP is not conform
                if (!IsSub)
                    Fill_Conformance(conformance::Tags_Value_Mismatch, Tags_Mismatch_Args(Tags_Format_Names[Tags_Xmp], Item.Name, Tags_Format_Names[Tags_Exif], Current, Item.Value));
                Fill(Stream_General, 0, Name, Item.Value, true);
                Sources[Item.Name]=Item.Format;
                Item.IsFilled=true;
                continue;
            }
            if (Format==Tags_Exif && Source!=Sources.end() && Source->second==Tags_Xmp && !Item.Name.compare(0, 16, "Encoded_Hardware"))
            {
                //The camera is written by itself in the TIFF tags, XMP has a copy of them which is sometimes not the same (e.g. a placeholder or a code name): Exif has priority and XMP is not conform
                if (!IsSub)
                    Fill_Conformance(conformance::Tags_Value_Mismatch, Tags_Mismatch_Args(Tags_Format_Names[Tags_Xmp], Item.Name, Tags_Format_Names[Tags_Exif], Current, Item.Value));
                Fill(Stream_General, 0, Name, Item.Value, true);
                Sources[Item.Name]=Item.Format;
                Item.IsFilled=true;
                continue;
            }
            if (IsDate)
            {
                //Same date with other details or in another time zone, the details of both are shown
                string Merged, Zone_Guessed;
                if (Tags_Date_Merge(Current, Item.Value, Merged, &Zone_Guessed))
                {
                    if (!Zone_Guessed.empty())
                    {
                        //A date in UTC in XMP is then a copy of the date without time zone converted to UTC with an assumed time zone (e.g. the one of the computer, which is not always the one of the camera), which XMP does not permit: XMP is not conform, and the time zone is not known
                        //Else the dates are conform, e.g. the date of the last modification of PNG, which is in UTC, and the one of Exif, which is in local time, written by the same tool
                        const bool Item_IsUtc=!Merged.compare(0, 19, Current, 0, 19);
                        const bool Utc_IsXmp=Item_IsUtc?(Format==Tags_Xmp):(Source!=Sources.end() && Source->second==Tags_Xmp);
                        if (Utc_IsXmp)
                        {
                            if (!IsSub)
                            {
                                const string Other=Item_IsUtc?(Source==Sources.end()?Retrieve_Value(Stream_General, 0, General_Format).To_UTF8():string(Tags_Format_Names[Source->second])):string(Tags_Format_Names[Format]);
                                Fill_Conformance(conformance::Tags_Value_MismatchUtcConversion, Tags_Mismatch_Args(Tags_Format_Names[Tags_Xmp], Item.Name, Other, Item_IsUtc?Item.Value:Current, Item_IsUtc?Current:Item.Value));
                            }
                            Merged.resize(Merged.size()-Zone_Guessed.size());
                        }
                    }
                    if (Merged!=Current)
                    {
                        Fill(Stream_General, 0, Name, Merged, true);
                        if (Merged==Item.Value)
                        {
                            Sources[Item.Name]=Item.Format;
                            Item.IsFilled=true;
                        }
                    }
                    continue;
                }

                //The date of the container and the date of the tags written when the file is finished (e.g. XMP written by the tool which exported the file): the same date when their difference is up to the duration of the file, with a margin of 1 minute as the writing is sometimes slower than real time
                int64s Difference;
                if (Source==Sources.end() && Tags_Date_Difference(Current, Item.Value, Difference) && Difference-60<=Duration_Seconds())
                    continue;

                //Not the same date
                //The date of the last modification is sometimes updated by a tool in one tag format only: the most recent one is used
                //The dates of the original and of the digitization are written by the camera itself in Exif, XMP has a copy of them which is sometimes not the same (e.g. the time of an edit): Exif has priority
                //The other tag format is not conform
                const bool IsMoreRecent=Item.Name=="Encoded_Date" && Source!=Sources.end() && Tags_Date_IsMoreRecent(Item.Value, Current);
                if (IsMoreRecent || (Format==Tags_Exif && Source!=Sources.end() && Source->second==Tags_Xmp && (Item.Name=="Recorded_Date" || Item.Name=="Mastered_Date")))
                {
                    if (!IsSub)
                        Fill_Conformance(conformance::Tags_Value_Mismatch, Tags_Mismatch_Args(Tags_Format_Names[Source->second], Item.Name, Tags_Format_Names[Format], Current, Item.Value));
                    Fill(Stream_General, 0, Name, Item.Value, true);
                    Sources[Item.Name]=Item.Format;
                    Item.IsFilled=true;
                    continue;
                }
            }
            //Also with ".." at the end instead of the end of the content, and for another audio tag format with the maximal size of ID3v1 (a copy of the content of ID3v1, e.g. APE tags made from the ID3v1 tags)
            const bool Short_IsStart=!Long.compare(0, Short.size(), Short);
            if (Short_IsStart || (!IsDate && Short.size()>2 && !Short.compare(Short.size()-2, 2, "..") && !Long.compare(0, Short.size()-2, Short, 0, Short.size()-2)))
            {
                if (Short_IsStart && IsDate && (Long[Short.size()]<'0' || Long[Short.size()]>'9'))
                {
                    if (Current_IsShort)
                    {
                        Fill(Stream_General, 0, Name, Item.Value, true);
                        Sources[Item.Name]=Item.Format;
                        Item.IsFilled=true;
                    }
                    continue;
                }
                const tags_format Short_Format=Current_IsShort?(Source==Sources.end()?Tags_Max:Source->second):(tags_format)Format;
                size_t Size_Max=Tags_Size_Max(Short_Format, Item.Name);
                if (!Size_Max && Short_Format<Tags_Id3v1 && (Item.Name=="Title" || Item.Name=="Track" || Item.Name=="Performer" || Item.Name=="Album" || Item.Name=="Comment"))
                    Size_Max=Tags_Size_Max(Tags_Id3v1, Item.Name);
                if (Size_Max && (Short_Format==Tags_Iim?Short.size():Text_Length(Short))>=Size_Max)
                {
                    if (Current_IsShort)
                    {
                        Fill(Stream_General, 0, Name, Item.Value, true);
                        Sources[Item.Name]=Item.Format;
                        Item.IsFilled=true;
                        if (Item.Name=="Title")
                        {
                            //The name of the track or of the movie made from the title (see Tags()) is the same content
                            for (const size_t Parameter : {(size_t)General_Track, (size_t)General_Movie})
                                if (Retrieve_Value(Stream_General, 0, Parameter)==Current)
                                    Fill(Stream_General, 0, Parameter, Item.Value, true);
                        }
                    }
                    continue;
                }
            }

            //ID3v1 has no character encoding: a text with characters which are not in ASCII is in a code page which is not known when the text of the other format has characters which are not in ISO-8859-1, it is not comparable and the text of the other format is used
            if (Format==Tags_Id3v1)
            {
                if (Tags_HasByteFrom(Item.Value, 0x80) && Tags_HasByteFrom(Current, 0xC4))
                    continue;
                if (Item.Name=="Genre" && Item.Value=="12")
                    continue; //"Other", for a genre which is not in the list of ID3v1
            }
            else if (Source!=Sources.end() && Source->second==Tags_Id3v1 && Tags_HasByteFrom(Current, 0x80) && Tags_HasByteFrom(Item.Value, 0xC4))
            {
                Fill(Stream_General, 0, Name, Item.Value, true);
                Sources[Item.Name]=Item.Format;
                Item.IsFilled=true;
                continue;
            }

            //Not the same content, which is expected for the tool: each part of the file may be written by another one
            if (!Item.Name.compare(0, 19, "Encoded_Application") || !Item.Name.compare(0, 15, "Encoded_Library"))
                continue;
            //Not the same content, which is expected for the user comment of Exif: it is not the comment of the file
            if (Item.Name=="Comment" && (Format==Tags_Exif || (Source!=Sources.end() && Source->second==Tags_Exif)))
                continue;
            if (IsSub)
                continue; //Compared by the parser these tags are given to
            const string Format_Name=Tags_Format_Names[Format];
            const string Other=Source==Sources.end()?Retrieve_Value(Stream_General, 0, General_Format).To_UTF8():string(Tags_Format_Names[Source->second]);
            const bool IsGenre=Item.Name=="Genre"; //Shown with its name when it is a number of the list of ID3v1
            Fill_Conformance(conformance::Tags_Value_Mismatch, Tags_Mismatch_Args(Format_Name, Item.Name, Other, IsGenre?Tags_Genre(Item.Value):Item.Value, IsGenre?Tags_Genre(Current):Current));
        }
    }
    if (!Picasa.empty())
    {
        //Picasa is a writing application, the last tool which wrote the file
        const string& Applications=Retrieve_Value(Stream_General, 0, General_Encoded_Application).To_UTF8();
        if (Applications.find("Picasa")==string::npos)
            Fill(Stream_General, 0, General_Encoded_Application, Applications.empty()?Picasa:(Picasa+" / "+Applications), true);
    }
    File_Offset=File_Offset_Save;
    if (!IsSub)
        Tags_ToMerge.clear(); //Else they are also for the parser the tags of this parser are given to, in their own format
}

//---------------------------------------------------------------------------
void File__Analyze::Tags()
{
    //Integrity
    if (!Count_Get(Stream_General))
        return;

    //-Movie/Album
    if (!Retrieve_IsEmpty(Stream_General, 0, General_Title) && Retrieve_IsEmpty(Stream_General, 0, General_Movie) && Retrieve_IsEmpty(Stream_General, 0, General_Track))
    {
        if (Count_Get(Stream_Video) && Retrieve_IsEmpty(Stream_General, 0, General_Collection))
            Fill(Stream_General, 0, General_Movie, Retrieve_Value(Stream_General, 0, General_Title).To_UTF8());
        else if (Count_Get(Stream_Audio))
            Fill(Stream_General, 0, General_Track, Retrieve_Value(Stream_General, 0, General_Title).To_UTF8());
    }
    if (!Retrieve_IsEmpty(Stream_General, 0, General_Title_More) && Retrieve_IsEmpty(Stream_General, 0, General_Movie_More) && Retrieve_IsEmpty(Stream_General, 0, General_Track_More))
    {
        if (Count_Get(Stream_Video) && Retrieve_IsEmpty(Stream_General, 0, General_Collection))
            Fill(Stream_General, 0, General_Movie_More, Retrieve_Value(Stream_General, 0, General_Title_More).To_UTF8());
        else if (Count_Get(Stream_Audio))
            Fill(Stream_General, 0, General_Track_More, Retrieve_Value(Stream_General, 0, General_Title_More).To_UTF8());
    }
    if (!Retrieve_IsEmpty(Stream_General, 0, General_Title_Url) && Retrieve_IsEmpty(Stream_General, 0, General_Movie_Url) && Retrieve_IsEmpty(Stream_General, 0, General_Track_Url))
    {
        if (Count_Get(Stream_Video) && Retrieve_IsEmpty(Stream_General, 0, General_Collection))
            Fill(Stream_General, 0, General_Movie_Url, Retrieve_Value(Stream_General, 0, General_Title_Url).To_UTF8());
        else if (Count_Get(Stream_Audio))
            Fill(Stream_General, 0, General_Track_Url, Retrieve_Value(Stream_General, 0, General_Title_Url).To_UTF8());
    }
    if (!Retrieve_IsEmpty(Stream_General, 0, General_Country) && Retrieve_IsEmpty(Stream_General, 0, General_Movie_Country))
    {
        if (Count_Get(Stream_Video) && Retrieve_IsEmpty(Stream_General, 0, General_Collection))
            Fill(Stream_General, 0, General_Movie_Country, Retrieve_Value(Stream_General, 0, General_Country));
    }

    //-Title
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title) && !Retrieve_IsEmpty(Stream_General, 0, General_Movie))
        Fill(Stream_General, 0, General_Title, Retrieve_Value(Stream_General, 0, General_Movie));
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title) && !Retrieve_IsEmpty(Stream_General, 0, General_Track))
        Fill(Stream_General, 0, General_Title, Retrieve_Value(Stream_General, 0, General_Track));
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title_More) && !Retrieve_IsEmpty(Stream_General, 0, General_Movie_More))
        Fill(Stream_General, 0, General_Title_More, Retrieve_Value(Stream_General, 0, General_Movie_More));
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title_More) && !Retrieve_IsEmpty(Stream_General, 0, General_Track_More))
        Fill(Stream_General, 0, General_Title_More, Retrieve_Value(Stream_General, 0, General_Track_More));
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title_Url) && !Retrieve_IsEmpty(Stream_General, 0, General_Movie_Url))
        Fill(Stream_General, 0, General_Title_Url, Retrieve_Value(Stream_General, 0, General_Movie_Url));
    if (Retrieve_IsEmpty(Stream_General, 0, General_Title_Url) && !Retrieve_IsEmpty(Stream_General, 0, General_Track_Url))
        Fill(Stream_General, 0, General_Title_Url, Retrieve_Value(Stream_General, 0, General_Track_Url));

    //-Genre
    const string Genre=Tags_Genre(Retrieve_Value(Stream_General, 0, General_Genre).To_UTF8());
    if (Genre!=Retrieve_Value(Stream_General, 0, General_Genre).To_UTF8())
        Fill(Stream_General, 0, General_Genre, Genre, true);
}

//***************************************************************************
// Internal Functions
//***************************************************************************

//---------------------------------------------------------------------------
//Duration
void File__Analyze::Duration_Duration123(stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (Retrieve_IsEmpty(StreamKind, StreamPos, Parameter)
     || (StreamKind==Stream_Audio && (Parameter==Audio_Interleave_Duration || Parameter==Audio_Interleave_Preload))) //Exception: string is built also from frame rate, already computed. TODO: check behavior with MIXML input
        return;

    //Clearing old data
    Clear(StreamKind, StreamPos, Parameter+1);
    Clear(StreamKind, StreamPos, Parameter+2);
    Clear(StreamKind, StreamPos, Parameter+3);
    Clear(StreamKind, StreamPos, Parameter+4);
    Clear(StreamKind, StreamPos, Parameter+5);
    Clear(StreamKind, StreamPos, Parameter+6);

    //Retrieving multiple values
    const auto List=Values_Split(Retrieve_Value(StreamKind, StreamPos, Parameter));

    //Per value
    for (size_t Pos=0; Pos<List.size(); Pos++)
    {
        int64s HH, MS;
        int32s MM, Sec;
        std::string DurationString1, DurationString2, DurationString3;
        bool Negative=false;
        if (!List[Pos].IsNumber() && List[Pos].To_UTF8().find_first_not_of("0123456789.+-")!=string::npos)
        {
            Fill(StreamKind, StreamPos, Parameter+1, List[Pos].To_UTF8()); // /String
            continue;
        }
        MS=List[Pos].To_int64s(); //in ms
        if (MS<0)
        {
            Negative=true;
            MS=-MS;
        }

        //Hours
        HH=MS/1000/60/60; //h
        if (HH>0)
        {
            DurationString1+=To_Text(HH)+MediaInfoLib::Config.Language_Get("h");
            DurationString2+=To_Text(HH)+MediaInfoLib::Config.Language_Get("h");
            if (HH<10)
                DurationString3+="0"+To_Text(HH)+":";
            else
                DurationString3+=To_Text(HH)+":";
            MS-=HH*60*60*1000;
        }
        else
        {
            DurationString3+="00:";
        }

        //Minutes
        MM=(int32s)(MS/1000/60); //mn
        if (MM>0 || HH>0)
        {
            if (DurationString1.size()>0)
                DurationString1+=" ";
            DurationString1+=To_Text(MM)+MediaInfoLib::Config.Language_Get("mn");
            if (DurationString2.size()>0)
                DurationString2+=" ";
            DurationString2+=To_Text(MM)+MediaInfoLib::Config.Language_Get("mn");
            if (MM<10)
                DurationString3+="0"+To_Text(MM)+":";
            else
                DurationString3+=To_Text(MM)+":";
            MS-=MM*60*1000;
        }
        else
        {
            DurationString3+="00:";
        }

        //Seconds
        Sec=(int32s)(MS/1000); //s
        if (Sec>0 || MM>0 || HH>0)
        {
            if (DurationString1.size()>0)
                DurationString1+=" ";
            DurationString1+=To_Text(Sec)+MediaInfoLib::Config.Language_Get("s");
            if (HH==0)
            {
                if (DurationString2.size()>0)
                    DurationString2+=" ";
                DurationString2+=To_Text(Sec)+MediaInfoLib::Config.Language_Get("s");
            }
            if (Sec<10)
                DurationString3+="0"+To_Text(Sec)+".";
            else
                DurationString3+=To_Text(Sec)+".";
            MS-=Sec*1000;
        }
        else
        {
            DurationString3+="00.";
        }

        //Milliseconds (always present, so a duration of 0 is not an empty string)
        if (DurationString1.size()>0)
            DurationString1+=" ";
        DurationString1+=To_Text(MS)+MediaInfoLib::Config.Language_Get("ms");
        if (HH==0 && MM==0)
        {
            if (DurationString2.size()>0)
                DurationString2+=" ";
            DurationString2+=To_Text(MS)+MediaInfoLib::Config.Language_Get("ms");
        }
        if (MS<10)
            DurationString3+="00"+To_Text(MS);
        else if (MS<100)
            DurationString3+="0"+To_Text(MS);
        else
            DurationString3+=To_Text(MS);

        if (Negative)
        {
            DurationString1="-"+DurationString1;
            DurationString2="-"+DurationString2;
            DurationString3="-"+DurationString3;
        }

        Fill(StreamKind, StreamPos, Parameter+1, DurationString2); // /String
        Fill(StreamKind, StreamPos, Parameter+2, DurationString1); // /String1
        Fill(StreamKind, StreamPos, Parameter+3, DurationString2); // /String2
        Fill(StreamKind, StreamPos, Parameter+4, DurationString3); // /String3

        if (HH<=0xFF && Retrieve(StreamKind, StreamPos, Parameter+6, Info_Name)==Retrieve(StreamKind, StreamPos, Parameter, Info_Name).To_UTF8()+"/String5")
        {
            std::string DurationString4;
            Variant FrameRateS;
            if (FrameRateS.empty() && StreamKind==Stream_Audio)
                FrameRateS=Retrieve_Value(Stream_Audio, StreamPos, "TimeCode_FirstFrame_FrameRate");
            if (FrameRateS.empty() && StreamKind==Stream_Audio)
                FrameRateS=Retrieve_Value(Stream_Audio, StreamPos, "Dolby_Atmos_Metadata AssociatedVideo_FrameRate");
            if (FrameRateS.empty() && StreamKind!=Stream_Audio)
                FrameRateS=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameRate));
            float64 FrameRateF=FrameRateS.To_float64();
            int64s FrameRateI=float64_int64s(FrameRateF);
            float64 FrameRateExact=Video_FrameRate_Rounded(FrameRateF);
            if (StreamKind!=Stream_Audio)
            {
                const Variant FrameRate_Num=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameRate_Num));
                const Variant FrameRate_Den=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameRate_Den));
                if (!FrameRate_Num.empty() && !FrameRate_Den.empty())
                {
                    const float64 Num=FrameRate_Num.To_float64(), Den=FrameRate_Den.To_float64();
                    if (Num>0 && Den>0)
                        FrameRateExact=Num/Den;
                }
            }
            Variant FrameCountS;
            if (Parameter==Fill_Parameter(StreamKind, Generic_Duration))
                FrameCountS=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameCount));
            if (FrameCountS.empty() || StreamKind==Stream_Text || (StreamKind==Stream_Audio && Retrieve_Value(Stream_Audio, StreamPos, Stream_Audio)!="PCM"))
            {
                //FrameCount is not based on frame rate
                FrameCountS=Variant(List[Pos].To_float64()*FrameRateExact/1000, 0);
            }
            if (!FrameRateS.empty() && !FrameCountS.empty() && FrameRateI && FrameRateI<256)
            {
                bool DropFrame=false;
                bool DropFrame_IsValid=false;

                // Testing delay
                if (!DropFrame_IsValid)
                {
                    const std::string TC=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Delay_Original_DropFrame)).To_UTF8();
                    if (TC.size()>=11 && TC[2]==':' && TC[5]==':')
                    {
                        switch (TC[8])
                        {
                            case ':':
                                            DropFrame=false;
                                            DropFrame_IsValid=true;
                                            break;
                            case ';':
                                            DropFrame=true;
                                            DropFrame_IsValid=true;
                                            break;
                            default      :  ;
                        }
                    }
                }

                // Testing time code track
                if (!DropFrame_IsValid)
                {
                    for (size_t Step=Retrieve_Value(Stream_General, 0, General_Format)=="MXF"?0:1; Step<2; ++Step)
                    {
                        for (size_t TC_Pos=0; TC_Pos<Count_Get(Stream_Other); ++TC_Pos)
                            if (Retrieve_Value(Stream_Other, TC_Pos, Other_Type)=="Time code"
                             && (Step || Retrieve_Value(Stream_Other, TC_Pos, Other_TimeCode_Settings)=="Source Package"))
                            {
                                const std::string TC=Retrieve_Value(Stream_Other, TC_Pos, Other_TimeCode_FirstFrame).To_UTF8();
                                if (TC.size()>=11 && TC[2]==':' && TC[5]==':')
                                {
                                    switch (TC[8])
                                    {
                                        case ':':
                                                        DropFrame=false;
                                                        DropFrame_IsValid=true;
                                                        break;
                                        case ';':
                                                        DropFrame=true;
                                                        DropFrame_IsValid=true;
                                                        break;
                                        default      :  ;
                                    }
                                }

                                if (DropFrame_IsValid)
                                    break; //Using first time code track
                            }

                        if (DropFrame_IsValid)
                            break; //Using first time code track
                    }
                }

                // Testing time code
                if (!DropFrame_IsValid)
                {
                    const std::string TC=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_TimeCode_FirstFrame)).To_UTF8();
                    if (TC.size()>=11 && TC[2]==':' && TC[5]==':')
                    {
                        switch (TC[8])
                        {
                            case ':':
                                            DropFrame=false;
                                            DropFrame_IsValid=true;
                                            break;
                            case ';':
                                            DropFrame=true;
                                            DropFrame_IsValid=true;
                                            break;
                            default      :  ;
                        }
                    }
                }

                // Value from another stream
                if (!DropFrame_IsValid)
                {
                    bool DropFrame_AlreadyThere_IsValid=false;
                    bool DropFrame_AlreadyThere;
                    for (size_t i=Stream_General; i<Stream_Max; i++)
                    {
                        size_t Count=Count_Get((stream_t)i);
                        for (size_t j=0; j<Count; j++)
                        {
                            const std::string TC=Retrieve_Value((stream_t)i, j, Fill_Parameter((stream_t)i, Generic_TimeCode_FirstFrame)).To_UTF8();
                            if (TC.size()>=11 && TC[2]==':' && TC[5]==':')
                            {
                                switch (TC[8])
                                {
                                    case ':':
                                                    DropFrame=false;
                                                    DropFrame_IsValid=true;
                                                    break;
                                    case ';':
                                                    DropFrame=true;
                                                    DropFrame_IsValid=true;
                                                    break;
                                    default      :  ;
                                }
                            }
                            if (!DropFrame_IsValid)
                                continue;
                            if (DropFrame_AlreadyThere_IsValid)
                            {
                                if (DropFrame_AlreadyThere==DropFrame)
                                    continue;
                                DropFrame_IsValid=false;
                                i=Stream_Max;
                                break;
                            }
                            DropFrame_AlreadyThere_IsValid=true;
                            DropFrame_AlreadyThere=DropFrame;
                        }
                    }
                }

                // Testing frame rate (1/1001)
                if (!DropFrame_IsValid)
                {
                    int32s  FrameRateI=float32_int32s(FrameRateS.To_float32());
                    if (!(FrameRateI%30))
                    {
                        float32 FrameRateF=FrameRateS.To_float32();
                        float FrameRateF_Min=((float32)FrameRateI)/((float32)1.002);
                        float FrameRateF_Max=(float32)FrameRateI;
                        if (FrameRateF>=FrameRateF_Min && FrameRateF<FrameRateF_Max)
                        {
                            // Default from user
                            #if MEDIAINFO_ADVANCED
                                switch (Config->File_DefaultTimeCodeDropFrame_Get())
                                {
                                    case 0 :
                                            DropFrame=false;
                                            break;
                                    default:
                                            DropFrame=true;
                                }
                            #else //MEDIAINFO_ADVANCED
                                DropFrame=true;
                            #endif //MEDIAINFO_ADVANCED
                        }
                        else
                            DropFrame=false;
                    }
                    else
                        DropFrame=false;
                }

                TimeCode TC((int64_t)FrameCountS.To_int64s(), (uint32_t)float32_int32s(FrameRateS.To_float32()-1), TimeCode::DropFrame(DropFrame).FPS1001(FrameRateI!=FrameRateF));
                DurationString4=TC.ToString();

                Fill(StreamKind, StreamPos, Parameter+5, DurationString4); // /String4
            }
            std::string DurationString5(DurationString3);
            if (!DurationString4.empty())
            {
                DurationString5+=' ';
                DurationString5+='(';
                DurationString5+=DurationString4;
                DurationString5+=')';
            }
            Fill(StreamKind, StreamPos, Parameter+6, DurationString5); // /String5
        }
    }
}

//---------------------------------------------------------------------------
//FileSize
void File__Analyze::FileSize_FileSize123(stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (Retrieve_IsEmpty(StreamKind, StreamPos, Parameter))
        return;

    float F1=(float)Retrieve_Value(StreamKind, StreamPos, Parameter).To_int64s(); //Video C++ 6 patch, should be int64u

    //--Bytes, KiB, MiB or GiB...
    int32u Pow3=0;
    while(F1>=1024)
    {
        F1/=1024;
        Pow3++;
    }
    //--Count of digits
    int8u I2, I3, I4;
         if (F1>=100)
    {
        I2=0;
        I3=0;
        I4=1;
    }
    else if (F1>=10)
    {
        I2=0;
        I3=1;
        I4=2;
    }
    else //if (F1>=1)
    {
        I2=1;
        I3=2;
        I4=3;
    }
    std::string Measure; bool MeasureIsAlwaysSame;
    switch (Pow3)
    {
        case  0 : Measure=" Byte"; MeasureIsAlwaysSame=false; break;
        case  1 : Measure=" KiB";  MeasureIsAlwaysSame=true;  break;
        case  2 : Measure=" MiB";  MeasureIsAlwaysSame=true;  break;
        case  3 : Measure=" GiB";  MeasureIsAlwaysSame=true;  break;
        case  4 : Measure=" TiB";  MeasureIsAlwaysSame=true;  break;
        case  5 : Measure=" PiB";  MeasureIsAlwaysSame=true;  break;
        case  6 : Measure=" EiB";  MeasureIsAlwaysSame=true;  break;
        default : Measure=" ?iB";  MeasureIsAlwaysSame=true;
    }
    Fill(StreamKind, StreamPos, Parameter+2, MediaInfoLib::Config.Language_Get(To_Text(F1,  0), Measure, MeasureIsAlwaysSame), true); // /String1
    Fill(StreamKind, StreamPos, Parameter+3, MediaInfoLib::Config.Language_Get(To_Text(F1, I2), Measure, MeasureIsAlwaysSame), true); // /String2
    Fill(StreamKind, StreamPos, Parameter+4, MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame), true); // /String3
    Fill(StreamKind, StreamPos, Parameter+5, MediaInfoLib::Config.Language_Get(To_Text(F1, I4), Measure, MeasureIsAlwaysSame), true); // /String4
    float64 F2=(float)Retrieve_Value(StreamKind, StreamPos, Parameter).To_float64();
    float64 File_Size_WithReferencedFiles=(float)Retrieve_Value(Stream_General, 0, General_FileSize).To_float64();
    if (File_Size_WithReferencedFiles>0 && Parameter==Fill_Parameter(StreamKind, Generic_StreamSize) && F2*100/File_Size_WithReferencedFiles<=100)
    {
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_StreamSize_Proportion), F2/File_Size_WithReferencedFiles, 5, true);
        Fill(StreamKind, StreamPos, Parameter+6, MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true); // /String5
        Fill(StreamKind, StreamPos, Parameter+1,  MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true);
    }
    else if (File_Size_WithReferencedFiles>0 && Parameter==Fill_Parameter(StreamKind, Generic_StreamSize_Encoded) && F2*100/File_Size_WithReferencedFiles<=100)
    {
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_StreamSize_Encoded_Proportion), F2/File_Size_WithReferencedFiles, 5, true);
        Fill(StreamKind, StreamPos, Parameter+6, MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true); // /String5
        Fill(StreamKind, StreamPos, Parameter+1,  MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true);
    }
    else if (File_Size_WithReferencedFiles>0 && Parameter==Fill_Parameter(StreamKind, Generic_Source_StreamSize) && F2*100/File_Size_WithReferencedFiles<=100)
    {
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Source_StreamSize_Proportion), F2/File_Size_WithReferencedFiles, 5, true);
        Fill(StreamKind, StreamPos, Parameter+6, MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true); // /String5
        Fill(StreamKind, StreamPos, Parameter+1,  MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true);
    }
    else if (File_Size_WithReferencedFiles>0 && Parameter==Fill_Parameter(StreamKind, Generic_Source_StreamSize_Encoded) && F2*100/File_Size_WithReferencedFiles<=100)
    {
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Source_StreamSize_Encoded_Proportion), F2/File_Size_WithReferencedFiles, 5, true);
        Fill(StreamKind, StreamPos, Parameter+6, MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true); // /String5
        Fill(StreamKind, StreamPos, Parameter+1,  MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame)+" ("+To_Text(F2*100/File_Size_WithReferencedFiles, 0)+"%)", true);
    }
    else
        Fill(StreamKind, StreamPos, Parameter+1,  MediaInfoLib::Config.Language_Get(To_Text(F1, I3), Measure, MeasureIsAlwaysSame), true);
}

//---------------------------------------------------------------------------
//FileSize
void File__Analyze::Kilo_Kilo123(stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (Retrieve_IsEmpty(StreamKind, StreamPos, Parameter))
        return;

    //Clearing old data
    Clear(StreamKind, StreamPos, Parameter+1);

    //Retrieving multiple values
    const auto List=Values_Split(Retrieve_Value(StreamKind, StreamPos, Parameter));
    std::vector<std::string> List2;

    //Per value
    for (size_t Pos=0; Pos<List.size(); Pos++)
    {
        int64u BitRate=List[Pos].To_int64u();

        //Text
        const std::string Text=List[Pos].IsNumber()?std::string():List[Pos].To_UTF8();
        if (BitRate==0 && !List[Pos].IsNumber() && (Text.empty() || (unsigned char)Text[0]>'9'))
        {
            List2.push_back(MediaInfoLib::Config.Language_Get(Text));
        }
        else
        {
            //Well known values
            std::string BitRateS;
            if (StreamKind==Stream_Audio)
            {
                if (Parameter==Audio_BitRate
                 && (Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="PCM"
                  || Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="ADPCM"
                  || Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="U-Law"
                  || Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="Qdesign 1"
                  || Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="Qdesign 2"
                  || Retrieve_Value(Stream_Audio, StreamPos, Audio_Format)=="DTS"))
                {
                    if (BitRate==  66150) BitRateS=  "66.15";
                    if (BitRate== 132300) BitRateS= "132.3";
                    if (BitRate== 176400) BitRateS= "176.4";
                    if (BitRate== 264600) BitRateS= "264.6";
                    if (BitRate== 352800) BitRateS= "352.8";
                    if (BitRate== 529200) BitRateS= "529.2";
                    if (BitRate== 705600) BitRateS= "705.6";
                    if (BitRate==1411200) BitRateS="1411.2";
                }
                if (Parameter==Audio_SamplingRate)
                {
                    if (BitRate==  11024) BitRateS=  "11.024";
                    if (BitRate==  11025) BitRateS=  "11.025";
                    if (BitRate==  22050) BitRateS=  "22.05";
                    if (BitRate==  44100) BitRateS=  "44.1";
                    if (BitRate==  88200) BitRateS=  "88.2";
                    if (BitRate== 176400) BitRateS= "176.4";
                    if (BitRate== 352800) BitRateS= "352.8";
                }
            }
            if (!BitRateS.empty())
            {
                std::string Measure=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure);
                Measure.insert(1, "K");
                List2.push_back(MediaInfoLib::Config.Language_Get(BitRateS, Measure, true));
            }
            else
            {
                //Standard
                if (BitRate>10000000000LL)
                {
                    std::string Measure=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure);
                    Measure.insert(1, "G");
                    List2.push_back(MediaInfoLib::Config.Language_Get(To_Text(((float)BitRate)/1000000000, BitRate>100000000000LL?0:1), Measure, true));
                }
                else if (BitRate>10000000)
                {
                    std::string Measure=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure);
                    Measure.insert(1, "M");
                    List2.push_back(MediaInfoLib::Config.Language_Get(To_Text(((float)BitRate)/1000000, BitRate>100000000?0:1), Measure, true));
                }
                else if (BitRate>10000)
                {
                    std::string Measure=MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure);
                    Measure.insert(1, "K");
                    List2.push_back(MediaInfoLib::Config.Language_Get(To_Text(((float)BitRate)/1000, BitRate>100000?0:1), Measure, true));
                }
                else
                    List2.push_back(MediaInfoLib::Config.Language_Get(To_Text(BitRate), MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure), true));
            }
        }
    }

    Fill(StreamKind, StreamPos, Parameter+1, Text_Join(List2));
}

//---------------------------------------------------------------------------
//Value --> Value with measure
void File__Analyze::Value_Value123(stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    if (Retrieve(StreamKind, StreamPos, Parameter, Info_Measure).empty())
        return;

    //Special cases
    if (StreamKind==Stream_Audio && Parameter==Audio_BitDepth_Detected && Retrieve_Value(Stream_Audio, StreamPos, Audio_BitDepth).Text_IsSame(Retrieve_Value(Stream_Audio, StreamPos, Audio_BitDepth_Detected)))
        return;

    //Clearing old data
    Clear(StreamKind, StreamPos, Parameter+1);

    //Retrieving multiple values
    const auto List=Text_Split(Retrieve_Value(StreamKind, StreamPos, Parameter).To_UTF8());
    std::vector<std::string> List2;

    //Per value
    for (size_t Pos=0; Pos<List.size(); Pos++)
    {
        //Filling
        List2.push_back(MediaInfoLib::Config.Language_Get(List[Pos], MediaInfoLib::Config.Info_Get(StreamKind, Parameter, Info_Measure)));

        //Special case : Audio Channels with ChannelMode
        if (StreamKind==Stream_Audio && Parameter==Audio_Channel_s_)
        {
            const std::string ChannelMode=Retrieve_Value(Stream_Audio, StreamPos, "ChannelMode").To_UTF8();
            if (ChannelMode.size()>3 || (ChannelMode.size()==3 && ChannelMode[2]!='0'))
            {
                List2[List2.size()-1]+=" (";
                List2[List2.size()-1]+=ChannelMode;
                List2[List2.size()-1]+=")";
            }
        }

        //Special cases - Frame rate
        auto FrameRate_Index=Fill_Parameter(StreamKind, Generic_FrameRate);
        if (Parameter==FrameRate_Index)
        {
            const std::string FrameRate=List2.size()<=List.size()?List[List2.size()-1]:std::string();
            const Variant FrameRate_Num=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameRate_Num));
            const Variant FrameRate_Den=Retrieve_Value(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_FrameRate_Den));
            if (!FrameRate.empty()
             && !FrameRate_Num.empty()
             && !FrameRate_Den.empty()
             && FrameRate_Den.To_int32u()!=1)
                List2[List2.size()-1]=MediaInfoLib::Config.Language_Get(FrameRate+" ("+FrameRate_Num.To_UTF8()+"/"+FrameRate_Den.To_UTF8()+")", " fps");
        }
        if (StreamKind==Stream_Video
         && Parameter==Video_FrameRate_Original
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Video_FrameRate_Original)
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Video_FrameRate_Original_Num)
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Video_FrameRate_Original_Den)
         && Retrieve_Value(StreamKind, StreamPos, Video_FrameRate_Original_Den).To_int32u()!=1)
            List2[List2.size()-1]=MediaInfoLib::Config.Language_Get(Retrieve_Value(StreamKind, StreamPos, Video_FrameRate_Original).To_UTF8()+" ("+Retrieve_Value(StreamKind, StreamPos, Video_FrameRate_Original_Num).To_UTF8()+"/"+Retrieve_Value(StreamKind, StreamPos, Video_FrameRate_Original_Den).To_UTF8()+")", " fps");
        if (StreamKind==Stream_Text
         && Parameter==Text_FrameRate_Original
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Text_FrameRate_Original)
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Text_FrameRate_Original_Num)
         && !Retrieve_IsEmpty(StreamKind, StreamPos, Text_FrameRate_Original_Den)
         && Retrieve_Value(StreamKind, StreamPos, Text_FrameRate_Original_Den).To_int32u()!=1)
            List2[List2.size()-1]=MediaInfoLib::Config.Language_Get(Retrieve_Value(StreamKind, StreamPos, Text_FrameRate_Original).To_UTF8()+" ("+Retrieve_Value(StreamKind, StreamPos, Text_FrameRate_Original_Num).To_UTF8()+"/"+Retrieve_Value(StreamKind, StreamPos, Text_FrameRate_Original_Den).To_UTF8()+")", " fps");

        //Special cases - 120 fps 24/30 mode
        if (StreamKind==Stream_Video
         && Parameter==Video_FrameRate
         && Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate).To_int32u()==120
         && Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Minimum).To_int32u()==24
         && Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Maximum).To_int32u()==30)
            List2[List2.size()-1]=MediaInfoLib::Config.Language_Get(Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate).To_UTF8()+" (24/30)", " fps");

        //Special case : audio with samples per frames
        if (StreamKind==Stream_Audio && Parameter==Audio_FrameRate)
        {
            auto SamplesPerFrame_List=Text_Split(Retrieve_Value(Stream_Audio, StreamPos, Audio_SamplesPerFrame).To_UTF8());
            if (!SamplesPerFrame_List.empty())
            {
                size_t i=List2.size()-1;
                while (List2.size()<SamplesPerFrame_List.size())
                    List2.push_back(List2[List2.size()-1]);
                while (SamplesPerFrame_List.size()<List2.size())
                    SamplesPerFrame_List.push_back(SamplesPerFrame_List[SamplesPerFrame_List.size()-1]);
                for (; i<List2.size(); i++)
                {
                    List2[i]+=" (";
                    List2[i]+=SamplesPerFrame_List[i];
                    List2[i]+=" SPF)";
                }
            }
        }
    }

    Fill(StreamKind, StreamPos, Parameter+1, Text_Join(List2), true);
}

//---------------------------------------------------------------------------
//Value --> Yes or No
void File__Analyze::YesNo_YesNo(stream_t StreamKind, size_t StreamPos, size_t Parameter)
{
    //Filling
    Fill(StreamKind, StreamPos, Parameter+1, MediaInfoLib::Config.Language_Get(Retrieve_Value(StreamKind, StreamPos, Parameter).To_UTF8()), true);
}

//---------------------------------------------------------------------------
void File__Analyze::CodecID_Fill(const std::string &Value, stream_t StreamKind, size_t StreamPos, infocodecid_format_t Format, stream_t StreamKind_CodecID)
{
    if (StreamKind_CodecID==Stream_Max)
        StreamKind_CodecID=StreamKind;

    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID), Value);
    const std::string C1=MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Format);
    if (!C1.empty())
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format), C1, true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID_Info), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Description), true);
    Fill(StreamKind, StreamPos, "CodecID/Hint", MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Hint), true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID_Url), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Url), true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Version), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Version), true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format_Profile), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Profile), true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_ColorSpace), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_ColorSpace), true);
    Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_ChromaSubsampling), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_ChromaSubsampling), true);
    if (Retrieve_IsEmpty(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_BitDepth)) && !MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_BitDepth).empty())
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_BitDepth), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_BitDepth), true);
    if (Retrieve_IsEmpty(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Compression_Mode)))
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Compression_Mode), MediaInfoLib::Config.CodecID_Get(StreamKind_CodecID, Format, Value, InfoCodecID_Compression_Mode), true);

    //Specific cases
    if (Value=="v210" || Value=="V210")
        Fill(Stream_Video, StreamPos, Video_BitDepth, 10);
    if (StreamKind==Stream_Video && Value.size()==4 && Value[0]=='U' && (Value[1]=='L' || Value[1]=='M') && (Value[2]=='Y' || Value[2]=='H') && (Value[3]=='0' || Value[3]=='2' || Value[3]=='4')) //Ut Video, YUV
        Fill(Stream_Video, StreamPos, Video_matrix_coefficients, Value[2]=='Y'?"BT.601":"BT.709", Unlimited, true, true);
}

//---------------------------------------------------------------------------
// Exact value of a ratio: a fraction is already exact, a rounded value is replaced by the well known ratio it comes from
struct ratio_wellknown
{
    int8u   Num;
    int8u   Den;
    float64 Max;
};
static const ratio_wellknown PixelAspectRatio_WellKnown[]=
{
    {  12, 11, 1.001 },
    {  10, 11, 1.001 },
    {  16, 11, 1.001 },
    {  16, 15, 1.001 },
    {  40, 33, 1.001 },
    {  24, 11, 1.001 },
    {  20, 11, 1.001 },
    {  32, 11, 1.001 },
    {  80, 33, 1.001 },
    {  18, 11, 1.001 },
    {  15, 11, 1.001 },
    {  64, 33, 1.001 },
    { 160, 99, 1.001 },
    {   4,  3, 1.01 },
    {   3,  2, 1.001 },
    {   2,  1, 1.001 },
    {  59, 54, 1.001 },
    {   8,  9, 1.001 },
};
static Variant PixelAspectRatio_Exact(const Variant& Value)
{
    if (Value.Type()==Variant::Type_Fraction)
        return Value;
    const float32 PAR=Value.To_float32();
    for (const auto& Ratio : PixelAspectRatio_WellKnown)
    {
        const float32 Exact=(float32)Ratio.Num/(float32)Ratio.Den;
        if (PAR>Exact*0.999 && PAR<Exact*Ratio.Max)
            return Variant::Fraction(Ratio.Num, Ratio.Den);
    }
    return Value;
}
static Variant DisplayAspectRatio_Exact(const Variant& Value)
{
    if (Value.Type()==Variant::Type_Fraction)
        return Value;
    if (Value=="1.778")
        return Variant::Fraction(16, 9);
    if (Value=="1.333")
        return Variant::Fraction(4, 3);
    return Value;
}

//---------------------------------------------------------------------------
void File__Analyze::PixelAspectRatio_Fill(const fill_value& Value, stream_t StreamKind, size_t StreamPos, size_t Parameter_Width, size_t Parameter_Height, size_t /*Parameter_PixelAspectRatio*/, size_t Parameter_DisplayAspectRatio)
{
    if (Value.empty() || !Retrieve_IsEmpty(StreamKind, StreamPos, Parameter_DisplayAspectRatio))
        return;

    const Variant PAR=Value.Stored();
    if (!PAR.To_float64() || (PAR.Type()==Variant::Type_Fraction && !PAR.Rounded(PAR.Decimals()).Num())) //No ratio if it is shown as 0
        return;
    const Variant Width=Retrieve_Value(StreamKind, StreamPos, Parameter_Width);
    const Variant Height=Retrieve_Value(StreamKind, StreamPos, Parameter_Height);
    if (Width.To_float64() && Height.To_float64())
        Fill(StreamKind, StreamPos, Parameter_DisplayAspectRatio, PixelAspectRatio_Exact(PAR)*Width/Height);
}

//---------------------------------------------------------------------------
void File__Analyze::DisplayAspectRatio_Fill(const fill_value& Value, stream_t StreamKind, size_t StreamPos, size_t Parameter_Width, size_t Parameter_Height, size_t Parameter_PixelAspectRatio, size_t Parameter_DisplayAspectRatio)
{
    if (Value.empty())
        return;

    Variant DAR=Value.Stored();

    if (Retrieve_IsEmpty(StreamKind, StreamPos, Parameter_PixelAspectRatio))
    {
        const Variant Width=Retrieve_Value(StreamKind, StreamPos, Parameter_Width);
        const Variant Height=Retrieve_Value(StreamKind, StreamPos, Parameter_Height);
        if (DAR.To_float64() && Width.To_float64() && Height.To_float64())
        {
            DAR=DisplayAspectRatio_Exact(DAR);
            Fill(StreamKind, StreamPos, Parameter_PixelAspectRatio, DAR*Height/Width);
        }
    }

    // /String version
    Fill(StreamKind, StreamPos, Parameter_DisplayAspectRatio+1, DisplayAspectRatio_String(DAR.To_float32()), true);
}

//---------------------------------------------------------------------------
size_t File__Analyze::Fill_Parameter(stream_t StreamKind, generic StreamPos)
{
    switch (StreamKind)
    {
        case Stream_General :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return General_Format;
                                    case Generic_Format_Info : return General_Format_Info;
                                    case Generic_Format_Url : return General_Format_Url;
                                    case Generic_Format_String : return General_Format_String;
                                    case Generic_Format_Version : return General_Format_Version;
                                    case Generic_Format_Commercial : return General_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return General_Format_Commercial_IfAny;
                                    case Generic_Format_Profile : return General_Format_Profile;
                                    case Generic_Format_Level: return General_Format_Level;
                                    case Generic_Format_Settings : return General_Format_Settings;
                                    case Generic_Format_AdditionalFeatures : return General_Format_AdditionalFeatures;
                                    case Generic_InternetMediaType : return General_InternetMediaType;
                                    case Generic_CodecID : return General_CodecID;
                                    case Generic_CodecID_Info : return General_CodecID_Info;
                                    case Generic_CodecID_Hint : return General_CodecID_Hint;
                                    case Generic_CodecID_Url : return General_CodecID_Url;
                                    case Generic_CodecID_Description : return General_CodecID_Description;
                                    case Generic_Codec : return General_Codec;
                                    case Generic_Codec_String : return General_Codec_String;
                                    case Generic_Codec_Info : return General_Codec_Info;
                                    case Generic_Codec_Url : return General_Codec_Url;
                                    case Generic_Duration : return General_Duration;
                                    case Generic_Duration_String : return General_Duration_String;
                                    case Generic_Duration_String1 : return General_Duration_String1;
                                    case Generic_Duration_String2 : return General_Duration_String2;
                                    case Generic_Duration_String3 : return General_Duration_String3;
                                    case Generic_Duration_String4 : return General_Duration_String4;
                                    case Generic_Duration_String5 : return General_Duration_String5;
                                    case Generic_FrameRate : return General_FrameRate;
                                    case Generic_FrameRate_String: return General_FrameRate_String;
                                    case Generic_FrameRate_Num: return General_FrameRate_Num;
                                    case Generic_FrameRate_Den: return General_FrameRate_Den;
                                    case Generic_FrameCount : return General_FrameCount;
                                    case Generic_Delay : return General_Delay;
                                    case Generic_Delay_String : return General_Delay_String;
                                    case Generic_Delay_String1 : return General_Delay_String1;
                                    case Generic_Delay_String2 : return General_Delay_String2;
                                    case Generic_Delay_String3 : return General_Delay_String3;
                                    case Generic_Delay_String4 : return General_Delay_String4;
                                    case Generic_Delay_String5 : return General_Delay_String5;
                                    case Generic_Delay_Settings : return General_Delay_Settings;
                                    case Generic_Delay_DropFrame : return General_Delay_DropFrame;
                                    case Generic_Delay_Source : return General_Delay_Source;
                                    case Generic_Delay_Source_String : return General_Delay_Source_String;
                                    case Generic_StreamSize : return General_StreamSize;
                                    case Generic_StreamSize_String : return General_StreamSize_String;
                                    case Generic_StreamSize_String1 : return General_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return General_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return General_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return General_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return General_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return General_StreamSize_Proportion;
                                    case Generic_ServiceName : return General_ServiceName;
                                    case Generic_ServiceProvider : return General_ServiceProvider;
                                    default: return (size_t)-1;
                                }
        case Stream_Video :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Video_Format;
                                    case Generic_Format_Info : return Video_Format_Info;
                                    case Generic_Format_Url : return Video_Format_Url;
                                    case Generic_Format_String: return Video_Format_String;
                                    case Generic_Format_Commercial : return Video_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Video_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Video_Format_Version;
                                    case Generic_Format_Profile : return Video_Format_Profile;
                                    case Generic_Format_Level: return Video_Format_Level;
                                    case Generic_Format_Tier: return Video_Format_Tier;
                                    case Generic_Format_Settings : return Video_Format_Settings;
                                    case Generic_Format_AdditionalFeatures : return Video_Format_AdditionalFeatures;
                                    case Generic_InternetMediaType : return Video_InternetMediaType;
                                    case Generic_CodecID : return Video_CodecID;
                                    case Generic_CodecID_Info : return Video_CodecID_Info;
                                    case Generic_CodecID_Hint : return Video_CodecID_Hint;
                                    case Generic_CodecID_Url : return Video_CodecID_Url;
                                    case Generic_CodecID_Description : return Video_CodecID_Description;
                                    case Generic_Codec : return Video_Codec;
                                    case Generic_Codec_String : return Video_Codec_String;
                                    case Generic_Codec_Info : return Video_Codec_Info;
                                    case Generic_Codec_Url : return Video_Codec_Url;
                                    case Generic_Codec_CC : return Video_Codec_CC;
                                    case Generic_Width: return Video_Width;
                                    case Generic_Height: return Video_Height;
                                    case Generic_Duration : return Video_Duration;
                                    case Generic_Duration_String : return Video_Duration_String;
                                    case Generic_Duration_String1 : return Video_Duration_String1;
                                    case Generic_Duration_String2 : return Video_Duration_String2;
                                    case Generic_Duration_String3 : return Video_Duration_String3;
                                    case Generic_Duration_String4 : return Video_Duration_String4;
                                    case Generic_Duration_String5 : return Video_Duration_String5;
                                    case Generic_Source_Duration : return Video_Source_Duration;
                                    case Generic_Source_Duration_String : return Video_Source_Duration_String;
                                    case Generic_Source_Duration_String1 : return Video_Source_Duration_String1;
                                    case Generic_Source_Duration_String2 : return Video_Source_Duration_String2;
                                    case Generic_Source_Duration_String3 : return Video_Source_Duration_String3;
                                    case Generic_Source_Duration_String4 : return Video_Source_Duration_String4;
                                    case Generic_Source_Duration_String5 : return Video_Source_Duration_String5;
                                    case Generic_BitRate_Mode : return Video_BitRate_Mode;
                                    case Generic_BitRate_Mode_String : return Video_BitRate_Mode_String;
                                    case Generic_BitRate : return Video_BitRate;
                                    case Generic_BitRate_String : return Video_BitRate_String;
                                    case Generic_BitRate_Minimum : return Video_BitRate_Minimum;
                                    case Generic_BitRate_Minimum_String : return Video_BitRate_Minimum_String;
                                    case Generic_BitRate_Nominal : return Video_BitRate_Nominal;
                                    case Generic_BitRate_Nominal_String : return Video_BitRate_Nominal_String;
                                    case Generic_BitRate_Maximum : return Video_BitRate_Maximum;
                                    case Generic_BitRate_Maximum_String : return Video_BitRate_Maximum_String;
                                    case Generic_BitRate_Encoded : return Video_BitRate_Encoded;
                                    case Generic_BitRate_Encoded_String : return Video_BitRate_Encoded_String;
                                    case Generic_FrameRate : return Video_FrameRate;
                                    case Generic_FrameRate_String: return Video_FrameRate_String;
                                    case Generic_FrameRate_Num: return Video_FrameRate_Num;
                                    case Generic_FrameRate_Den: return Video_FrameRate_Den;
                                    case Generic_FrameCount : return Video_FrameCount;
                                    case Generic_Source_FrameCount : return Video_Source_FrameCount;
                                    case Generic_ColorSpace : return Video_ColorSpace;
                                    case Generic_ChromaSubsampling : return Video_ChromaSubsampling;
                                    case Generic_Resolution : return Video_Resolution;
                                    case Generic_Resolution_String : return Video_Resolution_String;
                                    case Generic_BitDepth : return Video_BitDepth;
                                    case Generic_BitDepth_String : return Video_BitDepth_String;
                                    case Generic_Compression_Mode : return Video_Compression_Mode;
                                    case Generic_Compression_Mode_String : return Video_Compression_Mode_String;
                                    case Generic_Compression_Ratio : return Video_Compression_Ratio;
                                    case Generic_Delay : return Video_Delay;
                                    case Generic_Delay_String : return Video_Delay_String;
                                    case Generic_Delay_String1 : return Video_Delay_String1;
                                    case Generic_Delay_String2 : return Video_Delay_String2;
                                    case Generic_Delay_String3 : return Video_Delay_String3;
                                    case Generic_Delay_String4 : return Video_Delay_String4;
                                    case Generic_Delay_String5 : return Video_Delay_String5;
                                    case Generic_Delay_Settings : return Video_Delay_Settings;
                                    case Generic_Delay_DropFrame : return Video_Delay_DropFrame;
                                    case Generic_Delay_Source : return Video_Delay_Source;
                                    case Generic_Delay_Source_String : return Video_Delay_Source_String;
                                    case Generic_Delay_Original : return Video_Delay_Original;
                                    case Generic_Delay_Original_String : return Video_Delay_Original_String;
                                    case Generic_Delay_Original_String1 : return Video_Delay_Original_String1;
                                    case Generic_Delay_Original_String2 : return Video_Delay_Original_String2;
                                    case Generic_Delay_Original_String3 : return Video_Delay_Original_String3;
                                    case Generic_Delay_Original_String4 : return Video_Delay_Original_String4;
                                    case Generic_Delay_Original_Settings : return Video_Delay_Original_Settings;
                                    case Generic_Delay_Original_DropFrame : return Video_Delay_Original_DropFrame;
                                    case Generic_Delay_Original_Source : return Video_Delay_Original_Source;
                                    case Generic_TimeCode_FirstFrame : return Video_TimeCode_FirstFrame;
                                    case Generic_TimeCode_DropFrame: return Video_TimeCode_DropFrame;
                                    case Generic_TimeCode_Settings: return Video_TimeCode_Settings;
                                    case Generic_TimeCode_Source: return Video_TimeCode_Source;
                                    case Generic_StreamSize : return Video_StreamSize;
                                    case Generic_StreamSize_String : return Video_StreamSize_String;
                                    case Generic_StreamSize_String1 : return Video_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return Video_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return Video_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return Video_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return Video_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return Video_StreamSize_Proportion;
                                    case Generic_StreamSize_Encoded : return Video_StreamSize_Encoded;
                                    case Generic_StreamSize_Encoded_String : return Video_StreamSize_Encoded_String;
                                    case Generic_StreamSize_Encoded_String1 : return Video_StreamSize_Encoded_String1;
                                    case Generic_StreamSize_Encoded_String2 : return Video_StreamSize_Encoded_String2;
                                    case Generic_StreamSize_Encoded_String3 : return Video_StreamSize_Encoded_String3;
                                    case Generic_StreamSize_Encoded_String4 : return Video_StreamSize_Encoded_String4;
                                    case Generic_StreamSize_Encoded_String5 : return Video_StreamSize_Encoded_String5;
                                    case Generic_StreamSize_Encoded_Proportion : return Video_StreamSize_Encoded_Proportion;
                                    case Generic_Source_StreamSize : return Video_Source_StreamSize;
                                    case Generic_Source_StreamSize_String : return Video_Source_StreamSize_String;
                                    case Generic_Source_StreamSize_String1 : return Video_Source_StreamSize_String1;
                                    case Generic_Source_StreamSize_String2 : return Video_Source_StreamSize_String2;
                                    case Generic_Source_StreamSize_String3 : return Video_Source_StreamSize_String3;
                                    case Generic_Source_StreamSize_String4 : return Video_Source_StreamSize_String4;
                                    case Generic_Source_StreamSize_String5 : return Video_Source_StreamSize_String5;
                                    case Generic_Source_StreamSize_Proportion : return Video_Source_StreamSize_Proportion;
                                    case Generic_Source_StreamSize_Encoded : return Video_Source_StreamSize_Encoded;
                                    case Generic_Source_StreamSize_Encoded_String : return Video_Source_StreamSize_Encoded_String;
                                    case Generic_Source_StreamSize_Encoded_String1 : return Video_Source_StreamSize_Encoded_String1;
                                    case Generic_Source_StreamSize_Encoded_String2 : return Video_Source_StreamSize_Encoded_String2;
                                    case Generic_Source_StreamSize_Encoded_String3 : return Video_Source_StreamSize_Encoded_String3;
                                    case Generic_Source_StreamSize_Encoded_String4 : return Video_Source_StreamSize_Encoded_String4;
                                    case Generic_Source_StreamSize_Encoded_String5 : return Video_Source_StreamSize_Encoded_String5;
                                    case Generic_Source_StreamSize_Encoded_Proportion : return Video_Source_StreamSize_Encoded_Proportion;
                                    case Generic_Language : return Video_Language;
                                    default: return (size_t)-1;
                                }
        case Stream_Audio :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Audio_Format;
                                    case Generic_Format_Info : return Audio_Format_Info;
                                    case Generic_Format_Url : return Audio_Format_Url;
                                    case Generic_Format_String : return Audio_Format_String;
                                    case Generic_Format_Commercial : return Audio_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Audio_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Audio_Format_Version;
                                    case Generic_Format_Profile : return Audio_Format_Profile;
                                    case Generic_Format_Level: return Audio_Format_Level;
                                    case Generic_Format_Settings : return Audio_Format_Settings;
                                    case Generic_Format_AdditionalFeatures : return Audio_Format_AdditionalFeatures;
                                    case Generic_InternetMediaType : return Audio_InternetMediaType;
                                    case Generic_CodecID : return Audio_CodecID;
                                    case Generic_CodecID_Info : return Audio_CodecID_Info;
                                    case Generic_CodecID_Hint : return Audio_CodecID_Hint;
                                    case Generic_CodecID_Url : return Audio_CodecID_Url;
                                    case Generic_CodecID_Description : return Audio_CodecID_Description;
                                    case Generic_Codec : return Audio_Codec;
                                    case Generic_Codec_String : return Audio_Codec_String;
                                    case Generic_Codec_Info : return Audio_Codec_Info;
                                    case Generic_Codec_Url : return Audio_Codec_Url;
                                    case Generic_Codec_CC : return Audio_Codec_CC;
                                    case Generic_Duration : return Audio_Duration;
                                    case Generic_Duration_String : return Audio_Duration_String;
                                    case Generic_Duration_String1 : return Audio_Duration_String1;
                                    case Generic_Duration_String2 : return Audio_Duration_String2;
                                    case Generic_Duration_String3 : return Audio_Duration_String3;
                                    case Generic_Duration_String4 : return Audio_Duration_String4;
                                    case Generic_Duration_String5 : return Audio_Duration_String5;
                                    case Generic_Source_Duration : return Audio_Source_Duration;
                                    case Generic_Source_Duration_String : return Audio_Source_Duration_String;
                                    case Generic_Source_Duration_String1 : return Audio_Source_Duration_String1;
                                    case Generic_Source_Duration_String2 : return Audio_Source_Duration_String2;
                                    case Generic_Source_Duration_String3 : return Audio_Source_Duration_String3;
                                    case Generic_Source_Duration_String4 : return Audio_Source_Duration_String4;
                                    case Generic_Source_Duration_String5 : return Audio_Source_Duration_String5;
                                    case Generic_BitRate_Mode : return Audio_BitRate_Mode;
                                    case Generic_BitRate_Mode_String : return Audio_BitRate_Mode_String;
                                    case Generic_BitRate : return Audio_BitRate;
                                    case Generic_BitRate_String : return Audio_BitRate_String;
                                    case Generic_BitRate_Minimum : return Audio_BitRate_Minimum;
                                    case Generic_BitRate_Minimum_String : return Audio_BitRate_Minimum_String;
                                    case Generic_BitRate_Nominal : return Audio_BitRate_Nominal;
                                    case Generic_BitRate_Nominal_String : return Audio_BitRate_Nominal_String;
                                    case Generic_BitRate_Maximum : return Audio_BitRate_Maximum;
                                    case Generic_BitRate_Maximum_String : return Audio_BitRate_Maximum_String;
                                    case Generic_BitRate_Encoded : return Audio_BitRate_Encoded;
                                    case Generic_BitRate_Encoded_String : return Audio_BitRate_Encoded_String;
                                    case Generic_FrameRate : return Audio_FrameRate;
                                    case Generic_FrameRate_String: return Audio_FrameRate_String;
                                    case Generic_FrameRate_Num: return Audio_FrameRate_Num;
                                    case Generic_FrameRate_Den: return Audio_FrameRate_Den;
                                    case Generic_FrameCount : return Audio_FrameCount;
                                    case Generic_Source_FrameCount : return Audio_Source_FrameCount;
                                    case Generic_Resolution : return Audio_Resolution;
                                    case Generic_Resolution_String : return Audio_Resolution_String;
                                    case Generic_BitDepth : return Audio_BitDepth;
                                    case Generic_BitDepth_String : return Audio_BitDepth_String;
                                    case Generic_Compression_Mode : return Audio_Compression_Mode;
                                    case Generic_Compression_Mode_String : return Audio_Compression_Mode_String;
                                    case Generic_Compression_Ratio : return Audio_Compression_Ratio;
                                    case Generic_Delay : return Audio_Delay;
                                    case Generic_Delay_String : return Audio_Delay_String;
                                    case Generic_Delay_String1 : return Audio_Delay_String1;
                                    case Generic_Delay_String2 : return Audio_Delay_String2;
                                    case Generic_Delay_String3 : return Audio_Delay_String3;
                                    case Generic_Delay_String4 : return Audio_Delay_String4;
                                    case Generic_Delay_String5 : return Audio_Delay_String5;
                                    case Generic_Delay_Settings : return Audio_Delay_Settings;
                                    case Generic_Delay_DropFrame : return Audio_Delay_DropFrame;
                                    case Generic_Delay_Source : return Audio_Delay_Source;
                                    case Generic_Delay_Source_String : return Audio_Delay_Source_String;
                                    case Generic_Delay_Original : return Audio_Delay_Original;
                                    case Generic_Delay_Original_String : return Audio_Delay_Original_String;
                                    case Generic_Delay_Original_String1 : return Audio_Delay_Original_String1;
                                    case Generic_Delay_Original_String2 : return Audio_Delay_Original_String2;
                                    case Generic_Delay_Original_String3 : return Audio_Delay_Original_String3;
                                    case Generic_Delay_Original_String4 : return Audio_Delay_Original_String4;
                                    case Generic_Delay_Original_Settings : return Audio_Delay_Original_Settings;
                                    case Generic_Delay_Original_DropFrame : return Audio_Delay_Original_DropFrame;
                                    case Generic_Delay_Original_Source : return Audio_Delay_Original_Source;
                                    case Generic_Video_Delay : return Audio_Video_Delay;
                                    case Generic_Video_Delay_String : return Audio_Video_Delay_String;
                                    case Generic_Video_Delay_String1 : return Audio_Video_Delay_String1;
                                    case Generic_Video_Delay_String2 : return Audio_Video_Delay_String2;
                                    case Generic_Video_Delay_String3 : return Audio_Video_Delay_String3;
                                    case Generic_Video_Delay_String4 : return Audio_Video_Delay_String4;
                                    case Generic_TimeCode_FirstFrame : return Audio_TimeCode_FirstFrame;
                                    case Generic_TimeCode_DropFrame: return Audio_TimeCode_DropFrame;
                                    case Generic_TimeCode_Settings: return Audio_TimeCode_Settings;
                                    case Generic_TimeCode_Source: return Audio_TimeCode_Source;
                                    case Generic_StreamSize : return Audio_StreamSize;
                                    case Generic_StreamSize_String : return Audio_StreamSize_String;
                                    case Generic_StreamSize_String1 : return Audio_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return Audio_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return Audio_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return Audio_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return Audio_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return Audio_StreamSize_Proportion;
                                    case Generic_StreamSize_Encoded : return Audio_StreamSize_Encoded;
                                    case Generic_StreamSize_Encoded_String : return Audio_StreamSize_Encoded_String;
                                    case Generic_StreamSize_Encoded_String1 : return Audio_StreamSize_Encoded_String1;
                                    case Generic_StreamSize_Encoded_String2 : return Audio_StreamSize_Encoded_String2;
                                    case Generic_StreamSize_Encoded_String3 : return Audio_StreamSize_Encoded_String3;
                                    case Generic_StreamSize_Encoded_String4 : return Audio_StreamSize_Encoded_String4;
                                    case Generic_StreamSize_Encoded_String5 : return Audio_StreamSize_Encoded_String5;
                                    case Generic_StreamSize_Encoded_Proportion : return Audio_StreamSize_Encoded_Proportion;
                                    case Generic_Source_StreamSize : return Audio_Source_StreamSize;
                                    case Generic_Source_StreamSize_String : return Audio_Source_StreamSize_String;
                                    case Generic_Source_StreamSize_String1 : return Audio_Source_StreamSize_String1;
                                    case Generic_Source_StreamSize_String2 : return Audio_Source_StreamSize_String2;
                                    case Generic_Source_StreamSize_String3 : return Audio_Source_StreamSize_String3;
                                    case Generic_Source_StreamSize_String4 : return Audio_Source_StreamSize_String4;
                                    case Generic_Source_StreamSize_String5 : return Audio_Source_StreamSize_String5;
                                    case Generic_Source_StreamSize_Proportion : return Audio_Source_StreamSize_Proportion;
                                    case Generic_Source_StreamSize_Encoded : return Audio_Source_StreamSize_Encoded;
                                    case Generic_Source_StreamSize_Encoded_String : return Audio_Source_StreamSize_Encoded_String;
                                    case Generic_Source_StreamSize_Encoded_String1 : return Audio_Source_StreamSize_Encoded_String1;
                                    case Generic_Source_StreamSize_Encoded_String2 : return Audio_Source_StreamSize_Encoded_String2;
                                    case Generic_Source_StreamSize_Encoded_String3 : return Audio_Source_StreamSize_Encoded_String3;
                                    case Generic_Source_StreamSize_Encoded_String4 : return Audio_Source_StreamSize_Encoded_String4;
                                    case Generic_Source_StreamSize_Encoded_String5 : return Audio_Source_StreamSize_Encoded_String5;
                                    case Generic_Source_StreamSize_Encoded_Proportion : return Audio_Source_StreamSize_Encoded_Proportion;
                                    case Generic_Language : return Audio_Language;
                                    default: return (size_t)-1;
                                }
        case Stream_Text :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Text_Format;
                                    case Generic_Format_Info : return Text_Format_Info;
                                    case Generic_Format_Url : return Text_Format_Url;
                                    case Generic_Format_String : return Text_Format_String;
                                    case Generic_Format_Commercial : return Text_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Text_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Text_Format_Version;
                                    case Generic_Format_Profile : return Text_Format_Profile;
                                    case Generic_Format_Settings : return Text_Format_Settings;
                                    case Generic_Format_AdditionalFeatures : return Text_Format_AdditionalFeatures;
                                    case Generic_InternetMediaType : return Text_InternetMediaType;
                                    case Generic_CodecID : return Text_CodecID;
                                    case Generic_CodecID_Info : return Text_CodecID_Info;
                                    case Generic_CodecID_Hint : return Text_CodecID_Hint;
                                    case Generic_CodecID_Url : return Text_CodecID_Url;
                                    case Generic_CodecID_Description : return Text_CodecID_Description;
                                    case Generic_Codec : return Text_Codec;
                                    case Generic_Codec_String : return Text_Codec_String;
                                    case Generic_Codec_Info : return Text_Codec_Info;
                                    case Generic_Codec_Url : return Text_Codec_Url;
                                    case Generic_Codec_CC : return Text_Codec_CC;
                                    case Generic_Width: return Text_Width;
                                    case Generic_Height: return Text_Height;
                                    case Generic_Duration : return Text_Duration;
                                    case Generic_Duration_String : return Text_Duration_String;
                                    case Generic_Duration_String1 : return Text_Duration_String1;
                                    case Generic_Duration_String2 : return Text_Duration_String2;
                                    case Generic_Duration_String3 : return Text_Duration_String3;
                                    case Generic_Duration_String4 : return Text_Duration_String4;
                                    case Generic_Duration_String5 : return Text_Duration_String5;
                                    case Generic_Source_Duration : return Text_Source_Duration;
                                    case Generic_Source_Duration_String : return Text_Source_Duration_String;
                                    case Generic_Source_Duration_String1 : return Text_Source_Duration_String1;
                                    case Generic_Source_Duration_String2 : return Text_Source_Duration_String2;
                                    case Generic_Source_Duration_String3 : return Text_Source_Duration_String3;
                                    case Generic_Source_Duration_String4 : return Text_Source_Duration_String4;
                                    case Generic_Source_Duration_String5 : return Text_Source_Duration_String5;
                                    case Generic_BitRate_Mode : return Text_BitRate_Mode;
                                    case Generic_BitRate_Mode_String : return Text_BitRate_Mode_String;
                                    case Generic_BitRate : return Text_BitRate;
                                    case Generic_BitRate_String : return Text_BitRate_String;
                                    case Generic_BitRate_Minimum : return Text_BitRate_Minimum;
                                    case Generic_BitRate_Minimum_String : return Text_BitRate_Minimum_String;
                                    case Generic_BitRate_Nominal : return Text_BitRate_Nominal;
                                    case Generic_BitRate_Nominal_String : return Text_BitRate_Nominal_String;
                                    case Generic_BitRate_Maximum : return Text_BitRate_Maximum;
                                    case Generic_BitRate_Maximum_String : return Text_BitRate_Maximum_String;
                                    case Generic_BitRate_Encoded : return Text_BitRate_Encoded;
                                    case Generic_BitRate_Encoded_String : return Text_BitRate_Encoded_String;
                                    case Generic_FrameRate : return Text_FrameRate;
                                    case Generic_FrameRate_String: return Text_FrameRate_String;
                                    case Generic_FrameRate_Num: return Text_FrameRate_Num;
                                    case Generic_FrameRate_Den: return Text_FrameRate_Den;
                                    case Generic_FrameCount : return Text_FrameCount;
                                    case Generic_Source_FrameCount : return Text_Source_FrameCount;
                                    case Generic_ColorSpace : return Text_ColorSpace;
                                    case Generic_ChromaSubsampling : return Text_ChromaSubsampling;
                                    case Generic_Resolution : return Text_Resolution;
                                    case Generic_Resolution_String : return Text_Resolution_String;
                                    case Generic_BitDepth : return Text_BitDepth;
                                    case Generic_BitDepth_String : return Text_BitDepth_String;
                                    case Generic_Compression_Mode : return Text_Compression_Mode;
                                    case Generic_Compression_Mode_String : return Text_Compression_Mode_String;
                                    case Generic_Compression_Ratio : return Text_Compression_Ratio;
                                    case Generic_Delay : return Text_Delay;
                                    case Generic_Delay_String : return Text_Delay_String;
                                    case Generic_Delay_String1 : return Text_Delay_String1;
                                    case Generic_Delay_String2 : return Text_Delay_String2;
                                    case Generic_Delay_String3 : return Text_Delay_String3;
                                    case Generic_Delay_String4 : return Text_Delay_String4;
                                    case Generic_Delay_String5 : return Text_Delay_String5;
                                    case Generic_Delay_Settings : return Text_Delay_Settings;
                                    case Generic_Delay_DropFrame : return Text_Delay_DropFrame;
                                    case Generic_Delay_Source : return Text_Delay_Source;
                                    case Generic_Delay_Source_String : return Text_Delay_Source_String;
                                    case Generic_Delay_Original : return Text_Delay_Original;
                                    case Generic_Delay_Original_String : return Text_Delay_Original_String;
                                    case Generic_Delay_Original_String1 : return Text_Delay_Original_String1;
                                    case Generic_Delay_Original_String2 : return Text_Delay_Original_String2;
                                    case Generic_Delay_Original_String3 : return Text_Delay_Original_String3;
                                    case Generic_Delay_Original_String4 : return Text_Delay_Original_String4;
                                    case Generic_Delay_Original_Settings : return Text_Delay_Original_Settings;
                                    case Generic_Delay_Original_DropFrame : return Text_Delay_Original_DropFrame;
                                    case Generic_Delay_Original_Source : return Text_Delay_Original_Source;
                                    case Generic_Video_Delay : return Text_Video_Delay;
                                    case Generic_Video_Delay_String : return Text_Video_Delay_String;
                                    case Generic_Video_Delay_String1 : return Text_Video_Delay_String1;
                                    case Generic_Video_Delay_String2 : return Text_Video_Delay_String2;
                                    case Generic_Video_Delay_String3 : return Text_Video_Delay_String3;
                                    case Generic_Video_Delay_String4 : return Text_Video_Delay_String4;
                                    case Generic_TimeCode_FirstFrame : return Text_TimeCode_FirstFrame;
                                    case Generic_TimeCode_DropFrame: return Text_TimeCode_DropFrame;
                                    case Generic_TimeCode_Settings: return Text_TimeCode_Settings;
                                    case Generic_TimeCode_Source: return Text_TimeCode_Source;
                                    case Generic_StreamSize : return Text_StreamSize;
                                    case Generic_StreamSize_String : return Text_StreamSize_String;
                                    case Generic_StreamSize_String1 : return Text_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return Text_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return Text_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return Text_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return Text_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return Text_StreamSize_Proportion;
                                    case Generic_StreamSize_Encoded : return Text_StreamSize_Encoded;
                                    case Generic_StreamSize_Encoded_String : return Text_StreamSize_Encoded_String;
                                    case Generic_StreamSize_Encoded_String1 : return Text_StreamSize_Encoded_String1;
                                    case Generic_StreamSize_Encoded_String2 : return Text_StreamSize_Encoded_String2;
                                    case Generic_StreamSize_Encoded_String3 : return Text_StreamSize_Encoded_String3;
                                    case Generic_StreamSize_Encoded_String4 : return Text_StreamSize_Encoded_String4;
                                    case Generic_StreamSize_Encoded_String5 : return Text_StreamSize_Encoded_String5;
                                    case Generic_StreamSize_Encoded_Proportion : return Text_StreamSize_Encoded_Proportion;
                                    case Generic_Source_StreamSize : return Text_Source_StreamSize;
                                    case Generic_Source_StreamSize_String : return Text_Source_StreamSize_String;
                                    case Generic_Source_StreamSize_String1 : return Text_Source_StreamSize_String1;
                                    case Generic_Source_StreamSize_String2 : return Text_Source_StreamSize_String2;
                                    case Generic_Source_StreamSize_String3 : return Text_Source_StreamSize_String3;
                                    case Generic_Source_StreamSize_String4 : return Text_Source_StreamSize_String4;
                                    case Generic_Source_StreamSize_String5 : return Text_Source_StreamSize_String5;
                                    case Generic_Source_StreamSize_Proportion : return Text_Source_StreamSize_Proportion;
                                    case Generic_Source_StreamSize_Encoded : return Text_Source_StreamSize_Encoded;
                                    case Generic_Source_StreamSize_Encoded_String : return Text_Source_StreamSize_Encoded_String;
                                    case Generic_Source_StreamSize_Encoded_String1 : return Text_Source_StreamSize_Encoded_String1;
                                    case Generic_Source_StreamSize_Encoded_String2 : return Text_Source_StreamSize_Encoded_String2;
                                    case Generic_Source_StreamSize_Encoded_String3 : return Text_Source_StreamSize_Encoded_String3;
                                    case Generic_Source_StreamSize_Encoded_String4 : return Text_Source_StreamSize_Encoded_String4;
                                    case Generic_Source_StreamSize_Encoded_String5 : return Text_Source_StreamSize_Encoded_String5;
                                    case Generic_Source_StreamSize_Encoded_Proportion : return Text_Source_StreamSize_Encoded_Proportion;
                                    case Generic_Language : return Text_Language;
                                    default: return (size_t)-1;
                                }
        case Stream_Other :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Other_Format;
                                    case Generic_Format_Info : return Other_Format_Info;
                                    case Generic_Format_Url : return Other_Format_Url;
                                    case Generic_Format_String : return Other_Format_String;
                                    case Generic_Format_Commercial : return Other_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Other_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Other_Format_Version;
                                    case Generic_Format_Profile : return Other_Format_Profile;
                                    case Generic_Format_Settings : return Other_Format_Settings;
                                    case Generic_Format_AdditionalFeatures : return Other_Format_AdditionalFeatures;
                                    case Generic_CodecID : return Other_CodecID;
                                    case Generic_CodecID_Info : return Other_CodecID_Info;
                                    case Generic_CodecID_Hint : return Other_CodecID_Hint;
                                    case Generic_CodecID_Url : return Other_CodecID_Url;
                                    case Generic_CodecID_Description : return Other_CodecID_Description;
                                    case Generic_Duration : return Other_Duration;
                                    case Generic_Duration_String : return Other_Duration_String;
                                    case Generic_Duration_String1 : return Other_Duration_String1;
                                    case Generic_Duration_String2 : return Other_Duration_String2;
                                    case Generic_Duration_String3 : return Other_Duration_String3;
                                    case Generic_Duration_String4 : return Other_Duration_String4;
                                    case Generic_Duration_String5 : return Other_Duration_String5;
                                    case Generic_FrameRate : return Other_FrameRate;
                                    case Generic_FrameRate_String: return Other_FrameRate_String;
                                    case Generic_FrameRate_Num: return Other_FrameRate_Num;
                                    case Generic_FrameRate_Den: return Other_FrameRate_Den;
                                    case Generic_FrameCount : return Other_FrameCount;
                                    case Generic_Source_FrameCount : return Other_Source_FrameCount;
                                    case Generic_Delay : return Other_Delay;
                                    case Generic_Delay_String : return Other_Delay_String;
                                    case Generic_Delay_String1 : return Other_Delay_String1;
                                    case Generic_Delay_String2 : return Other_Delay_String2;
                                    case Generic_Delay_String3 : return Other_Delay_String3;
                                    case Generic_Delay_String4 : return Other_Delay_String4;
                                    case Generic_Delay_String5 : return Other_Delay_String5;
                                    case Generic_Delay_Settings : return Other_Delay_Settings;
                                    case Generic_Delay_DropFrame : return Other_Delay_DropFrame;
                                    case Generic_Delay_Source : return Other_Delay_Source;
                                    case Generic_Delay_Source_String : return Other_Delay_Source_String;
                                    case Generic_Delay_Original : return Other_Delay_Original;
                                    case Generic_Delay_Original_String : return Other_Delay_Original_String;
                                    case Generic_Delay_Original_String1 : return Other_Delay_Original_String1;
                                    case Generic_Delay_Original_String2 : return Other_Delay_Original_String2;
                                    case Generic_Delay_Original_String3 : return Other_Delay_Original_String3;
                                    case Generic_Delay_Original_String4 : return Other_Delay_Original_String4;
                                    case Generic_Delay_Original_Settings : return Other_Delay_Original_Settings;
                                    case Generic_Delay_Original_DropFrame : return Other_Delay_Original_DropFrame;
                                    case Generic_Delay_Original_Source : return Other_Delay_Original_Source;
                                    case Generic_Video_Delay : return Other_Video_Delay;
                                    case Generic_Video_Delay_String : return Other_Video_Delay_String;
                                    case Generic_Video_Delay_String1 : return Other_Video_Delay_String1;
                                    case Generic_Video_Delay_String2 : return Other_Video_Delay_String2;
                                    case Generic_Video_Delay_String3 : return Other_Video_Delay_String3;
                                    case Generic_Video_Delay_String4 : return Other_Video_Delay_String4;
                                    case Generic_TimeCode_FirstFrame : return Other_TimeCode_FirstFrame;
                                    case Generic_TimeCode_DropFrame: return Other_TimeCode_DropFrame;
                                    case Generic_TimeCode_Settings: return Other_TimeCode_Settings;
                                    case Generic_TimeCode_Source: return Other_TimeCode_Source;
                                    case Generic_StreamSize : return Other_StreamSize;
                                    case Generic_StreamSize_String : return Other_StreamSize_String;
                                    case Generic_StreamSize_String1 : return Other_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return Other_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return Other_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return Other_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return Other_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return Other_StreamSize_Proportion;
                                    case Generic_StreamSize_Encoded : return Other_StreamSize_Encoded;
                                    case Generic_StreamSize_Encoded_String : return Other_StreamSize_Encoded_String;
                                    case Generic_StreamSize_Encoded_String1 : return Other_StreamSize_Encoded_String1;
                                    case Generic_StreamSize_Encoded_String2 : return Other_StreamSize_Encoded_String2;
                                    case Generic_StreamSize_Encoded_String3 : return Other_StreamSize_Encoded_String3;
                                    case Generic_StreamSize_Encoded_String4 : return Other_StreamSize_Encoded_String4;
                                    case Generic_StreamSize_Encoded_String5 : return Other_StreamSize_Encoded_String5;
                                    case Generic_StreamSize_Encoded_Proportion : return Other_StreamSize_Encoded_Proportion;
                                    case Generic_Source_StreamSize : return Other_Source_StreamSize;
                                    case Generic_Source_StreamSize_String : return Other_Source_StreamSize_String;
                                    case Generic_Source_StreamSize_String1 : return Other_Source_StreamSize_String1;
                                    case Generic_Source_StreamSize_String2 : return Other_Source_StreamSize_String2;
                                    case Generic_Source_StreamSize_String3 : return Other_Source_StreamSize_String3;
                                    case Generic_Source_StreamSize_String4 : return Other_Source_StreamSize_String4;
                                    case Generic_Source_StreamSize_String5 : return Other_Source_StreamSize_String5;
                                    case Generic_Source_StreamSize_Proportion : return Other_Source_StreamSize_Proportion;
                                    case Generic_Source_StreamSize_Encoded : return Other_Source_StreamSize_Encoded;
                                    case Generic_Source_StreamSize_Encoded_String : return Other_Source_StreamSize_Encoded_String;
                                    case Generic_Source_StreamSize_Encoded_String1 : return Other_Source_StreamSize_Encoded_String1;
                                    case Generic_Source_StreamSize_Encoded_String2 : return Other_Source_StreamSize_Encoded_String2;
                                    case Generic_Source_StreamSize_Encoded_String3 : return Other_Source_StreamSize_Encoded_String3;
                                    case Generic_Source_StreamSize_Encoded_String4 : return Other_Source_StreamSize_Encoded_String4;
                                    case Generic_Source_StreamSize_Encoded_String5 : return Other_Source_StreamSize_Encoded_String5;
                                    case Generic_Source_StreamSize_Encoded_Proportion : return Other_Source_StreamSize_Encoded_Proportion;
                                    case Generic_Language : return Other_Language;
                                    default: return (size_t)-1;
                                }
        case Stream_Image :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Image_Format;
                                    case Generic_Format_Info : return Image_Format_Info;
                                    case Generic_Format_Url : return Image_Format_Url;
                                    case Generic_Format_String : return Image_Format_String;
                                    case Generic_Format_Commercial : return Image_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Image_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Image_Format_Version;
                                    case Generic_Format_Profile : return Image_Format_Profile;
                                    case Generic_Format_AdditionalFeatures : return Image_Format_AdditionalFeatures;
                                    case Generic_InternetMediaType : return Image_InternetMediaType;
                                    case Generic_CodecID : return Image_CodecID;
                                    case Generic_CodecID_Info : return Image_CodecID_Info;
                                    case Generic_CodecID_Hint : return Image_CodecID_Hint;
                                    case Generic_CodecID_Url : return Image_CodecID_Url;
                                    case Generic_CodecID_Description : return Image_CodecID_Description;
                                    case Generic_Codec : return Image_Codec;
                                    case Generic_Codec_String : return Image_Codec_String;
                                    case Generic_Codec_Info : return Image_Codec_Info;
                                    case Generic_Codec_Url : return Image_Codec_Url;
                                    case Generic_Width: return Image_Width;
                                    case Generic_Height: return Image_Height;
                                    case Generic_ColorSpace : return Image_ColorSpace;
                                    case Generic_ChromaSubsampling : return Image_ChromaSubsampling;
                                    case Generic_Resolution : return Image_Resolution;
                                    case Generic_Resolution_String : return Image_Resolution_String;
                                    case Generic_BitDepth : return Image_BitDepth;
                                    case Generic_BitDepth_String : return Image_BitDepth_String;
                                    case Generic_Compression_Mode : return Image_Compression_Mode;
                                    case Generic_Compression_Mode_String : return Image_Compression_Mode_String;
                                    case Generic_Compression_Ratio : return Image_Compression_Ratio;
                                    case Generic_StreamSize : return Image_StreamSize;
                                    case Generic_StreamSize_String : return Image_StreamSize_String;
                                    case Generic_StreamSize_String1 : return Image_StreamSize_String1;
                                    case Generic_StreamSize_String2 : return Image_StreamSize_String2;
                                    case Generic_StreamSize_String3 : return Image_StreamSize_String3;
                                    case Generic_StreamSize_String4 : return Image_StreamSize_String4;
                                    case Generic_StreamSize_String5 : return Image_StreamSize_String5;
                                    case Generic_StreamSize_Proportion : return Image_StreamSize_Proportion;
                                    case Generic_Language : return Image_Language;
                                    default: return (size_t)-1;
                                }
        case Stream_Menu :
                                switch (StreamPos)
                                {
                                    case Generic_Format : return Menu_Format;
                                    case Generic_Format_Info : return Menu_Format_Info;
                                    case Generic_Format_Url : return Menu_Format_Url;
                                    case Generic_Format_String : return Menu_Format_String;
                                    case Generic_Format_Commercial : return Menu_Format_Commercial;
                                    case Generic_Format_Commercial_IfAny : return Menu_Format_Commercial_IfAny;
                                    case Generic_Format_Version : return Menu_Format_Version;
                                    case Generic_Format_Profile : return Menu_Format_Profile;
                                    case Generic_Format_Settings : return Menu_Format_Settings;
                                    case Generic_CodecID : return Menu_CodecID;
                                    case Generic_CodecID_Info : return Menu_CodecID_Info;
                                    case Generic_CodecID_Hint : return Menu_CodecID_Hint;
                                    case Generic_CodecID_Url : return Menu_CodecID_Url;
                                    case Generic_CodecID_Description : return Menu_CodecID_Description;
                                    case Generic_Codec : return Menu_Codec;
                                    case Generic_Codec_String : return Menu_Codec_String;
                                    case Generic_Codec_Info : return Menu_Codec_Info;
                                    case Generic_Codec_Url : return Menu_Codec_Url;
                                    case Generic_Duration : return Menu_Duration;
                                    case Generic_Duration_String : return Menu_Duration_String;
                                    case Generic_Duration_String1 : return Menu_Duration_String1;
                                    case Generic_Duration_String2 : return Menu_Duration_String2;
                                    case Generic_Duration_String3 : return Menu_Duration_String3;
                                    case Generic_Duration_String4 : return Menu_Duration_String4;
                                    case Generic_Duration_String5 : return Menu_Duration_String5;
                                    case Generic_Language : return Menu_Language;
                                    case Generic_ServiceName : return Menu_ServiceName;
                                    case Generic_ServiceProvider : return Menu_ServiceProvider;
                                    default: return (size_t)-1;
                                }
        default: return (size_t)-1;
    }
}

} //NameSpace
