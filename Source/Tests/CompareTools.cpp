/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

// Comparison of the output of MediaInfoLib with the ones of FFmpeg (ffprobe) and ExifTool on a corpus of files.
// The outputs of the other tools are converted to the fields of MediaInfo, then the values are compared.
// CompareTools_Names.csv has the names with the same meaning, CompareTools_Expected.csv the intended differences.
// Documentation: Source/Doc/CompareTools.md

#include "MediaInfo/MediaInfo.h"
#include "MediaInfo/MediaInfo_Config.h"
#include "ZenLib/Dir.h"
#include "ZenLib/File.h"
#include "ZenLib/FileName.h"
#include "ZenLib/ZtringListList.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <clocale>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <thread>
#include <vector>
#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include <shellapi.h>
#else
    #include <sys/wait.h>
#endif

using ZenLib::Ztring;

namespace
{
typedef std::vector<std::string> strings; // In UTF-8

const unsigned Timeout=120; // Maximum duration of the analysis of a file by the library, in seconds

//***************************************************************************
// Texts
//***************************************************************************

strings Split(const std::string& Value, const std::string& Separator)
{
    strings Items;
    size_t Begin=0;
    for (size_t End; (End=Value.find(Separator, Begin))!=std::string::npos; Begin=End+Separator.size())
        Items.push_back(Value.substr(Begin, End-Begin));
    Items.push_back(Value.substr(Begin));
    return Items;
}

std::string Lower(std::string Value)
{
    for (char& Character : Value)
        if (Character>='A' && Character<='Z')
            Character+='a'-'A';
    return Value;
}

// "*" is for any text, "?" for any character
bool Wildcard(const char* Value, const char* Pattern)
{
    const char* Star=nullptr; // What follows the last "*", and the value from which it is tested
    const char* Star_Value=nullptr;
    for (;;)
    {
        if (*Pattern=='*')
        {
            Star=++Pattern;
            Star_Value=Value;
        }
        else if (!*Value)
            return !*Pattern;
        else if (*Pattern=='?')
        {
            ++Pattern;
            do
                ++Value;
            while ((*Value&0xC0)==0x80); // All the bytes of the character
        }
        else if (*Pattern==*Value)
        {
            ++Pattern;
            ++Value;
        }
        else if (Star)
        {
            Pattern=Star;
            Value=++Star_Value;
        }
        else
            return false;
    }
}

// Patterns are separated by "|", "-" is for no value. Any value is accepted if there is no pattern
bool Match(const std::string& Value, const std::string& Patterns)
{
    for (const std::string& Pattern : Split(Patterns, "|"))
        if (Patterns.empty() || (Pattern=="-" ? Value.empty() : Wildcard(Value.c_str(), Pattern.c_str())))
            return true;
    return false;
}

// With a single space between the words, and line breaks replaced by " / " as MediaInfo does
std::string Clean(const std::string& Value)
{
    std::string Result;
    std::string Separator;
    for (const char Character : Value)
        if (strchr("\r\n", Character))
            Separator=" / ";
        else if (!strchr(" \t", Character))
        {
            if (!Result.empty())
                Result+=Separator;
            Result+=Character;
            Separator.clear();
        }
        else if (Separator.empty())
            Separator=" ";
    return Result;
}

// Words in lower case, with a space before and after each of them, without punctuation and symbols
std::string Words(const std::string& Value)
{
    const std::string Text=Lower(Value)+' ';
    std::string Result(1, ' ');
    for (size_t I=0; I<Text.size(); ++I)
    {
        const unsigned char Character=Text[I];
        if (Character==0xC2 || Character==0xE2) // Symbols (U+0080 to U+00BF, U+2000 to U+2FFF)
            I+=Character==0xC2 ? 1 : 2;
        else if (Character>=0x80 || isalnum(Character))
            Result+=Text[I];
        else if (Result.back()!=' ')
            Result+=' ';
    }
    return Result;
}

// Same without spaces
std::string Letters(const std::string& Value)
{
    std::string Result=Words(Value);
    Result.erase(std::remove(Result.begin(), Result.end(), ' '), Result.end());
    return Result;
}

//***************************************************************************
// Values
//***************************************************************************

// If the whole text is a number
bool ToNumber(const std::string& Value, double& Number)
{
    if (Value.empty() || Value.find_first_not_of("0123456789+-.eE")!=std::string::npos)
        return false;
    char* End;
    Number=strtod(Value.c_str(), &End);
    return !*End;
}

// Number of a text like "16:9" or "30000/1001", 0 if it is not known
double Ratio(const std::string& Value)
{
    const size_t Separator=Value.find_first_of(":/");
    double Numerator, Denominator;
    if (Separator==std::string::npos || !ToNumber(Value.substr(0, Separator), Numerator) || !ToNumber(Value.substr(Separator+1), Denominator) || Denominator==0)
        return 0;
    return Numerator/Denominator;
}

// Value, or percentage of a number
double Tolerance(const std::string& Value, double Number)
{
    return atof(Value.c_str())*(Match(Value, "*%") ? std::fabs(Number)/100 : 1);
}

// Year, month, day, hour, minute, second, up to the precision of the date. The time zone is ignored
std::vector<int> Date(const std::string& Value)
{
    std::vector<int> Items;
    const char* Pos=Value.c_str();
    while (Items.size()<6 && isdigit((unsigned char)*Pos))
    {
        char* End;
        Items.push_back((int)strtol(Pos, &End, 10));
        if (Items.size()==1 && End!=Pos+4)
            return std::vector<int>();
        Pos=End+strspn(End, " -:/.T");
    }
    return Items;
}

// Latitude and longitude in degrees, from a text like "48.8577 2.295", or with degrees, minutes and seconds
std::vector<double> Location(const std::string& Value)
{
    std::vector<double> Items;
    for (std::string Part : Split(Value, " "))
    {
        double Unit=Match(Part, "*S|*W") ? -1 : 1;
        for (char& Character : Part)
            if (!strchr("0123456789.-", Character))
                Character=' ';
        std::istringstream Numbers(Part); // Degrees, minutes, seconds
        double Result=0;
        for (double Number; Numbers >> Number; Unit/=60)
            Result+=Number*Unit;
        Items.push_back(Result);
    }
    return Items;
}

// Code without the region, with 2 letters if there is one, empty if it is not known
std::string Language(const std::string& Value)
{
    const std::string Code=Lower(Value.substr(0, Value.find_first_of("-_")));
    if (Match(Code, "und|zxx") || Code.find_first_not_of("abcdefghijklmnopqrstuvwxyz")!=std::string::npos)
        return std::string();
    const std::string Short=MediaInfoLib::Config.Iso639_1_Get(Code);
    return Short.empty() ? Code : Short;
}

//***************************************************************************
// JSON
//***************************************************************************

// Value: a text (also for a number), or the items of an object or of an array
struct json
{
    std::string Name;
    std::string Value;
    std::vector<json> Items;

