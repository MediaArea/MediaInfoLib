/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Inform part
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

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
#include "ZenLib/Utils.h"
#include <algorithm>
#include <cstring>
#include <map>
#if defined(MEDIAINFO_EBUCORE_YES)
    #include "MediaInfo/Export/Export_EbuCore.h"
    #include "MediaInfo/Export/Export_EbuCorePlus.h"
#endif //defined(MEDIAINFO_EBUCORE_YES)
#if defined(MEDIAINFO_EBUQC_YES)
    #include "MediaInfo/Export/Export_EbuQc.h"
#endif //defined(MEDIAINFO_EBUQC_YES)
#if defined(MEDIAINFO_FIMS_YES)
    #include "MediaInfo/Export/Export_Fims.h"
#endif //defined(MEDIAINFO_EBUCORE_YES)
#if defined(MEDIAINFO_MPEG7_YES)
    #include "MediaInfo/Export/Export_Mpeg7.h"
#endif //defined(MEDIAINFO_MPEG7_YES)
#if defined(MEDIAINFO_REVTMD_YES)
    #include "MediaInfo/Export/Export_reVTMD.h"
#endif //defined(MEDIAINFO_REVTMD_YES)
#if defined(MEDIAINFO_PBCORE_YES)
    #include "MediaInfo/Export/Export_PBCore.h"
    #include "MediaInfo/Export/Export_PBCore2.h"
#endif //defined(MEDIAINFO_PBCORE_YES)
#if defined(MEDIAINFO_NISO_YES)
#include "MediaInfo/Export/Export_Niso.h"
#endif //defined(MEDIAINFO_NISO_YES)
#if defined(MEDIAINFO_GRAPH_YES)
#include "MediaInfo/Export/Export_Graph.h"
#endif //defined(MEDIAINFO_GRAPH_YES)

#include "MediaInfo/MediaInfo_Internal.h"
#include "MediaInfo/File__Analyze.h"
#include "ThirdParty/base64/base64.h"
#include "MediaInfo/OutputHelpers.h"
#if defined(MEDIAINFO_JSON_YES) && MEDIAINFO_COMPRESS
    #include "zlib.h"
#endif //defined(MEDIAINFO_JSON_YES) && MEDIAINFO_COMPRESS

