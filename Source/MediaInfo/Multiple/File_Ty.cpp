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
#if defined(MEDIAINFO_TY_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Ty.h"
#if defined(MEDIAINFO_MPEGV_YES)
    #include "MediaInfo/Video/File_Mpegv.h"
#endif
#if defined(MEDIAINFO_MPEGA_YES)
    #include "MediaInfo/Audio/File_Mpega.h"
#endif
#if defined(MEDIAINFO_AC3_YES)
    #include "MediaInfo/Audio/File_Ac3.h"
#endif
#if defined(MEDIAINFO_EIA608_YES)
    #include "MediaInfo/Text/File_Eia608.h"
#endif
#include "MediaInfo/File_Unknown.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ThirdParty/tfsxml/tfsxml.h"
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
static const int32u Ty_Chunk_Size=0x20000;
static const int32u Ty_FileId=0xF5467ABD;

//---------------------------------------------------------------------------
static bool Ty_IsMaster(const int8u* Buffer, size_t Buffer_Size)
{
    return Buffer_Size>=12 && BigEndian2int32u(Buffer)==Ty_FileId && BigEndian2int32u(Buffer+8)==Ty_Chunk_Size;
}

//---------------------------------------------------------------------------
const char* Ty_Record_Name(int8u Type)
{
    switch (Type)
    {
        case 0x01 : return "Closed captions (field 1)";
        case 0x02 : return "Closed captions (field 2)";
        case 0xC0 : return "Audio";
        case 0xE0 : return "Video";
        default   : return "Unknown";
    }
}

//---------------------------------------------------------------------------
//Value of the type attribute of the current XML element
static string Ty_Xml_Type(tfsxml_string& p)
{
    tfsxml_string n={}, v={};
    while (!tfsxml_attr(&p, &n, &v))
        if (!tfsxml_strcmp_charp(n, "type"))
            return tfsxml_decode(v);
    return string();
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Ty::File_Ty()
:File__Analyze()
{
    //Configuration
    ParserName="TY";
}

//---------------------------------------------------------------------------
File_Ty::~File_Ty()
{
    for (auto& Stream : Streams)
        delete Stream.Parser;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Ty::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "TY");
}

