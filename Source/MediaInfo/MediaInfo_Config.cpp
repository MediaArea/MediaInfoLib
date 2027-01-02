/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Global configuration of MediaInfo
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
// Pre-compilation
#include "MediaInfo/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Debug
#ifdef MEDIAINFO_DEBUG
    #include <stdio.h>
    #include <windows.h>
    namespace MediaInfo_Config_Debug
    {
        FILE* F;
        std::string Debug;
        SYSTEMTIME st_In;

        void Debug_Open(bool Out)
        {
            F=fopen("C:\\Temp\\MediaInfo_Debug.txt", "a+t");
            Debug.clear();
            SYSTEMTIME st;
            GetLocalTime( &st );

            char Duration[100];
            if (Out)
            {
                FILETIME ft_In;
                if (SystemTimeToFileTime(&st_In, &ft_In))
                {
                    FILETIME ft_Out;
                    if (SystemTimeToFileTime(&st, &ft_Out))
                    {
                        ULARGE_INTEGER UI_In;
                        UI_In.HighPart=ft_In.dwHighDateTime;
                        UI_In.LowPart=ft_In.dwLowDateTime;

                        ULARGE_INTEGER UI_Out;
                        UI_Out.HighPart=ft_Out.dwHighDateTime;
                        UI_Out.LowPart=ft_Out.dwLowDateTime;

                        ULARGE_INTEGER UI_Diff;
                        UI_Diff.QuadPart=UI_Out.QuadPart-UI_In.QuadPart;

                        FILETIME ft_Diff;
                        ft_Diff.dwHighDateTime=UI_Diff.HighPart;
                        ft_Diff.dwLowDateTime=UI_Diff.LowPart;

                        SYSTEMTIME st_Diff;
                        if (FileTimeToSystemTime(&ft_Diff, &st_Diff))
                        {
                            sprintf(Duration, "%02hd:%02hd:%02hd.%03hd", st_Diff.wHour, st_Diff.wMinute, st_Diff.wSecond, st_Diff.wMilliseconds);
                        }
                        else
                            strcpy(Duration, "            ");
                    }
                    else
                        strcpy(Duration, "            ");

                }
                else
                    strcpy(Duration, "            ");
            }
            else
            {
                st_In=st;
                strcpy(Duration, "            ");
            }

            fprintf(F,"                                       %02hd:%02hd:%02hd.%03hd %s", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, Duration);
        }

        void Debug_Close()
        {
            Debug += "\r\n";
            fwrite(Debug.c_str(), Debug.size(), 1, F); \
            fclose(F);
        }
    }
    using namespace MediaInfo_Config_Debug;

    #define MEDIAINFO_DEBUG1(_NAME,_TOAPPEND) \
        Debug_Open(false); \
        Debug+=", ";Debug+=_NAME; \
        _TOAPPEND; \
        Debug_Close();

    #define MEDIAINFO_DEBUG2(_NAME,_TOAPPEND) \
        Debug_Open(true); \
        Debug+=", ";Debug+=_NAME; \
        _TOAPPEND; \
        Debug_Close();
#else // MEDIAINFO_DEBUG
    #define MEDIAINFO_DEBUG1(_NAME,_TOAPPEND)
    #define MEDIAINFO_DEBUG2(_NAME,_TOAPPEND)
#endif // MEDIAINFO_DEBUG

//---------------------------------------------------------------------------
#include "MediaInfo/Setup.h"
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Config.h"
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/MediaInfo_Conformance.h"
#include "ZenLib/ZtringListListF.h"
#if defined(MEDIAINFO_FILE_YES)
#include "ZenLib/File.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include <algorithm>
#if defined(MEDIAINFO_LIBCURL_YES)
    #include "MediaInfo/Reader/Reader_libcurl.h"
#endif //defined(MEDIAINFO_LIBCURL_YES)
#if defined(MEDIAINFO_GRAPHVIZ_YES)
    #include "MediaInfo/Export/Export_Graph.h"
#endif //defined(MEDIAINFO_GRAPHVIZ_YES)
#if defined(MEDIAINFO_EBUCORE_YES)
    #include "MediaInfo/Export/Export_EbuCore.h"
#endif //defined(MEDIAINFO_EBUCORE_YES)
#include <limits>
using namespace ZenLib;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
const Char*  MediaInfo_Version=__T("MediaInfoLib - v26.12");
const Char*  MediaInfo_Url=__T("http://MediaArea.net/MediaInfo");
static const std::string EmptyString_Const; //Use it when we can't return a reference to a true string
static const text_table EmptyTable_Const; //Use it when we can't return a reference to a true table
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
extern const int16u Text_MacRoman[128]=
{
    0x00C4,
    0x00C5,
    0x00C7,
    0x00C9,
    0x00D1,
    0x00D6,
    0x00DC,
    0x00E1,
    0x00E0,
    0x00E2,
    0x00E4,
    0x00E3,
    0x00E5,
    0x00E7,
    0x00E9,
    0x00E8,
    0x00EA,
    0x00EB,
    0x00ED,
    0x00EC,
    0x00EE,
    0x00EF,
    0x00F1,
    0x00F3,
    0x00F2,
    0x00F4,
    0x00F6,
    0x00F5,
    0x00FA,
    0x00F9,
    0x00FB,
    0x00FC,
    0x2020,
    0x00B0,
    0x00A2,
    0x00A3,
    0x00A7,
    0x2022,
    0x00B6,
    0x00DF,
    0x00AE,
    0x00A9,
    0x2122,
    0x00B4,
    0x00A8,
    0x2260,
    0x00C6,
    0x00D8,
    0x221E,
    0x00B1,
    0x2264,
    0x2265,
    0x00A5,
    0x00B5,
    0x2202,
    0x2211,
    0x220F,
    0x03C0,
    0x222B,
    0x00AA,
    0x00BA,
    0x03A9,
    0x00E6,
    0x00F8,
    0x00BF,
    0x00A1,
    0x00AC,
    0x221A,
    0x0192,
    0x2248,
    0x2206,
    0x00AB,
    0x00BB,
    0x2026,
    0x00A0,
    0x00C0,
    0x00C3,
    0x00D5,
    0x0152,
    0x0153,
    0x2013,
    0x2014,
    0x201C,
    0x201D,
    0x2018,
    0x2019,
    0x00F7,
    0x25CA,
    0x00FF,
    0x0178,
    0x2044,
    0x20AC,
    0x2039,
    0x203A,
    0xFB01,
    0xFB02,
    0x2021,
    0x00B7,
    0x201A,
    0x201E,
    0x2030,
    0x00C2,
    0x00CA,
    0x00C1,
    0x00CB,
    0x00C8,
    0x00CD,
    0x00CE,
    0x00CF,
    0x00CC,
    0x00D3,
    0x00D4,
    0xF8FF,
    0x00D2,
    0x00DA,
    0x00DB,
    0x00D9,
    0x0131,
    0x02C6,
    0x02DC,
    0x00AF,
    0x02D8,
    0x02D9,
    0x02DA,
    0x00B8,
    0x02DD,
    0x02DB,
    0x02C7,
};

//---------------------------------------------------------------------------
void MediaInfo_Config_CodecID_General_Mpeg4   (InfoTable &Info);
void MediaInfo_Config_CodecID_Video_Matroska  (InfoTable &Info);
void MediaInfo_Config_CodecID_Video_Mpeg4     (InfoTable &Info);
void MediaInfo_Config_CodecID_Video_Ogg       (InfoTable &Info);
void MediaInfo_Config_CodecID_Video_Real      (InfoTable &Info);
void MediaInfo_Config_CodecID_Video_Riff      (InfoTable &Info);
void MediaInfo_Config_CodecID_Audio_Matroska  (InfoTable &Info);
void MediaInfo_Config_CodecID_Audio_Mpeg4     (InfoTable &Info);
void MediaInfo_Config_CodecID_Audio_Ogg       (InfoTable &Info);
void MediaInfo_Config_CodecID_Audio_Real      (InfoTable &Info);
void MediaInfo_Config_CodecID_Audio_Riff      (InfoTable &Info);
void MediaInfo_Config_CodecID_Text_Matroska   (InfoTable &Info);
void MediaInfo_Config_CodecID_Text_Mpeg4      (InfoTable &Info);
void MediaInfo_Config_CodecID_Text_Riff       (InfoTable &Info);
void MediaInfo_Config_CodecID_Other_Mpeg4     (InfoTable &Info);
void MediaInfo_Config_Codec                   (InfoTable &Info);
void MediaInfo_Config_DefaultLanguage         (InfoTable &Info);
void MediaInfo_Config_Iso639_1                (InfoTable &Info);
void MediaInfo_Config_Iso639_2                (InfoTable &Info);
void MediaInfo_Config_General                 (text_table &Info);
void MediaInfo_Config_Video                   (text_table &Info);
void MediaInfo_Config_Audio                   (text_table &Info);
void MediaInfo_Config_Text                    (text_table &Info);
void MediaInfo_Config_Other                   (text_table &Info);
void MediaInfo_Config_Image                   (text_table &Info);
void MediaInfo_Config_Menu                    (text_table &Info);
void MediaInfo_Config_Summary                 (text_table &Info);
void MediaInfo_Config_Format                  (InfoTable &Info);
void MediaInfo_Config_Library_DivX            (InfoTable &Info);
void MediaInfo_Config_Library_XviD            (InfoTable &Info);
void MediaInfo_Config_Library_MainConcept_Avc (InfoTable &Info);
void MediaInfo_Config_Library_VorbisCom       (InfoTable &Info);
void MediaInfo_Config_Company                 (InfoTable &Info);
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Output formats

static const char* OutputFormats_JSONFields[] =
{
    "name",
    "desc",
    "mime",
};
static const size_t output_formats_item_size = sizeof(OutputFormats_JSONFields) / sizeof(decltype(*OutputFormats_JSONFields));
typedef const char* output_formats_item[output_formats_item_size];
static output_formats_item OutputFormats[] =
{
    { "Text",                   "Text",                                                         "text/plain",       },
    { "HTML",                   "HTML",                                                         "text/html",        },
    { "XML",                    "MediaInfo XML",                                                "text/xml",         },
    { "JSON",                   "MediaInfo JSON",                                               "text/json",        },
    { "EBUCore+",               "EBUCore+ 2.0",                                                 "application/ld+json", },
    { "EBUCore_1.8_ps",         "EBUCore 1.8 (XML; acq. metadata: parameter then segment)",     "text/xml",         },
    { "EBUCore_1.8_sp",         "EBUCore 1.8 (XML; acq. metadata: segment then parameter)",     "text/xml",         },
    { "EBUCore_1.8_ps_JSON",    "EBUCore 1.8 (JSON; acq. metadata: parameter then segment)",    "text/json",        },
    { "EBUCore_1.8_sp_JSON",    "EBUCore 1.8 (JSON; acq. metadata: segment then parameter)",    "text/json",        },
    { "EBUCore_1.6",            "EBUCore 1.6",                                                  "text/xml",         },
    { "EBUQC",                  "EBU QC Report (conformance)",                                  "text/xml",         },
    { "FIMS_1.3",               "FIMS 1.3",                                                     "text/xml",         },
    { "MPEG-7_Strict",          "MPEG-7 (Strict)",                                              "text/xml",         },
    { "MPEG-7_Relaxed",         "MPEG-7 (Relaxed)",                                             "text/xml",         },
    { "MPEG-7_Extended",        "MPEG-7 (Extended)",                                            "text/xml",         },
    { "PBCore_2.1",             "PBCore 2.1",                                                   "text/xml",         },
    { "PBCore_2.0",             "PBCore 2.0",                                                   "text/xml",         },
    { "PBCore_1.2",             "PBCore 1.2",                                                   "text/xml",         },
    { "NISO_Z39.87",            "NISO Z39.87",                                                  "text/xml",         },
};
static const size_t output_formats_size = sizeof(OutputFormats) / sizeof(decltype(*OutputFormats));

//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
MediaInfo_Config Config;
//---------------------------------------------------------------------------

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

void MediaInfo_Config::Init(bool Force)
{
    {
        CriticalSectionLocker CSL(CS);
    //We use Init() instead of COnstructor because for some backends (like WxWidgets...) does NOT like constructor of static object with Unicode conversion

    //Test
    if (Force)
    {
        #if defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES) || MEDIAINFO_ADVANCED
            ExternalMetadata.clear();
            ExternalMetaDataConfig.clear();
        #endif //defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES) || MEDIAINFO_ADVANCED
        #ifdef MEDIAINFO_ADVANCED
            ParseOnlyKnownExtensions.clear();
        #endif
        Trace_Layers.reset();
        Trace_Modificators.clear();
        Version.clear();
        ColumnSeparator.clear();
        LineSeparator.clear();
        TagSeparator.clear();
        Quote.clear();
        DecimalPoint.clear();
        ThousandsPoint.clear();
        CarriageReturnReplace.clear();
        Language.clear();
        Custom_View.clear();
        Inform_View_Update();
        Custom_View_Replace.clear();
        for (size_t Format=0; Format<InfoCodecID_Format_Max; Format++)
            for (size_t StreamKind=0; StreamKind<Stream_Max; StreamKind++)
                CodecID[Format][StreamKind].clear();
        Format.clear();
        Codec.clear();
        for (size_t Format=0; Format<InfoLibrary_Format_Max; Format++)
            Library[Format].clear();
        Iso639_1.clear();
        Iso639_2.clear();
        Company.clear();
        for (size_t StreamKind=0; StreamKind<Stream_Max; StreamKind++)
        {
            Info_IsLoaded[StreamKind].store(false, std::memory_order_release);
            Info[StreamKind].clear();
            Info_Index[StreamKind].clear();
        }
        SubFile_Config.clear();
        CustomMapping.clear();
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssh_PublicKeyFileName.clear();
            Ssh_PrivateKeyFileName.clear();
            Ssh_KnownHostsFileName.clear();
            Ssl_CertificateFileName.clear();
            Ssl_CertificateFormat.clear();
            Ssl_PrivateKeyFileName.clear();
            Ssl_PrivateKeyFormat.clear();
            Ssl_CertificateAuthorityFileName.clear();
            Ssl_CertificateAuthorityPath.clear();
            Ssl_CertificateRevocationListFileName.clear();
        #endif //defined(MEDIAINFO_LIBCURL_YES)
    }
    else if (!LineSeparator.empty())
    {
        return; //Already done
    }

    //Filling
    FormatDetection_MaximumOffset=0;
    #if MEDIAINFO_ADVANCED
        VariableGopDetection_Occurences=4;
        VariableGopDetection_GiveUp=false;
        InitDataNotRepeated_Occurences=(int64u)-1; //Disabled by default
        InitDataNotRepeated_GiveUp=false;
    #endif //MEDIAINFO_ADVANCED
    #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
        TimeOut=(int64u)-1;
        AcceptSignals=true;
    #endif //MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    MpegTs_MaximumOffset=64*1024*1024;
    MpegTs_MaximumScanDuration=30000000000LL;
    MpegTs_ForceStreamDisplay=false;
    #if MEDIAINFO_ADVANCED
        MpegTs_VbrDetection_Delta=0;
        MpegTs_VbrDetection_Occurences=4;
        MpegTs_VbrDetection_GiveUp=false;
    #endif //MEDIAINFO_ADVANCED
    #if MEDIAINFO_ADVANCED
        Format_Profile_Split=false;
    #endif //MEDIAINFO_ADVANCED
    #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
        Graph_Adm_ShowTrackUIDs=false;
        Graph_Adm_ShowChannelFormats=false;
    #endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    #if defined(MEDIAINFO_EBUCORE_YES)
        AcquisitionDataOutputMode=Export_EbuCore::AcquisitionDataOutputMode_Default;
    #endif //defined(MEDIAINFO_EBUCORE_YES)
    #if defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES)
        ExternalMetadata.clear();
        ExternalMetaDataConfig.clear();
    #endif //defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES)

    Complete=0;
    BlockMethod=0;
    Internet=0;
    MultipleValues=0;
    ShowFiles_Nothing=1;
    ShowFiles_VideoAudio=1;
    ShowFiles_VideoOnly=1;
    ShowFiles_AudioOnly=1;
    ShowFiles_TextOnly=1;
    ParseSpeed=(float32)0.5;
    Verbosity=(float32)0.5;
    Trace_Level=(float32)0.0;
    Compat=70778;
    Https=true;
    Trace_TimeSection_OnlyFirstOccurrence=false;
    Trace_Format=Trace_Format_Tree;
    Language_Raw=false;
    ReadByHuman=true;
    Inform_Version=false;
    Inform_Timestamp=false;
    Inform_HalfWidth=false;
    Inform_HideEnvironment=false;
    Legacy=false;
    LegacyStreamDisplay=false;
    SkipBinaryData=false;
    Demux=0;
    LineSeparator=Variant(EOL).To_UTF8();
    ColumnSeparator=";";
    TagSeparator=" / ";
    Quote="\"";
    DecimalPoint=".";
    ThousandsPoint.clear();
    CarriageReturnReplace=" / ";
    #if MEDIAINFO_CONFORMANCE
        Conformance_Limit=32;
        Conformance_Structured=false;
    #endif //MEDIAINFO_CONFORMANCE
    #if defined(MEDIAINFO_EBUQC_YES)
        Conformance_EbuQcCards=false;
    #endif //defined(MEDIAINFO_EBUQC_YES)
    #if MEDIAINFO_ADVANCED
        Collection_Trigger=-2;
        Collection_Display=display_if::Needed;
    #endif
    #if MEDIAINFO_EVENTS
        Event_CallBackFunction=NULL;
        Event_UserHandler=NULL;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_CONFORMANCE
        Usac_Profile=(int8u)-1;
        DolbyVision_Profile=false;
        Warning_Error=false;
    #endif //MEDIAINFO_CONFORMANCE
    #if defined(MEDIAINFO_LIBCURL_YES)
        URLEncode=URLEncode_Guess;
        Ssh_IgnoreSecurity=false;
        Ssl_IgnoreSecurity=false;
    #endif //defined(MEDIAINFO_LIBCURL_YES)
    #if MEDIAINFO_FIXITY
        TryToFix=false;
    #endif //MEDIAINFO_FIXITY
    #if MEDIAINFO_FLAG1
        Flags1=0;
    #endif //MEDIAINFO_FLAGX
    #if MEDIAINFO_FLAGX
        FlagsX=0;
    #endif //MEDIAINFO_FLAGX

    }

    Language_Set(text_table());
}