    // Item of an object, empty if there is none
    const json& operator[](const std::string& Item) const
    {
        static const json Empty=json();
        const auto Found=std::find_if(Items.begin(), Items.end(), [&](const json& Value) { return Value.Name==Item; });
        return Found==Items.end() ? Empty : *Found;
    }
};

const char* const Json_Spaces=" \t\r\n";

// The position is after the value, or null if it is not valid
const char* Json_Text(const char* Pos, std::string& Text)
{
    if (*Pos!='"')
        return nullptr;
    while (*++Pos!='"')
    {
        if (*Pos=='\\')
            switch (*++Pos)
            {
                case 'b': Text+='\b'; continue;
                case 'f': Text+='\f'; continue;
                case 'n': Text+='\n'; continue;
                case 'r': Text+='\r'; continue;
                case 't': Text+='\t'; continue;
                case 'u': // The tools use it only for the control characters
                {
                    const std::string Code(Pos+1, std::find(Pos+1, Pos+5, '\0'));
                    Text+=Ztring(1, (ZenLib::Char)strtoul(Code.c_str(), nullptr, 16)).To_UTF8();
                    Pos+=Code.size();
                    continue;
                }
                default:;
            }
        if (!*Pos)
            return nullptr;
        Text+=*Pos;
    }
    return Pos+1;
}

const char* Json_Read(const char* Pos, json& Item)
{
    Pos+=strspn(Pos, Json_Spaces);
    if (*Pos=='"')
        return Json_Text(Pos, Item.Value);
    if (*Pos!='{' && *Pos!='[')
    {
        Item.Value.assign(Pos, strcspn(Pos, ",]} \t\r\n"));
        return Item.Value.empty() ? nullptr : Pos+Item.Value.size();
    }
    const bool IsObject=*Pos++=='{';
    for (;;)
    {
        Pos+=strspn(Pos, Json_Spaces);
        if (*Pos==(IsObject ? '}' : ']'))
            return Pos+1;
        if (!Item.Items.empty() && *Pos++!=',')
            return nullptr;
        Item.Items.push_back(json());
        if (IsObject)
        {
            Pos=Json_Text(Pos+strspn(Pos, Json_Spaces), Item.Items.back().Name);
            if (!Pos || *(Pos+=strspn(Pos, Json_Spaces))!=':')
                return nullptr;
            ++Pos;
        }
        Pos=Json_Read(Pos, Item.Items.back());
        if (!Pos)
            return nullptr;
    }
}

//***************************************************************************
// Streams
//***************************************************************************

// The fields have the names of the JSON output of MediaInfo, whatever is the tool.
// For the other tools, there may be several names by order of preference (e.g. "Title/Movie"), and several values
struct stream
{
    std::string Kind;
    std::string ID; // In the container (e.g. PID, track ID)
    std::string Order; // Position in the container, all kinds together
    std::map<std::string, strings> Fields;

    explicit stream(const std::string& Kind_) : Kind(Kind_) {}

    // First value, empty if there is none
    const std::string& Get(const std::string& Name) const
    {
        static const std::string Empty;
        const auto Field=Fields.find(Name);
        return Field==Fields.end() ? Empty : Field->second[0];
    }

    // Value of another tool if it is known, instead of the previous one. All the values are kept for the file, it may have several blocks of metadata
    void Set(const std::string& Name, const std::string& Value)
    {
        const std::string Text=Name=="Language" ? Language(Value) : Clean(Value);
        if (Match(Text, "-|unknown|unspecified|undef|inf") || (Text.find_first_not_of(" 0.:/-?")==std::string::npos && Name!="TimeCode_FirstFrame"))
            return;
        const size_t Separator=Match(Name, "Part_Position|Track_Position") ? Text.find_first_of("/o") : std::string::npos;
        strings& Values=Fields[Name];
        if (Kind!="General")
            Values.clear();
        Values.push_back(Text.substr(0, Separator));
        if (Separator!=std::string::npos) // "1/10" with FFmpeg, "1 of 10" with ExifTool
            Set(Name+"_Total", Text.substr(std::min(Text.find_first_of("0123456789", Separator), Text.size())));
    }
    void Set(const std::string& Name, double Value)
    {
        char Text[32];
        snprintf(Text, sizeof(Text), "%g", Value);
        Set(Name, std::string(Text));
    }