//---------------------------------------------------------------------------
void File_Ty::Streams_Finish()
{
    for (size_t Pos=0; Pos<Stream_Pos_Max; Pos++)
    {
        auto& Stream=Streams[Pos];
        if (!Stream.Parser || !Stream.Parser->Status[IsAccepted])
            continue;
        Fill(Stream.Parser);
        Finish(Stream.Parser);

        if (Pos>=Stream_Pos_Caption1)
        {
            for (size_t Pos2=0; Pos2<Stream.Parser->Count_Get(Stream_Text); Pos2++)
            {
                Stream_Prepare(Stream_Text);
                Merge(*Stream.Parser, Stream_Text, Pos2, StreamPos_Last);
                Fill(Stream_Text, StreamPos_Last, Text_ID, Stream.Parser->Retrieve(Stream_Text, Pos2, Text_ID), true);
            }
            continue;
        }

        stream_t StreamKind=Pos==Stream_Pos_Video?Stream_Video:Stream_Audio;
        if (!Stream.Parser->Count_Get(StreamKind))
            continue;
        Stream_Prepare(StreamKind);
        Merge(*Stream.Parser, StreamKind, 0, StreamPos_Last);

        //Timing from the PES time stamps
        if (Stream.PTS_Begin!=(int64u)-1)
        {
            Fill(StreamKind, StreamPos_Last, Fill_Parameter(StreamKind, Generic_Delay), (Variant(Stream.PTS_Begin)/90).WithDecimals(6), true);
            Fill(StreamKind, StreamPos_Last, Fill_Parameter(StreamKind, Generic_Delay_Source), "Container", Unlimited, true, true);
            if (Stream.PTS_End>Stream.PTS_Begin)
            {
                Variant Duration=Variant(Stream.PTS_End-Stream.PTS_Begin)/90; //Exact, rounded only when it is filled
                if (StreamKind==Stream_Video)
                {
                    const Variant FrameRate=Retrieve_Value(Stream_Video, StreamPos_Last, Video_FrameRate);
                    if (FrameRate.To_float64())
                        Duration=Duration+Variant(1000)/FrameRate;
                }
                else
                {
                    const Variant SamplesPerFrame=Retrieve_Value(Stream_Audio, StreamPos_Last, Audio_SamplesPerFrame);
                    const Variant SamplingRate=Retrieve_Value(Stream_Audio, StreamPos_Last, Audio_SamplingRate);
                    if (SamplesPerFrame.To_float64() && SamplingRate.To_float64())
                        Duration=Duration+SamplesPerFrame*1000/SamplingRate;
                }
                Fill(StreamKind, StreamPos_Last, Fill_Parameter(StreamKind, Generic_Duration), Duration.WithDecimals(0), true);
                if (StreamKind==Stream_Video)
                {
                    //Computed by the video parser from the parsed part only
                    Clear(Stream_Video, StreamPos_Last, Video_FrameCount);
                    Clear(Stream_Video, StreamPos_Last, Video_StreamSize);
                    Clear(Stream_Video, StreamPos_Last, Video_BitRate);
                }
            }
        }
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Ty::FileHeader_Begin()
{
    if (Buffer_Size<12)
        return false; //Must wait for more data
    if (!Ty_IsMaster(Buffer, Buffer_Size))
    {
        Reject();
        return false;
    }

    Stream_Begin=File_Offset;
    Stream_End=File_Size;
    if (Stream_Size!=(int64u)-1 && Stream_Size<Stream_End-Stream_Begin)
        Stream_End=Stream_Begin+Stream_Size;
    return true;
}

//---------------------------------------------------------------------------
void File_Ty::FileHeader_Parse()
{
    Accept();

    if (!Showing.empty())
    {
        Showing_Parse();
        Showing.clear();
    }
}

//---------------------------------------------------------------------------
void File_Ty::Showing_Parse()
{
    tfsxml_string p={}, b={}, v={};
    if (tfsxml_init(&p, Showing.data(), (unsigned)Showing.size(), 0))
        return;
    while (!tfsxml_next(&p, &b))
    {
        if (tfsxml_strcmp_charp(b, "Object"))
            continue;
        string StartDate, StartTime;
        if (tfsxml_enter(&p))
            break;
        while (!tfsxml_next(&p, &b))
        {
            if (!tfsxml_strcmp_charp(b, "SubObject"))
            {
                if (Ty_Xml_Type(p)!="Showing" || tfsxml_enter(&p))
                    continue;
                while (!tfsxml_next(&p, &b))
                {
                    if (tfsxml_strcmp_charp(b, "Object"))
                        continue;
                    string Type=Ty_Xml_Type(p);
                    if ((Type!="Program" && Type!="Station") || tfsxml_enter(&p))
                        continue;
                    while (!tfsxml_next(&p, &b))
                    {
                        size_t Parameter;
                        if (Type=="Program" && !tfsxml_strcmp_charp(b, "Title"))
                            Parameter=General_Title;
                        else if (Type=="Program" && !tfsxml_strcmp_charp(b, "Description"))
                            Parameter=General_Description;
                        else if (Type=="Station" && !tfsxml_strcmp_charp(b, "Name"))
                            Parameter=General_ServiceName;
                        else
                            continue;
                        if (!tfsxml_value(&p, &v))
                            Fill(Stream_General, 0, Parameter, Ztring().From_UTF8(tfsxml_decode(v)), true);
                    }
                }
            }
            else if (!tfsxml_strcmp_charp(b, "StartDate"))
            {
                if (!tfsxml_value(&p, &v))
                    StartDate=tfsxml_decode(v);
            }
            else if (!tfsxml_strcmp_charp(b, "StartTime"))
            {
                if (!tfsxml_value(&p, &v))
                    StartTime=tfsxml_decode(v);
            }
        }

        //Recording date, in days and seconds since 1970
        int64u Days=Ztring().From_UTF8(StartDate).To_int64u();
        int64u Seconds=Ztring().From_UTF8(StartTime).To_int64u();
        if (Days && Seconds<86400)
        {
            Ztring Time=Ztring().Date_From_Seconds_1970((int32u)(Days*86400+Seconds));
            if (!Time.empty())
            {
                Time.FindAndReplace(__T("UTC "), __T(""));
                Time+=__T(" UTC");
                Fill(Stream_General, 0, General_Recorded_Date, Time);
            }
        }
        break;
    }
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Ty::Header_Parse()
{
    int64u Pos=File_Offset+Buffer_Offset;
    int64u Size=Ty_Chunk_Size;
    if (Pos+Size>Stream_End)
        Size=Pos<Stream_End?(Stream_End-Pos):min(File_Size-Pos, Size);
    bool IsMaster=Ty_IsMaster(Buffer+Buffer_Offset, Buffer_Size-Buffer_Offset);
    Header_Fill_Code(IsMaster?1:0, IsMaster?"Master chunk":"Chunk");
    Header_Fill_Size(Size);
}

//---------------------------------------------------------------------------
void File_Ty::Data_Parse()
{
    int64u Pos=File_Offset+Buffer_Offset;
    if (Pos>=Stream_End)
    {
        Skip_XX(Element_Size,                                   "Data after the TY stream");
        Finish();
        return;
    }

    if (Element_Code)
        Master();
    else
        Chunk();

    //End of the TY stream
    if (Pos+Element_Size>=(Jumped?Jump_End:Stream_End))
    {
        //Only data from a previous recording at the end, trying before
        if (Jumped && !Jump_IsValid && Jump_Target>Jump_Begin && Jump_Count<16)
        {
            Jump_Count++;
            Jump_End=Jump_Target;
            Jump_Target=Jump_Target-Jump_Begin>4*Ty_Chunk_Size?(Jump_Target-4*Ty_Chunk_Size):Jump_Begin;
            GoTo(Jump_Target);
            return;
        }
        Finish();
        return;
    }

    //Jump to the end for the last time stamps
    Chunk_Count++;
    if (!Jumped && Config->ParseSpeed<1.0)
    {
        auto Stream_IsFilled=[](const stream& Stream) {return !Stream.Parser || Stream.Parser->Status[IsFilled];};
        if (Chunk_Count>=64 || (Chunk_Count>=16 && Streams[Stream_Pos_Video].Parser && Stream_IsFilled(Streams[Stream_Pos_Video]) && Stream_IsFilled(Streams[Stream_Pos_Audio])))
        {
            Jumped=true;
            Jump_Begin=Pos+Element_Size;
            Jump_End=Stream_End;
            int64u Chunks=(Stream_End-Stream_Begin)/Ty_Chunk_Size;
            Jump_Target=Stream_Begin+(Chunks>4?(Chunks-4):0)*Ty_Chunk_Size;
            if (Jump_Target>Jump_Begin)
                GoTo(Jump_Target);
            else
            {
                Jump_Target=Jump_Begin;
                Jump_IsValid=true;
            }
        }
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Ty::Master()
{
    //Parsing
    int32u Map_Size, Table_Size;
    Skip_B4(                                                    "File ID");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Chunk size");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Get_B4 (Map_Size,                                           "Chunk map size");
    Skip_B4(                                                    "Unknown");
    Get_B4 (Table_Size,                                         "Seek table size");
    int64u Entries=(Map_Size && Map_Size<=8)?(Table_Size/(8+Map_Size)):0;
    if (Element_Offset+Entries*(8+Map_Size)>Element_Size)
        Entries=0;
    int64u TimeStamp_First=(int64u)-1, TimeStamp_Last=(int64u)-1;
    if (Entries)
    {
        Element_Begin1("Seek table");
        for (int64u i=0; i<Entries; i++)
        {
            int64u TimeStamp;
            Element_Begin1("Entry");
            Get_B8 (TimeStamp,                                  "Time stamp"); Element_Info1(Ztring().Duration_From_Milliseconds(TimeStamp/1000000));
            Skip_XX(Map_Size,                                   "Chunk map");
            Element_End0();
            if (!i)
                TimeStamp_First=TimeStamp;
            TimeStamp_Last=TimeStamp;
        }
        Element_End0();
    }
    Skip_XX(Element_Size-Element_Offset,                        "Data");

    FILLING_BEGIN();
        if (Entries>=2 && TimeStamp_Last>TimeStamp_First)
        {
            Master_TimeStamp_Last=TimeStamp_Last;
            Master_TimeStamp_Step=(TimeStamp_Last-TimeStamp_First)/(Entries-1);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Ty::Chunk()
{
    //Chunk header
    if (Element_Size<4)
    {
        Skip_XX(Element_Size,                                   "Data");
        return;
    }
    int16u Records_Count;
    if (Buffer[Buffer_Offset+3]&0x80)
    {
        Get_L2 (Records_Count,                                  "Records count");
        Skip_L2(                                                "Sequence header record");
    }
    else
    {
        int8u Records_Count8;
        Get_L1 (Records_Count8,                                 "Records count");
        Skip_L1(                                                "Sequence header record");
        Skip_L2(                                                "Unknown");
        Records_Count=Records_Count8;
    }

    //Record headers
    struct record
    {
        int64u Size;
        int8u  Type;
        int8u  SubType;
        int8u  Data[2];
        bool   IsExtended;
    };
    vector<record> Records;
    int64u Payload_Size=0;
    int64u TimeStamp_Max=0;
    if (4+(int64u)Records_Count*16<=Element_Size)
    {
        const int8u* Record_Buffer=Buffer+Buffer_Offset+4;
        Records.resize(Records_Count);
        for (int16u i=0; i<Records_Count; i++)
        {
            const int8u* B=Record_Buffer+i*16;
            auto& Record=Records[i];
            Record.Type=B[3];
            Record.SubType=B[2]&0x0F;
            Record.IsExtended=(B[0]&0x80)?true:false;
            if (Record.IsExtended)
            {
                Record.Size=0;
                Record.Data[0]=(int8u)(((B[0]&0x0F)<<4)|(B[1]>>4));
                Record.Data[1]=(int8u)(((B[1]&0x0F)<<4)|(B[2]>>4));
            }
            else
            {
                Record.Size=(((int32u)B[0]<<8|B[1])<<4)|(B[2]>>4);
                Payload_Size+=Record.Size;
                int64u TimeStamp=BigEndian2int64u(B+8);
                if (TimeStamp>TimeStamp_Max)
                    TimeStamp_Max=TimeStamp;
            }
        }
    }
    if (Records.empty() || 4+(int64u)Records_Count*16+Payload_Size>Element_Size)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        if (Element_Size==Ty_Chunk_Size)
            Trusted_IsNot("Records");
        return;
    }

    //Chunks after the end of the recording, from a previous recording, have time stamps after the ones of the seek table
    if (Master_TimeStamp_Step && TimeStamp_Max>Master_TimeStamp_Last+2*Master_TimeStamp_Step)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data from a previous recording");
        return;
    }
    if (Jumped)
        Jump_IsValid=true;

    Element_Begin1("Record headers");
    for (const auto& Record : Records)
    {
        Element_Begin1(Ty_Record_Name(Record.Type));
        BS_Begin();
        if (Record.IsExtended)
        {
            Skip_S1( 4,                                         "Flags");
            Skip_S2(16,                                         "Data");
        }
        else
            Skip_S3(20,                                         "Size");
        Skip_S1( 4,                                             "Sub-type");
        BS_End();
        Skip_B1(                                                "Type");
        Skip_B4(                                                "Unknown");
        Info_B8(TimeStamp,                                      "Time stamp"); Param_Info1(Ztring().Duration_From_Milliseconds(TimeStamp/1000000));
        Element_End0();
    }
    Element_End0();

    //Records data
    for (const auto& Record : Records)
    {
        if (Record.IsExtended)
        {
            if ((Record.Type!=0x01 && Record.Type!=0x02) || Jumped)
                continue;
            #if defined(MEDIAINFO_EIA608_YES)
                auto& Stream=Streams[Record.Type==0x01?Stream_Pos_Caption1:Stream_Pos_Caption2];
                if (!Stream.Parser)
                {
                    auto Parser=new File_Eia608();
                    Parser->cc_type=Record.Type-1;
                    Open_Buffer_Init(Parser);
                    Stream.Parser=Parser;
                }
                Open_Buffer_Continue(Stream.Parser, Record.Data, 2);
            #endif //defined(MEDIAINFO_EIA608_YES)
            continue;
        }

        Element_Begin1(Ty_Record_Name(Record.Type));
        Element_Info1(Record.SubType);
        switch (Record.Type)
        {
            case 0xC0 : Record_Pes(Stream_Pos_Audio, (Record.SubType==0x09)?0xBD:0xC0, Record.Size); break;
            case 0xE0 : Record_Pes(Stream_Pos_Video, 0xE0, Record.Size); break;
            default   : Skip_XX(Record.Size,                    "Data");
        }
        Element_End0();
    }

    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Padding");
}

//---------------------------------------------------------------------------
void File_Ty::Record_Pes(size_t Stream_Pos, int8u stream_id, int64u Size)
{
    auto& Stream=Streams[Stream_Pos];
    int64u End=Element_Offset+Size;

    //PES header
    const int8u* B=Buffer+Buffer_Offset+(size_t)Element_Offset;
    if (Size>=9 && B[0]==0x00 && B[1]==0x00 && B[2]==0x01 && (B[3]==stream_id || (Stream_Pos==Stream_Pos_Audio && (B[3]==0xBD || B[3]==0xC0))) && (B[6]&0xC0)==0x80 && 9+(int64u)B[8]<=Size)
    {
        stream_id=B[3];
        if ((B[7]&0x80) && B[8]>=5)
        {
            const int8u* P=B+9;
            int64u PTS=(((int64u)(P[0]>>1)&0x07)<<30)|((int64u)P[1]<<22)|((int64u)(P[2]>>1)<<15)|((int64u)P[3]<<7)|(P[4]>>1);
            Element_Info1(Ztring().Duration_From_Milliseconds(PTS/90));
            if (!Jumped && (Stream.PTS_Begin==(int64u)-1 || PTS<Stream.PTS_Begin))
                Stream.PTS_Begin=PTS;
            if (Stream.PTS_End==(int64u)-1 || PTS>Stream.PTS_End)
                Stream.PTS_End=PTS;
        }
        Skip_XX(9+B[8],                                         "PES header");
    }
    else if (Stream_Pos==Stream_Pos_Audio && !Stream.Parser && Size>=9 && B[0]==0x00 && B[1]==0x00 && B[2]==0x01 && B[3]==0xBD)
        stream_id=0xBD;

    //Parser
    if (!Stream.Parser)
    {
        if (Element_Offset>=End)
        {
            Element_Offset=End;
            return; //Only a PES header, no content yet
        }
        File__Analyze* Parser;
        if (Stream_Pos==Stream_Pos_Video)
        {
            #if defined(MEDIAINFO_MPEGV_YES)
                Parser=new File_Mpegv();
            #else
                Parser=new File_Unknown();
            #endif
        }
        else if (stream_id==0xBD)
        {
            #if defined(MEDIAINFO_AC3_YES)
                Parser=new File_Ac3();
            #else
                Parser=new File_Unknown();
            #endif
        }
        else
        {
            #if defined(MEDIAINFO_MPEGA_YES)
                Parser=new File_Mpega();
            #else
                Parser=new File_Unknown();
            #endif
        }
        Open_Buffer_Init(Parser);
        Stream.Parser=Parser;
    }

    //Content
    if (Jumped || Stream.Parser->Status[IsFinished])
    {
        Skip_XX(End-Element_Offset,                             "Data");
        return;
    }
    Open_Buffer_Continue(Stream.Parser, End-Element_Offset);
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_TY_YES