//***************************************************************************
// Info
//***************************************************************************

static inline int _DigitValue(char ch, int Radix) //-1 if it is not a digit
{
    int ToReturn=-1;
    if (ch>='0' && ch<='9')
        ToReturn=ch-'0';
    else if (ch>='a' && ch<='f')
        ToReturn=ch-'a'+10;
    else if (ch>='A' && ch<='F')
        ToReturn=ch-'A'+10;
    return ToReturn<Radix?ToReturn:-1;
}

// UTF-8, an escaped value is a character (without Unicode, the strings being UTF-8, \x and octal values are bytes)
static std::string _DecodeEscapeC(const std::string& In, size_t Pos)
{
    std::string decoded;
    int32u High=0; //First part of a UTF-16 surrogate pair
    while (Pos<In.size())
    {
        if (In[Pos]!='\\' || Pos+1>=In.size())
        {
            decoded+=In[Pos++];
            High=0;
            continue;
        }

        const char Type=In[Pos+1];
        int Radix=0;
        size_t Digits_Pos=Pos+2, Digits_Max=0;
        switch (Type)
        {
            case 'a': decoded+='\a'; break;
            case 'b': decoded+='\b'; break;
            case 'f': decoded+='\f'; break;
            case 'n': decoded+='\n'; break;
            case 'r': decoded+='\r'; break;
            case 't': decoded+='\t'; break;
            case 'v': decoded+='\v'; break;
            case '\'':
            case '\"':
            case '\\':
            case '?': decoded+=Type; break;
            case 'x': Radix=16; Digits_Max=2; break;
            case 'u':
            case 'U': Radix=16; Digits_Max=4; break;
            default : Radix= 8; Digits_Max=3; Digits_Pos--;
        }
        if (!Radix)
        {
            Pos+=2;
            High=0;
            continue;
        }

        int32u Value=0;
        size_t Digits_End=Digits_Pos;
        for (; Digits_End<In.size() && Digits_End<Digits_Pos+Digits_Max; Digits_End++)
        {
            const int Digit=_DigitValue(In[Digits_End], Radix);
            if (Digit<0)
                break;
            Value=Value*Radix+Digit;
        }
        if (Digits_End==Digits_Pos)
        {
            decoded+=In[Pos++]; //Not an escape sequence
            High=0;
            continue;
        }
        Pos=Digits_End;

        if (sizeof(Char)==1 && Digits_Max!=4)
        {
            decoded+=(char)Value;
            High=0;
            continue;
        }
        if (High && Value>=0xDC00 && Value<0xE000)
        {
            decoded.resize(decoded.size()-3); //The first part, as it was a lone surrogate
            Value=0x10000+((High-0xD800)<<10)+(Value-0xDC00);
        }
        High=Value>=0xD800 && Value<0xDC00?Value:0;
        if (Value<0x80)
            decoded+=(char)Value;
        else if (Value<0x800)
        {
            decoded+=(char)(0xC0|(Value>>6));
            decoded+=(char)(0x80|(Value&0x3F));
        }
        else if (Value<0x10000)
        {
            decoded+=(char)(0xE0|(Value>>12));
            decoded+=(char)(0x80|((Value>>6)&0x3F));
            decoded+=(char)(0x80|(Value&0x3F));
        }
        else
        {
            decoded+=(char)(0xF0|(Value>>18));
            decoded+=(char)(0x80|((Value>>12)&0x3F));
            decoded+=(char)(0x80|((Value>>6)&0x3F));
            decoded+=(char)(0x80|(Value&0x3F));
        }
    }
    return decoded;
}

static std::string Text_Table_Join_NoQuotes(const text_table& Table, const char* LineSeparator, const char* Separator);