    // Image which is not the main content (e.g. cover, thumbnail)
    bool IsSecondary() const
    {
        return Kind=="Image" && !Match(Get("Type"), "-|Primary");
    }
};
typedef std::vector<stream> streams;

//---------------------------------------------------------------------------
streams Read_MediaInfo(const json& Document)
{
    streams Streams;
    for (const json& Track : Document["media"]["track"].Items)
    {
        stream Stream(Track["@type"].Value);
        Stream.ID=Track["ID"].Value;
        Stream.Order=Track["StreamOrder"].Value;
        for (const json& Field : Track.Items)
        {
            Stream.Fields[Field.Name].push_back(Clean(Field.Value));
            for (const json& Extra : Field.Items)
                Stream.Fields[Field.Name+'.'+Extra.Name].push_back(Clean(Extra.Value));
        }
        Streams.push_back(Stream);
    }
    return Streams;
}

//---------------------------------------------------------------------------
json FFmpeg_PixelFormats; // Descriptions by ffprobe
std::map<std::string, std::string> FFmpeg_ChannelLayouts; // Channels by name of layout

const char* const FFmpeg_Tags[][2]=
{
    {"album", "Album"},
    {"album_artist", "Album_Performer"},
    {"artist", "Performer"},
    {"comment", "Comment/Description/Title_More"},
    {"composer", "Composer"},
    {"copyright", "Copyright"},
    {"creation_time", "Encoded_Date/Recorded_Date/Mastered_Date"},
    {"date", "Recorded_Date/Released_Date/Encoded_Date"},
    {"description", "Description/Comment/extra.Description"},
    {"disc", "Part_Position"},
    {"encoder", "Encoded_Application/Encoded_Library/Encoded_Library_String/Encoded_OperatingSystem_Version"},
    {"genre", "Genre"},
    {"timecode", "TimeCode_FirstFrame"},
    {"title", "Title/Movie/Track"},
    {"track", "Track_Position"},
};

void FFmpeg_SetTags(stream& Stream, const json& Tags)
{
    for (const json& Tag : Tags.Items)
        for (const auto& Item : FFmpeg_Tags)
            if (Lower(Tag.Name)==Item[0])
                Stream.Set(Item[1], Tag.Value);
}

void FFmpeg_SetProfile(stream& Stream, const json& Item)
{
    const std::string& Codec=Item["codec_name"].Value;
    const std::string& Profile=Item["profile"].Value;
    double Number;
    if (!ToNumber(Profile, Number)) // Else value of the stream without name
        Stream.Set(Codec=="dnxhd" ? "Format_Commercial" : Stream.Kind=="Audio" && Codec!="mpegh_3d_audio" ? "Format_AdditionalFeatures" : "Format_Profile", Profile);

    static const char* const Mpeg2_Levels[]={"", "", "High", "", "High", "Main", "High 1440", "", "Main", "", "Low"}; // 2 and 5 are for the profile 4:2:2
    const int Level=atoi(Item["level"].Value.c_str());
    if (Level<=0)
        return;
    if (Codec=="h264")
        Stream.Set("Format_Level", Level/10.0);
    if (Codec=="hevc")
        Stream.Set("Format_Level", Level/30.0);
    if (Codec=="vvc")
        Stream.Set("Format_Level", Level/16+Level%16/3/10.0);
    if (Codec=="av1")
        Stream.Set("Format_Level", 2+Level/4+Level%4/10.0);
    if (Codec=="mpeg2video" && Level<=10)
        Stream.Set("Format_Level", std::string(Mpeg2_Levels[Level]));
}

void FFmpeg_SetPixelFormat(stream& Stream, const std::string& Name)
{
    static const char* const ChromaSubsamplings[3][3]= // By log2 of the horizontal and vertical ratios
    {
        {"4:4:4", "4:4:0", ""},
        {"4:2:2", "4:2:0", ""},
        {"4:1:1", "", "4:1:0"},
    };
    for (const json& Format : FFmpeg_PixelFormats["pixel_formats"].Items)
    {
        if (Format["name"].Value!=Name)
            continue;
        const std::vector<json>& Components=Format["components"].Items;
        const bool IsPalette=Format["flags"]["palette"].Value=="1";
        const bool IsRGB=Format["flags"]["rgb"].Value=="1" || IsPalette;
        const bool IsXYZ=Match(Name, "xyz*");
        const bool IsYUV=!IsRGB && !IsXYZ && Components.size()>2;
        const bool HasAlpha=Format["flags"]["alpha"].Value=="1" && !IsPalette;
        if (!Match(Name, "bayer*"))
            Stream.Set("ColorSpace", std::string(IsRGB ? "RGB" : IsXYZ ? "XYZ" : IsYUV ? "YUV" : "Y")+(HasAlpha ? "A" : ""));
        if (IsYUV)
            Stream.Set("ChromaSubsampling", std::string(ChromaSubsamplings[atoi(Format["log2_chroma_w"].Value.c_str())%3][atoi(Format["log2_chroma_h"].Value.c_str())%3]));
        const auto IsSame=[&](const json& Component) { return Component["bit_depth"].Value==Components[0]["bit_depth"].Value; };
        if (!IsPalette && !Components.empty() && std::all_of(Components.begin(), Components.end(), IsSame))
            Stream.Set("BitDepth", Components[0]["bit_depth"].Value);
    }
}

void FFmpeg_SetVideo(stream& Stream, const json& Item)
{
    Stream.Set("Width", Item["width"].Value);
    Stream.Set("Height", Item["height"].Value);
    Stream.Set("PixelAspectRatio", Ratio(Item["sample_aspect_ratio"].Value));
    Stream.Set("DisplayAspectRatio", Ratio(Item["display_aspect_ratio"].Value));
    FFmpeg_SetPixelFormat(Stream, Item["pix_fmt"].Value);
    Stream.Set("colour_range", Item["color_range"].Value);
    Stream.Set("colour_primaries", Item["color_primaries"].Value);
    Stream.Set("transfer_characteristics", Item["color_transfer"].Value);
    Stream.Set("matrix_coefficients", Item["color_space"].Value);
    Stream.Set("ChromaSubsampling_Position", Item["chroma_location"].Value);
    const std::string& FieldOrder=Item["field_order"].Value;
    if (FieldOrder=="progressive")
        Stream.Set("ScanType", "Progressive");
    if (Match(FieldOrder, "tt|tb|bt|bb")) // The first letter is for the order of storage, the second one for the order of display
    {
        Stream.Set("ScanType", "Interlaced");
        Stream.Set("ScanOrder", FieldOrder[1]=='t' ? "TFF" : "BFF");
    }
    for (const json& SideData : Item["side_data_list"].Items)
    {
        Stream.Set("MaxCLL", SideData["max_content"].Value);
        Stream.Set("MaxFALL", SideData["max_average"].Value);
        Stream.Set("MasteringDisplay_Luminance_Min", Ratio(SideData["min_luminance"].Value));
        Stream.Set("MasteringDisplay_Luminance_Max", Ratio(SideData["max_luminance"].Value));
        if (SideData["side_data_type"].Value=="Display Matrix")
            Stream.Set("Rotation", std::fmod(360-atof(SideData["rotation"].Value.c_str()), 360)); // It is counterclockwise
        if (SideData["side_data_type"].Value=="DOVI configuration record")
            Stream.Set("HDR_Format", "Dolby Vision");
    }
}

void FFmpeg_SetAudio(stream& Stream, const json& Item)
{
    Stream.Set("Channels", Item["channels"].Value);
    Stream.Set("SamplingRate", Item["sample_rate"].Value);
    std::string Layout=Item["channel_layout"].Value;
    if (FFmpeg_ChannelLayouts.count(Layout))
        Layout=FFmpeg_ChannelLayouts[Layout];
    else if (Match(Layout, "*(*+*)")) // Without name, e.g. "6 channels (FL+FR+FC+LFE+FLC+FRC)"
        Layout=Layout.substr(Layout.find('(')+1, Layout.find(')')-Layout.find('(')-1);
    std::replace(Layout.begin(), Layout.end(), '+', ' ');
    if (!Match(Layout, "* channels"))
        Stream.Set("ChannelLayout", Layout);
}

// Parts of a stream: FFmpeg shows each of them, MediaInfo only the whole
void FFmpeg_SetGroup(streams& Streams, const json& Group)
{
    const std::string& Type=Group["type"].Value;
    if (!Match(Type, "Tile Grid|IAMF Audio Element|Dolby Vision*"))
        return;
    bool IsFirst=true; // It is used for the whole
    for (const json& Item : Group["streams"].Items)
    {
        const size_t Position=1+(size_t)atoi(Item["index"].Value.c_str()); // After the general stream
        if (Position>=Streams.size())
            continue;
        stream& Stream=Streams[Position];
        if (!IsFirst)
            Stream.Kind="Other";
        else if (Type=="Tile Grid")
        {
            Stream.Kind="Image";
            Stream.ID=std::to_string(strtoul(Group["id"].Value.c_str(), nullptr, 0));
            Stream.Order.clear();
            Stream.Fields.erase("DisplayAspectRatio"); // It is the one of the first tile
            for (const json& Grid : Group["components"].Items)
            {
                Stream.Set("Width", Grid["width"].Value);
                Stream.Set("Height", Grid["height"].Value);
            }
        }
        IsFirst=false;
    }
}

streams Read_FFmpeg(const json& Document)
{
    const json& Container=Document["format"];
    const std::string& Format=Container["format_name"].Value;
    if (Format.empty())
        return streams(); // Not supported
    const bool IsImage=Match(Format, "*_pipe|image2|jpeg_mpf");
    streams Streams(1, stream("General"));
    Streams[0].Set("Format", Format);
    FFmpeg_SetTags(Streams[0], Container["tags"]);
    if (!IsImage) // An image is shown as a video with 1 frame
    {
        Streams[0].Set("Duration", Container["duration"].Value);
        Streams[0].Set("OverallBitRate", Container["bit_rate"].Value);
    }

    for (const json& Item : Document["streams"].Items)
    {
        const std::string& Type=Item["codec_type"].Value;
        const bool IsCover=Item["disposition"]["attached_pic"].Value=="1";
        const bool IsMissing=Format=="jpeg_mpf" && Item["width"].Value=="0"; // Image of the multi-picture index which is not in the file
        stream Stream(Type=="audio" ? "Audio" : Type=="subtitle" ? "Text" : Type!="video" || IsMissing ? "Other" : IsCover || IsImage ? "Image" : "Video");
        Stream.Order=Item["index"].Value;
        Stream.ID=Item["id"].Value;
        if (Match(Stream.ID, "0x*"))
        {
            const unsigned long ID=strtoul(Stream.ID.c_str(), nullptr, 16);
            Stream.ID=(Format=="mpeg" && ID<=0xFF ? "189-" : "")+std::to_string(Format=="mpeg" ? ID&0xFF : ID); // Small values are for the parts of the private stream 1 of MPEG-PS
        }
        if (IsCover)
            Stream.Set("Type", "Cover"); // Its tags are only the kind and the name of the picture
        else
            FFmpeg_SetTags(Format=="ogg" ? Streams[0] : Stream, Item["tags"]); // The tags of Ogg are in its streams
        Stream.Set("Language", Item["tags"]["language"].Value);
        Stream.Set("Format", Item["codec_name"].Value);
        FFmpeg_SetProfile(Stream, Item);
        if (Type=="video")
            FFmpeg_SetVideo(Stream, Item);
        if (Type=="audio")
            FFmpeg_SetAudio(Stream, Item);
        Stream.Set("BitDepth", Item["bits_per_sample"].Value);
        Stream.Set("BitDepth", Item["bits_per_raw_sample"].Value);
        if (Stream.Kind!="Image")
        {
            Stream.Set("Duration", Item["duration"].Value);
            Stream.Set("BitRate", Item["bit_rate"].Value);
        }
        if (Stream.Kind=="Video")
        {
            Stream.Set("FrameRate", Ratio(Item["r_frame_rate"].Value));
            Stream.Set("FrameRate", Ratio(Item["avg_frame_rate"].Value));
            Stream.Set("FrameCount", Item["nb_frames"].Value);
            Stream.Set("FrameCount", Item["nb_read_packets"].Value);
        }
        if (Format=="matroska,webm") // Other formats have no such flag
        {
            Stream.Set("Default", Item["disposition"]["default"].Value=="1" ? "Yes" : "No");
            Stream.Set("Forced", Item["disposition"]["forced"].Value=="1" ? "Yes" : "No");
        }
        Streams.push_back(Stream);
    }
    for (const json& Group : Document["stream_groups"].Items)
        FFmpeg_SetGroup(Streams, Group);
    if (!Document["chapters"].Items.empty())
        Streams.push_back(stream("Menu"));
    return Streams;
}

//---------------------------------------------------------------------------
// Tags, with their group if it is significant, kinds of stream (the ones of an image are like the ones of a video), fields
const char* const ExifTool_Tags[][3]=
{
    // Container
    {"FileType", "General", "Format"},
    {"MIMEType", "General", "InternetMediaType"},
    {"Duration", "General", "Duration"},
    // Metadata
    {"Album", "General", "Album"},
    {"AlbumArtist", "General", "Album_Performer"},
    {"Artist", "General", "Performer/Director/Encoded_Library"},
    {"Author", "General", "Performer/Director/Encoded_Library"},
    {"Comment", "General", "Comment/Description"},
    {"Composer", "General", "Composer"},
    {"Copyright", "General", "Copyright"},
    {"Creator", "General", "Performer/Director/Encoded_Library"},
    {"DateTimeOriginal", "General", "Recorded_Date/Mastered_Date/Encoded_Date"},
    {"Description", "General", "Description/Comment/Title"},
    {"DiskNumber", "General", "Part_Position"},
    {"Encoder", "General", "Encoded_Application/Encoded_Library/Encoded_Library_String"},
    {"ExifIFD:CreateDate", "General", "Mastered_Date"},
    {"Genre", "General", "Genre"},
    {"GPSPosition", "General", "Recorded_Location"},
    {"IFD0:ModifyDate", "General", "Encoded_Date"},
    {"ImageDescription", "General", "Description/Comment/Title"},
    {"Keywords", "General", "Keywords/Subject"},
    {"Make", "General", "Encoded_Hardware_CompanyName/Encoded_Hardware/Encoded_Application_CompanyName"},
    {"Model", "General", "Encoded_Hardware_Model/Encoded_Hardware_Name/Encoded_Hardware"},
    {"MuxingApp", "General", "Encoded_Library"},
    {"Rights", "General", "Copyright"},
    {"Software", "General", "Encoded_Application/Encoded_Application_String/Encoded_Application_Version/Encoded_Library/Encoded_Library_String/Encoded_OperatingSystem_Version/Encoded_Hardware_Version"},
    {"Subject", "General", "Keywords/Subject"},
    {"Title", "General", "Title/Movie/Track"},
    {"TrackNumber", "General", "Track_Position"},
    {"UserComment", "General", "Comment/Description"},
    {"WritingApp", "General", "Encoded_Application"},
    // Camera
    {"ExifIFD:ExposureCompensation", "General", "extra.ExposureBiasValue"},
    {"ExifIFD:ExposureTime", "General", "extra.ShutterSpeed_Time"},
    {"ExifIFD:FNumber", "General", "extra.IrisFNumber"},
    {"ExifIFD:FocalLength", "General", "extra.LensZoomActualFocalLength"},
    {"ExifIFD:FocalLengthIn35mmFormat", "General", "extra.LensZoom35mmStillCameraEquivalent"},
    {"ExifIFD:ISO", "General", "extra.ISOSensitivity"},
    {"ExifIFD:LensMake", "General", "extra.LensMake"},
    {"ExifIFD:LensModel", "General", "extra.LensModel"},
    // Streams
    {"AudioBitrate", "Audio", "BitRate"},
    {"AudioBitsPerSample", "Audio", "BitDepth"},
    {"AudioChannels", "Audio", "Channels"},
    {"AudioSampleRate", "Audio", "SamplingRate"},
    {"Channels", "Audio", "Channels"},
    {"ColorPrimaries", "Video", "colour_primaries"},
    {"File:YCbCrSubSampling", "Video", "ChromaSubsampling"},
    {"FrameRate", "Video", "FrameRate"},
    {"MatrixCoefficients", "Video", "matrix_coefficients"},
    {"NumChannels", "Audio", "Channels"},
    {"SampleRate", "Audio", "SamplingRate"},
    {"TransferCharacteristics", "Video", "transfer_characteristics"},
    {"VideoCodec", "Video", "CodecID"},
    {"VideoCodecID", "Video", "CodecID"},
    {"VideoFrameCount", "Video", "FrameCount"},
    {"VideoFrameRate", "Video", "FrameRate"},
    // Tracks
    {"Track:AudioCodecID", "Audio", "CodecID"},
    {"Track:AudioFormat", "Audio", "CodecID"},
    {"Track:CompressorID", "Video", "CodecID"},
    {"Track:ImageHeight", "Video", "Height"},
    {"Track:ImageWidth", "Video", "Width"},
    {"Track:MediaLanguageCode", "Video|Audio|Text", "Language"},
    {"Track:SourceImageHeight", "Video", "Height"},
    {"Track:SourceImageWidth", "Video", "Width"},
    {"Track:SubtitleCodecID", "Text", "CodecID"},
    {"Track:TrackDuration", "Video|Audio|Text", "Duration"},
    {"Track:TrackLanguage", "Video|Audio|Text", "Language"},
};

// Groups which are not about the main content of the file (e.g. preview, history), and tag with another meaning in a group
const char* const ExifTool_Ignored="System:*|ExifTool:*|IFD1:*|IFD2:*|IFD3:*|IFD4:*|IFD5:*|SubIFD*:*|MPImage*:*|PreviewIFD*:*|XMP-xmpMM:*|XMP-crs:*|XMP-photomech:*|XMP-xmpDM:*|JFXX:*|Photoshop:*|ICC*:*|OpenEXR:Channels";

// Value of a tag as a text, empty if it is not known or not a text
std::string ExifTool_Value(const json& Tags, const json& Tag)
{
    std::string Value=Tag.Value;
    for (const json& Item : Tag.Items)
        Value+=(Value.empty() ? "" : " / ")+Item.Value;
    if (Match(Value, "(Binary data *") || std::any_of(Value.begin(), Value.end(), [](unsigned char Character) { return Character<' ' && !isspace(Character); }))
        return std::string();
    if (Match(Tag.Name, "*:UserComment") && Match(Tags["ExifTool:Warning"].Value, "*Invalid EXIF text encoding for UserComment*"))
        return std::string(); // Private data of the camera
    if (Match(Tag.Name, "*Date*") && Date(Value).empty())
        return std::string();
    if (Match(Tag.Name, "ExifIFD:FNumber|ExifIFD:ISO"))
        return Value.substr(0, Value.find(' ')); // Some cameras write several times the value, or other numbers after it
    return Value;
}

// Stream corresponding to a group of tags if it is a track
stream ExifTool_Track(const json& Tags, const std::string& Group)
{
    const std::string Type=Tags[Group+"HandlerType"].Value+Tags[Group+"TrackType"].Value;
    stream Stream(Match(Type, "vide|1") ? "Video" : Match(Type, "soun|2") ? "Audio" : Match(Type, "text|sbtl|subt|clcp|17") ? "Text" : "Other");
    if (Stream.Kind=="Other" && !Tags[Group+"AudioFormat"].Value.empty())
        Stream.Kind="Audio";
    if (Stream.Kind=="Other" && !Tags[Group+"CompressorID"].Value.empty())
        Stream.Kind="Video";
    Stream.ID=Tags[Group+"TrackID"].Value+Tags[Group+"TrackNumber"].Value;
    return Stream;
}

streams Read_ExifTool(const json& Document)
{
    if (Document.Items.empty() || Document.Items[0]["File:FileType"].Value.empty())
        return streams(); // Not supported
    const json& Tags=Document.Items[0];
    streams Streams(1, stream("General"));
    Streams.push_back(stream(Match(Tags["File:MIMEType"].Value, "image/*") ? "Image" : "Video"));
    Streams.push_back(stream("Audio"));
    const std::string& Size=Tags["Composite:ImageSize"].Value;
    Streams[1].Set("Width", Size.substr(0, Size.find(' ')));
    Streams[1].Set("Height", Size.substr(Size.find(' ')+1));
    std::map<std::string, size_t> Tracks; // Position of the stream by group
    for (const json& Tag : Tags.Items)
    {
        const std::string Group=Tag.Name.substr(0, Tag.Name.find(':')+1);
        const std::string Name=Tag.Name.substr(Group.size());
        const bool IsTrack=Match(Group, "Track*");
        if (IsTrack && !Tracks.count(Group))
        {
            Tracks[Group]=Streams.size();
            Streams.push_back(ExifTool_Track(Tags, Group));
        }
        for (const auto& Item : ExifTool_Tags)
        {
            if (Name!=Item[0] && Tag.Name!=Item[0] && (!IsTrack || "Track:"+Name!=Item[0]))
                continue;
            stream& Stream=Streams[IsTrack ? Tracks[Group] : Match(Item[1], "General") ? 0 : Match(Item[1], "Video") ? 1 : 2];
            if (IsTrack ? Match(Stream.Kind, Item[1]) : !Match(Tag.Name, ExifTool_Ignored))
                Stream.Set(Item[2], ExifTool_Value(Tags, Tag));
        }
    }
    for (size_t I=1; I<3; ++I)
        if (Streams[I].Fields.empty() || !Tracks.empty())
            Streams[I].Kind="Other"; // The values of the tracks are more precise
    return Streams;
}

//***************************************************************************
// Configuration
//***************************************************************************

// Columns of the tables, the last one is mandatory. The report has the format of the table of the intended differences
enum name { Name_Tool, Name_Field, Name_Other, Name_MediaInfo };
const char* const Name_Columns="Tool;Field;Name;MediaInfo";
enum expected { Expected_File, Expected_Tool, Expected_Stream, Expected_Field, Expected_MediaInfo, Expected_Other, Expected_When, Expected_Tolerance, Expected_Reason, Expected_Max };
const char* const Expected_Columns="File;Tool;Stream;Field;MediaInfo;Other;When;Tolerance;Reason";

struct line
{
    strings Cells;
    std::string Origin; // File and line
    size_t Used;
};
std::map<std::string, std::vector<strings> > Names; // By tool and field
std::vector<line> ExpectedDifferences;

// Accepted difference of the numbers, as a value or as a percentage of the value of the other tool, and fields from which they are computed
const char* const Numbers[][3]=
{
    {"BitRate", "5%", "Duration"},
    {"DisplayAspectRatio", "0.01", "Width|Height|PixelAspectRatio"},
    {"Duration", "0.1", ""},
    {"extra.ExposureBiasValue", "0.001", ""},
    {"extra.IrisFNumber", "0.051", ""},
    {"extra.LensZoomActualFocalLength", "0.001", ""},
    {"extra.ShutterSpeed_Time", "0.1%", ""},
    {"FrameCount", "1", "Duration"},
    {"FrameRate", "0.01", ""},
    {"MasteringDisplay_Luminance_Min", "0.0001", ""},
    {"OverallBitRate", "2%", "Duration"},
    {"PixelAspectRatio", "0.002", ""},
    {"SamplingRate", "1", ""},
};

std::string ReadFile(const Ztring& Name)
{
    std::string Content;
    ZenLib::File File;
    if (File.Open(Name))
    {
        Content.resize((size_t)File.Size_Get());
        Content.resize(File.Read((ZenLib::int8u*)&Content[0], Content.size()));
    }
    return Content;
}

// The first line of a table has the names of the columns, a line starting with "#" is a comment
bool ReadTable(const Ztring& Name, const std::string& Columns, std::vector<line>& Lines)
{
    const ZenLib::ZtringListList Table(Ztring().From_UTF8(ReadFile(Name)));
    const size_t Count=Split(Columns, ";").size();
    for (size_t I=0; I<Table.size(); ++I)
    {
        line Line={strings(Count), ZenLib::FileName(Name).FullName_Get().To_UTF8()+", line "+std::to_string(I+1), 0};
        for (size_t J=0; J<Count && J<Table[I].size(); ++J)
            Line.Cells[J]=Table[I][J].To_UTF8();
        const bool IsComment=Match(Line.Cells[0], "#*") || Line.Cells==strings(Count);
        const bool IsOk=I ? IsComment || (!Line.Cells[Count-1].empty() && Table[I].size()<=Count) : Line.Cells==Split(Columns, ";");
        if (!IsOk)
        {
            std::cerr << Line.Origin << ": the columns are not " << Columns << '\n';
            return false;
        }
        if (I && !IsComment)
            Lines.push_back(Line);
    }
    if (Table.empty())
        std::cerr << Name.To_UTF8() << " can not be read\n";
    return !Table.empty();
}

// Tables of the source directory, and optional additional table of intended differences
bool ReadConfiguration(const Ztring& Additional)
{
    const Ztring Directory=Ztring().From_UTF8(COMPARE_TOOLS_DIRECTORY "/");
    std::vector<line> Lines;
    if (!ReadTable(Directory+__T("CompareTools_Names.csv"), Name_Columns, Lines)
     || !ReadTable(Directory+__T("CompareTools_Expected.csv"), Expected_Columns, ExpectedDifferences)
     || (!Additional.empty() && !ReadTable(Additional, Expected_Columns, ExpectedDifferences)))
        return false;
    for (line& Line : Lines)
    {
        Line.Cells[Name_Other]=Lower(Line.Cells[Name_Other]);
        Names[Line.Cells[Name_Tool]+'.'+Line.Cells[Name_Field]].push_back(Line.Cells);
    }
    for (line& Line : ExpectedDifferences)
    {
        strings Files=Split(Line.Cells[Expected_File], "|");
        Line.Cells[Expected_File].clear();
        for (const std::string& File : Files) // End of the path
            if (!File.empty())
                Line.Cells[Expected_File]+=(Line.Cells[Expected_File].empty() ? "" : "|")+(File[0]=='*' ? File : "*/"+File);
    }
    return true;
}

//***************************************************************************
// Comparison
//***************************************************************************

// Accepted difference of a number, the difference of the fields from which it is computed is added
double Margin(const std::string& Field, double Number, const stream& A, const stream& B)
{
    double Result=0;
    for (const auto& Item : Numbers)
    {
        if (Field!=Item[0])
            continue;
        Result+=Tolerance(Item[1], Number);
        for (const std::string& Source : Split(Item[2], "|"))
        {
            double Source_A, Source_B;
            if (ToNumber(A.Get(Source), Source_A) && ToNumber(B.Get(Source), Source_B) && Source_A!=Source_B)
                Result+=(std::max(Source_A, Source_B)/std::min(Source_A, Source_B)-1)*std::fabs(Number);
        }
    }
    return Result;
}

// If a value of MediaInfo and the one of another tool have the same meaning
bool IsEqual(const std::string& Tool, const std::string& Field, const std::string& Value, const std::string& Other, const stream& A, const stream& B)
{
    if (Value==Other)
        return true;
    const std::string Name=Lower(Other);
    const auto Lines=Names.find(Tool+'.'+Field);
    if (Lines!=Names.end())
        for (const strings& Line : Lines->second)
            if (Match(Name, Line[Name_Other]))
                return Match(Value, Line[Name_MediaInfo]);
    if (Value.empty())
        return false;

    // Formatted values
    if (Field=="Language")
        return Language(Value)==Other;
    if (Field=="TimeCode_FirstFrame")
        return false; // The separators are significant
    if (Field=="ChannelLayout") // The order of the channels is not significant
    {
        strings Channels=Split(Value, " ");
        for (const std::string& Other_Channel : Split(Other, " "))
        {
            const auto Channel=std::find_if(Channels.begin(), Channels.end(), [&](const std::string& Item) { return IsEqual(Tool, "Channel", Item, Other_Channel, A, B); });
            if (Channel==Channels.end())
                return false;
            Channels.erase(Channel);
        }
        return Channels.empty();
    }
    if (Field=="Recorded_Location") // The altitude is not compared
    {
        const std::vector<double> Items=Location(Value);
        const std::vector<double> Other_Items=Location(Other);
        for (size_t I=0; I<2; ++I)
            if (I>=Items.size() || I>=Other_Items.size() || std::fabs(Items[I]-Other_Items[I])>0.0001)
                return false;
        return true;
    }
    if (Match(Field, "*_Date"))
    {
        std::vector<int> Items=Date(Value);
        std::vector<int> Other_Items=Date(Other);
        const size_t Size=std::min(Items.size(), Other_Items.size()); // The precision may be different
        Items.resize(Size);
        Other_Items.resize(Size);
        if (Size)
            return Items==Other_Items;
    }
    double Number, Other_Number;
    if (ToNumber(Value, Number) && ToNumber(Other, Other_Number) && std::fabs(Number-Other_Number)<=Margin(Field, Other_Number, A, B))
        return true;

    // Texts
    if (Other.find('?')!=std::string::npos && Wildcard(Value.c_str(), Other.c_str()))
        return true; // For the bytes which are not UTF-8
    if (Match(Field, "Encoded_Hardware_CompanyName|extra.LensMake") && Words(Other).find(Words(Value))!=std::string::npos)
        return true; // MediaInfo does not show the legal form
    if (Match(Field, "Encoded_Application|Encoded_Hardware_Model") && (Letters(Other).find(Letters(Value))!=std::string::npos || Words(Value).find(Words(Other))!=std::string::npos))
        return true; // MediaInfo has other fields for the company and the version
    return Letters(Value)==Letters(Other);
}

// How a stream of MediaInfo and the one of another tool correspond, 0 if they do not
int Affinity(const stream& A, const stream& B)
{
    const bool AreVisual=Match(A.Kind, "Video|Image") && Match(B.Kind, "Video|Image"); // The other tools do not separate them
    if (A.Kind=="Other" || (A.Kind!=B.Kind && !AreVisual))
        return 0;
    if (!A.ID.empty() && A.ID==B.ID)
        return 4;
    if (A.IsSecondary()!=B.IsSecondary())
        return 0;
    return A.Kind!=B.Kind ? 1 : A.Order.empty() || A.Order!=B.Order ? 2 : 3;
}

// Stream of another tool corresponding to each stream of MediaInfo: by identifier, then by position in the container, then by order
std::vector<const stream*> Pairs(const streams& Streams, const streams& Others)
{
    std::vector<const stream*> Result(Streams.size());
    for (int Value=4; Value; --Value)
        for (const stream& Other : Others)
            for (size_t I=0; I<Streams.size() && std::find(Result.begin(), Result.end(), &Other)==Result.end(); ++I)
                if (!Result[I] && Affinity(Streams[I], Other)==Value)
                    Result[I]=&Other;
    return Result;
}

struct difference
{
    strings Cells; // Columns of the table of the intended differences
    line* Expected; // Line of this table, null if the difference is not intended
};

// If the fields of MediaInfo have the indicated values, e.g. "Format=AVC & General.Format=Matroska|WebM"
bool IsTrue(const std::string& Conditions, const stream& General, const stream& Stream)
{
    for (const std::string& Condition : Split(Conditions, " & "))
    {
        const strings Parts=Split(Condition, "=");
        const bool IsGeneral=Match(Parts[0], "General.*");
        if (!Condition.empty() && !Match((IsGeneral ? General : Stream).Get(Parts[0].substr(IsGeneral ? 8 : 0)), Parts.back()))
            return false;
    }
    return true;
}

bool IsExpected(const strings& Cells, const strings& Patterns, const std::string& Path, const stream& General, const stream& Stream)
{
    for (const expected Column : {Expected_Field, Expected_Tool, Expected_MediaInfo, Expected_Other})
        if (!Match(Cells[Column], Patterns[Column]))
            return false;
    if (!Match(Stream.Kind, Patterns[Expected_Stream]) && !Match(Cells[Expected_Stream], Patterns[Expected_Stream]))
        return false;
    if (!Match(Path, Patterns[Expected_File]) || !IsTrue(Patterns[Expected_When], General, Stream))
        return false;
    double Number, Other_Number;
    return Patterns[Expected_Tolerance].empty()
        || (ToNumber(Cells[Expected_MediaInfo], Number) && ToNumber(Cells[Expected_Other], Other_Number) && std::fabs(Number-Other_Number)<=Tolerance(Patterns[Expected_Tolerance], Other_Number));
}

// Values of MediaInfo for a field of another tool, the first one is for the report
strings GetValues(const strings& Fields, const streams& Streams, const stream& Stream)
{
    strings Values;
    for (const std::string& Field : Fields)
        Values.push_back(Stream.Get(Field));
    if (Fields[0]=="TimeCode_FirstFrame") // MediaInfo has specific streams for them
        for (const stream& Item : Streams)
            Values.push_back(Item.Get(Fields[0]));
    Values.erase(std::remove(Values.begin(), Values.end(), std::string()), Values.end());
    for (size_t I=0, Count=Values.size(); I<Count; ++I)
    {
        const strings Items=Split(Values[I], " / ");
        if (Items.size()>1)
            Values.insert(Values.end(), Items.begin(), Items.end());
    }
    if (Values.empty())
        Values.push_back(std::string());
    return Values;
}

// Differences between the streams of MediaInfo and the ones of another tool
std::vector<difference> Compare(const std::string& Path, const std::string& Tool, const streams& Streams, const streams& Others)
{
    std::vector<difference> Differences;
    if (Others.empty())
        return Differences; // Not supported by the other tool
    const stream General=Streams.empty() ? stream("General") : Streams[0];
    const auto Add=[&](const stream& Stream, const std::string& Name, const std::string& Field, const std::string& Value, const std::string& Other)
    {
        difference Difference={strings(Expected_Max), nullptr};
        Difference.Cells[Expected_Tool]=Tool;
        Difference.Cells[Expected_Stream]=Name;
        Difference.Cells[Expected_Field]=Field;
        Difference.Cells[Expected_MediaInfo]=Value;
        Difference.Cells[Expected_Other]=Other;
        for (line& Line : ExpectedDifferences)
            if (!Difference.Expected && IsExpected(Difference.Cells, Line.Cells, Path, General, Stream))
                Difference.Expected=&Line;
        Differences.push_back(Difference);
    };

    // The other values are not comparable if the format is not the same
    if (!IsEqual(Tool, "Format", General.Get("Format"), Others[0].Get("Format"), General, Others[0]))
    {
        Add(General, General.Kind, "Format", General.Get("Format"), Others[0].Get("Format"));
        return Differences;
    }

    const std::vector<const stream*> Corresponding=Pairs(Streams, Others);
    std::map<std::string, size_t> Counts, Positions; // By kind
    for (const stream& Stream : Streams)
        ++Counts[Stream.Kind];
    for (size_t I=0; I<Streams.size(); ++I)
    {
        const stream& Stream=Streams[I];
        const std::string Name=Stream.Kind+(Counts[Stream.Kind]>1 ? " #"+std::to_string(++Positions[Stream.Kind]) : "");
        if (!Corresponding[I])
        {
            if (Match(Stream.Kind, "Video|Audio|Text|Image"))
                Add(Stream, Name, "Stream", Stream.Get("Format").empty() ? "Yes" : Stream.Get("Format"), std::string());
            continue;
        }
        for (const auto& Field : Corresponding[I]->Fields)
        {
            const strings Fields=Split(Field.first, "/");
            const strings Values=GetValues(Fields, Streams, Stream);
            bool IsFound=false; // One value in common is enough
            for (const std::string& Value : Values)
                for (const std::string& Other : Field.second)
                    IsFound=IsFound || IsEqual(Tool, Fields[0], Value, Other, Stream, *Corresponding[I]);
            if (!IsFound)
                Add(Stream, Name, Fields[0], Values[0], Field.second[0]);
        }
    }
    for (const stream& Other : Others)
        if (Other.Kind!="Other" && std::find(Corresponding.begin(), Corresponding.end(), &Other)==Corresponding.end())
        {
            const std::string Format=Other.Get("Format")+Other.Get("CodecID");
            Add(stream(Other.Kind), Other.Kind, "Stream", std::string(), Format.empty() ? "Yes" : Format);
        }
    return Differences;
}

//***************************************************************************
// Tools
//***************************************************************************

struct tool
{
    std::string Name;
    Ztring Command; // The name of the file is added at its end
    streams (*Read)(const json&);
    std::string Version; // For the cache, empty if there is none
};

Ztring Quote(Ztring Argument)
{
#ifdef _WIN32
    return __T('"')+Argument+__T('"');
#else
    Argument.FindAndReplace(__T("'"), __T("'\\''"), 0, ZenLib::Ztring_Recursive);
    return __T('\'')+Argument+__T('\'');
#endif
}

// Standard output of a command, empty if there is an error. False if there is no result (e.g. crash)
bool Execute(const Ztring& Command, std::string& Output)
{
#ifdef _WIN32
    FILE* Pipe=_wpopen((__T('"')+Command+__T(" <NUL 2>NUL\"")).c_str(), L"rb");
#else
    FILE* Pipe=popen(Ztring(Command+__T(" </dev/null 2>/dev/null")).To_Local().c_str(), "r");
#endif
    if (!Pipe)
        return false;
    char Buffer[0x10000];
    while (const size_t Size=fread(Buffer, 1, sizeof(Buffer), Pipe))
        Output.append(Buffer, Size);
#ifdef _WIN32
    const int Status=_pclose(Pipe);
#else
    int Status=pclose(Pipe);
    Status=WIFEXITED(Status) ? WEXITSTATUS(Status) : -1;
#endif
    if (Status)
        Output.clear();
    return Status==0 || Status==1; // 1 is for a file which is not supported
}

tool FFmpeg(const Ztring& Command)
{
    tool Tool={"FFmpeg", Command+__T(" -hide_banner -loglevel quiet -print_format json "), Read_FFmpeg, std::string()};
    Execute(Command+__T(" -version"), Tool.Version);

    // It describes its pixel formats and its channel layouts
    std::string PixelFormats, Layouts, Help;
    Execute(Tool.Command+__T("-show_pixel_formats"), PixelFormats);
    Json_Read(PixelFormats.c_str(), FFmpeg_PixelFormats);
    Execute(Tool.Command+__T("-layouts"), Layouts);
    std::istringstream Items(Layouts.substr(std::min(Layouts.find("DECOMPOSITION"), Layouts.size())));
    std::string Name, Channels;
    for (Items >> Name; Items >> Name >> Channels;)
        FFmpeg_ChannelLayouts[Name]=Channels;

    Execute(Tool.Command+__T("-h"), Help);
    Tool.Command+=__T("-show_format -show_streams -show_chapters -count_packets ");
    if (Help.find("-show_stream_groups")!=std::string::npos) // Not in the old versions
        Tool.Command+=__T("-show_stream_groups ");
    return Tool;
}

tool ExifTool(const Ztring& Command)
{
    tool Tool={"ExifTool", Command+__T(" -json -G1 -n -api LargeFileSupport=1 -charset filename=UTF8 "), Read_ExifTool, std::string()};
    Execute(Command+__T(" -ver"), Tool.Version);
    return Tool;
}

// Streams of a file, false if the tool has no result. The output may be kept in a directory for the next comparisons
bool GetStreams(const tool& Tool, const Ztring& Path, const Ztring& Cache, streams& Streams)
{
    const Ztring Command=Tool.Command+Quote(Path);
    Ztring Name;
    if (!Cache.empty() && !Tool.Version.empty())
    {
        const std::string Key=Tool.Version+Command.To_UTF8()+ZenLib::File::Modified_Get(Path).To_UTF8()+' '+std::to_string(ZenLib::File::Size_Get(Path));
        Name=Cache+ZenLib::PathSeparator+ZenLib::FileName(Path).FullName_Get()+__T('_')+Ztring::ToZtring((ZenLib::int64u)std::hash<std::string>()(Key), 16)+__T(".json");
    }
    std::string Output=ReadFile(Name);
    if (Output.empty())
    {
        if (!Execute(Command, Output))
            return false;
        Output+='\n'; // Not empty also if the file is not supported
        ZenLib::File File;
        if (!Name.empty() && File.Create(Name+__T(".tmp")))
        {
            File.Write((const ZenLib::int8u*)Output.c_str(), Output.size());
            File.Close();
            ZenLib::File::Move(Name+__T(".tmp"), Name, true);
        }
    }
    for (size_t Pos=0; (Pos=Output.find("\xEF\xBF\xBD", Pos))!=std::string::npos;)
        Output.replace(Pos, 3, 1, '?'); // FFmpeg replaces by U+FFFD the bytes which are not UTF-8, ExifTool by "?"
    json Document;
    if (Output.find_first_not_of(Json_Spaces)!=std::string::npos && !Json_Read(Output.c_str(), Document))
        return false;
    Streams=Tool.Read(Document);
    return true;
}

// Output of the library for a file. It is in another process, for having a result with the other files if there is a crash or an infinite loop
int Analyze(const Ztring& Path)
{
    std::thread([]
    {
        std::this_thread::sleep_for(std::chrono::seconds(Timeout));
        std::_Exit(-1);
    }).detach();
    MediaInfoLib::MediaInfo Info;
    Info.Option(__T("Complete"), __T("1"));
    Info.Option(__T("Inform"), __T("JSON"));
    Info.Option(__T("File_TestContinuousFileNames"), __T("0")); // Each file alone, even if the names are like the ones of a sequence of images
    Info.Open(Path);
    std::cout << Ztring(Info.Inform()).To_UTF8();
    return 0;
}

//***************************************************************************
// Main
//***************************************************************************

const char* const Usage=
    "Usage: compare_tools [options] path...\n"
    "Compares the output of MediaInfoLib with the ones of FFmpeg and ExifTool, on files or on all the files of directories.\n"
    "The report has the format of CompareTools_Expected.csv.\n"
    "\n"
    "--ffprobe=COMMAND    ffprobe of FFmpeg, empty for no comparison with it (default: ffprobe)\n"
    "--exiftool=COMMAND   ExifTool, empty for no comparison with it (default: exiftool)\n"
    "--mediainfo=COMMAND  Command line version of MediaInfo, for testing it instead of the library\n"
    "--config=FILE        Other intended differences, in addition to CompareTools_Expected.csv\n"
    "--cache=DIRECTORY    Keep the outputs of FFmpeg and ExifTool for the next comparisons\n"
    "--jobs=COUNT         Count of files analyzed at the same time (default: count of processors)\n"
    "--expected           Show also the intended differences, with their reasons\n"
    "--unused             Show the lines of the configuration which are not useful for these files\n"
    "\n"
    "The exit code is 0 if there is no unexpected difference, 1 if there is at least one, 2 if the comparison is not possible.\n";

struct file
{
    Ztring Path;
    std::string Name; // From the directory given by the user
    std::vector<difference> Differences;
    std::string Failures; // Tools without result
    std::atomic<bool> IsReady;