//---------------------------------------------------------------------------
#include <ctime>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
static bool Xml_Name_IsLetterOrDigit(char C)
{
    return (C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') || C=='_';
}

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
static std::string Xml_Name_Escape (const std::string &Name)
{
    std::string ToReturn;
    ToReturn.reserve(Name.size()+1);
    if (!Name.empty() && Name[0]>='0' && Name[0]<='9')
        ToReturn+='_';
    for (const char C : Name)
    {
        if (Xml_Name_IsLetterOrDigit(C))
            ToReturn+=C;
        else if (C && strchr(" /()*,:@", C))
            ToReturn+='_';
    }

    if (ToReturn.empty())
        return "Unknown";
    return ToReturn;
}
#endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)

//---------------------------------------------------------------------------
static std::string Xml_Name_Escape_0_7_78 (const std::string &Name)
{
    std::string ToReturn;
    ToReturn.reserve(Name.size()+1);
    for (const char C : Name)
    {
        if (Xml_Name_IsLetterOrDigit(C))
            ToReturn+=C;
        else if (C && strchr(" /*,:@.", C))
            ToReturn+='_';
    }

    if (ToReturn.empty())
        return "Unknown";
    if (ToReturn[0]>='0' && ToReturn[0]<='9')
        ToReturn.insert(0, 1, '_');
    return ToReturn;
}
Ztring Xml_Name_Escape_0_7_78 (const Ztring &Name)
{
    return Ztring().From_UTF8(Xml_Name_Escape_0_7_78(Name.To_UTF8()));
}

//---------------------------------------------------------------------------
static std::wstring ToFullWidth(const std::wstring& input)
{
    std::wstring result;
    for (wchar_t ch : input) {
        if (ch >= 0x20 && ch <= 0x7E) {
            if (ch == 0x20)
                result += 0x3000;
            else
                result += ch + 0xFEE0;
        }
        else
            result += ch;
    }
    return result;
}

//---------------------------------------------------------------------------
// Count of columns used by a character in a terminal: 2 for East Asian Wide and Fullwidth characters
static size_t DisplayWidth(wchar_t c)
{
    auto ch = (unsigned long)c;
    if (ch < 0x1100)
        return 1;
    if ((ch >= 0x1100 && ch <= 0x115F)    // Hangul Jamo initial consonants
     || (ch >= 0x2E80 && ch <= 0x303E)    // CJK Radicals Supplement to CJK Symbols and Punctuation
     || (ch >= 0x3041 && ch <= 0x33FF)    // Hiragana to CJK Compatibility
     || (ch >= 0x3400 && ch <= 0x4DBF)    // CJK Unified Ideographs Extension A
     || (ch >= 0x4E00 && ch <= 0x9FFF)    // CJK Unified Ideographs
     || (ch >= 0xA000 && ch <= 0xA4CF)    // Yi
     || (ch >= 0xAC00 && ch <= 0xD7A3)    // Hangul Syllables
     || (ch >= 0xD800 && ch <= 0xDBFF)    // UTF-16 high surrogate: supplementary ideographs and emojis are wide
     || (ch >= 0xF900 && ch <= 0xFAFF)    // CJK Compatibility Ideographs
     || (ch >= 0xFE30 && ch <= 0xFE4F)    // CJK Compatibility Forms
     || (ch >= 0xFF00 && ch <= 0xFF60)    // Fullwidth Forms
     || (ch >= 0xFFE0 && ch <= 0xFFE6)    // Fullwidth signs
     || (ch >= 0x1F300 && ch <= 0x1F64F)  // Emojis
     || (ch >= 0x1F900 && ch <= 0x1F9FF)  // Emojis
     || (ch >= 0x20000 && ch <= 0x3FFFD)) // CJK Unified Ideographs Extension B and next ones
        return 2;
    if (ch >= 0xDC00 && ch <= 0xDFFF)     // UTF-16 low surrogate: counted with the high surrogate
        return 0;
    return 1;
}

//---------------------------------------------------------------------------
// Name of a field, in a column of Size characters
static void Resize_InCharacters(std::string& Name, size_t Size)
{
    if (std::find_if(Name.begin(), Name.end(), [](char c) { return (unsigned char)c>=0x80; })==Name.end())
    {
        Name.resize(Size, ' ');
        return;
    }
    std::wstring Name_Wide=Variant(Name).To_Unicode(); //In characters, not in bytes
    Name_Wide.resize(Size, L' ');
    Name.clear();
    Variant(Name_Wide).Append(Name);
}

//---------------------------------------------------------------------------
// Padding with spaces up to Size columns, characters using 2 columns are counted as 2
static void ResizeToDisplayWidth(std::wstring& Name, size_t Size)
{
    size_t Width = 0;
    size_t Pos = 0;
    for (; Pos < Name.size(); Pos++) {
        auto CharWidth = DisplayWidth(Name[Pos]);
        if (Width + CharWidth > Size)
            break;
        Width += CharWidth;
    }
    Name.resize(Pos);
    Name.append(Size - Width, L' ');
}

//---------------------------------------------------------------------------
std::string URL_Encoded_Encode(const std::string& URL);
extern MediaInfo_Config Config;
extern const Char* MediaInfo_Version;
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Report for the MoreInfo page: raw deflate (RFC 1951) then base64url (RFC 4648) without padding
// Empty if the compression failed
#if defined(MEDIAINFO_JSON_YES) && MEDIAINFO_COMPRESS
static std::string MoreInfo_Compress(const std::string& Report)
{
    z_stream Stream;
    memset(&Stream, 0, sizeof(Stream));
    if (deflateInit2(&Stream, Z_BEST_COMPRESSION, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY)!=Z_OK)
        return {};
    uLong Compressed_Size=deflateBound(&Stream, (uLong)Report.size());
    std::string Compressed(Compressed_Size, '\0');
    Stream.next_in=(Bytef*)Report.data();
    Stream.avail_in=(uInt)Report.size();
    Stream.next_out=(Bytef*)&Compressed[0];
    Stream.avail_out=(uInt)Compressed_Size;
    int Result=deflate(&Stream, Z_FINISH);
    Compressed.resize(Stream.total_out);
    deflateEnd(&Stream);
    if (Result!=Z_STREAM_END)
        return {};

    std::string ToReturn=Base64::encode(Compressed);
    for (auto& Item : ToReturn)
    {
        if (Item=='+')
            Item='-';
        else if (Item=='/')
            Item='_';
    }
    auto End=ToReturn.find_last_not_of('=');
    ToReturn.resize(End==std::string::npos?0:(End+1));
    return ToReturn;
}
#endif //defined(MEDIAINFO_JSON_YES) && MEDIAINFO_COMPRESS
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
void MediaInfo_Internal::ConvertRetour(std::string& Retour)
{
    if (Retour.find('\\')!=std::string::npos)
    {
        Text_Replace_All(Retour, "\\r\\n", "\n");
        Text_Replace_All(Retour, "\\r", "\n");
        Text_Replace_All(Retour, "\\n", "\n");
    }
    if (Retour.find('\r')!=std::string::npos)
    {
        Text_Replace_All(Retour, "\r\n", "\n");
        Text_Replace_All(Retour, "\r", "\n");
    }
    const std::string LineSeparator=MediaInfoLib::Config.LineSeparator_Get().To_UTF8();
    if (LineSeparator!="\n")
        Text_Replace_All(Retour, "\n", LineSeparator);
}

//---------------------------------------------------------------------------
void MediaInfo_Internal::ConvertRetourSCX(std::string& Retour)
{
    if (Retour.find("|SC")==std::string::npos)
        return;
    Text_Replace_All(Retour, "|SC1|", "\\");
    Text_Replace_All(Retour, "|SC2|", "[");
    Text_Replace_All(Retour, "|SC3|", "]");
    Text_Replace_All(Retour, "|SC4|", ",");
    Text_Replace_All(Retour, "|SC5|", ";");
    Text_Replace_All(Retour, "|SC6|", "(");
    Text_Replace_All(Retour, "|SC7|", ")");
    Text_Replace_All(Retour, "|SC8|", ")");
    Text_Replace_All(Retour, "|SC9|", "),");
}

//---------------------------------------------------------------------------
string MediaInfo_Internal::Inform()
{
    const auto Inform_View=MediaInfoLib::Config.Inform_View_Get();
    const string& Inform_Name=Inform_View->Name;
    (void)Inform_Name; //Not used if the outputs are disabled
    {
        CriticalSectionLocker CSL(CS);
    if (Info && Info->Status[File__Analyze::IsUpdated])
        Info->Open_Buffer_Update();
    HumanReadable_Fill();
    }

    #if MEDIAINFO_TRACE
        if (Inform_Name!="MAXML" && (MediaInfoLib::Config.Trace_Level_Get() || Inform_Name=="Details"))
        {
            if (!Details.empty())
                return Details.c_str(); //Up to the first NUL
            else if (Info)
                return Info->Details_Get().c_str();
            else
                return string();
        }
    #endif //MEDIAINFO_TRACE

    #if MEDIAINFO_ADVANCED
        if (Config.TimeCode_Dumps)
        {
            string Result="<media";
            Result+=(Config.ParseSpeed<1.0 && Config.TimeCode_Dumps_IsPartial())?" full=\"0\"":" full=\"1\"";
            const string Options=Retrieve(Stream_General, 0, General_CompleteName, Info_Options).To_UTF8();
            if (InfoOption_ShowInInform<Options.size() && Options[InfoOption_ShowInInform]=='Y' && !(MediaInfoLib::Config.Inform_HideEnvironment_Get() && Field_IsEnvironment(*this, Stream_General, General_CompleteName)))
            {
                Result+=" ref=\"";
                Result+=XML_Encode(Retrieve(Stream_General, 0, General_CompleteName).To_UTF8());
                Result+='\"';
            }
            Result+=" format=\"";
            Result+=XML_Encode(Retrieve(Stream_General, 0, General_Format).To_UTF8());
            Result+="\">\n";
            for (auto& TimeCode_Dump : *Config.TimeCode_Dumps)
            {
                if (TimeCode_Dump.second.List_Finish)
                    TimeCode_Dump.second.List_Finish(TimeCode_Dump.second);
                Result+="  <timecode_stream";
                Result+=TimeCode_Dump.second.Attributes_First;
                if (TimeCode_Dump.second.Attributes_First.find(" frame_rate=\"")==string::npos && Count_Get(Stream_Video)==1)
                {
                    string FrameRate_Num=Retrieve(Stream_Video, 0, Video_FrameRate_Num).To_UTF8();
                    string FrameRate_Den=Retrieve(Stream_Video, 0, Video_FrameRate_Den).To_UTF8();
                    string FrameRate=Retrieve(Stream_Video, 0, Video_FrameRate).To_UTF8();
                    if (!FrameRate_Num.empty() && !FrameRate_Den.empty())
                        FrameRate=FrameRate_Num+'/'+FrameRate_Den;
                    if (!FrameRate.empty())
                    {
                        Result += " frame_rate=\"";
                        Result += XML_Encode(FrameRate);
                        Result += '"';
                    }
                }
                if (TimeCode_Dump.second.Attributes_First.find(" source=\"")==string::npos)
                {
                    auto ID_Pos=TimeCode_Dump.second.Attributes_First.find(" id=\"");
                    if (ID_Pos!=string::npos)
                    {
                        ID_Pos+=5;
                        auto ID_Pos2=TimeCode_Dump.second.Attributes_First.find("\"", ID_Pos);
                        if (ID_Pos2!=string::npos)
                        {
                            const string ID=TimeCode_Dump.second.Attributes_First.substr(ID_Pos, ID_Pos2-ID_Pos);
                            auto Count = Count_Get(Stream_Other);
                            for (size_t i = 0; i < Count; i++)
                            {
                                if (Retrieve(Stream_Other, i, Other_ID).To_UTF8() != ID)
                                    continue;
                                const string Source = Retrieve(Stream_Other, i, Other_TimeCode_Source).To_UTF8();
                                if (!Source.empty())
                                {
                                    Result += " source=\"";
                                    Result += XML_Encode(Source);
                                    Result += '"';
                                }
                            }
                        }
                    }
                }
                Result+=" frame_count=\""+std::to_string(TimeCode_Dump.second.FrameCount)+'\"';
                Result+=TimeCode_Dump.second.Attributes_Last;
                if (TimeCode_Dump.second.List.empty())
                    Result+="/>\n";
                else
                {
                    Result+=">\n";
                    Result+=TimeCode_Dump.second.List;
                    Result+="  </timecode_stream>\n";
                }
            }
            Result+="</media>";
            return Result;
        }
    #endif //MEDIAINFO_ADVANCED

    #if defined(MEDIAINFO_EBUCORE_YES)
        if (Inform_Name=="EBUCore_1.5")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_5, Export_EbuCore::AcquisitionDataOutputMode_Default,
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.6")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_6, Export_EbuCore::AcquisitionDataOutputMode_Default,
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, (Export_EbuCore::acquisitiondataoutputmode)MediaInfoLib::Config.AcquisitionDataOutputMode_Get(),
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8_parameterSegment" || Inform_Name=="EBUCore_1.8_ps")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, Export_EbuCore::AcquisitionDataOutputMode_parameterSegment,
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8_segmentParameter" || Inform_Name=="EBUCore_1.8_sp")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, Export_EbuCore::AcquisitionDataOutputMode_segmentParameter,
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.5_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_5, Export_EbuCore::AcquisitionDataOutputMode_Default,
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.6_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_6, Export_EbuCore::AcquisitionDataOutputMode_Default,
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, (Export_EbuCore::acquisitiondataoutputmode)MediaInfoLib::Config.AcquisitionDataOutputMode_Get(),
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8_parameterSegment_JSON" || Inform_Name=="EBUCore_1.8_ps_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, Export_EbuCore::AcquisitionDataOutputMode_parameterSegment,
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_1.8_segmentParameter_JSON" || Inform_Name=="EBUCore_1.8_sp_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::Version_1_8, Export_EbuCore::AcquisitionDataOutputMode_segmentParameter,
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore")
            return Export_EbuCore().Transform(*this, Export_EbuCore::version(Export_EbuCore::Version_Max-1), (Export_EbuCore::acquisitiondataoutputmode)MediaInfoLib::Config.AcquisitionDataOutputMode_Get(),
            Export_EbuCore::Format_XML, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Inform_Name=="EBUCore_JSON")
            return Export_EbuCore().Transform(*this, Export_EbuCore::version(Export_EbuCore::Version_Max-1), (Export_EbuCore::acquisitiondataoutputmode)MediaInfoLib::Config.AcquisitionDataOutputMode_Get(),
            Export_EbuCore::Format_JSON, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
        if (Export_EbuCorePlus_IsRequested())
            return Export_EbuCorePlus().Transform(*this);
    #endif //defined(MEDIAINFO_EBUCORE_YES)
    #if defined(MEDIAINFO_EBUQC_YES)
        if (Inform_Name=="EBUQC")
            return Export_EbuQc().Transform(*this);
    #endif //defined(MEDIAINFO_EBUQC_YES)
    #if defined(MEDIAINFO_EBUCORE_YES)
        if (Inform_Name=="FIMS_1.1")
            return Export_Fims().Transform(*this, Export_Fims::Version_1_1);
        if (Inform_Name=="FIMS_1.2")
            return Export_Fims().Transform(*this, Export_Fims::Version_1_2);
        if (Inform_Name=="FIMS_1.3")
            return Export_Fims().Transform(*this, Export_Fims::Version_1_3);
        if (Inform_Name=="FIMS")
            return Export_Fims().Transform(*this);
    #endif //defined(MEDIAINFO_FIMS_YES)
    #if defined(MEDIAINFO_MPEG7_YES)
        if (Inform_Name=="MPEG-7")
            return Export_Mpeg7().Transform(*this);
        if (Inform_Name=="MPEG-7_Strict")
            return Export_Mpeg7().Transform(*this, Export_Mpeg7::Version_Strict);
        if (Inform_Name=="MPEG-7_Relaxed")
            return Export_Mpeg7().Transform(*this, Export_Mpeg7::Version_BestEffort_Strict);
        if (Inform_Name=="MPEG-7_Extended_If_Needed")
            return Export_Mpeg7().Transform(*this, Export_Mpeg7::Version_BestEffort_Extended);
        if (Inform_Name=="MPEG-7_Extended")
            return Export_Mpeg7().Transform(*this, Export_Mpeg7::Version_Extended);
    #endif //defined(MEDIAINFO_MPEG7_YES)
    #if defined(MEDIAINFO_PBCORE_YES)
        if (Inform_Name=="PBCore_1" || Inform_Name=="PBCore1") // 1.x
            return Export_PBCore().Transform(*this);
        if (Inform_Name=="PBCore_1.2")
            return Export_PBCore().Transform(*this);
        if (Inform_Name=="PBCore_2" ||Inform_Name=="PBCore2") //2.x
            return Export_PBCore2().Transform(*this);
        if (Inform_Name=="PBCore_2.0")
            return Export_PBCore2().Transform(*this, Export_PBCore2::Version_2_0);
        if (Inform_Name=="PBCore_2.1")
            return Export_PBCore2().Transform(*this, Export_PBCore2::Version_2_1);
        if (Inform_Name=="PBCore") //x.x
            return Export_PBCore2().Transform(*this);
    #endif //defined(MEDIAINFO_PBCORE_YES)
    #if defined(MEDIAINFO_NISO_YES)
        if (Inform_Name=="NISO_Z39.87")
            return Export_Niso().Transform(*this, MediaInfoLib::Config.ExternalMetadata_Get(), MediaInfoLib::Config.ExternalMetaDataConfig_Get());
    #endif //defined(MEDIAINFO_NISO_YES)
    #if defined(MEDIAINFO_GRAPH_YES)
        if (Inform_Name=="Graph_Dot")
            return Export_Graph().Transform(*this, Export_Graph::Graph_All, Export_Graph::Format_Dot);
        #if defined(MEDIAINFO_GRAPHVIZ_YES)
            if (Inform_Name=="Graph_Svg")
                return Export_Graph().Transform(*this, Export_Graph::Graph_All, Export_Graph::Format_Svg);
        #endif //defined(MEDIAINFO_GRAPHVIZ_YES)
    #endif //defined(MEDIAINFO_GRAPH_YES)
    #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_AC4_YES)
        if (Inform_Name=="Graph_Ac4_Dot")
            return Export_Graph().Transform(*this, Export_Graph::Graph_Ac4, Export_Graph::Format_Dot);
        #if defined(MEDIAINFO_GRAPHVIZ_YES)
            if (Inform_Name=="Graph_Ac4_Svg")
                return Export_Graph().Transform(*this, Export_Graph::Graph_Ac4, Export_Graph::Format_Svg);
        #endif //defined(MEDIAINFO_GRAPHVIZ_YES)
    #endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_AC4_YES)
    #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_DOLBYE_YES)
        if (Inform_Name=="Graph_Ed2_Dot")
            return Export_Graph().Transform(*this, Export_Graph::Graph_Ed2, Export_Graph::Format_Dot);
        #if defined(MEDIAINFO_GRAPHVIZ_YES)
            if (Inform_Name=="Graph_Ed2_Svg")
                return Export_Graph().Transform(*this, Export_Graph::Graph_Ed2, Export_Graph::Format_Svg);
        #endif //defined(MEDIAINFO_GRAPHVIZ_YES)
    #endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_DOLBYE_YES)
    #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
        if (Inform_Name=="Graph_Adm_Dot")
            return Export_Graph().Transform(*this, Export_Graph::Graph_Adm, Export_Graph::Format_Dot);
        #if defined(MEDIAINFO_GRAPHVIZ_YES)
            if (Inform_Name=="Graph_Adm_Svg")
                return Export_Graph().Transform(*this, Export_Graph::Graph_Adm, Export_Graph::Format_Svg);
        #endif //defined(MEDIAINFO_GRAPHVIZ_YES)
    #endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_MPEGH3DA_YES)
        if (Inform_Name=="Graph_Mpegh3da_Dot")
            return Export_Graph().Transform(*this, Export_Graph::Graph_Mpegh3da, Export_Graph::Format_Dot);
        #if defined(MEDIAINFO_GRAPHVIZ_YES)
            if (Inform_Name=="Graph_Mpegh3da_Svg")
                return Export_Graph().Transform(*this, Export_Graph::Graph_Mpegh3da, Export_Graph::Format_Svg);
        #endif //defined(MEDIAINFO_GRAPHVIZ_YES)
    #endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_MPEGH3DA_YES)
    #if defined(MEDIAINFO_REVTMD_YES)
        if (Inform_Name=="reVTMD")
            return "reVTMD is disabled due to its non-free licensing."; //return Export_reVTMD().Transform(*this);
    #endif //defined(MEDIAINFO_REVTMD_YES)

    #if defined(MEDIAINFO_CUSTOM_YES)

    if (Inform_View->IsCustom)
    {
        const auto& View=*Inform_View;
        string Retour=View["File_Begin"];
        Retour+=View["General_Begin"];
        Retour+=Inform(Stream_General, 0, false);
        Retour+=View["General_End"];
        static const struct
        {
            stream_t    Kind;
            const char* Name;
        }
        Kinds[]=
        {
            {Stream_Video,  "Video"},
            {Stream_Audio,  "Audio"},
            {Stream_Text,   "Text"},
            {Stream_Other,  "Other"},
            {Stream_Image,  "Image"},
            {Stream_Menu,   "Menu"},
        };
        for (const auto& Kind : Kinds)
        {
            const size_t Count=Count_Get(Kind.Kind);
            if (!Count)
                continue;
            const string Name=Kind.Name;
            Retour+=View[Name+"_Begin"];
            for (size_t Pos=0; Pos<Count; Pos++)
            {
                if (Pos)
                    Retour+=View[Name+"_Middle"];
                Retour+=Inform(Kind.Kind, Pos, false);
            }
            Retour+=View[Name+"_End"];
        }
        Retour+=View["File_End"];

        ConvertRetour(Retour);

        //Special characters
        ConvertRetourSCX(Retour);

        return Retour;
    }
    #endif //defined(MEDIAINFO_CUSTOM_YES)

    #if defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES)

    //Informations
    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    Node* Node_Main=NULL;
    Node* Node_MI=NULL;
    #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
    std::string Retour; //UTF-8
    const std::string LineSeparator=MediaInfoLib::Config.LineSeparator_Get().To_UTF8();
    bool HTML=false;
    bool XML=false;
    bool XML_0_7_78_MA=false;
    bool XML_0_7_78_MI=false;
    bool JSON=false;
    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    bool Conformance_JSON=false;
    #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    bool CSV=false;
    #if defined(MEDIAINFO_HTML_YES)
    if (Inform_Name=="HTML")
        HTML=true;
    #endif //defined(MEDIAINFO_HTML_YES)
    #if defined(MEDIAINFO_XML_YES)
    if (Inform_Name=="OLDXML")
        XML=true;
    if (Inform_Name=="MAXML")
        XML_0_7_78_MA=true;
    if (Inform_Name=="MIXML" || Inform_Name=="XML" || Text_LowerCase(Inform_Name)=="xmlwithattr")
        XML_0_7_78_MI=true;
    #endif //defined(MEDIAINFO_XML_YES)
     #if defined(MEDIAINFO_JSON_YES)
    if (Inform_Name=="JSON" || Inform_Name=="JSON_URL" || Inform_Name=="Conformance_JSON")
        JSON=true;
    if (Inform_Name=="JSON_URL" || Inform_Name=="Conformance_JSON")
        Conformance_JSON=true;
    #endif //defined(MEDIAINFO_JSON_YES)
    #if defined(MEDIAINFO_CSV_YES)
    if (Inform_Name=="CSV")
        CSV=true;
    #endif //defined(MEDIAINFO_CSV_YES)

    if (HTML)
        Retour+="<!DOCTYPE html>\n"
            "<html lang=\"" + MediaInfoLib::Config.Language_Get(__T("  Language_ISO639")).To_UTF8() + "\">\n"
            "  <head>\n"
            "    <meta charset=\"utf-8\">\n"
            "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
            "    <title>MediaInfo</title>\n"
            "    <style>\n"
            "      :root { color-scheme: var(--color-scheme, light); }\n"
            "      @media (prefers-color-scheme: dark) {\n"
            "        :root { --color-scheme: dark; --border-color: blue; }\n"
            "      }\n"
            "      table { width: 100%; padding: 2px; border-spacing: 2px; border:1px solid var(--border-color, navy); margin-bottom: 18px; }\n"
            "      td.Prefix { width: 25vw; min-width: 150px; max-width: 500px; font-style: italic; }\n"
            "      h2 { margin-top: 0px; }\n"
            "      .cover-image {\n"
            "        height: 100px;\n"
            "        width: auto;\n"
            "        cursor: pointer;\n"
            "      }\n"
            "      .overlay-sheet {\n"
            "        display: none;\n"
            "        position: fixed;\n"
            "        top: 0;\n"
            "        left: 0;\n"
            "        width: 100%;\n"
            "        height: 100%;\n"
            "        background-color: rgba(0, 0, 0, 0.8);\n"
            "        justify-content: center;\n"
            "        align-items: center;\n"
            "        z-index: 1000;\n"
            "        cursor: pointer;\n"
            "      }\n"
            "      .overlay-image {\n"
            "        max-width: 90vw;\n"
            "        max-height: 90vh;\n"
            "        cursor: pointer;\n"
            "      }\n";
    #if defined(MEDIAINFO_EBUQC_YES)
    if (HTML && MediaInfoLib::Config.Conformance_EbuQcCards_Get())
        Retour+=Export_EbuQc::Html_Style();
    #endif //defined(MEDIAINFO_EBUQC_YES)
    if (HTML)
        Retour+=
            "    </style>\n"
            "  </head>\n"
            "  <body>\n";
    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    if (XML_0_7_78_MA || XML_0_7_78_MI || JSON)
    {
        Node_Main=new Node("media");
        const string Options=Retrieve(Stream_General, 0, General_CompleteName, Info_Options).To_UTF8();
        if (InfoOption_ShowInInform<Options.size() && Options[InfoOption_ShowInInform]=='Y' && !Conformance_JSON && !(MediaInfoLib::Config.Inform_HideEnvironment_Get() && Field_IsEnvironment(*this, Stream_General, General_CompleteName)))
            Node_Main->Add_Attribute("ref", Retrieve(Stream_General, 0, General_CompleteName).To_UTF8());
        if (Info && !Info->ParserName.empty())
            Node_Main->Add_Attribute("parser", Info->ParserName);
    }
    if (XML_0_7_78_MA)
    {
        Node_MI=new Node("MediaInfo");
        Node_MI->Add_Attribute("xmlns", __T("http")+(MediaInfoLib::Config.Https_Get()?Ztring(__T("s")):Ztring())+__T("://mediaarea.net/mediainfo"));
        Node_MI->Add_Attribute("version", "2.0");
        Node_Main->Childs.push_back(Node_MI);
    }
    if (XML)
    {
        if (Node_MI)
            Node_Main=Node_MI->Add_Child("File");
        else
            Node_Main=new Node("File");
    }
    #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)

    for (size_t StreamKind=(size_t)Stream_General; StreamKind<Stream_Max; StreamKind++)
    {
        //Pour chaque type de flux
        for (size_t StreamPos=0; StreamPos<(size_t)Count_Get((stream_t)StreamKind); StreamPos++)
        {
            //Pour chaque stream
            if (HTML) Retour+="    <table>\n      <tr>\n        <td colspan=\"2\"><h2>";
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            Node* Node_Current=NULL;
            if (XML || XML_0_7_78_MA || XML_0_7_78_MI || JSON) Node_Current=Node_MI?Node_MI->Add_Child("track", true):Node_Main->Add_Child("track", true);
            #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            const string B=Retrieve((stream_t)StreamKind, StreamPos, "StreamKindPos").To_UTF8();
            if (!XML && !XML_0_7_78_MA && !XML_0_7_78_MI && !JSON)
            {
                string A=Retrieve((stream_t)StreamKind, StreamPos, "StreamKind/String").To_UTF8();

                if (!B.empty())
                {
                    if (CSV)
                        A+=',';
                    else
                        A+=MediaInfoLib::Config.Language_Get(__T("  Config_Text_NumberTag")).To_UTF8();
                    A+=B;
                }
                Retour+=A;
            }
            if (HTML) Retour+="</h2></td>\n      </tr>";
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            if (XML || XML_0_7_78_MA || XML_0_7_78_MI || JSON)
            {
                Node_Current->Add_Attribute("type", Retrieve((stream_t)StreamKind, StreamPos, "StreamKind").To_UTF8()); // Also in the conformance report, the item of a message depends on the kind of the track
                if (!B.empty() && !Conformance_JSON) Node_Current->Add_Attribute("typeorder", B);
                Node* Track=new Node();
                Track->RawContent=Inform_Stream((stream_t)StreamKind, StreamPos);
                Node_Current->Childs.push_back(Track);
            }
            else
            #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            {
                Retour+=LineSeparator;
                Retour+=Inform_Stream((stream_t)StreamKind, StreamPos);
            }

            if (HTML) Retour += "    </table>";
            if (!XML && !XML_0_7_78_MA && !XML_0_7_78_MI && !JSON) Retour+=LineSeparator;
        }
    }

    if (HTML) {
        Retour += "    <div id=\"overlaySheet\" class=\"overlay-sheet\">\n"
            "      <img id=\"overlayImg\" class=\"overlay-image\" alt=\"Cover image\" src=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNkYAAAAAYAAjCB0C8AAAAASUVORK5CYII=\">\n"
            "    </div>\n"
            "    <script>\n"
            "      document.addEventListener('click', function(event) {\n"
            "        const target = event.target;\n"
            "        const overlaySheet = document.getElementById('overlaySheet');\n"
            "        const overlayImg = document.getElementById('overlayImg');\n"
            "        if (target.classList.contains('cover-image')) {\n"
            "          overlayImg.src = target.src;\n"
            "          overlaySheet.style.display = 'flex';\n"
            "        }\n"
            "        else {\n"
            "          overlaySheet.style.display = 'none';\n"
            "        }\n"
            "      });\n"
            "    </script>\n";
        Retour += "  </body>\n</html>\n";
    }

    if (!CSV && !HTML && !XML && !XML_0_7_78_MA && !XML_0_7_78_MI && !JSON && !MediaInfoLib::Config.Inform_HideEnvironment_Get())
    {
        if (MediaInfoLib::Config.Inform_Version_Get())
        {
            string Name=MediaInfoLib::Config.Language_Get(__T("ReportBy")).To_UTF8();
            int8u Name_Size=MediaInfoLib::Config.Language_Get(__T("  Config_Text_ColumnSize")).To_int8u();
            if (Name_Size==0)
                Name_Size=32; //Default
            Resize_InCharacters(Name, Name_Size);

            Retour+=Name;
            Retour+=MediaInfoLib::Config.Language_Get(__T("  Config_Text_Separator")).To_UTF8();
            Retour+=Ztring(MediaInfo_Version).To_UTF8();
            Retour+=LineSeparator;
        }

        if (MediaInfoLib::Config.Inform_Timestamp_Get())
        {
            string Name=MediaInfoLib::Config.Language_Get(__T("CreatedOn")).To_UTF8();

            int8u Name_Size=MediaInfoLib::Config.Language_Get(__T("  Config_Text_ColumnSize")).To_int8u();
            if (Name_Size==0)
                Name_Size=32; //Default
            Resize_InCharacters(Name, Name_Size);

            const string Date=Ztring().Date_From_Seconds_1970((int64s)time(NULL)).To_UTF8();

            Retour+=Name;
            Retour+=MediaInfoLib::Config.Language_Get(__T("  Config_Text_Separator")).To_UTF8();
            Retour+=Date;
            Retour+=LineSeparator;
        }
    }

    #if defined(MEDIAINFO_XML_YES)
        if (XML || XML_0_7_78_MA || XML_0_7_78_MI)
        {
            Retour=To_XML(*Node_Main, 0, false, false);
            delete Node_Main;
        }
    #endif //MEDIAINFO_XML_YES
    #if defined(MEDIAINFO_JSON_YES)
        if (JSON)
        {
            Retour+='{';
            if (!Conformance_JSON)
                Retour+='\n';
            if (!MediaInfoLib::Config.Inform_HideEnvironment_Get())
            {
                Node Node_Version("creatingLibrary");
                Node_Version.Add_Child("name", Ztring("MediaInfoLib"));
                Node_Version.Add_Child("version", Ztring(MediaInfo_Version).SubString(__T(" - v"), Ztring()));
                if (!Conformance_JSON)
                    Node_Version.Add_Child("url", Ztring(__T("http")+(MediaInfoLib::Config.Https_Get()?Ztring(__T("s")):Ztring())+__T("://mediaarea.net/MediaInfo")));
                Retour+=To_JSON(Node_Version, 0, false, false, false);
                Retour+=',';
                if (!Conformance_JSON)
                    Retour+='\n';
            }

            Retour+=To_JSON(*Node_Main, 0, false, false, false);
            if (!Conformance_JSON)
                Retour+='\n';
            Retour+='}';
            delete Node_Main;
        }
    #endif //MEDIAINFO_JSON_YES

    Text_Replace_All(Retour, "\\", "|SC1|");
    ConvertRetour(Retour);

    //Special characters
    ConvertRetourSCX(Retour);

    #if defined(MEDIAINFO_JSON_YES)
    if (Inform_Name=="JSON_URL" || Inform_Name=="Conformance_JSON")
    {
        // Fragment form: not sent to the server by the browser, the page posts it, so no URL length limit
        #if MEDIAINFO_COMPRESS
        std::string Report_Compressed=MoreInfo_Compress(Retour);
        if (!Report_Compressed.empty())
            Retour="https://mediaarea.net/MoreInfo#miz="+Report_Compressed;
        else
        #endif //MEDIAINFO_COMPRESS
            Retour="https://mediaarea.net/MoreInfo#mi="+URL_Encoded_Encode(Retour);
    }
    #endif //defined(MEDIAINFO_JSON_YES)

    #if MEDIAINFO_TRACE
        if (XML_0_7_78_MA)
        {
            if (MediaInfoLib::Config.Trace_Level_Get() || Inform_Name=="Details")
            {
                Retour+="<MediaTrace xmlns=\"http";
                if (MediaInfoLib::Config.Https_Get())
                    Retour+='s';
                Retour+="://mediaarea.net/mediatrace\" version=\"0.1\">\n";
                if (!Details.empty())
                    Retour+=Details.c_str(); //Up to the first NUL
                else if (Info)
                    Retour+=Info->Details_Get().c_str();
                Retour+="\n</MediaTrace>\n";
            }
        }
    #endif //MEDIAINFO_TRACE

    return Retour;

    #else //defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_CSV_YES)

    return string(); //Disabled

    #endif //defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_CSV_YES)
}

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES) || defined(MEDIAINFO_CUSTOM_YES)
#if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
namespace
{
struct nested
{
    std::vector<Node*>* Target{};
    string Name;
};
}
#endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
#if defined(MEDIAINFO_CSV_YES)
static string CSV_Encode(const string& Value)
{
    //Neutralizing spreadsheet formulas
    string Result;
    if (!Value.empty())
    {
        char First=Value[0];
        if (First=='=' || First=='+' || First=='@' || First=='\t' || First=='\r'
         || (First=='-' && (Value.size()==1 || ((Value[1]<'0' || Value[1]>'9') && Value[1]!='.')))) //Keeping negative numbers
            Result+='\'';
    }
    Result+=Value;

    //RFC 4180 quoting
    if (Result.find_first_of(",\"\r\n")!=string::npos)
    {
        Text_Replace_All(Result, "\"", "\"\"");
        Result.insert(0, 1, '"');
        Result+='"';
    }
    return Result;
}
#endif //defined(MEDIAINFO_CSV_YES)
#if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
static string Ms_To_Seconds(const string& Ms)
{
    //Exact, the decimal separator is moved
    size_t Begin=(!Ms.empty() && Ms[0]=='-')?1:0;
    size_t Point=Ms.find('.');
    if (Point==string::npos)
        Point=Ms.size();
    bool IsNumber=Point>Begin && Point+1!=Ms.size();
    for (size_t Pos=Begin; IsNumber && Pos<Ms.size(); Pos++)
        IsNumber=Pos==Point || (Ms[Pos]>='0' && Ms[Pos]<='9');
    if (IsNumber)
    {
        string ToReturn(Ms, 0, Begin);
        string Digits(Ms, Begin, Point-Begin);
        if (Digits.size()<4)
            Digits.insert(0, 4-Digits.size(), '0');
        ToReturn.append(Digits, 0, Digits.size()-3);
        ToReturn+='.';
        ToReturn.append(Digits, Digits.size()-3, 3);
        if (Point<Ms.size())
            ToReturn.append(Ms, Point+1, string::npos);
        return ToReturn;
    }

    //Not only a number
    return Ztring::ToZtring(Variant(Ms).To_float64()/1000, Point==Ms.size()?3:(int8u)(3+Ms.size()-Point-1)).To_UTF8();
}
#endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
string MediaInfo_Internal::Inform_Stream (stream_t StreamKind, size_t StreamPos)
{
    //Integrity
    if (StreamKind>=Stream_Max || StreamPos>=Stream[StreamKind].size())
        return string();

    const auto Inform_View=MediaInfoLib::Config.Inform_View_Get();
    const string& Inform_Name=Inform_View->Name;
    (void)Inform_Name; //Not used if the outputs are disabled
    string Retour; //UTF-8
    const string LineSeparator=MediaInfoLib::Config.LineSeparator_Get().To_UTF8();
    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    bool XML=false;
    bool XML_0_7_78=false;
    bool JSON=false;
    bool Conformance_JSON=false;
    #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES

    #if defined(MEDIAINFO_HTML_YES)
    bool HTML=Inform_Name=="HTML"?true:false;
    #if defined(MEDIAINFO_EBUQC_YES)
    const bool EbuQcCards=HTML && MediaInfoLib::Config.Conformance_EbuQcCards_Get();
    #endif //defined(MEDIAINFO_EBUQC_YES)
    #endif //defined(MEDIAINFO_HTML_YES)
    #if defined(MEDIAINFO_XML_YES)
    XML=Inform_Name=="OLDXML"?true:false;
    XML_0_7_78=(Inform_Name=="MAXML" || Inform_Name=="MIXML" || Inform_Name=="XML")?true:false;
    bool XWM_WithAttr=(Text_LowerCase(Inform_Name)=="xmlwithattr");
    if (XWM_WithAttr)
        XML_0_7_78=true;
    if (XML_0_7_78)
        XML=true;
    #endif //defined(MEDIAINFO_XML_YES)
    #if defined(MEDIAINFO_JSON_YES)
    JSON=(Inform_Name=="JSON" || Inform_Name=="JSON_URL" || Inform_Name=="Conformance_JSON")?true:false;
    Conformance_JSON=Inform_Name=="JSON_URL" || Inform_Name=="Conformance_JSON";
    #endif //defined(MEDIAINFO_JSON_YES)
    #if defined(MEDIAINFO_CSV_YES)
    bool CSV=Inform_Name=="CSV"?true:false;
    #endif //defined(MEDIAINFO_CSV_YES)
    #if defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
    bool Text=true;
    #if defined(MEDIAINFO_HTML_YES)
     if (HTML)
         Text=false;
    #endif //defined(MEDIAINFO_HTML_YES)
    #if defined(MEDIAINFO_XML_YES)
     if (XML)
         Text=false;
    #endif //defined(MEDIAINFO_XML_YES)
    #if defined(MEDIAINFO_JSON_YES)
     if (JSON)
         Text=false;
    #endif //defined(MEDIAINFO_JSON_YES)
    #if defined(MEDIAINFO_CSV_YES)
     if (CSV)
         Text=false;
    #endif //defined(MEDIAINFO_CSV_YES)
    #endif //defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_CSV_YES))

    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    std::vector<Node*> Fields;
    std::vector<Node*>* Fields_Current=&Fields;
    std::vector<Node*>* Extra=NULL;
    std::vector<nested> Nested;
    std::map<std::pair<std::vector<Node*>*, std::string>, std::vector<Node*> > Nested_Elements;
    bool ExpandSub=Config.File_ExpandSubs_Get();
    if ((XML_0_7_78 || JSON) && ExpandSub)
        Config.File_ExpandSubs_Set(false);
    #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES

    bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();

    //Layout of the text, from the language
    int8u Nom_Size=MediaInfoLib::Config.Language_Get(__T("  Config_Text_ColumnSize")).To_int8u();
    if (Nom_Size==0)
        Nom_Size=32; //Default
    const string Separator=MediaInfoLib::Config.Language_Get(__T("  Config_Text_Separator")).To_UTF8();
    const Ztring lang=MediaInfoLib::Config.Language_Get(__T("  Language_ISO639"));
    const bool IsCjk=!lang.compare(__T("ja")) || !lang.compare(__T("ko")) || !lang.compare(__T("zh-CN")) || !lang.compare(__T("zh-HK")) || !lang.compare(__T("zh-TW"));

    const size_t Info_Size=MediaInfoLib::Config.Info_Get(StreamKind).size();
    const auto Option_Get=[&](size_t Champ_Pos, size_t Option) -> char //NUL if there is no such option
    {
        if (Champ_Pos<Info_Size)
        {
            const Ztring& Options=MediaInfoLib::Config.Info_Get(StreamKind, Champ_Pos, Info_Options);
            return Option<Options.size()?(char)Options[Option]:'\0';
        }
        const string Options=Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Options).To_UTF8();
        return Option<Options.size()?Options[Option]:'\0';
    };
    for (const size_t Champ_Pos : Fields_Get(StreamKind, StreamPos))
    {
        //Pour chaque champ
        if (HideEnvironment && Field_IsEnvironment(*this, StreamKind, Champ_Pos))
            continue;
        const Variant Value=Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Text);
        if (Value.empty())
            continue; //Most of the fields
                bool Shouldshow=false;
        #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
        if (XML_0_7_78 || JSON)
        {
            const char Option=Option_Get(Champ_Pos, InfoOption_ShowInXml);
            if (Option=='Y' || (!Option && Champ_Pos>=Stream[StreamKind][StreamPos].size()))
                Shouldshow=true;
        }
        else
        #endif //defined(MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
        if (Option_Get(Champ_Pos, InfoOption_ShowInInform)=='Y')
            Shouldshow=true;
        if (!Shouldshow && MediaInfoLib::Config.Complete_Get())
            Shouldshow=true;
        #if defined(MEDIAINFO_JSON_YES)
            if (Conformance_JSON)
            {
                const string Name=Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Name).To_UTF8();
                if (Name!="StreamKind" && Name!="Format" && Name!="Metadata_Format" && Name.rfind("Conformance", 11))
                    Shouldshow=false; // Override, it is intended only for conformance checks
            }
        #endif 
        if (Shouldshow)
        {
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            //Extra
            if ((XML_0_7_78 || JSON) && !Extra && Champ_Pos>=Stream[StreamKind][StreamPos].size())
            {
                Node* Node_Extra=new Node("extra");
                Fields.push_back(Node_Extra);
                Fields_Current=Extra=&Node_Extra->Childs;
            }
            #endif //defined(MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES

            string Valeur;
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            if (XML || JSON)
            {
                Valeur=Value.To_UTF8();
                Valeur.resize(strlen(Valeur.c_str())); //Not after a NUL
            }
            else
            #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
                Value.Append(Valeur);

            string Nom;
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            if (!XML_0_7_78 && !JSON)
            #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
                Nom=Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Name_Text).To_UTF8();
            if (Nom.empty())
                Nom=Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Name).To_UTF8(); //Texte n'existe pas

            //Subs
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            bool IsXmlAttributeConformance=false;
            if (XML || JSON)
            {
                const string NextName=Retrieve(StreamKind, StreamPos, Champ_Pos+1, Info_Name).To_UTF8();
                size_t Nom_ToErase=0;

                if (!Nested.empty())
                {
                    nested* LastNested=&Nested[Nested.size()-1];
                    while(!Nested.empty()
                     && !(Nom.size()>LastNested->Name.size() && !Nom.rfind(LastNested->Name, LastNested->Name.size()) && Nom[LastNested->Name.size()]==' '))
                    {
                        Fields_Current=LastNested->Target;
                        Nested.pop_back();
                        if (Nested.empty())
                            break;
                        LastNested=&Nested[Nested.size()-1];
                    }
                    if (Nested.empty())
                    {
                        if (Extra)
                            Fields_Current=Extra;
                        else
                            Fields_Current=&Fields;
                    }
                    else
                    {
                        Nom_ToErase=LastNested->Name.size()+1;
                        if (XWM_WithAttr && LastNested->Name.rfind("Conformance", 0)==0)
                            IsXmlAttributeConformance=true;
                    }
                }

                if (NextName.size()>Nom.size() && !NextName.rfind(Nom, Nom.size()) && NextName[Nom.size()]==' ')
                {
                    string SubName=Nom;
                    size_t Space=SubName.rfind(' ');
                    if (Space!=(size_t)-1)
                        SubName.erase(0, Space+1);
                    size_t NumbersPos=SubName.find_last_not_of("0123456789");
                    size_t Number=(size_t)-1;
                    if (NumbersPos!=(size_t)-1)
                    {
                        if ((XML_0_7_78 || JSON) && NumbersPos+1<SubName.size() && SubName.size()-NumbersPos<=6)
                            Number=(size_t)strtoul(SubName.c_str()+NumbersPos+1, NULL, 10);
                        SubName.resize(NumbersPos+1);
                    }
                    if (XML_0_7_78 || JSON)
                        SubName=Xml_Name_Escape_0_7_78(SubName);
                    else
                        SubName=Xml_Name_Escape(SubName);
                    bool IsArray=NumbersPos!=(size_t)-1;
                    //Elements of the same name in the order of their number, an empty element for each missing number, so the position gives the number (messages of the same name, e.g. about all the elements, are not counted)
                    std::vector<Node*>& Elements=Nested_Elements[std::make_pair(Fields_Current, SubName)];
                    Node* Node_Sub=NULL;
                    if (Number!=(size_t)-1)
                    {
                        if (Number<Elements.size() && Elements[Number]->Childs.empty())
                            Node_Sub=Elements[Number];
                        while (Elements.size()<Number)
                        {
                            Fields_Current->push_back(new Node(SubName.c_str(), IsArray));
                            Elements.push_back(Fields_Current->back());
                        }
                    }
                    if (!Node_Sub)
                    {
                        Node_Sub=new Node(SubName.c_str(), IsArray);
                        Fields_Current->push_back(Node_Sub);
                        Elements.push_back(Node_Sub);
                    }
                    Nested.resize(Nested.size()+1);
                    nested& LastNested=Nested[Nested.size()-1];
                    LastNested.Name=Nom;
                    LastNested.Target=Fields_Current;
                    Fields_Current=&Node_Sub->Childs;
                    continue;
                }
                Nom.erase(0, Nom_ToErase);
            }
            #endif // defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)

            #if defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            if (Text)
            #endif //defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            {
                if (IsCjk)
                {
                    //Align Japanese, Korean and Chinese characters with ASCII characters
                    std::wstring Nom_Wide=Variant(Nom).To_Unicode();
                    if (MediaInfoLib::Config.Inform_HalfWidth_Get())
                        ResizeToDisplayWidth(Nom_Wide, Nom_Size); //Shorter and can be copied, aligned with a font having CJK characters twice as wide as the others (terminals)
                    else
                    {
                        //All characters in full width, aligned whatever is the font
                        Nom_Wide.resize(Nom_Size, ' ');
                        Nom_Wide=ToFullWidth(Nom_Wide);
                    }
                    Nom.clear();
                    Variant(Nom_Wide).Append(Nom);
                }
                else
                    Resize_InCharacters(Nom, Nom_Size);
            }

            //Handling values with \r\n inside
            #if defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            if (Text)
            #endif //defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            {
                if (Valeur.find('\r')!=string::npos || Valeur.find('\n')!=string::npos)
                {
                    Text_Replace_All(Valeur, "\r\n", " / ");
                    Text_Replace_All(Valeur, "\r", " / ");
                    Text_Replace_All(Valeur, "\n", " / ");
                    if (Valeur.size()>=3 && Valeur.rfind(" / ")== Valeur.size()-3)
                        Valeur.resize(Valeur.size()-3);
                }
            }

            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
                if ((XML_0_7_78 || JSON) && Champ_Pos<Info_Size && MediaInfoLib::Config.Info_Get(StreamKind, Champ_Pos, Info_Measure)==__T(" ms"))
                    Valeur=Ms_To_Seconds(Valeur);
            #endif // defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            Text_Replace_All(Valeur, "\\", "|SC1|");
            #if defined(MEDIAINFO_HTML_YES)
            if (HTML)
            {
                size_t Level=Nom.find_first_not_of(' ');
                if (Level==string::npos)
                    Level=Nom.size();
                string Prefix;
                for (size_t Pos=0; Pos<Level; Pos++)
                    Prefix+="&nbsp;";

                Retour+="      <tr>\n        <td class=\"Prefix\">";
                Retour+=Prefix;
                Retour.append(Nom, Level, string::npos);
                Retour+=" :</td>\n        <td>";
                Text_Replace_All(Valeur, "&", "&amp;");
                Text_Replace_All(Valeur, "<", "&lt;");
                Text_Replace_All(Valeur, ">", "&gt;");
                Text_Replace_All(Valeur, "  ", " &nbsp;");
                #if defined(MEDIAINFO_EBUQC_YES)
                string Cards;
                if (EbuQcCards)
                    Cards=Export_EbuQc::Html_Cards(*this, StreamKind, StreamPos, Champ_Pos);
                if (!Cards.empty())
                    Retour+="\n          <div class=\"EbuQc\">\n            <div>"+Valeur+"</div>\n"+Cards+"          </div>\n        ";
                else
                #endif //defined(MEDIAINFO_EBUQC_YES)
                    Retour+=Valeur;
                Retour+="</td>\n      </tr>";

                #if MEDIAINFO_ADVANCED
                if (MediaInfoLib::Config.Flags1_Get(Flags_Cover_Data_base64)) {
                    if (Retrieve(StreamKind, StreamPos, Champ_Pos, Info_Name) == "Cover") {
                        Retour += "\n      <tr>\n        <td class=\"Prefix\">";
                        Retour += "Cover image :</td>\n        <td>";

                        string cover_data = Retrieve(StreamKind, StreamPos, "Cover_Data").To_UTF8();
                        const string delimiter = MediaInfoLib::Config.TagSeparator_Get().To_UTF8();
                        std::vector<string> cover_data_vec;
                        size_t pos = 0;
                        while ((pos = cover_data.find(delimiter)) != std::string::npos) {
                            cover_data_vec.push_back(cover_data.substr(0, pos));
                            cover_data.erase(0, pos + delimiter.length());
                        }
                        cover_data_vec.push_back(cover_data);
                        for (size_t i = 0; i < cover_data_vec.size(); ++i) {
                            Retour += R"(<img class="cover-image" alt="Cover image preview" src="data:;base64,)" + cover_data_vec[i] + R"("> )";
                        }

                        Retour += "</td>\n      </tr>";
                    }
                }
                #endif //defined(MEDIAINFO_ADVANCED)
            }
            #endif //defined(MEDIAINFO_HTML_YES)
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            if (XML || JSON)
            {
                if (XML_0_7_78 || JSON)
                    Nom=Xml_Name_Escape_0_7_78(Nom);
                else
                    Nom=Xml_Name_Escape(Nom);
                size_t Modified;
                Content_Encode_Modifying(Valeur, Modified);
                if ((XML_0_7_78 || JSON) && Nom.size()>8 && Nom.rfind("_Version")==Nom.size()-8 && Valeur.size()>8 && Valeur.rfind("Version ", 0)==0)
                {
                    Valeur.erase(0, 8); // Remove useless "Version "
                    size_t SlashPos = Valeur.find(" / ");
                    if (SlashPos!=string::npos)
                        Valeur.erase(SlashPos);
                }
                string Format_Profile_More;
                if ((XML_0_7_78 || JSON) && Nom=="Format_Profile")
                {
                    size_t SeparatorPos=Valeur.find('@');
                    if (SeparatorPos!=string::npos && Valeur.find(" / ")==string::npos) //TODO: better support of compatibility modes (e.g. "Multiview") and sequences (e.g. different profiles in different files "BCS@L3 / BCS@L2 / BCS@L3")
                    {
                        Format_Profile_More=Valeur.substr(SeparatorPos+1);
                        Valeur.erase(SeparatorPos);
                    }
                }
                if ((XML_0_7_78 || JSON) && StreamKind==Stream_Audio && (Nom=="Format_Profile" || Nom=="SamplingRate" || Nom=="Channel(s)" || Nom=="ChannelPositions" || Nom=="ChannelLayout"))
                {
                    size_t SlashPos = Valeur.find(" / ");
                    if (SlashPos!=string::npos)
                        Valeur.erase(SlashPos);
                }

                #if MEDIAINFO_CONFORMANCE
                std::vector<conformance::data> ConformanceDatas;
                const auto Champ_Pos_More=Champ_Pos-MediaInfoLib::Config.Info_Get(StreamKind).size();
                if (MediaInfoLib::Config.Conformance_Structured_Get() && Champ_Pos>=MediaInfoLib::Config.Info_Get(StreamKind).size() && Champ_Pos_More<Stream_More[StreamKind][StreamPos].size())
                {
                    const auto& Line=Stream_More[StreamKind][StreamPos][Champ_Pos_More];
                    if (Line.size()>Info_Max)
                        ConformanceDatas=conformance::Data_Parse(Line[Info_Max].To_UTF8());
                }
                if (!ConformanceDatas.empty())
                {
                    //Structured conformance message: identifier, text, arguments, context and locations
                    for (const auto& Data : ConformanceDatas)
                    {
                        auto Node_Current=new Node(Nom, string(), true);
                        Node_Current->Add_Child("id", Data.Name);
                        Node_Current->Add_Child("text", Data.Text);
                        if (!Data.Actual.empty())
                            Node_Current->Add_Child("actual", Data.Actual);
                        if (!Data.Expected.empty())
                            Node_Current->Add_Child("expected", Data.Expected);
                        if (!Data.Args.empty())
                        {
                            auto Node_Args=Node_Current->Add_Child("args");
                            for (const auto& Arg : Data.Args)
                                Node_Args->Add_Child(Arg.first, Arg.second);
                        }
                        if (!Data.AdditionalConstraint.empty())
                            Node_Current->Add_Child("additional_constraint", Data.AdditionalConstraint);
                        if (!Data.StreamID.empty())
                            Node_Current->Add_Child("stream_id", Data.StreamID);
                        for (const auto& Location : Data.Locations)
                        {
                            auto Node_Location=Node_Current->Add_Child("location", true);
                            if (Location.IsConfiguration)
                                Node_Location->Add_Child("configuration", string("Yes"));
                            const auto Add=[&](const char* Name, const string& Value)
                            {
                                if (!Value.empty())
                                    Node_Location->Add_Child(Name, Value);
                            };
                            Add("frame", Location.Frame);
                            Add("frame_last", Location.Frame_Last);
                            Add("subframe", Location.SubFrame);
                            Add("subframe_last", Location.SubFrame_Last);
                            Add("time", Location.Time);
                            Add("time_last", Location.Time_Last);
                            Add("offset", Location.Offset);
                            Add("offset_last", Location.Offset_Last);
                        }
                        if (Data.Locations_More)
                            Node_Current->Add_Child("location_more", string("Yes"));
                        Fields_Current->push_back(Node_Current);
                    }
                }
                else
                #endif //MEDIAINFO_CONFORMANCE
                if (IsXmlAttributeConformance)
                {
                    auto Valeur_Parenthesis_Begin = Valeur.find(" (");
                    if (Valeur_Parenthesis_Begin != string::npos) {
                        auto Valeur_Parenthesis_Begin2 = Valeur_Parenthesis_Begin + 2;
                        auto Valeur_Parenthesis_End = Valeur.find(')', Valeur_Parenthesis_Begin2);
                        ZtringListList AttributesList;
                        if (Valeur_Parenthesis_End != string::npos) {
                            AttributesList.Separator_Set(0, ", ");
                            AttributesList.Separator_Set(1, " ");
                            AttributesList.Write(Ztring().From_UTF8(Valeur.substr(Valeur_Parenthesis_Begin2, Valeur_Parenthesis_End - Valeur_Parenthesis_Begin2)));
                            Valeur.erase(Valeur_Parenthesis_Begin);
                        }
                        for (auto& Item : AttributesList) {
                            if (Item.size() == 1 && Item[0] == __T("conf")) {
                                Item[0] = __T("frame");
                                Item.push_back(__T("conf"));
                            }
                        }
                        if (AttributesList.empty()) {
                            AttributesList.resize(1);
                        }
                        vector<ZtringList> AttributesValues;
                        AttributesValues.resize(AttributesList.size());
                        for (size_t i = 0; i < AttributesValues.size(); i++) {
                            if (AttributesList[i].size() <= 1) {
                                continue;
                            }
                            AttributesValues[i].Separator_Set(0, "+");
                            AttributesValues[i].Write(AttributesList[i][1]);
                        }

                        size_t ItemCount = 0;
                        for (const auto& Item : AttributesValues) {
                            if (ItemCount < Item.size()) {
                                ItemCount = Item.size();
                            }
                        }
                        for (size_t j = 0; j < ItemCount; j++) {
                            auto Node_Current = new Node(Nom);
                            for (size_t i = 0; i < AttributesValues.size(); i++) {
                                auto Att = AttributesList[i][0].To_UTF8();
                                string Value;
                                if (j < AttributesValues[i].size()) {
                                    Value = AttributesValues[i][j].To_UTF8();
                                }
                                string Att2;
                                string Value2;
                                for (size_t k = 2; k < AttributesList[i].size(); k++) {
                                    const auto Item = AttributesList[i][k];
                                    if (!Item.empty()) {
                                        if (Item.back() == '%') {
                                            Att2 = Att + "_percent";
                                            Value2 = Item.To_UTF8();
                                        }
                                        else {
                                            Value += ' ';
                                            Value += Item.To_UTF8();
                                        }
                                    }
                                }
                                Node_Current->Add_Attribute(Att, Value);
                                if (!Att2.empty()) {
                                    Node_Current->Add_Attribute(Att2, Value2);
                                }
                            }
                            Node_Current->Value = Valeur;
                            Fields_Current->push_back(Node_Current);
                        }
                    }
                }
                else {
                Node* Node_Current=NULL;
                Node_Current=new Node(Nom);
                if (Modified==1 && !MediaInfoLib::Config.SkipBinaryData_Get()) //Base64
                Node_Current->Add_Attribute("dt", "binary.base64");
                if (Modified == 1 && MediaInfoLib::Config.SkipBinaryData_Get())
                    Node_Current->Value = "(Binary data)";
                else
                    Node_Current->Value = Valeur;
                Fields_Current->push_back(Node_Current);

                if (!Format_Profile_More.empty())
                {
                    if (Format_Profile_More.size()>=2 && Format_Profile_More[0]=='L' && Format_Profile_More[1]>='0' && Format_Profile_More[1]<='9')
                        Format_Profile_More.erase(0, 1);
                    size_t SeparatorPos=Format_Profile_More.find('@');
                    if (SeparatorPos!=string::npos)
                    {
                        Node_Current=new Node("Format_Level", Format_Profile_More.substr(0, SeparatorPos));
                        Fields_Current->push_back(Node_Current);
                        Node_Current=new Node("Format_Tier", Format_Profile_More.substr(SeparatorPos+1));
                        Fields_Current->push_back(Node_Current);
                    }
                    else
                    {
                        Node_Current=new Node("Format_Level", Format_Profile_More);
                        Fields_Current->push_back(Node_Current);
                    }
                }
                }
            }

            #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            #if defined(MEDIAINFO_CSV_YES)
            if (CSV)
            {
                Retour+=CSV_Encode(Nom);
                Retour+=",";
                Retour+=CSV_Encode(Valeur);
            }
            #endif //defined(MEDIAINFO_CSV_YES)
            #if defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            if (Text)
            #endif //defined(MEDIAINFO_TEXT_YES) && (defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES))
            {
                Retour+=Nom;
                Retour+=Separator;
                Retour+=Valeur;
            }
            #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
            if (!XML && !JSON)
            #endif //MEDIAINFO_XML_YES || MEDIAINFO_JSON_YES
                Retour+=LineSeparator;
        }
    }
    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    if (ExpandSub)
        Config.File_ExpandSubs_Set(true);
    for (size_t Field=0; Field < Fields.size(); Field++)
    {
        if (XML)
            Retour+=To_XML(*(Fields[Field]), 1, false, false);
        else if (JSON)
        {
            Retour+=To_JSON(*(Fields[Field]), 1, false, false, false);
            if (Field<Fields.size()-1)
            {
                Retour+=',';
                if (!Conformance_JSON)
                    Retour+='\n';
            }
        }
        delete Fields[Field];
    }
    #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    ConvertRetour(Retour);

    #if defined(MEDIAINFO_JSON_YES)
        if (JSON)
            Text_Replace_All(Retour, "|SC1|", "\\\\");
        else
            Text_Replace_All(Retour, "|SC1|", "\\");
    #else
        Text_Replace_All(Retour, "|SC1|", "\\");
    #endif

    return Retour;
}