std::string MediaInfo_Config::Option (const char* Option, const std::string &Value_Raw)
{
    {
    CriticalSectionLocker CSL(CS);
    Text_Table_Set(SubFile_Config, Option, Value_Raw);
    }

    std::string Option_Lower(Option);
    size_t Egal_Pos=Option_Lower.find('=');
    if (Egal_Pos==string::npos)
        Egal_Pos=Option_Lower.size();
    transform(Option_Lower.begin(), Option_Lower.begin()+Egal_Pos, Option_Lower.begin(), ToLower_ASCII);

    //Parsing pointer to a file
    std::string Value; //With the bytes of the names of files which are not valid
    #if defined(MEDIAINFO_FILE_YES)
    if (Value_Raw.find("file://")==0)
    {
        //Open
        File F(Variant::To_Ztring(Value_Raw.substr(7)));

        //Read
        int64u Size=F.Size_Get();
        if (Size>=0xFFFFFFFF)
            Size=1024*1024;
        int8u* Buffer=new int8u[(size_t)Size+1];
        size_t Pos=F.Read(Buffer, (size_t)Size);
        F.Close();
        Buffer[Pos]='\0';
        Value=File__Analyze::Text_FromUTF8((const char*)Buffer, Pos); //Up to the first zero byte, empty if it is not valid
        delete[] Buffer; //Buffer=NULL;
    }
    else
    #endif //defined(MEDIAINFO_FILE_YES)
    if (Value_Raw.compare(0, 7, "cstr://")==0)
    {
        Value=_DecodeEscapeC(Value_Raw, 7);
    }
    else
        Value=Value_Raw;

    std::string Text(Value);
    Variant::UTF8_Surrogates_Replace(Text);

    if (Option_Lower.empty())
    {
        return std::string();
    }
    if (Option_Lower=="charset_config")
    {
        return std::string(); //Only used in DLL, no Library action
    }
    if (Option_Lower=="charset_output")
    {
        return std::string(); //Only used in DLL, no Library action
    }
    if (Option_Lower=="complete")
    {
        Complete_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="complete_get")
    {
        if (Complete_Get())
            return "1";
        else
            return std::string();
    }
    if (Option_Lower=="blockmethod")
    {
        if (Text.empty())
            BlockMethod_Set(0);
        else
            BlockMethod_Set(1);
        return std::string();
    }
    if (Option_Lower=="blockmethod_get")
    {
        if (BlockMethod_Get())
            return "1";
        else
            return std::string();
    }
    if (Option_Lower=="internet")
    {
        if (Text.empty())
            Internet_Set(0);
        else
            Internet_Set(1);
        return std::string();
    }
    if (Option_Lower=="internet_get")
    {
        if (Internet_Get())
            return "1";
        else
            return std::string();
    }
    if (Option_Lower=="demux")
    {
        std::string Value_Lower(Text);
        transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);

             if (Value_Lower=="all")
            Demux_Set(7);
        else if (Value_Lower=="frame")
            Demux_Set(1);
        else if (Value_Lower=="container")
            Demux_Set(2);
        else if (Value_Lower=="elementary")
            Demux_Set(4);
        else
            Demux_Set(0);
        return std::string();
    }
    if (Option_Lower=="demux_get")
    {
        switch (Demux_Get())
        {
            case 7 : return "All";
            case 1 : return "Frame";
            case 2 : return "Container";
            case 4 : return "Elementary";
            default: return std::string();
        }
    }
    if (Option_Lower=="multiplevalues")
    {
        if (Text.empty())
            MultipleValues_Set(0);
        else
            MultipleValues_Set(1);
        return std::string();
    }
    if (Option_Lower=="multiplevalues_get")
    {
        if (MultipleValues_Get())
            return "1";
        else
            return std::string();
    }
    if (Option_Lower=="parseonlyknownextensions")
    {
        #if MEDIAINFO_ADVANCED
            ParseOnlyKnownExtensions_Set(Text);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="parseonlyknownextensions_get")
    {
        #if MEDIAINFO_ADVANCED
            return ParseOnlyKnownExtensions_Get();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="parseonlyknownextensions_getlist")
    {
        #if MEDIAINFO_ADVANCED
            return ParseOnlyKnownExtensions_GetList_String();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="parseunknownextensions")
    {
        #if MEDIAINFO_ADVANCED
            if (Text=="0")
                ParseOnlyKnownExtensions_Set("1");
            else
                ParseOnlyKnownExtensions_Set(std::string());
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="parseunknownextensions_get")
    {
        #if MEDIAINFO_ADVANCED
            if (ParseOnlyKnownExtensions_Get().empty())
                return "1";
            else
                return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="showfiles_set")
    {
        ShowFiles_Set(Text_Table(Text));
        return std::string();
    }
    if (Option_Lower=="readbyhuman")
    {
        ReadByHuman_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="readbyhuman_get")
    {
        return ReadByHuman_Get()?"1":"0";
    }
    if (Option_Lower=="legacy")
    {
        Legacy_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="legacy_get")
    {
        return Legacy_Get()?"1":"0";
    }
    if (Option_Lower=="legacystreamdisplay")
    {
        LegacyStreamDisplay_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="legacystreamdisplay_get")
    {
        return LegacyStreamDisplay_Get()?"1":"0";
    }
    if (Option_Lower=="skipbinarydata")
    {
        SkipBinaryData_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="skipbinarydata_get")
    {
        return SkipBinaryData_Get()?"1":"0";
    }
    if (Option_Lower=="parsespeed")
    {
        ParseSpeed_Set(Variant(Text).To_float32());
        return std::string();
    }
    if (Option_Lower=="parsespeed_get")
    {
        return To_Text(ParseSpeed_Get(), 3);
    }
    if (Option_Lower=="verbosity")
    {
        Verbosity_Set(Variant(Text).To_float32());
        return std::string();
    }
    if (Option_Lower=="verbosity_get")
    {
        return To_Text(Verbosity_Get(), 3);
    }
    if (Option_Lower=="lineseparator")
    {
        LineSeparator_Set(Text);
        return std::string();
    }
    if (Option_Lower=="lineseparator_get")
    {
        return LineSeparator_Get();
    }
    if (Option_Lower=="version")
    {
        Version_Set(Text);
        return std::string();
    }
    if (Option_Lower=="version_get")
    {
        return Version_Get();
    }
    if (Option_Lower=="columnseparator")
    {
        ColumnSeparator_Set(Text);
        return std::string();
    }
    if (Option_Lower=="columnseparator_get")
    {
        return ColumnSeparator_Get();
    }
    if (Option_Lower=="tagseparator")
    {
        TagSeparator_Set(Text);
        return std::string();
    }
    if (Option_Lower=="tagseparator_get")
    {
        return TagSeparator_Get();
    }
    if (Option_Lower=="quote")
    {
        Quote_Set(Text);
        return std::string();
    }
    if (Option_Lower=="quote_get")
    {
        return Quote_Get();
    }
    if (Option_Lower=="decimalpoint")
    {
        DecimalPoint_Set(Text);
        return std::string();
    }
    if (Option_Lower=="decimalpoint_get")
    {
        return DecimalPoint_Get();
    }
    if (Option_Lower=="thousandspoint")
    {
        ThousandsPoint_Set(Text);
        return std::string();
    }
    if (Option_Lower=="thousandspoint_get")
    {
        return ThousandsPoint_Get();
    }
    if (Option_Lower=="carriagereturnreplace")
    {
        if (Text.find_first_of("\r\n")!=string::npos)
            return "\\r or \\n in CarriageReturnReplace is not supported";
        CarriageReturnReplace_Set(Text);
        return std::string();
    }
    if (Option_Lower=="carriagereturnreplace_get")
    {
        return CarriageReturnReplace_Get();
    }
    if (Option_Lower=="streammax")
    {
        StreamMax_Set(Text_Table(Text));
        return std::string();
    }
    if (Option_Lower=="streammax_get")
    {
        return StreamMax_Get();
    }
    if (Option_Lower=="language")
    {
        Language_Set(Text_Table(Text));
        return std::string();
    }
    if (Option_Lower=="language_format")
    {
        if (Text.empty()) return "1"; // Interface version, also usable with older DLLs.
        return Language_Format(Text_Table(Text));
    }
    if (Option_Lower=="language_get")
    {
        return Language_Get();
    }
    if (Option_Lower=="inform")
    {
        Inform_Set(Text_Table(Value)); //Also the bytes which are not valid
        return std::string();
    }
    if (Option_Lower=="output")
    {
        Inform_Set(Text_Table(Value)); //Also the bytes which are not valid
        return std::string();
    }
    if (Option_Lower=="inform_get")
    {
        return Inform_Get();
    }
    if (Option_Lower=="output_get")
    {
        return Inform_Get();
    }
    if (Option_Lower=="inform_replace")
    {
        Inform_Replace_Set(Text_Table(Value)); //Also the bytes which are not valid
        return std::string();
    }
    if (Option_Lower=="inform_replace_get")
    {
        return Inform_Get();
    }
    if (Option_Lower=="inform_version")
    {
        Inform_Version_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="inform_version_get")
    {
        return Inform_Version_Get()?"1":"0";
    }
    if (Option_Lower=="inform_timestamp")
    {
        Inform_Timestamp_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="inform_timestamp_get")
    {
        return Inform_Timestamp_Get()?"1":"0";
    }
    if (Option_Lower=="inform_halfwidth")
    {
        Inform_HalfWidth_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="inform_halfwidth_get")
    {
        return Inform_HalfWidth_Get()?"1":"0";
    }
    if (Option_Lower=="inform_hideenvironment")
    {
        Inform_HideEnvironment_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="inform_hideenvironment_get")
    {
        return Inform_HideEnvironment_Get()?"1":"0";
    }
    #if MEDIAINFO_ADVANCED
        if (Option_Lower=="cover_data")
        {
            return Cover_Data_Set(Text);
        }
        if (Option_Lower=="cover_data_get")
        {
            return Cover_Data_Get();
        }
        if (Option_Lower=="mesh_vertex_data")
        {
            return Flags_Enable_Mesh_Vertex_Data_Set(Text);
        }
        if (Option_Lower=="mesh_vertex_data_get")
        {
            return Flags_Enable_Mesh_Vertex_Data_Get()?"1":"0";
        }
    #endif //MEDIAINFO_ADVANCED
    #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
        if (Option_Lower=="enable_ffmpeg")
        {
            return Enable_FFmpeg_Set(Variant(Text).To_int8u()?true:false);
        }
        if (Option_Lower=="enable_ffmpeg_get")
        {
            return Enable_FFmpeg_Get()?"1":"0";
        }
    #endif //MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    #if MEDIAINFO_COMPRESS
        if (Option_Lower=="inform_compress")
        {
            return Inform_Compress_Set(Text);
        }
        if (Option_Lower=="inform_compress_get")
        {
            return Inform_Compress_Get();
        }
        if (Option_Lower=="input_compressed")
        {
            return Input_Compressed_Set(Text);
        }
        if (Option_Lower=="input_compressed_get")
        {
            return Input_Compressed_Get();
        }
    #endif //MEDIAINFO_COMPRESS
    if (Option_Lower=="details") //Legacy for trace_level
    {
        if (Text=="0")
            Trace_Level=0;
        return MediaInfo_Config::Option("Trace_Level", Value);
    }
    if (Option_Lower=="details_get") //Legacy for trace_level
    {
        return MediaInfo_Config::Option("Trace_Level_Get", Value);
    }
    if (Option_Lower=="detailslevel") //Legacy for trace_level
    {
        return MediaInfo_Config::Option("Trace_Level", Value);
    }
    if (Option_Lower=="detailslevel_get") //Legacy for trace_level
    {
        return MediaInfo_Config::Option("Trace_Level_Get", Value);
    }
    if (Option_Lower=="trace_level")
    {
        Trace_Level_Set(Text_Table(Text));
        if (Inform_Get()=="MAXML")
            Trace_Format_Set(Trace_Format_XML); // All must be XML
        if (Inform_Get()=="XML" || Inform_Get()=="MAXML")
        {
            Inform_Set(text_table());
            Trace_Format_Set(Trace_Format_XML); // TODO: better coherency in options
        }
        if (Inform_Get()=="MICRO_XML")
        {
            Inform_Set(text_table());
            Trace_Format_Set(Trace_Format_MICRO_XML);
        }
        return std::string();
    }
    if (Option_Lower=="trace_level_get")
    {
        return To_Text(Trace_Level_Get());
    }
    if (Option_Lower=="https")
    {
        Https_Set(Variant(Text).To_int64u()?true:false);
        return std::string();
    }
    if (Option_Lower=="no-https")
    {
        Https_Set(false);
        return std::string();
    }
    if (Option_Lower=="https_get")
    {
        return Https_Get()?"1":"0";
    }
    if (Option_Lower=="trace_timesection_onlyfirstoccurrence")
    {
        Trace_TimeSection_OnlyFirstOccurrence_Set(Variant(Text).To_int64u()?true:false);
        return std::string();
    }
    if (Option_Lower=="trace_timesection_onlyfirstoccurrence_get")
    {
        return Trace_TimeSection_OnlyFirstOccurrence_Get()?"1":"0";
    }
    if (Option_Lower=="detailsformat") //Legacy for trace_format
    {
        return MediaInfo_Config::Option("Trace_Format", Value);
    }
    if (Option_Lower=="detailsformat_get") //Legacy for trace_format
    {
        return MediaInfo_Config::Option("Trace_Format_Get", Value);
    }
    if (Option_Lower=="trace_format")
    {
        std::string NewValue_Lower(Text);
        transform(NewValue_Lower.begin(), NewValue_Lower.end(), NewValue_Lower.begin(), ToLower_ASCII);

        if (NewValue_Lower=="csv")
            Trace_Format_Set(Trace_Format_CSV);
        else if (NewValue_Lower=="xml" || NewValue_Lower=="maxml")
            Trace_Format_Set(Trace_Format_XML);
        else if (NewValue_Lower=="micro_xml")
            Trace_Format_Set(Trace_Format_MICRO_XML);
        else
            Trace_Format_Set(Trace_Format_Tree);
        return std::string();
    }
    if (Option_Lower=="trace_format_get")
    {
        switch (Trace_Format_Get())
        {
            case Trace_Format_CSV : return "CSV";
            case Trace_Format_XML : return "XML";
            case Trace_Format_MICRO_XML : return "MICRO_XML";
            default : return "Tree";
        }
    }
    if (Option_Lower=="detailsmodificator")
    {
        Trace_Modificator_Set(Text_Split_Quotes(Text, ";"));
        return std::string();
    }
    if (Option_Lower=="detailsmodificator_get")
    {
        return Trace_Modificator_Get(Text);
    }
    if (Option_Lower=="hideparameter")
    {
        return HideShowParameter(Text, 'N');
    }
    if (Option_Lower=="showparameter")
    {
        return HideShowParameter(Text, 'Y');
    }
    if (Option_Lower=="info_parameters")
    {
        text_table ToReturn=Info_Parameters_Get();

        //Adapt first column
        for (auto& Line : ToReturn)
        {
            if (Line.size()<2)
                Line.resize(2);
            if (!Line[1].empty())
            {
                Line[0].resize(25, ' ');
                Line[0]+=" :";
            }
        }

        return Text_Table_Join_NoQuotes(ToReturn, LineSeparator_Get().c_str(), " ");
    }
    if (Option_Lower=="info_outputformats")
    {
        return Info_OutputFormats_Get(BasicFormat_Text);
    }
    if (Option_Lower=="info_outputformats_csv")
    {
        return Info_OutputFormats_Get(BasicFormat_CSV);
    }
    if (Option_Lower=="info_outputformats_json")
    {
        return Info_OutputFormats_Get(BasicFormat_JSON);
    }
    if (Option_Lower=="info_parameters_csv")
    {
        return Text_Table_Join(Info_Parameters_Get(Text=="Complete"));
    }
    if (Option_Lower=="info_codecs")
    {
        return Info_Codecs_Get();
    }
    if (Option_Lower=="info_version")
    {
        return Info_Version_Get();
    }
    if (Option_Lower=="info_url")
    {
        return Info_Url_Get();
    }
    if (Option_Lower=="formatdetection_maximumoffset")
    {
        FormatDetection_MaximumOffset_Set(Text=="-1"?(int64u)-1:Variant(Text).To_int64u());
        return std::string();
    }
    if (Option_Lower=="formatdetection_maximumoffset_get")
    {
        return FormatDetection_MaximumOffset_Get()==(int64u)-1?std::string("-1"):To_Text(FormatDetection_MaximumOffset_Get());
    }
    if (Option_Lower=="variablegopdetection_occurences")
    {
        #if MEDIAINFO_ADVANCED
            VariableGopDetection_Occurences_Set(Variant(Text).To_int64u());
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="variablegopdetection_occurences_get")
    {
        #if MEDIAINFO_ADVANCED
            return To_Text(VariableGopDetection_Occurences_Get());
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="variablegopdetection_giveup")
    {
        #if MEDIAINFO_ADVANCED
            VariableGopDetection_GiveUp_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="variablegopdetection_giveup_get")
    {
        #if MEDIAINFO_ADVANCED
            return VariableGopDetection_GiveUp_Get()?"1":"0";
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="initdatanotrepeated_occurences")
    {
        #if MEDIAINFO_ADVANCED
            InitDataNotRepeated_Occurences_Set(Variant(Text).To_int64u());
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="initdatanotrepeated_occurences_get")
    {
        #if MEDIAINFO_ADVANCED
            return To_Text(InitDataNotRepeated_Occurences_Get());
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="initdatanotrepeated_giveup")
    {
        #if MEDIAINFO_ADVANCED
            InitDataNotRepeated_GiveUp_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="initdatanotrepeated_giveup_get")
    {
        #if MEDIAINFO_ADVANCED
            return InitDataNotRepeated_GiveUp_Get()?"1":"0";
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="timeout")
    {
        #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            TimeOut_Set(Text.empty()?((int64u)-1):Variant(Text).To_int64u());
            return std::string();
        #else // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    }
    if (Option_Lower=="timeout_get")
    {
        #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return To_Text(TimeOut_Get());
        #else // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    }
    if (Option_Lower=="acceptsignals")
    {
        #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            AcceptSignals_Set(!(Text=="0" || Text.empty()));
            return std::string();
        #else // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    }
    if (Option_Lower=="acceptsignals_get")
    {
        #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return AcceptSignals_Get()?"1":"0";
        #else // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
    }
    if (Option_Lower=="mpegts_maximumoffset")
    {
        MpegTs_MaximumOffset_Set(Text=="-1"?(int64u)-1:Variant(Text).To_int64u());
        return std::string();
    }
    if (Option_Lower=="mpegts_maximumoffset_get")
    {
        return MpegTs_MaximumOffset_Get()==(int64u)-1?std::string("-1"):To_Text(MpegTs_MaximumOffset_Get());
    }
    if (Option_Lower=="mpegts_vbrdetection_delta")
    {
        #if MEDIAINFO_ADVANCED
            MpegTs_VbrDetection_Delta_Set(Variant(Text).To_float64());
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_vbrdetection_delta_get")
    {
        #if MEDIAINFO_ADVANCED
            return To_Text(MpegTs_VbrDetection_Delta_Get(), 9);
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_vbrdetection_occurences")
    {
        #if MEDIAINFO_ADVANCED
            MpegTs_VbrDetection_Occurences_Set(Variant(Text).To_int64u());
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_vbrdetection_occurences_get")
    {
        #if MEDIAINFO_ADVANCED
            return To_Text(MpegTs_VbrDetection_Occurences_Get());
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_vbrdetection_giveup")
    {
        #if MEDIAINFO_ADVANCED
            MpegTs_VbrDetection_GiveUp_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_vbrdetection_giveup_get")
    {
        #if MEDIAINFO_ADVANCED
            return MpegTs_VbrDetection_GiveUp_Get()?"1":"0";
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="mpegts_maximumscanduration")
    {
        MpegTs_MaximumScanDuration_Set(Text=="-1"?(int64u)-1:float64_int64s(Variant(Text).To_float64()*1000000000));
        return std::string();
    }
    if (Option_Lower=="mpegts_maximumscanduration_get")
    {
        return MpegTs_MaximumScanDuration_Get()==(int64u)-1?std::string("-1"):To_Text(((float64)(int64s)MpegTs_MaximumScanDuration_Get())/1000000000, 9); //In seconds, as the option
    }
    if (Option_Lower=="mpegts_forcestreamdisplay")
    {
        MpegTs_ForceStreamDisplay_Set(Variant(Text).To_int8u()?true:false);
        return std::string();
    }
    if (Option_Lower=="mpegts_forcestreamdisplay_get")
    {
        return MpegTs_ForceStreamDisplay_Get()?"1":"0";
    }
    if (Option_Lower == "mpegts_forcetextstreamdisplay")
    {
        MpegTs_ForceTextStreamDisplay_Set(Variant(Text).To_int8u() ? true : false);
        return std::string();
    }
    if (Option_Lower == "mpegts_forcetextstreamdisplay_get")
    {
        return MpegTs_ForceTextStreamDisplay_Get() ? "1" : "0";
    }
    if (Option_Lower=="maxml_streamkinds")
    {
        #if MEDIAINFO_ADVANCED
            return MAXML_StreamKinds_Get();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="maxml_fields")
    {
        #if MEDIAINFO_ADVANCED
            return MAXML_Fields_Get(Text);
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="custommapping")
    {
        CustomMapping_Set(Text);
        return std::string();
    }
    if (Option_Lower=="conformance_limit")
    {
        #if MEDIAINFO_CONFORMANCE
            Conformance_Limit_Set(Text);
            return std::string();
        #else // MEDIAINFO_CONFORMANCE
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="conformance_output")
    {
        #if MEDIAINFO_CONFORMANCE
            return Conformance_Output_Set(Text);
        #else // MEDIAINFO_CONFORMANCE
            return "conformance features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="conformance_ebuqccards")
    {
        #if defined(MEDIAINFO_EBUQC_YES)
            Conformance_EbuQcCards_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else // defined(MEDIAINFO_EBUQC_YES)
            return "EBU QC features are disabled due to compilation options";
        #endif // defined(MEDIAINFO_EBUQC_YES)
    }
    if (Option_Lower=="conformance_ebuqccards_get")
    {
        #if defined(MEDIAINFO_EBUQC_YES)
            return Conformance_EbuQcCards_Get()?"1":"0";
        #else // defined(MEDIAINFO_EBUQC_YES)
            return "EBU QC features are disabled due to compilation options";
        #endif // defined(MEDIAINFO_EBUQC_YES)
    }
    if (Option_Lower=="info_conformance")
    {
        #if MEDIAINFO_CONFORMANCE
            return Variant(conformance::Catalog_Get()).To_UTF8();
        #else // MEDIAINFO_CONFORMANCE
            return "conformance features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="collection_trigger")
    {
        #if MEDIAINFO_ADVANCED
            Collection_Trigger_Set(Text);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="collection_display")
    {
        #if MEDIAINFO_ADVANCED
            std::string Value_Lower(Text);
            transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);
            return Collection_Display_Set(Value_Lower);
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="format_profile_split")
    {
        #if MEDIAINFO_ADVANCED
            Format_Profile_Split_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="format_profile_split_get")
    {
        #if MEDIAINFO_ADVANCED
            return Format_Profile_Split_Get()?"1":"0";;
        #else // MEDIAINFO_ADVANCED
            return "advanced features are disabled due to compilation options";
        #endif // MEDIAINFO_ADVANCED
    }
    if (Option_Lower=="graph_adm_showtrackuids")
    {
        #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            Graph_Adm_ShowTrackUIDs_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return "Feature disabled due to compilation options";
        #endif // defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    }
    if (Option_Lower == "graph_adm_showtrackuids_get")
    {
        #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return Graph_Adm_ShowTrackUIDs_Get()?"1":"0";
        #else //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return "Feature disabled due to compilation options";
        #endif // defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    }
    if (Option_Lower=="graph_adm_showchannelformats")
    {
        #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            Graph_Adm_ShowChannelFormats_Set(Variant(Text).To_int8u()?true:false);
            return std::string();
        #else //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return "Feature disabled due to compilation options";
        #endif // defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    }
    if (Option_Lower == "graph_adm_showchannelformats_get")
    {
        #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return Graph_Adm_ShowChannelFormats_Get()?"1":"0";
        #else //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
            return "Feature disabled due to compilation options";
        #endif // defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
    }
    if (Option_Lower=="acquisitiondataoutputmode")
    {
        #if defined(MEDIAINFO_EBUCORE_YES)
            const std::string Mode=Text_LowerCase(Text);
            if (     Mode=="default")
                AcquisitionDataOutputMode_Set(Export_EbuCore::AcquisitionDataOutputMode_Default);
            else if (Mode=="parametersegment")
                AcquisitionDataOutputMode_Set(Export_EbuCore::AcquisitionDataOutputMode_parameterSegment);
            else if (Mode=="segmentparameter")
                AcquisitionDataOutputMode_Set(Export_EbuCore::AcquisitionDataOutputMode_segmentParameter);
            else
                return "Invalid value";
            return std::string();
        #else // MEDIAINFO_EBUCORE_YES
            return "EBUCore features are disabled due to compilation options";
        #endif // MEDIAINFO_EBUCORE_YES
    }
    if (Option_Lower=="externalmetadata")
    {
        #if defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES)
            ExternalMetadata_Set(Text);
            return std::string();
        #else // MEDIAINFO_EBUCORE_YES || defined(MEDIAINFO_NISO_YES)
            return "Feature disabled due to compilation options";
        #endif // MEDIAINFO_EBUCORE_YES || defined(MEDIAINFO_NISO_YES)
    }
    if (Option_Lower=="externalmetadataconfig")
    {
        #if defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES)
            ExternalMetaDataConfig_Set(Text);
            return std::string();
        #else // MEDIAINFO_EBUCORE_YES || defined(MEDIAINFO_NISO_YES)
            return "Features disabled due to compilation options";
        #endif // MEDIAINFO_EBUCORE_YES || defined(MEDIAINFO_NISO_YES)
    }
    if (Option_Lower=="event_callbackfunction")
    {
        #if MEDIAINFO_EVENTS
            return Event_CallBackFunction_Set(Text);
        #else //MEDIAINFO_EVENTS
            return "Event manager is disabled due to compilation options";
        #endif //MEDIAINFO_EVENTS
    }
    if (Option_Lower=="urlencode")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            std::string Value_Lower(Text);
            transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);

                 if (Value_Lower=="guess")
                URLEncode_Set(URLEncode_Guess);
            else
                URLEncode_Set(Variant(Text).To_int8u()?URLEncode_Yes:URLEncode_No);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssh_knownhostsfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssh_KnownHostsFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }

    if (Option_Lower=="info_graph_svg_plugin_state")
    {
        #if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_GRAPHVIZ_YES)
            return GraphSvgPluginState()?"1":"0";
        #else // defined(MEDIAINFO_GRAPHVIZ_YES)
            return "Graphviz support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_GRAPHVIZ_YES)
    }

    if (Option_Lower=="profile"
     || Option_Lower=="admprofile" //Previous names of the option
     || Option_Lower=="mp4profile"
     || Option_Lower=="mxfprofile"
     || Option_Lower=="usacprofile")
    {
        #if MEDIAINFO_CONFORMANCE
            return Variant(Profile(Text)).To_UTF8();
        #else // MEDIAINFO_CONFORMANCE
            return "conformance features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="profiles"
     || Option_Lower=="profile_list" //Previous names of the option
     || Option_Lower=="admprofile_list"
     || Option_Lower=="mp4profile_list"
     || Option_Lower=="mxfprofile_list"
     || Option_Lower=="usacprofile_list")
    {
        #if MEDIAINFO_CONFORMANCE
            return Variant(Profile_List()).To_UTF8();
        #else // MEDIAINFO_CONFORMANCE
            return "conformance features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="warning")
    {
        #if MEDIAINFO_CONFORMANCE
            std::string Value_Lower(Text);
            transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);
            WarningError(Value_Lower=="error");
            return std::string();
        #else // MEDIAINFO_CONFORMANCE
            return "conformance features are disabled due to compilation options";
        #endif // MEDIAINFO_CONFORMANCE
    }
    if (Option_Lower=="info_canhandleurls")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            return CanHandleUrls()?"1":"0";
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssh_publickeyfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssh_PublicKeyFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssh_privatekeyfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssh_PrivateKeyFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssh_ignoresecurity")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssh_IgnoreSecurity_Set(Text.empty() || Variant(Text).To_float32());
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_certificatefilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_CertificateFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_certificateformat")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_CertificateFormat_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_privatekeyfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_PrivateKeyFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_privatekeyformat")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_PrivateKeyFormat_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_certificateauthorityfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_CertificateAuthorityFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_certificateauthoritypath")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_CertificateAuthorityPath_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_certificaterevocationlistfilename")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_CertificateRevocationListFileName_Set(Value);
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="ssl_ignoresecurity")
    {
        #if defined(MEDIAINFO_LIBCURL_YES)
            Ssl_IgnoreSecurity_Set(Text.empty() || Variant(Text).To_float32());
            return std::string();
        #else // defined(MEDIAINFO_LIBCURL_YES)
            return "Libcurl support is disabled due to compilation options";
        #endif // defined(MEDIAINFO_LIBCURL_YES)
    }
    if (Option_Lower=="trytofix")
    {
        #if MEDIAINFO_FIXITY
            TryToFix_Set(!(Text=="0" || Text.empty()));
            return std::string();
        #else //MEDIAINFO_FIXITY
            return "Fixity support is disabled due to compilation options";
        #endif //MEDIAINFO_FIXITY
    }
    return "Option not known";
}

//---------------------------------------------------------------------------
String MediaInfo_Config::Option (const String &Option_, const String &Value)
{
    return Variant::To_String(Option(Variant::From_String(Option_).c_str(), Variant::From_String(Value)));
}

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
void MediaInfo_Config::Complete_Set (size_t NewValue)
{
    CriticalSectionLocker CSL(CS);
    Complete=NewValue;
}

size_t MediaInfo_Config::Complete_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Complete;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::BlockMethod_Set (size_t NewValue)
{
    CriticalSectionLocker CSL(CS);
    BlockMethod=NewValue;
}

size_t MediaInfo_Config::BlockMethod_Get ()
{
    CriticalSectionLocker CSL(CS);
    return BlockMethod;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Internet_Set (size_t NewValue)
{
    CriticalSectionLocker CSL(CS);
    Internet=NewValue;
}

size_t MediaInfo_Config::Internet_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Internet;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::MultipleValues_Set (size_t NewValue)
{
    CriticalSectionLocker CSL(CS);
    MultipleValues=NewValue;
}

size_t MediaInfo_Config::MultipleValues_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MultipleValues;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED
void MediaInfo_Config::ParseOnlyKnownExtensions_Set(const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    ParseOnlyKnownExtensions=NewValue;
}

std::string MediaInfo_Config::ParseOnlyKnownExtensions_Get()
{
    CriticalSectionLocker CSL(CS);
    return ParseOnlyKnownExtensions;
}

bool MediaInfo_Config::ParseOnlyKnownExtensions_IsSet()
{
    CriticalSectionLocker CSL(CS);
    return !ParseOnlyKnownExtensions.empty();
}

std::set<std::string> MediaInfo_Config::ParseOnlyKnownExtensions_GetList_Set()
{
    // Example: "+M,-dat" add all extensions for Containers (M) except "dat"

    if (!ParseOnlyKnownExtensions_IsSet())
        return std::set<std::string>();

    std::string Value=ParseOnlyKnownExtensions_Get();
    std::string StreamKinds;
    bool DefaultList;
    std::set<std::string> List;
    std::set<std::string> Excluded;

    // Know extensions
    if (Value.empty() || (Value[0]=='1' && (Value.size()==1 || Value[1]==',' || Value[1]==';')))
    {
        DefaultList=true;
        if (Value.size()>=2)
            Value.erase(0, 2);
        else
            Value.clear();
    }
    else
        DefaultList=false;

    //With custom list
    if (!Value.empty())
    {
        text_list ValidExtensions;
        size_t SeparatorPos=Value.find_first_of(",;");
        if (SeparatorPos==string::npos)
            List.insert(Value);
        else
        {
            ValidExtensions=Text_Split_Quotes(Value, std::string(1, Value[SeparatorPos]).c_str());
        }
        for (size_t i = 0; i<ValidExtensions.size(); i++)
        {
            if (!ValidExtensions[i].empty())
            {
                switch (ValidExtensions[i][0])
                {
                    case '+':
                                    StreamKinds+=ValidExtensions[i].substr(1);
                                    DefaultList=true;
                                    continue;
                    case '-':
                                    Excluded.insert(ValidExtensions[i].substr(1));
                                    DefaultList=true;
                                    continue;
                    default:;
                }
            }
            List.insert(ValidExtensions[i]);
        }
    }

    //Default list
    if (DefaultList)
    {
        const InfoTable &FormatList=MediaInfoLib::Config.Format_Get();
        for (size_t Format=0; Format<FormatList.size(); Format++)
        {
            const char* Extensions_Begin;
            const char* Extensions_End;
            if (FormatList.Field(Format, InfoFormat_Extensions, Extensions_Begin, Extensions_End))
            {
                if (!StreamKinds.empty() && FormatList.Text(Format, InfoFormat_KindofFormat).find_first_of(StreamKinds)==string::npos)
                    continue;

                for (const auto& Extension : Text_Split_Quotes(std::string(Extensions_Begin, Extensions_End), " "))
                    if (Excluded.find(Extension)==Excluded.end())
                        List.insert(Extension);
            }
        }
    }

    return List;
}

std::string MediaInfo_Config::ParseOnlyKnownExtensions_GetList_String()
{
    std::string List;
    for (const auto& Extension : ParseOnlyKnownExtensions_GetList_Set())
    {
        List+=Extension;
        List+=',';
    }
    if (!List.empty())
        List.resize(List.size()-1);

    return List;
}
#endif //MEDIAINFO_ADVANCED

//---------------------------------------------------------------------------
void MediaInfo_Config::ShowFiles_Set (const text_table &NewShowFiles)
{
    CriticalSectionLocker CSL(CS);
    for  (size_t Pos=0; Pos<NewShowFiles.size(); Pos++)
    {
        const std::string Object=Text_Table_Get(NewShowFiles, Pos, 0);
             if (Object=="Nothing")
            ShowFiles_Nothing=Text_Table_Get(NewShowFiles, Pos, 1).empty()?1:0;
        else if (Object=="VideoAudio")
            ShowFiles_VideoAudio=Text_Table_Get(NewShowFiles, Pos, 1).empty()?1:0;
        else if (Object=="VideoOnly")
            ShowFiles_VideoOnly=Text_Table_Get(NewShowFiles, Pos, 1).empty()?1:0;
        else if (Object=="AudioOnly")
            ShowFiles_AudioOnly=Text_Table_Get(NewShowFiles, Pos, 1).empty()?1:0;
        else if (Object=="TextOnly")
            ShowFiles_TextOnly=Text_Table_Get(NewShowFiles, Pos, 1).empty()?1:0;
    }
}

size_t MediaInfo_Config::ShowFiles_Nothing_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ShowFiles_Nothing;
}

size_t MediaInfo_Config::ShowFiles_VideoAudio_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ShowFiles_VideoAudio;
}

size_t MediaInfo_Config::ShowFiles_VideoOnly_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ShowFiles_VideoOnly;
}

size_t MediaInfo_Config::ShowFiles_AudioOnly_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ShowFiles_AudioOnly;
}

size_t MediaInfo_Config::ShowFiles_TextOnly_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ShowFiles_TextOnly;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::ParseSpeed_Set (float32 NewValue)
{
    CriticalSectionLocker CSL(CS);
    ParseSpeed=NewValue;
}

float32 MediaInfo_Config::ParseSpeed_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ParseSpeed;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Verbosity_Set (float32 NewValue)
{
    CriticalSectionLocker CSL(CS);
    Verbosity=NewValue;
}

float32 MediaInfo_Config::Verbosity_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Verbosity;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::ReadByHuman_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    ReadByHuman=NewValue;
}

bool MediaInfo_Config::ReadByHuman_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ReadByHuman;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Legacy_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Legacy=NewValue;
}

bool MediaInfo_Config::Legacy_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Legacy;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::LegacyStreamDisplay_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    LegacyStreamDisplay=NewValue;
}