    file() : IsReady(false) {}
};

// All the files of a file or directory, false if there is none
bool AddFiles(const Ztring& Path, std::deque<file>& Files)
{
    Ztring Root=ZenLib::FileName(Path).Absolute_Get();
    while (Root.size()>1 && (Root.back()==__T('/') || Root.back()==__T('\\')))
        Root.resize(Root.size()-1);
    std::map<std::string, Ztring> Paths; // By name for the report, the order is the same on all the platforms
    for (const Ztring& Item : ZenLib::Dir::GetAllFileNames(Root))
    {
        std::string Name=Ztring(Item.substr(Root.find_last_of(__T("/\\"))+1)).To_UTF8();
        std::replace(Name.begin(), Name.end(), '\\', '/');
        Paths[Name]=Item;
    }
    for (const auto& Item : Paths)
    {
        Files.emplace_back();
        Files.back().Name=Item.first;
        Files.back().Path=Item.second;
    }
    if (Paths.empty())
        std::cerr << Path.To_UTF8() << " has no file\n";
    return !Paths.empty();
}

void CompareFile(file& File, const tool& MediaInfo, const std::vector<tool>& Tools, const Ztring& Cache)
{
    std::string Path=File.Path.To_UTF8();
    std::replace(Path.begin(), Path.end(), '\\', '/');
    streams Streams, Others;
    const bool IsOk=GetStreams(MediaInfo, File.Path, Cache, Streams);
    if (!IsOk)
        File.Failures=' '+MediaInfo.Name;
    for (size_t I=0; I<Tools.size() && IsOk; ++I)
        if (GetStreams(Tools[I], File.Path, Cache, Others))
        {
            const std::vector<difference> Differences=Compare(Path, Tools[I].Name, Streams, Others);
            File.Differences.insert(File.Differences.end(), Differences.begin(), Differences.end());
        }
        else
            File.Failures+=' '+Tools[I].Name;
    File.IsReady=true;
}

// Line of the report
void Write(strings Cells)
{
    for (size_t I=0; I<Cells.size(); ++I)
    {
        std::string& Cell=Cells[I];
        std::replace(Cell.begin(), Cell.end(), '|', '?'); // It is a separator in the configuration
        if (Cell.empty() && (I==Expected_MediaInfo || I==Expected_Other))
            Cell="-";
        if (Cell.find_first_of(";\"")!=std::string::npos)
        {
            for (size_t Pos=0; (Pos=Cell.find('"', Pos))!=std::string::npos; Pos+=2)
                Cell.insert(Pos, 1, '"');
            Cell='"'+Cell+'"';
        }
        std::cout << (I ? ";" : "") << Cell;
    }
    std::cout << '\n';
}

// Report, in the order of the files, and summary. True if there is no unexpected difference
bool Report(std::deque<file>& Files, bool WithExpected, bool WithUnused)
{
    std::map<std::string, size_t> Counts; // By field
    size_t Unexpected=0, Expected=0, Failures=0;
    std::cout << Expected_Columns << '\n';
    for (file& File : Files)
    {
        while (!File.IsReady)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if (!File.Failures.empty())
        {
            std::cerr << File.Name << ": no result with" << File.Failures << '\n';
            ++Failures;
        }
        for (difference& Difference : File.Differences)
        {
            strings& Cells=Difference.Cells;
            Cells[Expected_File]=File.Name;
            if (Difference.Expected)
            {
                Cells[Expected_Reason]=Difference.Expected->Cells[Expected_Reason];
                ++Difference.Expected->Used;
                ++Expected;
            }
            else
            {
                ++Counts[Cells[Expected_Tool]+' '+Split(Cells[Expected_Stream], " ")[0]+'.'+Cells[Expected_Field]];
                ++Unexpected;
            }
            if (!Difference.Expected || WithExpected)
                Write(Cells);
        }
        std::cout.flush();
        File.Differences=std::vector<difference>(); // No longer needed
    }

    if (WithUnused)
        for (const line& Line : ExpectedDifferences)
            if (!Line.Used)
                std::cerr << Line.Origin << ": not useful\n";
    std::multimap<size_t, std::string> Summary; // The most frequent ones at the end
    for (const auto& Count : Counts)
        Summary.insert(std::make_pair(Count.second, Count.first));
    for (const auto& Count : Summary)
        std::cerr << Count.second << ": " << Count.first << " differences\n";
    std::cerr << Files.size() << " files, " << Unexpected << " differences, " << Expected << " expected differences, " << Failures << " files without result\n";
    return !Unexpected && !Failures;
}

int Run(const std::vector<Ztring>& Arguments)
{
    std::map<std::string, Ztring> Options;
    Options["--ffprobe"]=__T("ffprobe");
    Options["--exiftool"]=__T("exiftool");
    Options["--jobs"]=Ztring::ToZtring(std::thread::hardware_concurrency());
    for (const char* Name : {"--analyze", "--cache", "--config", "--expected", "--mediainfo", "--unused"})
        Options[Name]=Ztring();
    std::vector<Ztring> Paths;
    bool IsOk=true;
    for (size_t I=1; I<Arguments.size(); ++I)
    {
        const size_t Separator=std::min(Arguments[I].find(__T('=')), Arguments[I].size());
        const std::string Name=Ztring(Arguments[I].substr(0, Separator)).To_UTF8();
        if (!Match(Name, "--*"))
            Paths.push_back(Arguments[I]);
        else if (Options.count(Name))
            Options[Name]=Separator==Arguments[I].size() ? Ztring(__T("1")) : Ztring(Arguments[I].substr(Separator+1));
        else
            IsOk=false;
    }
    if (!Options["--analyze"].empty()) // Used only by the program itself
        return Analyze(Options["--analyze"]);
    if (!IsOk || Paths.empty())
    {
        std::cerr << Usage;
        return 2;
    }
    if (!ReadConfiguration(Options["--config"]))
        return 2;

    std::vector<tool> Tools;
    if (!Options["--ffprobe"].empty())
        Tools.push_back(FFmpeg(Options["--ffprobe"]));
    if (!Options["--exiftool"].empty())
        Tools.push_back(ExifTool(Options["--exiftool"]));
    for (const tool& Tool : Tools)
        if (Tool.Version.empty())
        {
            std::cerr << Tool.Name << " can not be executed\n";
            return 2;
        }
    tool MediaInfo={"MediaInfo", Options["--mediainfo"]+__T(" --Full --Output=JSON --File_TestContinuousFileNames=0 "), Read_MediaInfo, std::string()};
    if (Options["--mediainfo"].empty())
        MediaInfo.Command=Quote(Arguments[0])+__T(" --analyze="); // The library, in another process
    const Ztring Cache=Options["--cache"];
    if (!Cache.empty() && !ZenLib::Dir::Exists(Cache))
        ZenLib::Dir::Create(Cache);
    std::deque<file> Files;
    for (const Ztring& Path : Paths)
        if (!AddFiles(Path, Files))
            return 2;

    std::atomic<size_t> Next(0);
    std::vector<std::thread> Threads;
    for (size_t I=std::max(Options["--jobs"].To_int32s(), (ZenLib::int32s)1); I; --I)
        Threads.push_back(std::thread([&]
        {
            for (size_t Position; (Position=Next++)<Files.size();)
                CompareFile(Files[Position], MediaInfo, Tools, Cache);
        }));
    IsOk=Report(Files, !Options["--expected"].empty(), !Options["--unused"].empty());
    for (std::thread& Thread : Threads)
        Thread.join();
    return IsOk ? 0 : 1;
}
}

int main(int Argc, char* Argv[])
{
    setlocale(LC_CTYPE, ""); // For the names of files
    std::vector<Ztring> Arguments;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    LPWSTR* Wide=CommandLineToArgvW(GetCommandLineW(), &Argc);
    for (int I=0; I<Argc; ++I)
        Arguments.push_back(Ztring().From_Unicode(Wide[I]));
    LocalFree(Wide);
    (void)Argv;
#else
    for (int I=0; I<Argc; ++I)
        Arguments.push_back(Ztring().From_Local(Argv[I]));
#endif
    return Run(Arguments);
}
