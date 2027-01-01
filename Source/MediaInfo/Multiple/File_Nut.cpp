/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Source: http://svn.mplayerhq.hu/nut/docs/nut.txt?view=markup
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
#if defined(MEDIAINFO_NUT_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Nut.h"
#if defined(MEDIAINFO_AC3_YES)
    #include "MediaInfo/Audio/File_Ac3.h"
#endif
#if defined(MEDIAINFO_DTS_YES)
    #include "MediaInfo/Audio/File_Dts.h"
#endif
#if defined(MEDIAINFO_MPEGA_YES)
    #include "MediaInfo/Audio/File_Mpega.h"
#endif
#include "MediaInfo/MediaInfo_Config.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Const
//***************************************************************************

//---------------------------------------------------------------------------
namespace Elements
{
    const int64u main       =0x4E4D7A561F5F04ADLL;
    const int64u stream     =0x4E5311405BF2F9DBLL;
    const int64u syncpoint  =0x4E4BE4ADEECA4569LL;
    const int64u index      =0x4E58DD672F23E64ELL;
    const int64u info       =0x4E49AB68B596BA78LL;
}

//---------------------------------------------------------------------------
namespace FrameFlags
{
    const int64u coded_pts  =1<<3;
    const int64u stream_id  =1<<4;
    const int64u size_msb   =1<<5;
    const int64u checksum   =1<<6;
    const int64u reserved   =1<<7;
    const int64u sm_data    =1<<8;
    const int64u header_idx =1<<10;
    const int64u match_time =1<<11;
    const int64u coded      =1<<12;
    const int64u invalid    =1<<13;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Nut::Streams_Finish()
{
    for (const auto& Stream : Streams)
    {
        const auto Parser=Stream.second.Parser.get();
        if (!Parser)
            continue;
        Finish(Parser);
        Merge(*Parser, Stream.second.StreamKind, 0, Stream.second.StreamPos);
    }
}

//***************************************************************************
// Buffer
//***************************************************************************

//---------------------------------------------------------------------------
void File_Nut::FileHeader_Parse()
{
    //Parsing
    Element_Begin1("Nut header");
    std::string file_id_string;
    int8u file_id_string_zero;
    Get_String(24, file_id_string,                               "file_id_string");
    Get_B1 (file_id_string_zero,                                 "file_id_string zero");
    Element_End0();

    FILLING_BEGIN();
        //Integrity
        if (file_id_string!="nut/multimedia container" || file_id_string_zero)
        {
            Reject("Nut");
            return;
        }

        //Filling
        Accept("Nut");

        Fill(Stream_General, 0, General_Format, "Nut");
    FILLING_END();
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Nut::Header_Parse()
{
    DataMustAlwaysBeComplete=true;

    if (IndexPtr_IsExpected)
    {
        //End of the file
        Header_Fill_Code(0, "index_ptr");
        Header_Fill_Size(12);
        return;
    }

    //Parsing
    int8u  N;
    Peek_B1(N);
    if (N==0x4E) //'N'
    {
        //Header
        int64u startcode, forward_ptr;
        Get_B8(startcode,                                       "startcode");
        Get_VS(forward_ptr,                                     "forward_ptr");
        if (forward_ptr>4096)
            Skip_B4(                                            "header_checksum");

        Header_Fill_Code2(startcode, To_Text(startcode, 16)); //Quick filling for CC8 with text
        Header_Fill_Size(Element_Offset+forward_ptr); //4 for cheksum

    }
    else if (!Frames_AreNeeded() || !Frame_Header_Parse())
    {
        //Frame, not parsed
        if (Element_IsWaitingForMoreData())
            return;
        Header_Fill_Code(0, "Frame");
        Header_Fill_Size(Buffer_Size-Buffer_Offset);
    }
}

//---------------------------------------------------------------------------
bool File_Nut::Frame_Header_Parse()
{
    if (Buffer_Size-Buffer_Offset<128 && File_Offset+Buffer_Size<File_Size) //More than the usual size of this header
    {
        Element_WaitForMoreData();
        return false;
    }

    //Parsing
    int64u data_size_msb=0;
    int8u frame_code;
    Get_B1 (frame_code,                                         "frame_code");
    Frame=FrameCodes[frame_code];
    if (Frame.flags&FrameFlags::coded)
    {
        int64u coded_flags;
        Get_VS (coded_flags,                                    "coded_flags");
        Frame.flags^=coded_flags;
    }
    if (Frame.flags&FrameFlags::stream_id)
        Get_VS (Frame.stream_id,                                "stream_id");
    if (Frame.flags&FrameFlags::coded_pts)
        Skip_VS(                                                "coded_pts");
    if (Frame.flags&FrameFlags::size_msb)
        Get_VS (data_size_msb,                                  "data_size_msb");
    if (Frame.flags&FrameFlags::match_time)
        Skip_VS(                                                "match_time_delta");
    if (Frame.flags&FrameFlags::header_idx)
        Get_VS (Frame.header_idx,                               "header_idx");
    if (Frame.flags&FrameFlags::reserved)
        Get_VS (Frame.reserved_count,                           "frame_res");
    for (int64u i=0; i<Frame.reserved_count && Element_Offset<Element_Size; i++)
        Skip_VS(                                                "reserved");
    if (Frame.flags&FrameFlags::checksum)
        Skip_B4(                                                "checksum");

    //Coherency
    const auto Remain=File_Size-(File_Offset+Buffer_Offset);
    if (!Element_IsOK() || (Frame.flags&FrameFlags::invalid) || Streams.find(Frame.stream_id)==Streams.end() || Frame.data_size_lsb>Remain || (Frame.data_size_mul && data_size_msb>Remain/Frame.data_size_mul))
    {
        FrameCodes.clear(); //The position of the next frame is unknown
        return false;
    }
    auto data_size=Frame.data_size_lsb+Frame.data_size_mul*data_size_msb;
    if (data_size>4096)
        Frame.header_idx=0;
    if (Frame.header_idx>=ElisionHeaders.size() || data_size<ElisionHeaders[(size_t)Frame.header_idx].size())
    {
        FrameCodes.clear();
        return false;
    }
    data_size-=ElisionHeaders[(size_t)Frame.header_idx].size();

    DataMustAlwaysBeComplete=Parser_IsNeeded(Streams[Frame.stream_id].Parser.get()); //Else the frame is skipped
    Header_Fill_Code(1, "Frame");
    Header_Fill_Size(Element_Offset+data_size);
    return true;
}

//---------------------------------------------------------------------------
void File_Nut::Data_Parse()
{
    #define ELEMENT_CASE(_NAME) \
        case Elements::_NAME : _NAME(); break;

    //Parsing
    if (IndexPtr_IsExpected)
    {
        //Size of the index, which is the last element of the file
        int64u index_ptr;
        Get_B8 (index_ptr,                                      "index_ptr");
        Skip_B4(                                                "checksum");
        IndexPtr_IsExpected=false;
        if (index_ptr>12 && index_ptr<File_Size-25) //25 is the size of the file header
            GoToFromEnd(index_ptr, "Nut");
        else
            Finish("Nut");
        return;
    }
    if (!Element_Code)
    {
        Skip_XX(Element_Size,                                   "Data");
        Index_Search();
        return;
    }
    if (Element_Code==1)
    {
        frame();
        if (!Frames_AreNeeded())
            Index_Search();
        return;
    }
    if (Element_Size < 4)
    {
        Skip_XX(Element_Size,                                   "Unknown");
        return;
    }
    Element_Size-=4;
    #ifndef __BORLANDC__
        switch (Element_Code)
    #else //__BORLANDC__
        switch (Element_Code&0xFFFFFFFF) //Borland does not like int64u for const?
    #endif //__BORLANDC__
    {
        ELEMENT_CASE(main);
        ELEMENT_CASE(stream);
        ELEMENT_CASE(syncpoint);
        ELEMENT_CASE(index);
        ELEMENT_CASE(info);
        default : Skip_XX(Element_Size,                         "Data");
    }

    Element_Size+=4;
    if (Element_Offset+4!=Element_Size)
        Skip_XX(Element_Size - 4 - Element_Offset,              "Unknown");
    Skip_B4(                                                    "cheksum");
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Nut::main()
{
    Element_Name("main");

    //Headers may be repeated
    FrameCodes.clear();
    ElisionHeaders.clear();

    //Parsing
    int64u version, time_base_count;
    Get_VS (version,                                            "version");
    if (version>3)
        Skip_VS(                                                "minor_version");
    Skip_VS(                                                    "stream_count");
    Skip_VS(                                                    "max_distance");
    Get_VS (time_base_count,                                    "time_base_count");
    Loop_CheckValue(time_base_count, 2, "time_base_count");
    TimeBases.clear();
    for(int64u i=0; i<time_base_count; i++)
    {
        int64u time_base_num, time_base_denom;
        Get_VS (time_base_num,                                  "time_base_num");
        Get_VS (time_base_denom,                                "time_base_denom");
        TimeBases.push_back({time_base_num, time_base_denom});
    }
    int64u tmp_mul=1, tmp_stream=0, tmp_head_idx=0;
    std::vector<frame_item> FrameCodes_Temp;
    FrameCodes_Temp.reserve(256);

    for(int16u i=0; i<256;)
    {
        if (Element_Offset>=Element_Size)
        {
            Trusted_IsNot("frame codes not valid");
            break;
        }
        int64u tmp_flag, tmp_fields, tmp_size, tmp_res, count;
        Get_VS (tmp_flag,                                       "tmp_flag");
        Get_VS (tmp_fields,                                     "tmp_fields");
        Loop_CheckValue(tmp_fields, 1, "tmp_fields"); //1 value per field
        if(tmp_fields>0)
            Skip_VS(                                            "tmp_pts"); //TODO: signed
        if(tmp_fields>1)
            Get_VS (tmp_mul,                                    "tmp_mul");
        if(tmp_fields>2)
            Get_VS (tmp_stream,                                 "tmp_stream");
        if(tmp_fields>3)
            Get_VS (tmp_size,                                   "tmp_size");
        else
            tmp_size=0;
        if(tmp_fields>4)
            Get_VS (tmp_res,                                    "tmp_res");
        else
            tmp_res=0;
        if(tmp_fields>5)
            Get_VS(count,                                       "count");
        else
            count=tmp_mul-tmp_size;
        if(tmp_fields>6)
            Skip_VS(                                            "tmp_match"); //TODO: signed
        if(tmp_fields>7)
            Get_VS (tmp_head_idx,                               "tmp_head_idx");
        for(int64u j=8; j<tmp_fields; j++)
            Skip_VS(                                            "tmp_reserved[i]");
        if (!count)
        {
            Trusted_IsNot("count not valid");
            break; //No progress
        }

        for(int64u j=0; j<count && i<256; j++, i++)
        {
            if (i == 'N')
            {
                FrameCodes_Temp.push_back({FrameFlags::invalid, 0, 0, 0, 0, 0});
                j--;
                continue;
            }
            //pts_delta[i]= tmp_pts;
            FrameCodes_Temp.push_back({tmp_flag, tmp_stream, tmp_mul, tmp_size+j, tmp_res, tmp_head_idx});
        }
    }
    ElisionHeaders.resize(1); //The first one is empty
    if (Element_Offset<Element_Size)
    {
        int64u header_count_minus1;
        Get_VS (header_count_minus1,                            "header_count_minus1");
        for (int64u i=0; i<header_count_minus1 && Element_Offset<Element_Size; i++)
        {
            int64u elision_header_length;
            string elision_header;
            Get_VS (elision_header_length,                      "elision_header length");
            if (elision_header_length>Element_Size-Element_Offset)
            {
                Trusted_IsNot("elision_header length not valid");
                break;
            }
            elision_header.assign((const char*)Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)elision_header_length);
            Skip_XX(elision_header_length,                      "elision_header");
            ElisionHeaders.push_back(elision_header);
        }
    }
    if (version>3 && Element_Offset<Element_Size)
        Skip_VS(                                                "main_flags");

    FILLING_BEGIN();
        if (FrameCodes_Temp.size()==256)
            FrameCodes=std::move(FrameCodes_Temp);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Nut::stream()
{
    Element_Name("stream");

    //Parsing
    int64u stream_id, stream_class, fourcc_length, codec_specific_data_length;
    int64u width=0, height=0, sample_width=0, sample_height=0, samplerate_num=0, samplerate_denom=0, channel_count=0;
    int32u fourcc=0;
    Get_VS (stream_id,                                          "stream_id");
    Get_VS (stream_class,                                       "stream_class");
    Get_VS (fourcc_length,                                      "fourcc length");
    switch (fourcc_length)
    {
        case 2 :
            {
                int16u fourcc2;
                Get_C2 (fourcc2,                                "fourcc");
                fourcc=((int32u)fourcc2)<<16;
            }
            break;
        case 4 : Get_C4 (fourcc,                                "fourcc"); break;
        default: Skip_XX(fourcc_length,                         "fourcc");
    }
    Skip_VS(                                                    "time_base_id");
    Skip_VS(                                                    "msb_pts_shift");
    Skip_VS(                                                    "max_pts_distance");
    Skip_VS(                                                    "decode_delay");
    Skip_VS(                                                    "stream_flags");
    Get_VS (codec_specific_data_length,                         "codec_specific_data length");
    bool IsAss=false;
    if (fourcc==0x53534100 && codec_specific_data_length<=Element_Size-Element_Offset) //SSA, also used for ASS
        IsAss=string((const char*)Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)codec_specific_data_length).find("[V4+ Styles]")!=string::npos;
    Skip_XX(codec_specific_data_length,                         "codec_specific_data");
    switch (stream_class)
    {
        case 0 : //video
            {
                Get_VS (width,                                  "width");
                Get_VS (height,                                 "height");
                Get_VS (sample_width,                           "sample_width");
                Get_VS (sample_height,                          "sample_height");
                Skip_VS(                                        "colorspace_type");
            }
            break;
        case 1 : //audio
            {
                Get_VS (samplerate_num,                         "samplerate_num");
                Get_VS (samplerate_denom,                       "samplerate_denom");
                Get_VS (channel_count,                          "channel_count");
            }
            break;
        case 2 : //subtitles
            {
            }
            break;
        case 3 : //userdata
            {
            }
            break;
        default: ;
    }

    if (Element_Offset!=Element_Size)
        Skip_XX(Element_Size - Element_Offset,                  "Data");

    FILLING_BEGIN();
        if (Streams.find(stream_id)!=Streams.end())
            return; //Headers may be repeated
        stream_t StreamKind;
        switch (stream_class)
        {
            case 0 : StreamKind=Stream_Video; break;
            case 1 : StreamKind=Stream_Audio; break;
            case 2 : StreamKind=Stream_Text; break;
            default: StreamKind=Stream_Other;
        }
        Stream_Prepare(StreamKind);
        auto& Stream=Streams[stream_id];
        Stream.StreamKind=StreamKind;
        Stream.StreamPos=StreamPos_Last;
        Fill(StreamKind, StreamPos_Last, General_ID, stream_id);
        Codec_Fill(StreamKind, StreamPos_Last, fourcc);
        if (IsAss)
            Fill(Stream_Text, StreamPos_Last, Text_Format, "ASS", Unlimited, true, true);
        if (width)
            Fill(Stream_Video, StreamPos_Last, Video_Width, width, 10, true);
        if (height)
            Fill(Stream_Video, StreamPos_Last, Video_Height, height, 10, true);
        if (sample_width && sample_height)
            Fill(Stream_Video, StreamPos_Last, Video_PixelAspectRatio, ((float64)sample_width)/sample_height, 3, true);
        if (samplerate_num && samplerate_denom)
            Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, (samplerate_num+samplerate_denom/2)/samplerate_denom, 10, true);
        if (channel_count)
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, channel_count, 10, true);
        if (StreamKind==Stream_Audio && Retrieve_Value(Stream_Audio, StreamPos_Last, Audio_Format)=="PCM")
            Fill(Stream_Audio, StreamPos_Last, Audio_BitRate, Retrieve_Value(Stream_Audio, StreamPos_Last, Audio_SamplingRate).To_int64u()*channel_count*Retrieve_Value(Stream_Audio, StreamPos_Last, Audio_BitDepth).To_int64u(), 10, true);
        Stream.Parser.reset(Parser_Create(StreamKind, StreamPos_Last));
        if (Stream.Parser)
            Open_Buffer_Init(Stream.Parser.get());
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Nut::syncpoint()
{
    Element_Name("syncpoint");

    //Parsing
    Skip_XX(Element_Size,                                        "Data");
}

//---------------------------------------------------------------------------
void File_Nut::index()
{
    Element_Name("index");

    //Parsing
    int64u max_pts;
    Get_VS (max_pts,                                            "max_pts");
    Skip_XX(Element_Size-Element_Offset,                        "Data");

    FILLING_BEGIN();
        if (!TimeBases.empty())
        {
            const auto& TimeBase=TimeBases[(size_t)(max_pts%TimeBases.size())];
            max_pts/=TimeBases.size();
            if (TimeBase.second)
                Fill(Stream_General, 0, General_Duration, (Variant(max_pts)*TimeBase.first*1000/TimeBase.second).WithDecimals(0), true); //Time stamp of the last frame
        }
        Finish("Nut"); //This is the last element
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Nut::info()
{
    Element_Name("info");

    //Parsing
    int64u stream_id_plus1, chapter_id, count;
    Get_VS (stream_id_plus1,                                    "stream_id_plus1");
    Get_VS (chapter_id,                                         "chapter_id");
    Skip_VS(                                                    "chapter_start");
    Skip_VS(                                                    "chapter_len");
    Get_VS (count,                                              "count");
    for (int64u i=0; i<count && Element_Offset<Element_Size; i++)
    {
        Element_Begin1("field");
        int64u length, type;
        string name, value;
        Get_VS (length,                                         "name length");
        Get_UTF8(length, name,                                  "name");
        Get_VS (type,                                           "type or value");
        switch (type) //Signed: 2 is for -1, 4 for -2, 6 for -3, 8 for -4...
        {
            case 2 :
            case 4 :
                    if (type==4)
                    {
                        Get_VS (length,                         "type length");
                        Skip_UTF8(length,                       "type");
                    }
                    Get_VS (length,                             "value length");
                    Get_UTF8(length, value,                     "value");
                    if (type==4)
                        value.clear(); //Binary or unknown
                    break;
            case 6 :
            case 8 :
                    Skip_VS(                                    "value");
                    break;
            default:
                    if (!(type&1) && type)
                        Skip_VS(                                "numerator");
        }
        Element_Info1(name);
        Element_End0();

        FILLING_BEGIN();
            if (value.empty() || chapter_id)
                continue;
            stream_t StreamKind=Stream_General;
            size_t StreamPos=0;
            if (stream_id_plus1)
            {
                const auto Stream=Streams.find(stream_id_plus1-1);
                if (Stream==Streams.end())
                    continue;
                StreamKind=Stream->second.StreamKind;
                StreamPos=Stream->second.StreamPos;
            }
            const auto Name=Text_LowerCase(name);
            if (Name=="r_frame_rate")
            {
                const auto Slash=value.find('/');
                const auto Num=Variant(value.substr(0, Slash)).To_float64();
                const auto Den=Slash==string::npos?1:Variant(value.substr(Slash+1)).To_float64();
                if (StreamKind==Stream_Video && Num>0 && Den>0 && Num/Den<1000) //Else it is a time base
                    Fill(Stream_Video, StreamPos, Video_FrameRate, Num/Den, 3, true);
            }
            else if (Name=="disposition")
            {
                if (value=="default")
                    Fill(StreamKind, StreamPos, "Default", "Yes", Unlimited, true, true);
                else if (value=="forced")
                    Fill(StreamKind, StreamPos, "Forced", "Yes", Unlimited, true, true);
            }
            else if (Name=="language" || Name=="x-language")
            {
                if (StreamKind!=Stream_General)
                    Fill(StreamKind, StreamPos, "Language", value, true);
            }
            else if (Name=="title")
                Fill(StreamKind, StreamPos, "Title", value);
            else if (Name=="encoder")
                Fill(StreamKind, StreamPos, StreamKind==Stream_General?"Encoded_Application":"Encoded_Library", value);
            else if (StreamKind==Stream_General)
            {
                     if (Name=="author" || Name=="artist")
                    Fill(Stream_General, 0, General_Performer, value);
                else if (Name=="description")
                    Fill(Stream_General, 0, General_Description, value);
                else if (Name=="copyright")
                    Fill(Stream_General, 0, General_Copyright, value);
                else if (Name=="comment")
                    Fill(Stream_General, 0, General_Comment, value);
                else if (Name!="uses" && Name!="depends" && Name!="replaces")
                    Fill(Stream_General, 0, name.c_str(), value);
            }
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Nut::frame()
{
    Element_Info1(Frame.stream_id);

    if (!Element_IsComplete_Get()) //No parser needs it
    {
        Skip_XX(Element_TotalSize_Get(),                        "Data");
        return;
    }

    //Parsing
    if (Frame.flags&FrameFlags::sm_data)
    {
        frame_side_data();
        frame_side_data();
    }
    const auto Parser=Streams[Frame.stream_id].Parser.get();
    if (!Parser_IsNeeded(Parser) || !Element_IsOK())
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }
    const auto& ElisionHeader=ElisionHeaders[(size_t)Frame.header_idx];
    if (ElisionHeader.empty())
        Open_Buffer_Continue(Parser);
    else
    {
        const auto Data=ElisionHeader+string((const char*)Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size-Element_Offset));
        Open_Buffer_Continue(Parser, (const int8u*)Data.c_str(), Data.size());
        Element_Offset=Element_Size;
    }
}

//---------------------------------------------------------------------------
void File_Nut::frame_side_data()
{
    Element_Begin1("Side data or metadata");
    int64u count;
    Get_VS (count,                                              "count");
    for (int64u i=0; i<count && Element_Offset<Element_Size; i++)
    {
        int64u length, type;
        Get_VS (length,                                         "name length");
        Skip_UTF8(length,                                       "name");
        Get_VS (type,                                           "type or value");
        switch (type) //See info()
        {
            case 4 :
                    Get_VS (length,                             "type length");
                    Skip_UTF8(length,                           "type");
                    //Fall through
            case 2 :
                    Get_VS (length,                             "value length");
                    Skip_XX(length,                             "value");
                    break;
            default:
                    if (!(type&1) && type)
                        Skip_VS(                                "value or numerator");
        }
    }
    Element_End0();
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
File__Analyze* File_Nut::Parser_Create(stream_t StreamKind, size_t StreamPos)
{
    if (StreamKind!=Stream_Audio)
        return nullptr;
    const auto Format=Retrieve_Value(Stream_Audio, StreamPos, Audio_Format).To_UTF8();
    #if defined(MEDIAINFO_MPEGA_YES)
        if (Format=="MPEG Audio")
        {
            auto Parser=new File_Mpega;
            Parser->FrameIsAlwaysComplete=true;
            return Parser;
        }
    #endif
    #if defined(MEDIAINFO_AC3_YES)
        if (Format=="AC-3" || Format=="E-AC-3")
            return new File_Ac3;
    #endif
    #if defined(MEDIAINFO_DTS_YES)
        if (Format=="DTS")
            return new File_Dts;
    #endif
    return nullptr;
}

//---------------------------------------------------------------------------
bool File_Nut::Frames_AreNeeded() const
{
    if (FrameCodes.empty() || Index_IsSearched || File_Offset+Buffer_Offset>=16*1024*1024)
        return false;
    for (const auto& Stream : Streams)
        if (Parser_IsNeeded(Stream.second.Parser.get()))
            return true;
    return false;
}

//---------------------------------------------------------------------------
bool File_Nut::Parser_IsNeeded(const File__Analyze* Parser)
{
    return Parser && !Parser->Status[IsFilled] && !Parser->Status[IsFinished];
}

//---------------------------------------------------------------------------
void File_Nut::Index_Search()
{
    //The index is at the end of the file
    if (!Index_IsSearched && File_Size>=25+12)
    {
        Index_IsSearched=true;
        IndexPtr_IsExpected=true;
        GoToFromEnd(12, "Nut");
    }
    else
        Finish("Nut");
}

//---------------------------------------------------------------------------
void File_Nut::Codec_Fill(stream_t StreamKind, size_t StreamPos, int32u fourcc)
{
    if (!fourcc)
        return;

    //Format tag of WAV, in little-endian
    if (StreamKind==Stream_Audio && !(fourcc&0xFFFF))
    {
        CodecID_Fill(To_Text(((fourcc>>24)|(fourcc>>8))&0xFFFF, 16), Stream_Audio, StreamPos, InfoCodecID_Format_Riff);
        return;
    }

    const auto CodecID=To_Text_CC4(fourcc);
    switch (StreamKind)
    {
        case Stream_Video:
            CodecID_Fill(CodecID, Stream_Video, StreamPos, MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Riff, CodecID).empty()?InfoCodecID_Format_Mpeg4:InfoCodecID_Format_Riff);
            break;
        case Stream_Audio:
            {
                //PCM: "P", kind of sample, interleaved ("D") or planar ("P"), bit depth, in the order of the endianness
                const bool IsLittle=(fourcc>>24)=='P';
                const int8u Kind=(int8u)(IsLittle?(fourcc>>16):(fourcc>>8));
                const int8u Layout=(int8u)(IsLittle?(fourcc>>8):(fourcc>>16));
                const int8u BitDepth=(int8u)(IsLittle?fourcc:(fourcc>>24));
                if ((IsLittle || (fourcc&0xFF)=='P') && (Kind=='S' || Kind=='U' || Kind=='F') && (Layout=='D' || Layout=='P') && BitDepth && BitDepth<=64)
                {
                    Fill(Stream_Audio, StreamPos, Audio_Format, "PCM");
                    Fill(Stream_Audio, StreamPos, Audio_CodecID, IsLittle?(CodecID.substr(0, 3)+'['+To_Text(BitDepth)+']'):('['+To_Text(BitDepth)+']'+To_Text_CC3(fourcc&0xFFFFFF)));
                    if (BitDepth>8)
                        Fill(Stream_Audio, StreamPos, Audio_Format_Settings_Endianness, IsLittle?"Little":"Big");
                    if (Kind=='F')
                        Fill(Stream_Audio, StreamPos, Audio_Format_Profile, "Float");
                    else
                        Fill(Stream_Audio, StreamPos, Audio_Format_Settings_Sign, Kind=='S'?"Signed":"Unsigned");
                    Fill(Stream_Audio, StreamPos, Audio_BitDepth, BitDepth);
                    Fill(Stream_Audio, StreamPos, Audio_BitRate_Mode, "CBR");
                }
                else
                    CodecID_Fill(CodecID, Stream_Audio, StreamPos, InfoCodecID_Format_Mpeg4);
            }
            break;
        case Stream_Text:
            Fill(Stream_Text, StreamPos, Text_CodecID, CodecID);
            switch (fourcc)
            {
                case 0x41535300: Fill(Stream_Text, StreamPos, Text_Format, "ASS"); break; //ASS
                case 0x53534100: Fill(Stream_Text, StreamPos, Text_Format, "SSA"); break; //SSA
                case 0x55544638: Fill(Stream_Text, StreamPos, Text_Format, "UTF-8"); break; //UTF8
                case 0x44564453: Fill(Stream_Text, StreamPos, Text_Format, "VobSub"); break; //DVDS
                case 0x44564253: Fill(Stream_Text, StreamPos, Text_Format, "DVB Subtitle"); break; //DVBS
                case 0x44564254: Fill(Stream_Text, StreamPos, Text_Format, "Teletext"); break; //DVBT
                default:;
            }
            break;
        default:
            Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_CodecID), CodecID);
    }
}

}

#endif //MEDIAINFO_NUT_YES