bool MediaInfo_Config::LegacyStreamDisplay_Get ()
{
    CriticalSectionLocker CSL(CS);
    return LegacyStreamDisplay;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::SkipBinaryData_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    SkipBinaryData=NewValue;
}

bool MediaInfo_Config::SkipBinaryData_Get ()
{
    CriticalSectionLocker CSL(CS);
    return SkipBinaryData;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Trace_Level_Set (const text_table &NewTrace_Level)
{
    CriticalSectionLocker CSL(CS);

    //Global
    if (NewTrace_Level.size()==1 && NewTrace_Level[0].size()==1)
    {
        Trace_Level=Variant(NewTrace_Level[0][0]).To_float32();
        if (Trace_Layers.to_ulong()==0) //if not set to a specific layer
            Trace_Layers.set();
        return;
    }

    //Per item
    else
    {
        Trace_Layers.reset();
        for (size_t Pos=0; Pos<NewTrace_Level.size(); Pos++)
        {
            if (NewTrace_Level[Pos].size()==2)
            {
                if (NewTrace_Level[Pos][0]=="Container1")
                    Trace_Layers.set(0, Variant(NewTrace_Level[Pos][1]).To_int64u()?true:false);
            }
        }
    }
}

float32 MediaInfo_Config::Trace_Level_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Trace_Level;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Compat_Set (int64u NewValue)
{
    CriticalSectionLocker CSL(CS);
    Compat=NewValue;
}

int64u MediaInfo_Config::Compat_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Compat;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Https_Set(bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Https=NewValue;
}

bool MediaInfo_Config::Https_Get()
{
    CriticalSectionLocker CSL(CS);
    return Https;
}

//---------------------------------------------------------------------------
std::bitset<32> MediaInfo_Config::Trace_Layers_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Trace_Layers;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Trace_TimeSection_OnlyFirstOccurrence_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    Trace_TimeSection_OnlyFirstOccurrence=Value;
}

bool MediaInfo_Config::Trace_TimeSection_OnlyFirstOccurrence_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Trace_TimeSection_OnlyFirstOccurrence;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Trace_Format_Set (trace_Format NewValue)
{
    CriticalSectionLocker CSL(CS);
    Trace_Format=NewValue;
}

MediaInfo_Config::trace_Format MediaInfo_Config::Trace_Format_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Trace_Format;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Trace_Modificator_Set (const text_list &NewValue)
{
    text_list List(NewValue);
    if (List.size()!=2)
        return;
    transform(List[0].begin(), List[0].end(), List[0].begin(), ToLower_ASCII);

    CriticalSectionLocker CSL(CS);
    Trace_Modificators[List[0]]=List[1]=="1";
}

std::string MediaInfo_Config::Trace_Modificator_Get (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    std::map<std::string, bool>::iterator ToReturn=Trace_Modificators.find(Value);
    if (ToReturn!=Trace_Modificators.end())
        return ToReturn->second?"1":"0";
    else
        return std::string();
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Demux_Set (int8u NewValue)
{
    CriticalSectionLocker CSL(CS);
    Demux=NewValue;
}

int8u MediaInfo_Config::Demux_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Demux;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::LineSeparator_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    LineSeparator=NewValue;
}

std::string MediaInfo_Config::LineSeparator_Get ()
{
    CriticalSectionLocker CSL(CS);
    return LineSeparator;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Version_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    const text_table Values=Text_Table(NewValue);
    Version=Values.empty()?std::string():Text_Join(Values[0], ";"); //Only the 1st value
}

std::string MediaInfo_Config::Version_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Version;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::ColumnSeparator_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    ColumnSeparator=NewValue;
}

std::string MediaInfo_Config::ColumnSeparator_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ColumnSeparator;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::TagSeparator_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    TagSeparator=NewValue;
}

std::string MediaInfo_Config::TagSeparator_Get ()
{
    CriticalSectionLocker CSL(CS);
    return TagSeparator;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Quote_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    Quote=NewValue;
}

std::string MediaInfo_Config::Quote_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Quote;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::DecimalPoint_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    DecimalPoint=NewValue;
}

std::string MediaInfo_Config::DecimalPoint_Get ()
{
    CriticalSectionLocker CSL(CS);
    return DecimalPoint;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::ThousandsPoint_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    ThousandsPoint=NewValue;
}

std::string MediaInfo_Config::ThousandsPoint_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ThousandsPoint;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::CarriageReturnReplace_Set (const std::string &NewValue)
{
    CriticalSectionLocker CSL(CS);
    CarriageReturnReplace=NewValue;
}