//---------------------------------------------------------------------------
// Value of a field, the bytes of a file name which are not valid are kept, the name must be usable
template<typename T>
static string Field_Text(MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, const T& Field)
{
    string ToReturn;
    MI.Retrieve(StreamKind, StreamPos, Field).Append(ToReturn);
    return ToReturn;
}

//---------------------------------------------------------------------------
// Text between Begin and End from Pos, empty if one of them is not found
static string Text_Between(const string& Text, const char* Begin, char End, size_t Pos)
{
    Pos=Text.find(Begin, Pos);
    if (Pos==string::npos)
        return string();
    Pos+=strlen(Begin);
    const size_t Pos_End=Text.find(End, Pos);
    return Pos_End==string::npos?string():Text.substr(Pos, Pos_End-Pos);
}

//---------------------------------------------------------------------------
// Items of $if(), separated by commas, an item beginning with a quote is up to the next quote (2 quotes are for 1 quote in the item)
static vector<string> If_Items(const string& Text)
{
    vector<string> Items;
    for (size_t Pos=0; Pos<Text.size();)
    {
        string Item;
        if (Text[Pos]=='"')
        {
            Pos++;
            size_t Pos_End=Pos;
            while (Pos_End<Text.size() && (Text[Pos_End]!='"' || (Pos_End+1<Text.size() && Text[Pos_End+1]=='"')))
                Pos_End+=Text[Pos_End]=='"'?2:1;
            if (Pos_End>Text.size())
                Pos_End=Text.size();
            Item.assign(Text, Pos, Pos_End-Pos);
            Pos=Pos_End+2; //Quote and separator
        }
        else
        {
            size_t Pos_End=Text.find(',', Pos);
            if (Pos_End==string::npos)
                Pos_End=Text.size();
            Item.assign(Text, Pos, Pos_End-Pos);
            Pos=Pos_End+1;
        }
        Text_Replace_All(Item, "\"\"", "\"");
        Items.push_back(Item);
    }
    Items.resize(std::max(Items.size(), (size_t)3)); //Field, text if the field is not empty, text if the field is empty
    return Items;
}