std::string MediaInfo_Config::CarriageReturnReplace_Get ()
{
    CriticalSectionLocker CSL(CS);
    return CarriageReturnReplace;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::StreamMax_Set (const text_table &)
{
    CriticalSectionLocker CSL(CS);
    //TODO : implementation
}

std::string MediaInfo_Config::StreamMax_Get ()
{
    CriticalSectionLocker CSL(CS);
    //TODO : implementation
    return std::string();
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Language_Set (const text_table &NewValue)
{
    CriticalSectionLocker CSL(CS);

    Language_Count_Selected.clear();
    for (size_t Pos=0; Pos<NewValue.size(); ++Pos)
        if (NewValue[Pos].size()>=2 && !NewValue[Pos][1].empty())
            Language_Count_Selected.Set(NewValue[Pos][0], NewValue[Pos][1]);
    // An empty thousands separator is intentional, unlike an empty translation.
    for (size_t Pos=0; Pos<NewValue.size(); ++Pos)
        if (!NewValue[Pos].empty() && NewValue[Pos][0]=="  Config_Text_ThousandsSeparator")
            Language_Count_Selected.Set(NewValue[Pos][0], NewValue[Pos].size()>1?NewValue[Pos][1]:std::string());
    Language_Count_SelectedRules.Load(Language_Count_Selected);
    if (Language_Default.empty())
    {
        MediaInfo_Config_DefaultLanguage(Language_Default);
        Language_Count_Default.Default_Set(&Language_Default);
        Language_Count_DefaultRules.Load(Language_Count_Default);
    }

    //Which language to choose?
    //-Raw
         if (NewValue.size()==1 && NewValue[0].size()==1 && NewValue[0][0]=="raw")
    {
        Language_Raw=true;
        Language.clear();
        //Exceptions
        Language.Set("  Config_Text_ColumnSize", "32");
        Language.Set("  Config_Text_Separator", " : ");
        Language.Set("  Config_Text_NumberTag", " #");
        Language.Set("  Config_Text_FloatSeparator", ".");
        Language.Set("  Config_Text_ThousandsSeparator", std::string());
    }
    //-Add custom language to English language
    else
    {
        Language_Raw=false;
        //Fill base words (with English translation)
        Language.clear();
        Language.Default_Set(&Language_Default);
        //Add custom language to English language
        for (size_t Pos=0; Pos<NewValue.size(); Pos++)
            if (NewValue[Pos].size()>=2)
                Language.Set(NewValue[Pos][0], NewValue[Pos][1]);
            else if (NewValue[Pos].size()==1 && NewValue[0].size()==1 && NewValue[0][0]=="  Config_Text_ThousandsSeparator") // Only the thousands separator is authorized to be empty, else empty content means keeping default value
                Language.Set(NewValue[Pos][0], std::string());
    }

    //Fill Info
    for (size_t StreamKind=0; StreamKind<Stream_Max; StreamKind++)
        if (!Info[StreamKind].empty())
            Language_Set((stream_t)StreamKind);
}

//***************************************************************************
// Tables
//***************************************************************************

const size_t InfoTable::Unknown;
const int16u InfoTable::Index_Empty;

//---------------------------------------------------------------------------
void InfoTable::Load(const char* Text, size_t Text_Size)
{
    clear();

    const char* Text_End=Text+Text_Size;
    Lines.reserve(Text_Size/32);
    while (Text<Text_End)
    {
        line Line;
        Line.Begin=Text;
        Line.End=(const char*)memchr(Text, '\n', Text_End-Text);
        if (!Line.End)
            Line.End=Text_End;
        Line.Key_End=(const char*)memchr(Text, ';', Line.End-Text);
        if (Line.Key_End && Lines.size()<Index_Empty) //Lines without separator are ignored
            Lines.push_back(Line);
        Text=Line.End+1;
    }
    Index_Fill();
}

//---------------------------------------------------------------------------
void InfoTable::Sort()
{
    std::stable_sort(Lines.begin(), Lines.end(), [](const line& A, const line& B) {
        const size_t A_Size=A.Key_End-A.Begin, B_Size=B.Key_End-B.Begin;
        const int Compare=memcmp(A.Begin, B.Begin, std::min(A_Size, B_Size));
        return Compare?Compare<0:A_Size<B_Size;
    });
    Index_Fill();
}

//---------------------------------------------------------------------------
bool InfoTable::Key_IsBefore(size_t Line1, size_t Line2) const
{
    const std::string Key1(Lines[Line1].Begin, Lines[Line1].Key_End), Key2(Lines[Line2].Begin, Lines[Line2].Key_End);
    return Key1<Key2;
}

//---------------------------------------------------------------------------
size_t InfoTable::Index_Find(const char* Key, size_t Key_Size) const
{
    int32u Hash=0x811C9DC5; //FNV-1a
    for (size_t i=0; i<Key_Size; i++)
        Hash=(Hash^(int8u)Key[i])*0x01000193;
    for (size_t Pos=Hash&(Index.size()-1);; Pos=(Pos+1)&(Index.size()-1))
    {
        if (Index[Pos]==Index_Empty)
            return Pos;
        const line& Line=Lines[Index[Pos]];
        if ((size_t)(Line.Key_End-Line.Begin)==Key_Size && !memcmp(Line.Begin, Key, Key_Size))
            return Pos;
    }
}

//---------------------------------------------------------------------------
void InfoTable::Index_Fill()
{
    //Size is a power of 2 and at least half of the table is empty
    size_t Size=1;
    while (Size<Lines.size()*2)
        Size*=2;
    Index.assign(Size, Index_Empty);
    for (size_t Line=0; Line<Lines.size(); Line++)
    {
        int16u& Item=Index[Index_Find(Lines[Line].Begin, Lines[Line].Key_End-Lines[Line].Begin)];
        if (Item==Index_Empty) //First one is kept
            Item=(int16u)Line;
    }
}

//---------------------------------------------------------------------------
size_t InfoTable::Find(const char* Key, size_t Key_Size) const
{
    if (Lines.empty())
        return Unknown;
    const size_t Pos=Index_Find(Key, Key_Size);
    return Index[Pos]==Index_Empty?Unknown:Index[Pos];
}

//---------------------------------------------------------------------------
size_t InfoTable::Find_Next(size_t Line) const
{
    const char* Key=Lines[Line].Begin;
    const size_t Key_Size=Lines[Line].Key_End-Key;
    for (Line++; Line<Lines.size(); Line++)
        if ((size_t)(Lines[Line].Key_End-Lines[Line].Begin)==Key_Size && !memcmp(Lines[Line].Begin, Key, Key_Size))
            return Line;
    return Unknown;
}

//---------------------------------------------------------------------------
bool InfoTable::Field(size_t Line, size_t Pos, const char*& Begin, const char*& End) const
{
    const line& Item=Lines[Line];
    Begin=Item.Begin;
    End=Item.Key_End;
    for (; Pos; Pos--)
    {
        if (End==Item.End)
            return false;
        Begin=End+1;
        End=(const char*)memchr(Begin, ';', Item.End-Begin);
        if (!End)
            End=Item.End;
    }
    return true;
}

//---------------------------------------------------------------------------
std::string InfoTable::Get(const std::string& Key, size_t Pos) const
{
    const size_t Line=Find(Key);
    return Line==Unknown?std::string():Text(Line, Pos);
}

//---------------------------------------------------------------------------
std::string InfoTable::Get(const std::string& Key, size_t Pos, const std::string& WithValue, size_t WithValue_Pos) const
{
    for (size_t Line=Find(Key); Line!=Unknown; Line=Find_Next(Line))
        if (Text(Line, WithValue_Pos)==WithValue)
            return Text(Line, Pos);
    return std::string();
}

//---------------------------------------------------------------------------
void InfoTable_Load(InfoTable& Info, const char* Text, size_t Text_Size)
{
    Info.Load(Text, Text_Size);
}

//---------------------------------------------------------------------------
void InfoTable_Load(text_table& Info, const char* Text, size_t Text_Size)
{
    Info.clear();

    const char* Text_End=Text+Text_Size;
    size_t Lines_Count=0;
    for (const char* C=Text; C<Text_End; C++)
        if (*C=='\n')
            Lines_Count++;
    Info.reserve(Lines_Count+1);

    while (Text<Text_End)
    {
        const char* Line_End=(const char*)memchr(Text, '\n', Text_End-Text);
        if (!Line_End)
            Line_End=Text_End;
        Info.emplace_back();
        text_list& Line=Info.back();
        Line.reserve(Info_Max); //Translated texts are added
        for (;;)
        {
            const char* Field_End=(const char*)memchr(Text, ';', Line_End-Text);
            if (!Field_End)
                Field_End=Line_End;
            Line.emplace_back(Text, Field_End);
            if (Field_End==Line_End)
                break;
            Text=Field_End+1;
        }
        while (!Line.empty() && Line.back().empty())
            Line.pop_back(); //Empty fields at the end are not kept
        Text=Line_End+1;
    }
}

//***************************************************************************
// Lines of texts
//***************************************************************************

//---------------------------------------------------------------------------
text_table Text_Table(const std::string& Text, const std::string& LineSeparator, char Separator)
{
    std::string EndOfLine(LineSeparator);
    if (EndOfLine.empty() || Variant(EOL).To_UTF8()==EndOfLine)
    {
        const size_t Pos=Text.find_first_of("\r\n");
        EndOfLine=(Pos!=string::npos && Text[Pos]=='\r')?(Text.compare(Pos, 2, "\r\n")?"\r":"\r\n"):"\n";
    }
    const char Stops[]={Separator, EndOfLine[0], '\0'};

    text_table Table;
    size_t Line=0, Item=0;
    bool InQuotes=false;
    bool ItemStarted=false;
    const auto Append=[&](const char* Data, size_t Size)
    {
        if (Line>=Table.size())
            Table.resize(Line+1);
        if (Item>=Table[Line].size())
            Table[Line].resize(Item+1);
        Table[Line][Item].append(Data, Size);
    };
    for (size_t Pos=0; Pos<Text.size(); )
    {
        if (InQuotes)
        {
            if (Text[Pos]=='"')
            {
                if (Pos+1<Text.size() && Text[Pos+1]=='"')
                {
                    Append("\"", 1);
                    Pos+=2;
                    continue;
                }
                InQuotes=false;
                Pos++;
                continue;
            }
            size_t End=Text.find('"', Pos);
            if (End==string::npos)
                End=Text.size();
            Append(Text.data()+Pos, End-Pos);
            Pos=End;
            continue;
        }
        if (!ItemStarted && Text[Pos]=='"')
        {
            InQuotes=true;
            ItemStarted=true;
            Pos++;
            continue;
        }
        if (!Text.compare(Pos, EndOfLine.size(), EndOfLine))
        {
            Pos+=EndOfLine.size();
            Line++;
            Item=0;
            ItemStarted=false;
            continue;
        }
        if (Text[Pos]==Separator)
        {
            Pos++;
            Item++;
            ItemStarted=false;
            continue;
        }

        //This character and the next ones up to the next separator or end of line
        size_t End=Text.find_first_of(Stops, Pos+1);
        if (End==string::npos)
            End=Text.size();
        Append(Text.data()+Pos, End-Pos);
        ItemStarted=true;
        Pos=End;
    }
    return Table;
}

//---------------------------------------------------------------------------
std::string Text_Table_Join(const text_table& Table, const char* LineSeparator, const char* Separator)
{
    const std::string EndOfLine=LineSeparator?std::string(LineSeparator):Variant(EOL).To_UTF8();
    std::string ToReturn;
    for (size_t Pos=0; Pos<Table.size(); Pos++)
    {
        if (Pos)
            ToReturn+=EndOfLine;
        ToReturn+=Text_Join(Table[Pos], Separator);
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
static std::string Text_Table_Join_NoQuotes(const text_table& Table, const char* LineSeparator, const char* Separator) //For the display
{
    std::string ToReturn;
    for (size_t Pos=0; Pos<Table.size(); Pos++)
    {
        if (Pos)
            ToReturn+=LineSeparator;
        for (size_t Item=0; Item<Table[Pos].size(); Item++)
        {
            if (Item)
                ToReturn+=Separator;
            ToReturn+=Table[Pos][Item];
        }
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
void Text_Table_Set(text_table& Table, const std::string& Key, const std::string& Value)
{
    for (auto& Line : Table)
        if (!Line.empty() && Line[0]==Key)
        {
            if (Line.size()<2)
                Line.resize(2);
            Line[1]=Value;
            return;
        }
    Table.push_back({Key, Value});
}

//***************************************************************************
// Translation
//***************************************************************************

//---------------------------------------------------------------------------
bool InfoTranslation::Get(const std::string& Key, std::string& Value) const
{
    if (!Custom.empty())
    {
        const auto Item=Custom.find(Key);
        if (Item!=Custom.end())
        {
            Value=Item->second;
            return true;
        }
    }
    if (!Default)
        return false;
    const size_t Line=Default->Find(Key);
    if (Line==InfoTable::Unknown)
        return false;
    Value=Default->Text(Line, 1);
    return true;
}

//---------------------------------------------------------------------------
std::vector<std::string> InfoTranslation::Keys(const std::string& Prefix) const
{
    std::vector<std::string> ToReturn;
    for (auto Item=Custom.lower_bound(Prefix); Item!=Custom.end() && !Item->first.compare(0, Prefix.size(), Prefix); ++Item)
        ToReturn.push_back(Item->first);
    if (Default)
        for (size_t Line=0; Line<Default->size(); Line++)
        {
            const std::string Key=Default->Text(Line, 0);
            if (!Key.compare(0, Prefix.size(), Prefix))
                ToReturn.push_back(Key);
        }
    return ToReturn;
}

//---------------------------------------------------------------------------
// Translated text, or the text itself if there is no translation. Unknown texts (names of fields, values...) are not added to the table
static std::string Language_Find(const InfoTranslation& Language, const std::string& Value)
{
    std::string ToReturn(Value);
    Language.Get(Value, ToReturn);
    return ToReturn;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Language_Set (stream_t StreamKind)
{
    //CriticalSectionLocker CSL(CS); //No, only used internaly

    //Fill Info
    for (size_t Pos=0; Pos<Info[StreamKind].size(); Pos++)
    {
        //Strings - Info_Name_Text
        text_list& Line=Info[StreamKind][Pos];
        if (Line.size()<=Info_Measure_Text || Line.size()<=Info_Name_Text)
            Line.resize(std::max(Info_Measure_Text, Info_Name_Text)+1);
        std::string ToReplace=Line[Info_Name];
        size_t Slash_Pos=Language_Raw?string::npos:ToReplace.find('/');
        if (Slash_Pos!=string::npos)
        {
            const size_t String_Pos=ToReplace.find("/String", Slash_Pos);
            if (String_Pos!=string::npos)
            {
                size_t String_Size=7;
                if (String_Pos+String_Size<ToReplace.size() && ToReplace[String_Pos+String_Size]>='1' && ToReplace[String_Pos+String_Size]<='9')
                    String_Size++; // "/String1" to "/String9"
                ToReplace.erase(String_Pos, String_Size);
                Slash_Pos=ToReplace.find('/');
            }
        }
        std::string Name_Text;
        if (Slash_Pos!=string::npos) //Complex values, like XXX/YYY --> We translate both XXX and YYY
        {
            Name_Text=Language_Find(Language, ToReplace.substr(0, Slash_Pos));
            Name_Text+='/';
            Name_Text+=Language_Find(Language, ToReplace.substr(Slash_Pos+1));
        }
        else
            Name_Text=Language_Find(Language, ToReplace);
        Line[Info_Name_Text]=Name_Text;

        //Strings - Info_Measure_Text
        const std::string Measure=Line[Info_Measure];
        Line[Info_Measure_Text]=Measure.empty()?Measure:Language_Find(Language, Measure);
    }
}

std::string MediaInfo_Config::Language_Get ()
{
    CriticalSectionLocker CSL(CS);
    return std::string(); //TODO =Language.Read();
}

std::string MediaInfo_Config::Language_Get_Translate(const std::string &Par, const std::string &Value)
{
    //Each value of a list is translated, e.g. "VFR / CFR"
    if (Value.find(" / ")!=string::npos)
    {
        auto List=Text_Split(Value);
        for (auto& Item : List)
            Item=Language_Get_Translate(Par, Item);
        return Text_Join(List);
    }

    const std::string Translated=Language_Get(Par+Value);
    return Translated.compare(0, Par.size(), Par)?Translated:Value;
}

std::string MediaInfo_Config::Language_Get (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);

    if (Value.find(" / ")==string::npos)
    {
        if (Language_Raw || Value.size()<7 || Value.compare(Value.size()-7, 7, "/String"))
            return Language_Find(Language, Value);
        return Language_Find(Language, Value.substr(0, Value.size()-7));
    }

    //Per value
    auto List=Text_Split(Value);
    for (auto& Item : List)
        Item=Language_Find(Language, Item);
    return Text_Join(List);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Language_Get (const std::string &Count, const std::string &Value, bool ValueIsAlwaysSame)
{
    CriticalSectionLocker CSL(CS);
    if (Count.empty() || Count.find_first_not_of("0123456789.+-/*() ")!=string::npos)
        return Count;
    if (Language_Raw)
        return Count+Value;
    return CountMessages::FormatUnit(Language_Count_Selected, Language_Count_Default, Language_Count_SelectedRules, Language_Count_DefaultRules, Count, Value, ValueIsAlwaysSame);
}

std::string MediaInfo_Config::Language_Format (const text_table &Request)
{
    CriticalSectionLocker CSL(CS);
    return CountMessages::Format(Language_Count_Selected, Language_Count_Default, Language_Count_SelectedRules, Language_Count_DefaultRules, Request);
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_Set (const text_table &NewValue)
{
    const std::string Kind=Text_Table_Get(NewValue, 0, 0);
    if (Kind=="Details")
        Trace_Level_Set(Text_Table(Text_Table_Get(NewValue, 0, 1)));
    else if (Trace_Level_Get() && Kind=="XML")
    {
        Trace_Format_Set(Trace_Format_XML); // TODO: better coherency in options
        return;
    }
    else if (Trace_Level_Get() && Kind=="MICRO_XML")
    {
        Trace_Format_Set(Trace_Format_MICRO_XML);
        return;
    }
    else
    {
        if (Kind=="MAXML")
            Trace_Format_Set(Trace_Format_XML); //All must be XML
        else
            Trace_Format_Set(Trace_Format_Tree); // TODO: better coherency in options

        CriticalSectionLocker CSL(CS);

        //Inform
        if (NewValue.size()==1 && NewValue[0].size()==1 && Kind=="Summary")
            MediaInfo_Config_Summary(Custom_View);
        else
            Custom_View=NewValue;
    }

    CriticalSectionLocker CSL(CS);

    //Parsing pointers to files in streams
    #if defined(MEDIAINFO_FILE_YES)
    for (size_t Pos=0; Pos<Custom_View.size(); Pos++)
    {
        if (Custom_View[Pos].size()>1 && Custom_View[Pos][1].find("file://")==0)
        {
            //Open
            const Ztring FileName=Variant::To_Ztring(Custom_View[Pos][1].substr(7));
            File F(FileName.c_str());

            //Read
            int64u Size=F.Size_Get();
            if (Size>=0xFFFFFFFF)
                Size=1024*1024;
            int8u* Buffer=new int8u[(size_t)Size+1];
            size_t F_Offset=F.Read(Buffer, (size_t)Size);
            F.Close();
            Buffer[F_Offset]='\0';
            std::string FromFile=File__Analyze::Text_FromUTF8((const char*)Buffer, F_Offset); //Up to the first zero byte, empty if it is not valid
            Variant::UTF8_Surrogates_Replace(FromFile);
            delete[] Buffer; //Buffer=NULL;

            //Merge
            Text_Replace_All(FromFile, "\r\n", "\n");
            Text_Replace_All(FromFile, "\n", "\\r\\n");
            Custom_View[Pos][1]=FromFile;
        }
    }
    #endif //defined(MEDIAINFO_FILE_YES)

    Inform_View_Update();
}

void MediaInfo_Config::Inform_View_Update ()
{
    std::shared_ptr<inform_view> View=std::make_shared<inform_view>();
    View->Name=Text_Table_Join(Custom_View);
    for (size_t Pos=0; Pos<Custom_View.size(); Pos++)
        if (!Custom_View[Pos].empty())
        {
            View->Templates.insert(std::make_pair(Custom_View[Pos][0], Text_Table_Get(Custom_View, Pos, 1))); //First one is kept
        }
    for (const char* Kind : {"General", "Video", "Audio", "Text", "Other", "Image", "Menu"})
        if (!(*View)[Kind].empty())
            View->IsCustom=true;
    Custom_View_UTF8=View;
}

std::shared_ptr<const MediaInfo_Config::inform_view> MediaInfo_Config::Inform_View_Get ()
{
    CriticalSectionLocker CSL(CS);
    if (!Custom_View_UTF8)
        Inform_View_Update();
    return Custom_View_UTF8;
}

std::string MediaInfo_Config::Inform_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Text_Table_Join(Custom_View);
}

std::string MediaInfo_Config::Inform_Get (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    for (const auto& Line : Custom_View)
        if (!Line.empty() && Line[0]==Value)
            return Line.size()>1?Line[1]:std::string();
    return std::string();
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_Replace_Set (const text_table &NewValue_Replace)
{
    CriticalSectionLocker CSL(CS);

    //Parsing
    for (size_t Pos=0; Pos<NewValue_Replace.size(); Pos++)
    {
        if (NewValue_Replace[Pos].size()==2)
            Text_Table_Set(Custom_View_Replace, NewValue_Replace[Pos][0], NewValue_Replace[Pos][1]);
    }
}

text_table MediaInfo_Config::Inform_Replace_Get_All ()
{
    CriticalSectionLocker CSL(CS);
    return Custom_View_Replace;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_Version_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Inform_Version=NewValue;
}

bool MediaInfo_Config::Inform_Version_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Inform_Version;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_Timestamp_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Inform_Timestamp=NewValue;
}

bool MediaInfo_Config::Inform_Timestamp_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Inform_Timestamp;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_HalfWidth_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Inform_HalfWidth=NewValue;
}

bool MediaInfo_Config::Inform_HalfWidth_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Inform_HalfWidth;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Inform_HideEnvironment_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Inform_HideEnvironment=NewValue;
}

bool MediaInfo_Config::Inform_HideEnvironment_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Inform_HideEnvironment;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED
std::string MediaInfo_Config::Cover_Data_Set (const std::string &NewValue_)
{
    std::string NewValue(NewValue_);
    transform(NewValue.begin(), NewValue.end(), NewValue.begin(), ToLower_ASCII);
    const int64u Mask=~((1<<Flags_Cover_Data_base64));
    int64u Value;
    if (NewValue.empty())
        Value=0;
    else if (NewValue=="base64")
        Value=(1<< Flags_Cover_Data_base64);
    else
        return "Unsupported";

    CriticalSectionLocker CSL(CS);
    Flags1&=Mask;
    Flags1|=Value;
    return std::string();
}

std::string MediaInfo_Config::Cover_Data_Get ()
{
    CriticalSectionLocker CSL(CS);
    std::string ToReturn;
    if (Flags1&(1<< Flags_Cover_Data_base64))
        ToReturn="base64";

    return ToReturn;
}
#endif //MEDIAINFO_ADVANCED


//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED
std::string MediaInfo_Config::Flags_Enable_Mesh_Vertex_Data_Set (const std::string &NewValue_)
{
    std::string NewValue(NewValue_);
    transform(NewValue.begin(), NewValue.end(), NewValue.begin(), ToLower_ASCII);
    const int64u Mask=~((1<<Flags_Enable_Mesh_Vertex_Data));
    int64u Value;
    if (NewValue.empty())
        Value=0;
    else if (NewValue=="1")
        Value=(1<<Flags_Enable_Mesh_Vertex_Data);
    else
        return "Unsupported";

    CriticalSectionLocker CSL(CS);
    Flags1&=Mask;
    Flags1|=Value;
    return std::string();
}

bool MediaInfo_Config::Flags_Enable_Mesh_Vertex_Data_Get()
{
    CriticalSectionLocker CSL(CS);
    return Flags1&(1<< Flags_Enable_Mesh_Vertex_Data);
}
#endif //MEDIAINFO_ADVANCED

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
std::string MediaInfo_Config::Enable_FFmpeg_Set (bool NewValue)
{
    const int64u Mask=~((1<<Flags_Enable_FFmpeg));
    int64u Value;
    if (NewValue)
        Value=(1<<Flags_Enable_FFmpeg);
    else
        Value=0;

    CriticalSectionLocker CSL(CS);
    Flags1&=Mask;
    Flags1|=Value;
    return std::string();
}

bool MediaInfo_Config::Enable_FFmpeg_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Flags1&(1<<Flags_Enable_FFmpeg);
}
#endif //MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)

//---------------------------------------------------------------------------
#if MEDIAINFO_COMPRESS
std::string MediaInfo_Config::Inform_Compress_Set (const std::string &NewValue_)
{
    std::string NewValue(NewValue_);
    transform(NewValue.begin(), NewValue.end(), NewValue.begin(), ToLower_ASCII);
    const int64u Mask=~((1<<Flags_Inform_zlib)|(1<<Flags_Inform_base64));
    int64u Value;
    if (NewValue.empty())
        Value=0;
    else if (NewValue== "base64")
        Value=(1<<Flags_Inform_base64);
    else if (NewValue== "zlib+base64")
        Value=(1<<Flags_Inform_zlib)|(1<<Flags_Inform_base64);
    else
        return "Unsupported";

    CriticalSectionLocker CSL(CS);
    FlagsX&=Mask;
    FlagsX|=Value;
    return std::string();
}

std::string MediaInfo_Config::Inform_Compress_Get ()
{
    CriticalSectionLocker CSL(CS);
    std::string ToReturn;
    if (FlagsX&(1<<Flags_Inform_zlib))
        ToReturn="zlib";
    if (FlagsX&(1<<Flags_Inform_base64))
    {
        if (!ToReturn.empty())
            ToReturn+='+';
        ToReturn+="base64";
    }

    return ToReturn;
}
#endif //MEDIAINFO_COMPRESS

//---------------------------------------------------------------------------
#if MEDIAINFO_COMPRESS
std::string MediaInfo_Config::Input_Compressed_Set (const std::string &NewValue_)
{
    std::string NewValue(NewValue_);
    transform(NewValue.begin(), NewValue.end(), NewValue.begin(), ToLower_ASCII);
    const int64u Mask=~((1<<Flags_Input_zlib)|(1<<Flags_Input_base64));
    int64u Value;
    if (NewValue.empty())
        Value=0;
    else if (NewValue== "zlib")
        Value=(1<<Flags_Input_zlib);
    else if (NewValue== "base64")
        Value=(1<<Flags_Input_base64);
    else if (NewValue== "zlib+base64")
        Value=(1<<Flags_Input_zlib)|(1<<Flags_Input_base64);
    else
        return "Unsupported";

    CriticalSectionLocker CSL(CS);
    FlagsX&=Mask;
    FlagsX|=Value;
    return std::string();
}

std::string MediaInfo_Config::Input_Compressed_Get ()
{
    CriticalSectionLocker CSL(CS);
    std::string ToReturn;
    if (FlagsX&(1<<Flags_Input_zlib))
        ToReturn="zlib";
    if (FlagsX&(1<<Flags_Input_base64))
    {
        if (!ToReturn.empty())
            ToReturn+='+';
        ToReturn+="base64";
    }

    return ToReturn;
}
#endif //MEDIAINFO_COMPRESS

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Format_Get (const std::string &Value, infoformat_t KindOfFormatInfo)
{
    //Loading codec table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Format.empty())
        Format_Load();
    }

    return Format.Get(Value, KindOfFormatInfo);
}

//---------------------------------------------------------------------------
const InfoTable &MediaInfo_Config::Format_Get ()
{
    //Loading codec table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Format.empty())
        Format_Load();
    }

    return Format;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Format_Load()
{
    //CriticalSectionLocker CSL(CS); //No, only used internaly

    MediaInfo_Config_Format(Format);
    Format.Sort();
}

//---------------------------------------------------------------------------
size_t MediaInfo_Config::Format_FromExtension(const std::string &Extension)
{
    if (Extension.empty())
        return InfoTable::Unknown;

    const InfoTable &FormatList=Format_Get();
    for (size_t Line=0; Line<FormatList.size(); Line++)
    {
        const char* Begin;
        const char* End;
        if (!FormatList.Field(Line, InfoFormat_Extensions, Begin, End))
            continue;
        while (Begin<End)
        {
            const char* Item_End=(const char*)memchr(Begin, ' ', End-Begin);
            if (!Item_End)
                Item_End=End;
            if ((size_t)(Item_End-Begin)==Extension.size() && !memcmp(Begin, Extension.c_str(), Extension.size()))
                return Line;
            Begin=Item_End+1;
        }
    }
    return InfoTable::Unknown;
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Codec_Get (const std::string &Value, infocodec_t KindOfCodecInfo)
{
    //Loading codec table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Codec.empty())
        MediaInfo_Config_Codec(Codec);
    }

    return Codec.Get(Value, KindOfCodecInfo);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Codec_Get (const std::string &Value, infocodec_t KindOfCodecInfo, stream_t KindOfStream)
{
    //Loading codec table if not yet done
    {
    CriticalSectionLocker CSL(CS);
    if (Codec.empty())
        MediaInfo_Config_Codec(Codec);
    }

    //Transform to text
    std::string KindOfStreamS;
    switch (KindOfStream)
    {
        case Stream_General  : KindOfStreamS="G"; break;
        case Stream_Video    : KindOfStreamS="V"; break;
        case Stream_Audio    : KindOfStreamS="A"; break;
        case Stream_Text     : KindOfStreamS="T"; break;
        case Stream_Image    : KindOfStreamS="I"; break;
        case Stream_Other : KindOfStreamS="C"; break;
        case Stream_Menu     : KindOfStreamS="M"; break;
        case Stream_Max      : KindOfStreamS=" "; break;
    }

    return Codec.Get(Value, KindOfCodecInfo, KindOfStreamS, InfoCodec_KindOfStream);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::CodecID_Get (stream_t KindOfStream, infocodecid_format_t Format, const std::string &Value, infocodecid_t KindOfCodecIDInfo)
{
    if (Format>=InfoCodecID_Format_Max || Format<0 || KindOfStream>=Stream_Max || KindOfStream<0)
        return std::string();
    {
    CriticalSectionLocker CSL(CS);
    if (CodecID[Format][KindOfStream].empty())
    {
        switch (KindOfStream)
        {
            case Stream_General :
                                    switch (Format)
                                    {
                                        case InfoCodecID_Format_Mpeg4 : MediaInfo_Config_CodecID_General_Mpeg4(CodecID[Format][KindOfStream]); break;
                                        default: ;
                                    }
                                    break;
            case Stream_Video   :
                                    switch (Format)
                                    {
                                        case InfoCodecID_Format_Matroska : MediaInfo_Config_CodecID_Video_Matroska(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Mpeg4    : MediaInfo_Config_CodecID_Video_Mpeg4(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Real     : MediaInfo_Config_CodecID_Video_Real(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Riff     : MediaInfo_Config_CodecID_Video_Riff(CodecID[Format][KindOfStream]); break;
                                        default: ;
                                    }
                                    break;
            case Stream_Audio   :
                                    switch (Format)
                                    {
                                        case InfoCodecID_Format_Matroska : MediaInfo_Config_CodecID_Audio_Matroska(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Mpeg4    : MediaInfo_Config_CodecID_Audio_Mpeg4(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Real     : MediaInfo_Config_CodecID_Audio_Real(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Riff     : MediaInfo_Config_CodecID_Audio_Riff(CodecID[Format][KindOfStream]); break;
                                        default: ;
                                    }
                                    break;
            case Stream_Text    :
                                    switch (Format)
                                    {
                                        case InfoCodecID_Format_Matroska : MediaInfo_Config_CodecID_Text_Matroska(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Mpeg4    : MediaInfo_Config_CodecID_Text_Mpeg4(CodecID[Format][KindOfStream]); break;
                                        case InfoCodecID_Format_Riff     : MediaInfo_Config_CodecID_Text_Riff(CodecID[Format][KindOfStream]); break;
                                        default: ;
                                    }
                                    break;
            case Stream_Other   :
                                    switch (Format)
                                    {
                                        case InfoCodecID_Format_Mpeg4    : MediaInfo_Config_CodecID_Other_Mpeg4(CodecID[Format][KindOfStream]); break;
                                        default: ;
                                    }
                                    break;
            default: ;
        }
    }
    }
    return CodecID[Format][KindOfStream].Get(Value, KindOfCodecIDInfo);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Library_Get (infolibrary_format_t Format, const std::string &Value, infolibrary_t KindOfLibraryInfo)
{
    if (Format>=InfoLibrary_Format_Max || Format<0)
        return std::string();
    {
    CriticalSectionLocker CSL(CS);
    if (Library[Format].empty())
    {
        switch (Format)
        {
            case InfoLibrary_Format_DivX : MediaInfo_Config_Library_DivX(Library[Format]); break;
            case InfoLibrary_Format_XviD : MediaInfo_Config_Library_XviD(Library[Format]); break;
            case InfoLibrary_Format_MainConcept_Avc : MediaInfo_Config_Library_MainConcept_Avc(Library[Format]); break;
            case InfoLibrary_Format_VorbisCom : MediaInfo_Config_Library_VorbisCom(Library[Format]); break;
            default: ;
        }
    }
    }
    return Library[Format].Get(Value, KindOfLibraryInfo);
}

//---------------------------------------------------------------------------
const InfoTable &MediaInfo_Config::Company_Get ()
{
    //Loading table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Company.empty())
        MediaInfo_Config_Company(Company);
    }

    return Company;
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Iso639_1_Get (const std::string &Value)
{
    //Loading codec table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Iso639_1.empty())
        MediaInfo_Config_Iso639_1(Iso639_1);
    }

    return Iso639_1.Get(Text_LowerCase(Value), 1);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Iso639_2_Get (const std::string &Value)
{
    //Loading codec table if not yet done
    {
        CriticalSectionLocker CSL(CS);
    if (Iso639_2.empty())
        MediaInfo_Config_Iso639_2(Iso639_2);
    }

    return Iso639_2.Get(Text_LowerCase(Value), 1);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Iso639_Find (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    if (Language_Default.empty())
        MediaInfo_Config_DefaultLanguage(Language_Default);
    const std::string Value_Lower=Text_LowerCase(Value);

    size_t Found=InfoTable::Unknown; //First one in the order of the keys
    for (size_t Line=0; Line<Language_Default.size(); Line++)
    {
        const char* Begin;
        const char* End;
        if (!Language_Default.Field(Line, 0, Begin, End) || End-Begin<9 || strncmp(Begin, "Language_", 9))
            continue;
        if (Text_LowerCase(Language_Default.Text(Line, 1))==Value_Lower && (Found==InfoTable::Unknown || Language_Default.Key_IsBefore(Line, Found)))
            Found=Line;
    }
    if (Found==InfoTable::Unknown)
        return std::string();
    return Language_Default.Text(Found, 0).substr(9);
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Iso639_Translate (const std::string &Value)
{
    std::string Code(Value);
    if (Code.size()==3 && !MediaInfoLib::Config.Iso639_1_Get(Code).empty())
        Code=MediaInfoLib::Config.Iso639_1_Get(Code);
    if (Code.size()>3 && !MediaInfoLib::Config.Iso639_Find(Code).empty())
        Code=MediaInfoLib::Config.Iso639_Find(Code);
    if (Code.size()>3)
        return Value;
    std::string Language_Translated=MediaInfoLib::Config.Language_Get("Language_"+Code);
    if (Language_Translated.find("Language_")==0)
        return Value; //No translation found
    return Language_Translated;
}

//---------------------------------------------------------------------------
void MediaInfo_Config::Language_Set_Internal(stream_t KindOfStream)
{
    //Loading codec table if not yet done
    if (KindOfStream>=0 && KindOfStream<Stream_Max && Info[KindOfStream].empty())
        switch (KindOfStream)
        {
            case Stream_General :   MediaInfo_Config_General(Info[Stream_General]);   Language_Set(Stream_General); break;
            case Stream_Video :     MediaInfo_Config_Video(Info[Stream_Video]);       Language_Set(Stream_Video); break;
            case Stream_Audio :     MediaInfo_Config_Audio(Info[Stream_Audio]);       Language_Set(Stream_Audio); break;
            case Stream_Text :      MediaInfo_Config_Text(Info[Stream_Text]);         Language_Set(Stream_Text); break;
            case Stream_Other :     MediaInfo_Config_Other(Info[Stream_Other]);       Language_Set(Stream_Other); break;
            case Stream_Image :     MediaInfo_Config_Image(Info[Stream_Image]);       Language_Set(Stream_Image); break;
            case Stream_Menu :      MediaInfo_Config_Menu(Info[Stream_Menu]);         Language_Set(Stream_Menu); break;
        default:;
        }
    if (KindOfStream>=0 && KindOfStream<Stream_Max)
        Info_IsLoaded[KindOfStream].store(true, std::memory_order_release);
}

//---------------------------------------------------------------------------
const std::string &MediaInfo_Config::Info_Get (stream_t KindOfStream, const std::string &Value, info_t KindOfInfo)
{
    if (KindOfStream<0 || KindOfStream>=Stream_Max)
        return EmptyString_Get();
    size_t Pos=Info_Find(KindOfStream, Value);
    if (Pos==Error || (size_t)KindOfInfo>=Info[KindOfStream][Pos].size())
        return EmptyString_Get();
    return Info[KindOfStream][Pos][KindOfInfo];
}

const std::string &MediaInfo_Config::Info_Get (stream_t KindOfStream, size_t Pos, info_t KindOfInfo)
{
    Language_Set_All(KindOfStream);

    if (KindOfStream<0 || KindOfStream>=Stream_Max)
        return EmptyString_Get();
    if (Pos>=Info[KindOfStream].size() || (size_t)KindOfInfo>=Info[KindOfStream][Pos].size())
        return EmptyString_Get();
    return Info[KindOfStream][Pos][KindOfInfo];
}

const text_table &MediaInfo_Config::Info_Get(stream_t KindOfStream)
{
    if (KindOfStream<0 || KindOfStream>=Stream_Max)
        return EmptyTable_Const;

    Language_Set_All(KindOfStream);

    return Info[KindOfStream];
}

//---------------------------------------------------------------------------
// Item of the hash table with this name, or the empty item where it would be
static const int16u Info_Index_Empty=(int16u)-1;
static size_t Info_Index_Find(const std::vector<int16u>& Index, const text_table& Fields, const char* Name, size_t Name_Size)
{
    int32u Hash=0x811C9DC5; //FNV-1a
    for (size_t i=0; i<Name_Size; i++)
        Hash=(Hash^(int8u)Name[i])*0x01000193;
    for (size_t Pos=Hash&(Index.size()-1);; Pos=(Pos+1)&(Index.size()-1))
    {
        if (Index[Pos]==Info_Index_Empty)
            return Pos;
        const std::string& Field=Fields[Index[Pos]][Info_Name];
        if (Field.size()==Name_Size && !memcmp(Field.c_str(), Name, Name_Size))
            return Pos;
    }
}

//---------------------------------------------------------------------------
size_t MediaInfo_Config::Info_Find(stream_t KindOfStream, const char* ToFind, size_t KindOfSearch)
{
    if (KindOfStream<0 || KindOfStream>=Stream_Max)
        return Error;
    if (KindOfSearch!=Info_Name)
    {
        const text_table& Fields=Info_Get(KindOfStream);
        for (size_t Pos=0; Pos<Fields.size(); Pos++)
            if (Fields[Pos].size()>KindOfSearch && Fields[Pos][KindOfSearch]==ToFind)
                return Pos;
        return Error;
    }

    //Same without comparing with each name
    CriticalSectionLocker CSL(CS);
    Language_Set_Internal(KindOfStream);
    const text_table& Fields=Info[KindOfStream];
    std::vector<int16u>& Index=Info_Index[KindOfStream];
    if (Index.empty())
    {
        //Size is a power of 2 and at least half of the table is empty
        size_t Size=1;
        while (Size<Fields.size()*2)
            Size*=2;
        Index.resize(Size, Info_Index_Empty);
        for (size_t Pos=0; Pos<Fields.size(); Pos++)
            if (Fields[Pos].size()>Info_Name)
            {
                const std::string& Field=Fields[Pos][Info_Name];
                auto& Item=Index[Info_Index_Find(Index, Fields, Field.c_str(), Field.size())];
                if (Item==Info_Index_Empty) //First one is kept
                    Item=(int16u)Pos;
            }
    }

    const int16u ToReturn=Index[Info_Index_Find(Index, Fields, ToFind, strlen(ToFind))];
    return ToReturn==Info_Index_Empty?Error:ToReturn;
}

//---------------------------------------------------------------------------
// Item of the line of the field with this name, empty if there is none
static std::string Info_Read(const text_table& Fields, const char* Name, size_t KindOfInfo)
{
    for (const auto& Field : Fields)
        if (!Field.empty() && Field[Info_Name]==Name)
            return KindOfInfo<Field.size()?Field[KindOfInfo]:std::string();
    return std::string();
}

//---------------------------------------------------------------------------
text_table MediaInfo_Config::Info_Parameters_Get (bool Complete)
{
    text_table ToReturn;
    {
    CriticalSectionLocker CSL(CS);

    //Loading all
    MediaInfo_Config_General(Info[Stream_General]);
    MediaInfo_Config_Video(Info[Stream_Video]);
    MediaInfo_Config_Audio(Info[Stream_Audio]);
    MediaInfo_Config_Text(Info[Stream_Text]);
    MediaInfo_Config_Other(Info[Stream_Other]);
    MediaInfo_Config_Image(Info[Stream_Image]);
    MediaInfo_Config_Menu(Info[Stream_Menu]);

    //Building
    for (size_t StreamKind=0; StreamKind<Stream_Max; StreamKind++)
    {
        if (StreamKind)
            ToReturn.emplace_back(); //Separation of the kinds of stream
        ToReturn.push_back({Info_Read(Info[StreamKind], "StreamKind", Info_Text)});
        for (const auto& Field : Info[StreamKind])
            if (!Field.empty() && !Field[Info_Name].empty())
            {
                if (Complete)
                    ToReturn.push_back(Field);
                else
                    ToReturn.push_back({Field[Info_Name], Info_Info<Field.size()?Field[Info_Info]:std::string()});
            }
    }
    }

    //Reset of language file
    Language_Set(text_table()); //TODO: it is reseted to English, it should actually not modify the language config (MediaInfo_Config_xxx() modifies the language config)

    return ToReturn;
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::HideShowParameter(const std::string &Value, char Show)
{
    text_list List=Text_Split_Quotes(Value, ",");

    for (size_t j=0; j<List.size(); j++)
    {
        const std::string KindOfStreamS=List[j].substr(0, List[j].find('_'));
        stream_t StreamKind=Stream_Max;
        if (KindOfStreamS=="General") StreamKind=Stream_General;
        if (KindOfStreamS=="Video") StreamKind=Stream_Video;
        if (KindOfStreamS=="Audio") StreamKind= Stream_Audio;
        if (KindOfStreamS=="Text") StreamKind= Stream_Text;
        if (KindOfStreamS=="Other") StreamKind= Stream_Other;
        if (KindOfStreamS=="Image") StreamKind= Stream_Image;
        if (KindOfStreamS=="Menu") StreamKind= Stream_Menu;
        if (StreamKind==Stream_Max)
            return List[j]+=" is unknown";

        //Loading codec table if not yet done
        {
        CriticalSectionLocker CSL(CS);
        if (Info[StreamKind].empty())
            switch (StreamKind)
            {
                case Stream_General :   MediaInfo_Config_General(Info[Stream_General]);   Language_Set(Stream_General); break;
                case Stream_Video :     MediaInfo_Config_Video(Info[Stream_Video]);       Language_Set(Stream_Video); break;
                case Stream_Audio :     MediaInfo_Config_Audio(Info[Stream_Audio]);       Language_Set(Stream_Audio); break;
                case Stream_Text :      MediaInfo_Config_Text(Info[Stream_Text]);         Language_Set(Stream_Text); break;
                case Stream_Other :     MediaInfo_Config_Other(Info[Stream_Other]);       Language_Set(Stream_Other); break;
                case Stream_Image :     MediaInfo_Config_Image(Info[Stream_Image]);       Language_Set(Stream_Image); break;
                case Stream_Menu :      MediaInfo_Config_Menu(Info[Stream_Menu]);         Language_Set(Stream_Menu); break;
                default:;
            }
        }

        const std::string FieldName=List[j].substr(List[j].find('_')+1);
        bool Found=false;
        for (size_t i=0; i<Info[StreamKind].size(); i++)
            if (!Info[StreamKind][i].empty() && Info[StreamKind][i][Info_Name]==FieldName)
            {
                if (Info_Options<Info[StreamKind][i].size())
                {
                    Info[StreamKind][i][Info_Options].resize(InfoOption_Max, ' ');
                    Info[StreamKind][i][Info_Options][InfoOption_ShowInInform]=Show;
                    Info[StreamKind][i][Info_Options][InfoOption_ShowInXml]=Show;
                }
                Found=true;
                break;
            }
        if (!Found)
            return List[j]+=" is unknown";
    }

    return std::string();
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Info_OutputFormats_Get(basicformat Format)
{
    switch (Format)
    {
        case BasicFormat_Text:
        case BasicFormat_CSV:
                                {
                                text_table ToReturn(output_formats_size);
                                for (size_t i = 0; i < output_formats_size; i++)
                                    ToReturn[i].assign(OutputFormats[i], OutputFormats[i]+output_formats_item_size);
                                if (Format==BasicFormat_CSV)
                                    return Text_Table_Join(ToReturn, nullptr, ",");

                                //Adapt first column
                                size_t max_len = 0;
                                for (const auto& Line : ToReturn)
                                    max_len = std::max(max_len, Line[0].size());
                                for (auto& Line : ToReturn)
                                    if (!Line[1].empty())
                                    {
                                        Line[0].resize(max_len + 1, ' ');
                                        Line[0] += ':';
                                    }
                                return Text_Table_Join_NoQuotes(ToReturn, LineSeparator_Get().c_str(), " ");
                                }
        case BasicFormat_JSON:
                                {
                                string ToReturn("{\"output\":[");
                                for (size_t i = 0; i < output_formats_size; i++)
                                {
                                    ToReturn += "{";
                                    for (size_t j = 0; j < output_formats_item_size; j++)
                                    {
                                        ToReturn += "\"";
                                        ToReturn += OutputFormats_JSONFields[j];
                                        ToReturn += "\":\"";
                                        ToReturn += OutputFormats[i][j];
                                        ToReturn += (j + 1 < output_formats_item_size)?"\",":"\"";
                                    }
                                    ToReturn += (i + 1 < output_formats_size)?"},":"}";
                                }
                                ToReturn += "]}";
                                return ToReturn;
                                }
        default: return std::string();
    }
}

//---------------------------------------------------------------------------
std::string MediaInfo_Config::Info_Tags_Get () const
{
    return std::string();
}

std::string MediaInfo_Config::Info_Codecs_Get ()
{
    CriticalSectionLocker CSL(CS);

    //Loading
    InfoTable Codec_Sorted;
    MediaInfo_Config_Codec(Codec_Sorted);
    Codec_Sorted.Sort();

    //Building
    text_table ToReturn(Codec_Sorted.size()+1); //With an end of line at the end
    for (size_t Line=0; Line<Codec_Sorted.size(); Line++)
    {
        const char* Begin;
        const char* End;
        for (size_t Pos=0; Codec_Sorted.Field(Line, Pos, Begin, End); Pos++)
            ToReturn[Line].emplace_back(Begin, End);
    }

    return Text_Table_Join(ToReturn);
}

std::string MediaInfo_Config::Info_Version_Get () const
{
    return Variant(MediaInfo_Version).To_UTF8();
}

std::string MediaInfo_Config::Info_Url_Get () const
{
    return Variant(MediaInfo_Url).To_UTF8();
}

const std::string &MediaInfo_Config::EmptyString_Get () const
{
    return EmptyString_Const;
}

void MediaInfo_Config::FormatDetection_MaximumOffset_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    FormatDetection_MaximumOffset=Value;
}

int64u MediaInfo_Config::FormatDetection_MaximumOffset_Get ()
{
    CriticalSectionLocker CSL(CS);
    return FormatDetection_MaximumOffset;
}

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::VariableGopDetection_Occurences_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    VariableGopDetection_Occurences=Value;
}

int64u MediaInfo_Config::VariableGopDetection_Occurences_Get ()
{
    CriticalSectionLocker CSL(CS);
    return VariableGopDetection_Occurences;
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::VariableGopDetection_GiveUp_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    VariableGopDetection_GiveUp=Value;
}

bool MediaInfo_Config::VariableGopDetection_GiveUp_Get ()
{
    CriticalSectionLocker CSL(CS);
    return VariableGopDetection_GiveUp;
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::InitDataNotRepeated_Occurences_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    InitDataNotRepeated_Occurences=Value;
}

int64u MediaInfo_Config::InitDataNotRepeated_Occurences_Get ()
{
    CriticalSectionLocker CSL(CS);
    return InitDataNotRepeated_Occurences;
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::InitDataNotRepeated_GiveUp_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    InitDataNotRepeated_GiveUp=Value;
}

bool MediaInfo_Config::InitDataNotRepeated_GiveUp_Get ()
{
    CriticalSectionLocker CSL(CS);
    return InitDataNotRepeated_GiveUp;
}
#endif // MEDIAINFO_ADVANCED


#if MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)
void MediaInfo_Config::TimeOut_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    TimeOut=Value;
}

int64u MediaInfo_Config::TimeOut_Get ()
{
    CriticalSectionLocker CSL(CS);
    return TimeOut;
}

void MediaInfo_Config::AcceptSignals_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    AcceptSignals=Value;
}

bool MediaInfo_Config::AcceptSignals_Get ()
{
    CriticalSectionLocker CSL(CS);
    return AcceptSignals;
}
#endif // MEDIAINFO_ADVANCED && defined(MEDIAINFO_FILE_YES)

void MediaInfo_Config::MpegTs_MaximumOffset_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_MaximumOffset=Value;
}

int64u MediaInfo_Config::MpegTs_MaximumOffset_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_MaximumOffset;
}

void MediaInfo_Config::MpegTs_MaximumScanDuration_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_MaximumScanDuration=Value;
}

int64u MediaInfo_Config::MpegTs_MaximumScanDuration_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_MaximumScanDuration;
}

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::MpegTs_VbrDetection_Delta_Set (float64 Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_VbrDetection_Delta=Value;
}

float64 MediaInfo_Config::MpegTs_VbrDetection_Delta_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_VbrDetection_Delta;
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::MpegTs_VbrDetection_Occurences_Set (int64u Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_VbrDetection_Occurences=Value;
}

int64u MediaInfo_Config::MpegTs_VbrDetection_Occurences_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_VbrDetection_Occurences;
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::MpegTs_VbrDetection_GiveUp_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_VbrDetection_GiveUp=Value;
}

bool MediaInfo_Config::MpegTs_VbrDetection_GiveUp_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_VbrDetection_GiveUp;
}
#endif // MEDIAINFO_ADVANCED

void MediaInfo_Config::MpegTs_ForceStreamDisplay_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_ForceStreamDisplay=Value;
}

bool MediaInfo_Config::MpegTs_ForceStreamDisplay_Get ()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_ForceStreamDisplay;
}

void MediaInfo_Config::MpegTs_ForceTextStreamDisplay_Set(bool Value)
{
    CriticalSectionLocker CSL(CS);
    MpegTs_ForceTextStreamDisplay = Value;
}

bool MediaInfo_Config::MpegTs_ForceTextStreamDisplay_Get()
{
    CriticalSectionLocker CSL(CS);
    return MpegTs_ForceTextStreamDisplay;
}

#if MEDIAINFO_ADVANCED
std::string MediaInfo_Config::MAXML_StreamKinds_Get ()
{
    text_list List;
    CriticalSectionLocker CSL(CS);
    for (size_t StreamKind=0; StreamKind<Stream_Max; StreamKind++)
    {
        Language_Set_Internal(stream_t(StreamKind));
        List.push_back(Info_Read(Info[StreamKind], "StreamKind", Info_Text));
    }

    return Text_Join(List, ",");
}
#endif // MEDIAINFO_ADVANCED

#if MEDIAINFO_ADVANCED
extern string Xml_Name_Escape_0_7_78 (const string& Name);
std::string MediaInfo_Config::MAXML_Fields_Get (const std::string &StreamKind_String)
{
    CriticalSectionLocker CSL(CS);

    size_t StreamKind=Stream_General;
    for (; StreamKind<Stream_Max; StreamKind++)
    {
        Language_Set_Internal(stream_t(StreamKind));

        if (StreamKind_String==Info_Read(Info[StreamKind], "StreamKind", Info_Text))
            break;
    }

    if (StreamKind>=Stream_Max)
        return std::string();

    text_list List;
    for (size_t FieldPos = 0; FieldPos < Info[StreamKind].size(); FieldPos++)
        if (Info_Options < Info[StreamKind][FieldPos].size()
         && InfoOption_ShowInXml < Info[StreamKind][FieldPos][Info_Options].size()
         && Info[StreamKind][FieldPos][Info_Options][InfoOption_ShowInXml]=='Y')
            List.push_back(Xml_Name_Escape_0_7_78(Info[StreamKind][FieldPos][Info_Name]));

    return Text_Join(List, ",");
}
#endif // MEDIAINFO_ADVANCED

//***************************************************************************
// SubFile
//***************************************************************************

//---------------------------------------------------------------------------
text_table MediaInfo_Config::SubFile_Config_Get ()
{
    CriticalSectionLocker CSL(CS);

    return SubFile_Config;
}

//***************************************************************************
// Collections
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
std::string MediaInfo_Config::Conformance_Limit_Set(const std::string& Value)
{
    int64s ValueI;
    auto Value_Lower(Value);
    transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);
    if (Value_Lower=="inf")
        ValueI=-1;
    else
    {
        ValueI=Variant(Value).To_int64s();
        if ((!ValueI && Value != "0") || ValueI<0)
            return "Invalid Conformance_Limit value";
    }

    CriticalSectionLocker CSL(CS);
    Conformance_Limit=(int64u)ValueI;
    return {};
}

int64u MediaInfo_Config::Conformance_Limit_Get()
{
    CriticalSectionLocker CSL(CS);

    return Conformance_Limit;
}

std::string MediaInfo_Config::Conformance_Output_Set(const std::string& Value)
{
    auto Value_Lower(Value);
    transform(Value_Lower.begin(), Value_Lower.end(), Value_Lower.begin(), ToLower_ASCII);
    bool NewValue;
    if (Value_Lower.empty() || Value_Lower=="text")
        NewValue=false;
    else if (Value_Lower=="structured")
        NewValue=true;
    else
        return "Invalid Conformance_Output value, permitted values are Text and Structured";

    CriticalSectionLocker CSL(CS);
    Conformance_Structured=NewValue;
    return {};
}

bool MediaInfo_Config::Conformance_Structured_Get()
{
    CriticalSectionLocker CSL(CS);

    return Conformance_Structured;
}
#endif // MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_EBUQC_YES)
void MediaInfo_Config::Conformance_EbuQcCards_Set(bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    Conformance_EbuQcCards=NewValue;
}

bool MediaInfo_Config::Conformance_EbuQcCards_Get()
{
    CriticalSectionLocker CSL(CS);
    return Conformance_EbuQcCards;
}
#endif // defined(MEDIAINFO_EBUQC_YES)

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED
void MediaInfo_Config::Collection_Trigger_Set(const std::string& Value)
{
    int64s ValueI;
    if (!Value.empty() && Value.back()=='x')
        ValueI=-Variant(Value).To_int64s();
    else
        ValueI=(int64s)(Variant(Value).To_float32()*1000);

    CriticalSectionLocker CSL(CS);

    Collection_Trigger=ValueI;
}

int64s MediaInfo_Config::Collection_Trigger_Get()
{
    CriticalSectionLocker CSL(CS);

    return Collection_Trigger;
}
#endif // MEDIAINFO_ADVANCED

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED
std::string MediaInfo_Config::Collection_Display_Set(const std::string& Value)
{
    display_if ValueI;
    if (Value=="never")
        ValueI=display_if::Never;
    else if (Value=="needed")
        ValueI=display_if::Needed;
    else if (Value.empty() || Value=="supported")
        ValueI=display_if::Supported;
    else if (Value=="always")
        ValueI=display_if::Always;
    else
        return "Unknown Collection_Display value";

    CriticalSectionLocker CSL(CS);

    Collection_Display=ValueI;
    return std::string();
}

display_if MediaInfo_Config::Collection_Display_Get()
{
    CriticalSectionLocker CSL(CS);

    return Collection_Display;
}
#endif // MEDIAINFO_ADVANCED

//***************************************************************************
// Custom mapping
//***************************************************************************

void MediaInfo_Config::CustomMapping_Set (const std::string &Value)
{
    const text_list List=Text_Split_Quotes(Value, ",");
    if (List.size()==3)
    {
        CriticalSectionLocker CSL(CS);
        CustomMapping[List[0]][List[1]]=List[2];
    }
}

std::string MediaInfo_Config::CustomMapping_Get (const std::string &Format, const std::string &Field)
{
    CriticalSectionLocker CSL(CS);
    return CustomMapping[Format][Field];
}

bool MediaInfo_Config::CustomMapping_IsPresent(const std::string &Format, const std::string &Field)
{
    CriticalSectionLocker CSL(CS);
    std::map<std::string, std::map<std::string, std::string> >::iterator PerFormat=CustomMapping.find(Format);
    if (PerFormat==CustomMapping.end())
        return false;
    std::map<std::string, std::string>::iterator PerField=PerFormat->second.find(Field);
    if (PerField==PerFormat->second.end())
        return false;
    return true;
}

//***************************************************************************
// Report changes
//***************************************************************************

#if MEDIAINFO_ADVANCED
void MediaInfo_Config::Format_Profile_Split_Set(bool Value)
{
    CriticalSectionLocker CSL(CS);
    Format_Profile_Split=Value;
}

bool MediaInfo_Config::Format_Profile_Split_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Format_Profile_Split;
}
#endif // MEDIAINFO_ADVANCED

#if defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)
void MediaInfo_Config::Graph_Adm_ShowTrackUIDs_Set(bool Value)
{
    CriticalSectionLocker CSL(CS);
    Graph_Adm_ShowTrackUIDs=Value;
}

bool MediaInfo_Config::Graph_Adm_ShowTrackUIDs_Get()
{
    CriticalSectionLocker CSL(CS);
    return Graph_Adm_ShowTrackUIDs;
}

void MediaInfo_Config::Graph_Adm_ShowChannelFormats_Set(bool Value)
{
    CriticalSectionLocker CSL(CS);
    Graph_Adm_ShowChannelFormats=Value;
}

bool MediaInfo_Config::Graph_Adm_ShowChannelFormats_Get()
{
    CriticalSectionLocker CSL(CS);
    return Graph_Adm_ShowChannelFormats;
}
#endif //defined(MEDIAINFO_GRAPH_YES) && defined(MEDIAINFO_ADM_YES)

#if defined(MEDIAINFO_EBUCORE_YES)
void MediaInfo_Config::AcquisitionDataOutputMode_Set(size_t Value)
{
    CriticalSectionLocker CSL(CS);
    AcquisitionDataOutputMode=Value;
}

size_t MediaInfo_Config::AcquisitionDataOutputMode_Get ()
{
    CriticalSectionLocker CSL(CS);
    return AcquisitionDataOutputMode;
}
#endif // MEDIAINFO_EBUCORE_YES
#if defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES) || MEDIAINFO_ADVANCED
void MediaInfo_Config::ExternalMetadata_Set(std::string Value)
{
    CriticalSectionLocker CSL(CS);
    if (!ExternalMetadata.empty() && !Value.empty() && Value.find_first_of("\r\n")==string::npos) //Exception: if new value is on a single line, we add content to the previous content
    {
        ExternalMetadata+=LineSeparator;
        ExternalMetadata+=Value;
        return;
    }
    ExternalMetadata=Value;
}

std::string MediaInfo_Config::ExternalMetadata_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ExternalMetadata;
}

void MediaInfo_Config::ExternalMetaDataConfig_Set(std::string Value)
{
    CriticalSectionLocker CSL(CS);
    ExternalMetaDataConfig=Value;
}

std::string MediaInfo_Config::ExternalMetaDataConfig_Get ()
{
    CriticalSectionLocker CSL(CS);
    return ExternalMetaDataConfig;
}
#endif //defined(MEDIAINFO_EBUCORE_YES) || defined(MEDIAINFO_NISO_YES) || MEDIAINFO_ADVANCED

//***************************************************************************
// Event
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_EVENTS
bool MediaInfo_Config::Event_CallBackFunction_IsSet ()
{
    CriticalSectionLocker CSL(CS);

    return Event_CallBackFunction?true:false;
}
#endif //MEDIAINFO_EVENTS

//---------------------------------------------------------------------------
#if MEDIAINFO_EVENTS
std::string MediaInfo_Config::Event_CallBackFunction_Set (const std::string &Value)
{
    const text_list List=Text_Split_Quotes(Value, ";");

    CriticalSectionLocker CSL(CS);

    if (List.empty())
    {
        Event_CallBackFunction=(MediaInfo_Event_CallBackFunction*)NULL;
        Event_UserHandler=NULL;
    }
    else
        for (size_t Pos=0; Pos<List.size(); Pos++)
        {
            if (List[Pos].find("CallBack=memory://")==0)
                Event_CallBackFunction=(MediaInfo_Event_CallBackFunction*)Variant(List[Pos].substr(18)).To_int64u();
            else if (List[Pos].find("UserHandle=memory://")==0)
                Event_UserHandler=(void*)Variant(List[Pos].substr(20)).To_int64u();
            else if (List[Pos].find("UserHandler=memory://")==0)
                Event_UserHandler=(void*)Variant(List[Pos].substr(21)).To_int64u();
            else
                return "Problem during Event_CallBackFunction value parsing";
        }

    return std::string();
}
#endif //MEDIAINFO_EVENTS

//---------------------------------------------------------------------------
#if MEDIAINFO_EVENTS
std::string MediaInfo_Config::Event_CallBackFunction_Get ()
{
    CriticalSectionLocker CSL(CS);

    return "CallBack=memory://"+To_Text((size_t)Event_CallBackFunction)+";UserHandler=memory://"+To_Text((size_t)Event_UserHandler);
}
#endif //MEDIAINFO_EVENTS

//---------------------------------------------------------------------------
#if MEDIAINFO_EVENTS
void MediaInfo_Config::Event_Send (const int8u* Data_Content, size_t Data_Size)
{
    CriticalSectionLocker CSL(CS);

    if (Event_CallBackFunction)
    {
        MEDIAINFO_DEBUG1(   "Event",
                            Debug+=", EventID=";Debug+=To_Text(LittleEndian2int32u(Data_Content), 16);)

        Event_CallBackFunction ((unsigned char*)Data_Content, Data_Size, Event_UserHandler);

        MEDIAINFO_DEBUG2(   "Event",
                            )
    }
}
#endif //MEDIAINFO_EVENTS

//---------------------------------------------------------------------------
#if MEDIAINFO_EVENTS
void MediaInfo_Config::Log_Send (int8u Type, int8u Severity, int32u MessageCode, const std::string &Message)
{
    struct MediaInfo_Event_Log_0 Event;
    Event.EventCode=MediaInfo_EventCode_Create(MediaInfo_Parser_None, MediaInfo_Event_Log, 0);
    Event.Type=Type;
    Event.Severity=Severity;
    Event.Reserved2=(int8u)-1;
    Event.Reserved3=(int8u)-1;
    Event.MessageCode=MessageCode;
    Event.Reserved4=(int32u)-1;
    const wstring MessageU=Variant(Message).To_Unicode();
    const string MessageA=Variant(MessageU).To_UTF8(); //Always valid, e.g. with bytes received from a server
    Event.MessageString=MessageU.c_str();
    Event.MessageStringU=MessageU.c_str();
    Event.MessageStringA=MessageA.c_str();
    Event_Send((const int8u*)&Event, sizeof(MediaInfo_Event_Log_0));
}
#endif //MEDIAINFO_EVENTS

//***************************************************************************
// Graphviz
//***************************************************************************

#if defined(MEDIAINFO_GRAPHVIZ_YES)
bool MediaInfo_Config::GraphSvgPluginState()
{
    CriticalSectionLocker CSL(CS);
    return Export_Graph::Load();
}
#endif //defined(MEDIAINFO_GRAPHVIZ_YES)

//***************************************************************************
// Default profiles
//***************************************************************************

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
// Profiles of all formats, accepted together by the Profile option
static const char* const AdmProfile_Names[]=
{
    "urn:ebu:tech:3392:1.0:1",
    "urn:ebu:tech:3392:1.0:2",
    "urn:ebu:tech:3392:1.0:3",
    "urn:ebu:tech:3392:1.0:4",
};
static const char* const AdmProfile_3393_Names[]=
{
    "urn:ebu:tech:3393:1.0:1",
};
static const char* const Mp4Profile_Names[]=
{
    "CMAF", //CMAF brands are also accepted
};
static const char* const MxfProfile_Names[]=
{
    "ARD_ZDF", //ARD/ZDF profile matching the kind of content
    "ARD_ZDF_HDF-01a",
    "ARD_ZDF_HDF-01b",
    "ARD_ZDF_HDF-02a",
    "ARD_ZDF_HDF-02b",
    "ARD_ZDF_HDF-03a",
    "ARD_ZDF_HDF-03b",
    "ARD_ZDF_SDF-01",
    "ARD_ZDF_SDF-02",
    "ARD_ZDF_XDF-01",
    "ARD_ZDF_XDF-02",
    "SMPTE_ST_2067-2", //IMF Track File (Image, Audio, Timed Text or Ancillary Data)
    "SMPTE_ST_2067-201", //IAB Track File (IMF)
    "SMPTE_ST_2067-202", //ISXD Track File (IMF)
    "SMPTE_ST_2067-203", //MGA S-ADM Track File (IMF), with Operational Mode A
    "SMPTE_ST_2067-204", //ADM Audio Track File (IMF), with Operational Mode A
    "SMPTE_ST_2067-21", //Image Track File of IMF Application #2E (JPEG 2000)
    "SMPTE_ST_2067-5", //IMF Essence Component
    "SMPTE_ST_2067-50", //Image Track File of IMF Application #5 (ACES)
    "SMPTE_ST_337_2008", //Editions of SMPTE ST 337 and associated standards, only one can be requested (by default, latest edition without check of the data types)
    "SMPTE_ST_337_2015",
    "SMPTE_ST_337_2016",
    "SMPTE_ST_337_2019",
};
static const char* const DolbyVisionProfile_Names[]=
{
    "DolbyVision", //Dolby Vision RPU and XML metadata checks, not done by default for the moment
};
extern string Mpeg4_Descriptors_AudioProfileLevelString(int8u AudioProfileLevelIndication);
static string UsacProfile_Name(int8u AudioProfileLevelIndication)
{
    switch (AudioProfileLevelIndication)
    {
        case 0x00 : return "No Profile";
        case 0xFE : return "Unspecified";
        case 0xFF : return {}; //"No Audio", same value as no USAC profile requested
        default   : return Mpeg4_Descriptors_AudioProfileLevelString(AudioProfileLevelIndication);
    }
}
static string Profile_Normalize(string Name) //Case, hyphens and underscores are ignored
{
    transform(Name.begin(), Name.end(), Name.begin(), [](unsigned char c) { return toupper(c); });
    Name.erase(remove_if(Name.begin(), Name.end(), [](char c) { return c == '-' || c == '_'; }), Name.end());
    return Name;
}
template<size_t Size>
static size_t Profile_Find(const string& Item, const char* const (&Names)[Size])
{
    for (size_t i=0; i<Size; i++)
        if (Item==Profile_Normalize(Names[i]))
            return i;
    return (size_t)-1;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
string MediaInfo_Config::Profile(const std::string& Value)
{
    CriticalSectionLocker CSL(CS);
    if (Value.empty())
    {
        Adm_Profile=adm_profile();
        Mp4_Profile.clear();
        Mxf_Profile.clear();
        Usac_Profile=(int8u)-1;
        DolbyVision_Profile=false;
        return {};
    }
    auto Adm=Adm_Profile;
    auto Mp4=Mp4_Profile;
    auto Mxf=Mxf_Profile;
    auto Usac=Usac_Profile;
    auto DolbyVision=DolbyVision_Profile;
    for (const auto& Item_Text : Text_Split_Quotes(Value, ","))
    {
        const auto Item=Profile_Normalize(Item_Text);
        size_t Pos;
        if ((Pos=Profile_Find(Item, AdmProfile_Names))!=(size_t)-1)
        {
            Adm.Ebu3392=(int8u)(Pos+1);
            Adm.Ebu3392_Types=0;
        }
        else if (Item.size()>24 && !Item.compare(0, 22, "URN:EBU:TECH:3392:1.0:") && Item[22]>='1' && Item[22]<='4' && Item[23]==':') //Level and type combination, e.g. urn:ebu:tech:3392:1.0:2:dmo, not listed
        {
            static const char TypeLetters[]="DMOHB"; //Ordered by typeLabel value
            int8u Types=0;
            size_t TypeLetters_Pos=0;
            for (size_t i=24; i<Item.size(); i++)
            {
                while (TypeLetters[TypeLetters_Pos] && TypeLetters[TypeLetters_Pos]!=Item[i])
                    TypeLetters_Pos++;
                if (!TypeLetters[TypeLetters_Pos])
                    return "Unknown profile "+Item_Text+" (type combination letters shall be from \"dmohb\" and in this order)";
                Types|=(int8u)(1<<(TypeLetters_Pos+1));
                TypeLetters_Pos++;
            }
            Adm.Ebu3392=(int8u)(Item[22]-'0');
            Adm.Ebu3392_Types=Types;
        }
        else if ((Pos=Profile_Find(Item, AdmProfile_3393_Names))!=(size_t)-1)
            Adm.Ebu3393=(int8u)(Pos+1);
        else if (Item=="AUTO") //ADM, not listed
            Adm.Auto=true;
        else if (Item.size()==12 && !Item.compare(0, 11, "ITURBS.2076") && Item[11]>='0' && Item[11]<='2') //ADM ITU-R_BS.2076-0 to 2, not listed
            Adm.BS2076=(int8u)(Item[11]-'0');
        else if (Profile_Find(Item, Mp4Profile_Names)!=(size_t)-1 || Item=="CMFC" || Item=="CMFF" || Item=="CMFL" || Item=="CMFS")
            Mp4="cmfc";
        else if ((Pos=Profile_Find(Item, MxfProfile_Names))!=(size_t)-1)
        {
            if ((','+Mxf+',').find(string(",")+MxfProfile_Names[Pos]+',')!=string::npos)
                continue;
            if (!Mxf.empty())
                Mxf+=',';
            Mxf+=MxfProfile_Names[Pos];
        }
        else if (Profile_Find(Item, DolbyVisionProfile_Names)!=(size_t)-1)
            DolbyVision=true;
        else
        {
            int8u AudioProfileLevelIndication=0;
            for (; AudioProfileLevelIndication<0xFF; AudioProfileLevelIndication++)
            {
                const auto Name=UsacProfile_Name(AudioProfileLevelIndication);
                if (!Name.empty() && Item==Profile_Normalize(Name))
                    break;
            }
            if (AudioProfileLevelIndication==0xFF)
                return "Unknown profile "+Item_Text;
            if (Usac!=(int8u)-1 && Usac!=AudioProfileLevelIndication)
                return "Only one USAC profile can be requested";
            Usac=AudioProfileLevelIndication;
        }
    }
    if (Mxf.find("SMPTE_ST_337_")!=Mxf.rfind("SMPTE_ST_337_"))
        return "Only one SMPTE ST 337 edition can be requested";

    Adm_Profile=Adm;
    Mp4_Profile=Mp4;
    Mxf_Profile=Mxf;
    Usac_Profile=Usac;
    DolbyVision_Profile=DolbyVision;
    return {};
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
string MediaInfo_Config::Profile_List()
{
    string Result;
    const auto LineSep=LineSeparator_Get();
    const auto Add=[&](const string& Name)
    {
        if (!Result.empty())
            Result+=LineSep;
        Result+=Name;
    };
    for (const auto Name : AdmProfile_Names)
        Add(Name);
    for (const auto Name : AdmProfile_3393_Names)
        Add(Name);
    for (const auto Name : Mp4Profile_Names)
        Add(Name);
    for (const auto Name : MxfProfile_Names)
        Add(Name);
    for (const auto Name : DolbyVisionProfile_Names)
        Add(Name);
    for (int8u AudioProfileLevelIndication=0; AudioProfileLevelIndication<0xFF; AudioProfileLevelIndication++)
    {
        const auto Name=UsacProfile_Name(AudioProfileLevelIndication);
        if (!Name.empty())
            Add(Name);
    }
    return Result;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
MediaInfo_Config::adm_profile MediaInfo_Config::AdmProfile()
{
    CriticalSectionLocker CSL(CS);
    return Adm_Profile;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
string MediaInfo_Config::Mp4Profile()
{
    CriticalSectionLocker CSL(CS);
    return Mp4_Profile;
}
#endif //MEDIAINFO_ADVANCED

#if MEDIAINFO_CONFORMANCE
string MediaInfo_Config::MxfProfile()
{
    CriticalSectionLocker CSL(CS);
    return Mxf_Profile;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
int8u MediaInfo_Config::UsacProfile()
{
    CriticalSectionLocker CSL(CS);
    return Usac_Profile;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
bool MediaInfo_Config::DolbyVisionProfile()
{
    CriticalSectionLocker CSL(CS);
    return DolbyVision_Profile;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
void MediaInfo_Config::WarningError(bool Value)
{
    CriticalSectionLocker CSL(CS);
    Warning_Error=Value;
}
#endif //MEDIAINFO_CONFORMANCE

#if MEDIAINFO_CONFORMANCE
bool MediaInfo_Config::WarningError()
{
    CriticalSectionLocker CSL(CS);
    return Warning_Error;
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Curl
//***************************************************************************

#if defined(MEDIAINFO_LIBCURL_YES)
bool MediaInfo_Config::CanHandleUrls()
{
    CriticalSectionLocker CSL(CS);
    return Reader_libcurl::Load();
}

void MediaInfo_Config::URLEncode_Set (MediaInfo_Config::urlencode Value)
{
    CriticalSectionLocker CSL(CS);
    URLEncode=Value;
}

MediaInfo_Config::urlencode MediaInfo_Config::URLEncode_Get()
{
    CriticalSectionLocker CSL(CS);
    return URLEncode;
}

void MediaInfo_Config::Ssh_PublicKeyFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssh_PublicKeyFileName=Value;
}

std::string MediaInfo_Config::Ssh_PublicKeyFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssh_PublicKeyFileName;
}

void MediaInfo_Config::Ssh_PrivateKeyFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssh_PrivateKeyFileName=Value;
}

std::string MediaInfo_Config::Ssh_PrivateKeyFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssh_PrivateKeyFileName;
}

void MediaInfo_Config::Ssh_KnownHostsFileName_Set (const std::string &Value)
{
    if (Value.empty())
        return; //empty value means "disable security" for libcurl, not acceptable

    CriticalSectionLocker CSL(CS);
    Ssh_KnownHostsFileName=Value;
}

std::string MediaInfo_Config::Ssh_KnownHostsFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssh_KnownHostsFileName;
}

void MediaInfo_Config::Ssh_IgnoreSecurity_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    Ssh_IgnoreSecurity=Value;
}

bool MediaInfo_Config::Ssh_IgnoreSecurity_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssh_IgnoreSecurity;
}

void MediaInfo_Config::Ssl_CertificateFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_CertificateFileName=Value;
}

std::string MediaInfo_Config::Ssl_CertificateFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_CertificateFileName;
}

void MediaInfo_Config::Ssl_CertificateFormat_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_CertificateFormat=Value;
}

std::string MediaInfo_Config::Ssl_CertificateFormat_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_CertificateFormat;
}

void MediaInfo_Config::Ssl_PrivateKeyFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_PrivateKeyFileName=Value;
}

std::string MediaInfo_Config::Ssl_PrivateKeyFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_PrivateKeyFileName;
}

void MediaInfo_Config::Ssl_PrivateKeyFormat_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_PrivateKeyFormat=Value;
}

std::string MediaInfo_Config::Ssl_PrivateKeyFormat_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_PrivateKeyFormat;
}

void MediaInfo_Config::Ssl_CertificateAuthorityFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_CertificateAuthorityFileName=Value;
}

std::string MediaInfo_Config::Ssl_CertificateAuthorityFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_CertificateAuthorityFileName;
}

void MediaInfo_Config::Ssl_CertificateAuthorityPath_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_CertificateAuthorityPath=Value;
}

std::string MediaInfo_Config::Ssl_CertificateAuthorityPath_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_CertificateAuthorityPath;
}

void MediaInfo_Config::Ssl_CertificateRevocationListFileName_Set (const std::string &Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_CertificateRevocationListFileName=Value;
}

std::string MediaInfo_Config::Ssl_CertificateRevocationListFileName_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_CertificateRevocationListFileName;
}

void MediaInfo_Config::Ssl_IgnoreSecurity_Set (bool Value)
{
    CriticalSectionLocker CSL(CS);
    Ssl_IgnoreSecurity=Value;
}

bool MediaInfo_Config::Ssl_IgnoreSecurity_Get ()
{
    CriticalSectionLocker CSL(CS);
    return Ssl_IgnoreSecurity;
}
#endif //defined(MEDIAINFO_LIBCURL_YES)


#if MEDIAINFO_FIXITY
//---------------------------------------------------------------------------
void MediaInfo_Config::TryToFix_Set (bool NewValue)
{
    CriticalSectionLocker CSL(CS);
    TryToFix=NewValue;
}

bool MediaInfo_Config::TryToFix_Get ()
{
    CriticalSectionLocker CSL(CS);
    return TryToFix;
}
#endif //MEDIAINFO_FIXITY

} //NameSpace