//---------------------------------------------------------------------------
string MediaInfo_Internal::Inform (stream_t StreamKind, size_t StreamPos, bool IsDirect)
{
    //Integrity
    if (StreamKind>=Stream_Max || StreamPos>=Stream[StreamKind].size())
        return string();

    const auto View=MediaInfoLib::Config.Inform_View_Get();
    if (Inform_InCustomTemplate || !View->IsCustom)
        return Inform_Stream(StreamKind, StreamPos);

    string Retour=(*View)[Retrieve(StreamKind, 0, "StreamKind", Info_Text).To_UTF8()];
    Inform_InCustomTemplate=true;

    //Special characters
    if (Retour.find('\\')!=string::npos)
    {
        Text_Replace_All(Retour, "\\\\", "|SC1|");
        Text_Replace_All(Retour, "\\[", "|SC2|");
        Text_Replace_All(Retour, "\\]", "|SC3|");
        Text_Replace_All(Retour, "\\,", "|SC4|");
        Text_Replace_All(Retour, "\\;", "|SC5|");
        Text_Replace_All(Retour, "\\(", "|SC6|");
        Text_Replace_All(Retour, "\\)", "|SC7|");
    }

    //$xx$
    for (size_t Pos=0; (Pos=Retour.find('$', Pos))!=string::npos;)
    {
        const size_t Pos_End=Retour.find('$', Pos+1);
        if (Pos_End!=string::npos && Retour.size()>Pos+2 && Retour.compare(Pos+1, 3, "if(")) //To keep out "$" without any signification, or "$if(..."
        {
            const string ReplacedBy=MediaInfoLib::Config.Language_Get(Variant::To_Ztring(Retour.substr(Pos+1, Pos_End-Pos-1))).To_UTF8(); //TODO : case sensitive
            Retour.replace(Pos, Pos_End+1-Pos, ReplacedBy);
            Pos+=ReplacedBy.size();
        }
        else
            Pos++;
    }

    //$if()
    size_t Position=Retour.find("$if(");
    while (Position!=string::npos && Position>0)
    {
        const string If=Text_Between(Retour, "$if(", ')', Position);
        vector<string> Items=If_Items(If);

        //Test if there is something to replace
        const string Field=Text_Between(Items[0], "%", '%', 0);
        const size_t Field_Pos=MediaInfoLib::Config.Info_Find(StreamKind, Field.c_str());
        const bool IsEmpty=(Field_Pos!=Error?Retrieve(StreamKind, StreamPos, Field_Pos):Retrieve(StreamKind, StreamPos, Field)).empty();

        //Replace
        string& Item=Items[IsEmpty?2:1];
        for (size_t Item_Pos=0; (Item_Pos=Item.find('%', Item_Pos))!=string::npos;)
        {
            const string ToReplace=Text_Between(Item, "%", '%', Item_Pos);
            if (ToReplace.empty())
                break;
            string ReplacedBy=Field_Text(*this, StreamKind, StreamPos, ToReplace);
            Text_Replace_All(ReplacedBy, "\\", "|SC1|");
            Text_Replace_All(ReplacedBy, "[", "|SC2|");
            Text_Replace_All(ReplacedBy, "]", "|SC3|");
            Text_Replace_All(ReplacedBy, ",", "|SC4|");
            Text_Replace_All(ReplacedBy, ";", "|SC5|");
            Text_Replace_All(ReplacedBy, "(", "|SC6|");
            Text_Replace_All(ReplacedBy, ")", "|SC7|");
            Item.replace(Item_Pos, ToReplace.size()+2, ReplacedBy);
            Item_Pos+=ReplacedBy.size();
        }

        const string ToReplace="$if("+If+')';
        const size_t ToReplace_Pos=Retour.find(ToReplace);
        if (ToReplace_Pos==string::npos)
            break; //Without end
        Retour.replace(ToReplace_Pos, ToReplace.size(), Item);
        Position=Retour.find("$if(");
    }

    //[]
    for (size_t Pos=0; (Pos=Retour.find('[', Pos))!=string::npos;)
    {
        const size_t Pos_End=Retour.find(']', Pos+1);
        if (Pos_End==string::npos || Pos_End==Pos+1)
            break;
        string Content=Retour.substr(Pos+1, Pos_End-Pos-1);
        const string Field=Text_Between(Content, "%", '%', 0);
        const string ReplacedBy=Field_Text(*this, StreamKind, StreamPos, Field);
        if (ReplacedBy.empty())
            Content.clear();
        else
            Text_Replace(Content, '%'+Field+'%', ReplacedBy);
        Retour.replace(Pos, Pos_End+1-Pos, Content);
        Pos+=Content.size();
    }

    //%xxx%
    for (size_t Pos=0; (Pos=Retour.find('%', Pos))!=string::npos;)
    {
        string ToReplace;
        if (Retour.size()>Pos+2
         && ((Retour[Pos+1]>='a' && Retour[Pos+1]<='z')
          || (Retour[Pos+1]>='A' && Retour[Pos+1]<='Z'))) //To keep out "%" without any signification
            ToReplace=Text_Between(Retour, "%", '%', Pos);
        if (ToReplace.empty())
        {
            Pos++;
            continue;
        }
        string ReplacedBy=Field_Text(*this, StreamKind, StreamPos, ToReplace);
        Text_Replace_All(ReplacedBy, "\\", "|SC1|");
        Text_Replace_All(ReplacedBy, "),", "|SC9|");
        Text_Replace_All(ReplacedBy, ")", "|SC8|");
        Retour.replace(Pos, ToReplace.size()+2, ReplacedBy);
        Pos+=ReplacedBy.size();
    }

    ConvertRetour(Retour);

    //Special characters
    if (IsDirect)
        ConvertRetourSCX(Retour);

    Inform_InCustomTemplate=false;
    return Retour;
}
#endif //defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_CSV_YES) || defined(MEDIAINFO_CUSTOM_YES)

#if defined(MEDIAINFO_XML_YES)
//---------------------------------------------------------------------------
string MediaInfo_Internal::Xml_Content_Escape (const string &Content)
{
    string ToReturn;
    ToReturn.reserve(Content.size());
    for (const char C : Content)
        switch (C)
        {
            case '"' : ToReturn+="&quot;"; break;
            case '&' : ToReturn+="&amp;"; break;
            case '\'': ToReturn+="&apos;"; break;
            case '<' : ToReturn+="&lt;"; break;
            case '>' : ToReturn+="&gt;"; break;
            default  :
                        if ((unsigned char)C<0x20 && C!='\r' && C!='\n')
                            return Base64::encode(Content); //Is not valid in XML
                        ToReturn+=C;
        }
    return ToReturn;
}
#endif //defined(MEDIAINFO_XML_YES)

#if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
//---------------------------------------------------------------------------
void MediaInfo_Internal::Content_Encode_Modifying (std::string &Content, size_t &Modified)
{
    Modified=0;
    for (const char C : Content)
        if ((unsigned char)C<0x20)
        {
            Content=Base64::encode(Content);
            Modified=1; //Base64
            break;
        }
}
#endif

} //NameSpace
