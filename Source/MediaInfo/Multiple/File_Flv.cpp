/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
//
// Examples:
// http://samples.mplayerhq.hu/FLV/
//
// Reverse engineering
// http://osflash.org/documentation/amf/astypes
//
//---------------------------------------------------------------------------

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
#if defined(MEDIAINFO_FLV_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Flv.h"
#if defined(MEDIAINFO_AV1_YES)
    #include "MediaInfo/Video/File_Av1.h"
#endif
#if defined(MEDIAINFO_AVC_YES)
    #include "MediaInfo/Video/File_Avc.h"
#endif
#if defined(MEDIAINFO_HEVC_YES)
    #include "MediaInfo/Video/File_Hevc.h"
#endif
#if defined(MEDIAINFO_VP8_YES)
    #include "MediaInfo/Video/File_Vp8.h"
#endif
#if defined(MEDIAINFO_VP9_YES)
    #include "MediaInfo/Video/File_Vp9.h"
#endif
#if defined(MEDIAINFO_VVC_YES)
    #include "MediaInfo/Video/File_Vvc.h"
#endif
#if defined(MEDIAINFO_AAC_YES)
    #include "MediaInfo/Audio/File_Aac.h"
#endif
#if defined(MEDIAINFO_AC3_YES)
    #include "MediaInfo/Audio/File_Ac3.h"
#endif
#if defined(MEDIAINFO_FLAC_YES)
    #include "MediaInfo/Audio/File_Flac.h"
#endif
#if defined(MEDIAINFO_MPEGA_YES)
    #include "MediaInfo/Audio/File_Mpega.h"
#endif
#if defined(MEDIAINFO_OPUS_YES)
    #include "MediaInfo/Audio/File_Opus.h"
#endif
#if defined(MEDIAINFO_RM_YES)
    #include "MediaInfo/Multiple/File_Rm.h"
#endif
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if MEDIAINFO_EVENTS
    #include "MediaInfo/MediaInfo_Events.h"
#endif //MEDIAINFO_EVENTS
#include <algorithm>
#if MEDIAINFO_DEMUX
    #include "ThirdParty/base64/base64.h"
#endif //MEDIAINFO_DEMUX
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
static const int16u  Flv_Channels[]=
{
    1,
    2,
};

static const int16u  Flv_Resolution[]=
{
    8,
    16,
};

static const int16u Flv_SamplingRate[]=
{
    5500,
    11025,
    22050,
    44100,
    8000, //Special case for Nellymoser 8kHz mono
};

static const char* Flv_Format_Audio[16]=
{
    "PCM",
    "ADPCM",
    "MPEG Audio",
    "PCM",
    "Nellymoser", //16 KHz
    "Nellymoser", //8 KHz
    "Nellymoser",
    "ADPCM",
    "ADPCM",
    "",
    "AAC",
    "Speex",
    "",
    "",
    "MPEG Audio", //8 KHz
    "",
};

static const char* Flv_Format_Profile_Audio[16]=
{
    "",
    "",
    "Layer 3",
    "",
    "",
    "",
    "",
    "A-law",
    "U-law",
    "",
    "",
    "",
    "",
    "",
    "Layer 3", //8 KHz
    "",
};

static const char* Flv_Codec_Audio[16]=
{
    "Uncompressed",
    "ADPCM",
    "MPEG-1 Audio Layer 3",
    "",
    "Nellymoser 16kHz mono",
    "Nellymoser 8kHz mono",
    "Nellymoser",
    "ADPCM",
    "ADPCM",
    "",
    "AAC",
    "Speex",
    "",
    "",
    "MPEG Audio Layer 3",
    "",
};

static const char* Flv_CodecID_Hint_Audio[16]=
{
    "",
    "",
    "MP3",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "MP3", //8 KHz
    "",
};

static const char* Flv_Format_Video[16]=
{
    "",
    "",
    "Sorenson Spark",
    "Screen video",
    "VP6",
    "VP6",
    "Screen video 2",
    "AVC",
    "",
    "",
    "",
    "",
    "HEVC",
    "",
    "",
    "",
};

static const char* Flv_Format_Profile_Video[16]=
{
    "",
    "",
    "",
    "",
    "",
    "Alpha channel",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};

static const char* Flv_Codec_Video[16]=
{
    "",
    "",
    "Sorenson H263",
    "Screen video",
    "On2 VP6",
    "On2 VP6 with alpha channel",
    "Screen video 2",
    "AVC",
    "",
    "",
    "",
    "",
    "HEVC",
    "",
    "",
    "",
};

static const char* Flv_CodecID_Hint_Video[16]=
{
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};

static const char* Flv_ColorSpace_Video[16]=
{
    "",
    "",
    "YUV",
    "RGB",
    "YUV",
    "YUVA",
    "RGB",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};

#if MEDIAINFO_TRACE
static const char* Flv_H263_PictureSize[]=
{
    "custom, 1 byte",
    "custom, 2 bytes",
    "CIF (352x288)",
    "QCIF (176x144)",
    "SQCIF (128x96)",
    "320x240",
    "160x120",
    "",
};
#endif //MEDIAINFO_TRACE

static const int16u Flv_H263_WidthHeight[8][2]=
{
    {  0,   0},
    {  0,   0},
    {352, 288},
    {176, 144},
    {128, 96},
    {320, 240},
    {160, 120},
    {0, 0},
};

#if MEDIAINFO_TRACE
static const char* Flv_H263_PictureType[]=
{
    "IntraFrame",
    "InterFrame",
    "InterFrame (Disposable)",
    "",
};
static const char* Flv_VP6_FrameMode[]=
{
    "IntraFrame",
    "",
};

static const char* Flv_VP6_Marker[]=
{
    "VP6.1/6.2",
    "VP6.0",
};

static const char* Flv_VP6_Version[]=
{
    "",
    "",
    "",
    "",
    "",
    "",
    "VP6.0/6.1",
    "VP6.0 (Electronic Arts)",
    "VP6.2",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};

static const char* Flv_VP6_Version2[]=
{
    "VP6.0",
    "",
    "",
    "VP6.1/6.2",
};
#endif //MEDIAINFO_TRACE

enum flv_FrameType {
    Reserved0,
    KeyFrame,
    InterFrame,
    DisposableInterFrame,
    GeneratedKeyFrame,
    Command,
};
#if MEDIAINFO_TRACE
static const char* Flv_FrameType[]=
{
    "",
    "KeyFrame",
    "InterFrame",
    "InterFrame (Disposable)",
    "KeyFrame (Generated)",
    "Command",
    "",
    "",
};
#endif //MEDIAINFO_TRACE

enum flv_PacketType {
    SequenceStart,
    CodedFrames,
    SequenceEnd,
    CodedFramesX,
    Metadata,
    MPEG2TSSequenceStart,
    Multitrack,
    ModEx,
};
enum flv_PacketType_Audio { //Same as for video except these ones
    Audio_MultichannelConfig=4,
    Audio_Multitrack,
};
#if MEDIAINFO_TRACE
static const char* Flv_PacketType[] =
{
    "SequenceStart",
    "CodedFrames",
    "SequenceEnd",
    "CodedFramesX",
    "Metadata",
    "MPEG2TSSequenceStart",
    "Multitrack",
    "ModEx",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};
static const char* Flv_PacketType_Get(bool IsVideo, int8u PacketType)
{
    if (!IsVideo && PacketType==Audio_MultichannelConfig)
        return "MultichannelConfig";
    if (!IsVideo && PacketType==Audio_Multitrack)
        return "Multitrack";
    return Flv_PacketType[PacketType];
}
#endif //MEDIAINFO_TRACE

enum flv_MultiTrackType {
    OneTrack,
    ManyTracks,
    ManyTracksManyCodecs,
};
#if MEDIAINFO_TRACE
static const char* Flv_MultitrackType[] =
{
    "OneTrack",
    "ManyTracks",
    "ManyTracksManyCodecs",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
};

static const char* Flv_TagType[]=
{
    "DOUBLE",
    "UI8",
    "SCRIPTDATASTRING",
    "SCRIPTDATAOBJECT[n]",
    "SCRIPTDATASTRING defining the MovieClip path",
    "Null",
    "Undefined",
    "UI16",
    "SCRIPTDATAVARIABLE[ECMAArrayLength]",
    "EndOfObject",
    "SCRIPTDATAVARIABLE[n]",
    "SCRIPTDATADATE",
    "SCRIPTDATALONGSTRING",
    "Unsupported",
    "Recordset",
    "XML",
    "TypedObject",
    "AMF3 data",
};

static const char* Flv_Amf3Type[]=
{
    "Undefined",
    "Null",
    "Boolean-false",
    "Boolean-true",
    "Integer",
    "Number",
    "String",
    "XML",
    "Data",
    "Array",
    "Object",
    "XML String",
    "ByteArray",
};

static const char* Flv_AVCPacketType(int8u Value)
{
    switch (Value)
    {
        case 0 : return "AVC sequence header";
        case 1 : return "NALU";
        case 2 : return "end of sequence";
        default: return "";
    }
}

static const char* Flv_AACPacketType(int8u Value)
{
    switch (Value)
    {
        case 0 : return "AAC sequence header";
        case 1 : return "AAC Raw";
        default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Flv::File_Flv()
:File__Analyze()
{
    //File__Tags_Helper
    Base=this;
    Tags_AtStart_AreParsed=true;

    //Configuration
    ParserName="FLV";
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Flv;
        StreamIDs_Width[0]=2;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        Demux_Level=2; //Container
    #endif //MEDIAINFO_DEMUX

    //Internal
    Stream.resize(3); //Null, Video, Audio

    //Tag
    Tag_FourCc=0;
    Tag_PacketType=0;
    Tag_MultitrackType=0;
    Tag_TrackId=0;
    Tag_IsMultitrack=false;

    //Temp
    video_Parser_UntilFilled=false;
    video_Parser_IsInParts=false;
    Searching_Duration=false;
    MetaData_NotTrustable=false;
    Header_NoStream=false;
    PreviousTagSize=(int32u)-1;
    PreviousTagSize_Add11=11;
    Synched_IsForced=false;
    Tag_Begin=0;
    Tag_End=0;
    meta_filesize=(int64u)-1;
    meta_datarate=0;
    meta_duration=0;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Flv::Streams_Fill()
{
    //Streams not announced by the header
    if (Header_NoStream)
    {
        if (!Stream[Stream_Video].PacketCount && Count_Get(Stream_Video))
            Stream_Erase(Stream_Video, 0);
        if (!Stream[Stream_Audio].PacketCount && Count_Get(Stream_Audio))
            Stream_Erase(Stream_Audio, 0);
    }

    //Coherency
    if (Count_Get(Stream_Video) && Count_Get(Stream_Audio) && !Retrieve_IsEmpty(Stream_Video, 0, Video_BitRate) && Retrieve_IsEmpty(Stream_Audio, 0, Audio_BitRate))
    {
        meta_datarate=Retrieve_Value(Stream_Video, 0, Video_BitRate).To_int64u(); //It may be the one of the whole file
        Clear(Stream_Video, 0, Video_BitRate);
    }

    //Trying to detect VFR
    FrameRate_Fill(0, Stream[Stream_Video].FrameTimes);

    //Parsers
    if (Stream[Stream_Video].Parser!=NULL)
    {
        Fill(Stream[Stream_Video].Parser);
    }
    if (Stream[Stream_Audio].Parser!=NULL)
    {
        Fill(Stream[Stream_Audio].Parser);

        //Special case: AAC
        if (Stream[Stream_Audio].Parser->Retrieve_Value(Stream_Audio, 0, Audio_Format)=="AAC"
         || Stream[Stream_Audio].Parser->Retrieve_Value(Stream_Audio, 0, Audio_Format)=="MPEG Audio"
         || Stream[Stream_Audio].Parser->Retrieve_Value(Stream_Audio, 0, Audio_Format)=="Vorbis")
            Clear(Stream_Audio, 0, Audio_BitDepth); //Resolution is not valid for AAC / MPEG Audio / Vorbis
    }

    //Delay
    if (Stream[Stream_Video].Delay!=(int32u)-1)
    {
        Fill(Stream_Video, 0, Video_Delay, Stream[Stream_Video].Delay+Retrieve_Value(Stream_Video, 0, Video_Delay).To_int32u(), 10, true);
        Fill(Stream_Video, 0, Video_Delay_Source, "Container");
    }
    if (Stream[Stream_Audio].Delay!=(int32u)-1)
    {
        Fill(Stream_Audio, 0, Audio_Delay, Stream[Stream_Audio].Delay+Retrieve_Value(Stream_Audio, 0, Audio_Delay).To_int32u(), 10, true);
        Fill(Stream_Audio, 0, Audio_Delay_Source, "Container");
    }

    //Tags before the stream
    File__Tags_Helper::Streams_Fill();
}

//---------------------------------------------------------------------------
void File_Flv::Streams_Finish()
{
    if (File_Offset+Buffer_Offset!=File_Size)
        Read_Buffer_Unsynched();

    //Duration
    //if (meta_duration)
    //    Fill(Stream_General, 0, General_Duration, meta_duration, 10, true);
    Streams_Finish_PerStream(Stream_Video, 0, Stream[Stream_Video]);
    Streams_Finish_PerStream(Stream_Audio, 0, Stream[Stream_Audio]);

    /*
    float64 FrameRate=Retrieve_Value(Stream_Video, 0, Video_FrameRate);
    if (LastFrame_Time!=(int32u)-1 && FirstFrame_Time!=(int32u)-1)
        Duration_Final=LastFrame_Time-FirstFrame_Time+((LastFrame_Type==9 && FrameRate)?((int64u)(1000/FrameRate)):0);
    if (Duration_Final)
    {
        if (Count_Get(Stream_Video))
            Fill(Stream_Video, 0, Video_Duration, Duration_Final, 10, true);
        if (Count_Get(Stream_Audio))
            Fill(Stream_Audio, 0, Audio_Duration, Duration_Final, 10, true);

        //Integrity
        if (Count_Get(Stream_Video) && File_Size!=(int64u)-1 && !Retrieve_IsEmpty(Stream_Video, 0, Video_BitRate) && !Retrieve_IsEmpty(Stream_Video, 0, Video_Duration))
        {
            int64u BitRate_Video_Meta=Retrieve_Value(Stream_Video, 0, Video_BitRate);
            int64u Duration=Retrieve_Value(Stream_Video, 0, Video_Duration);
            int64u BitRate_Video_Duration=File_Size*8*1000/Duration;
            if (Count_Get(Stream_Audio) && !Retrieve_IsEmpty(Stream_Audio, 0, Audio_BitRate))
            {
                int64u BitRate_Audio=Retrieve_Value(Stream_Audio, 0, Audio_BitRate);
                if (BitRate_Audio<BitRate_Video_Duration)
                    BitRate_Video_Duration-=BitRate_Audio;
                else if (BitRate_Audio)
                    BitRate_Video_Duration=0; //There is a problem
            }
            if (BitRate_Video_Meta<BitRate_Video_Duration/2 || BitRate_Video_Meta>BitRate_Video_Duration*2)
                Clear(Stream_Video, 0, Video_BitRate);
        }
    }
    */

    if (Stream[Stream_Video].Parser!=NULL)
    {
        File__Analyze::Finish(Stream[Stream_Video].Parser);
        FrameRate_Adapt(0, Stream[Stream_Video]);
        Merge(*Stream[Stream_Video].Parser, Stream_Video, 0, 0);

        //Video and Text are together, e.g. captions in the video stream
        for (size_t Text_Pos=0; Text_Pos<Stream[Stream_Video].Parser->Count_Get(Stream_Text); Text_Pos++)
        {
            File__Analyze::Stream_Prepare(Stream_Text);
            Merge(*Stream[Stream_Video].Parser, Stream_Text, Text_Pos, StreamPos_Last);
            Fill(Stream_Text, StreamPos_Last, Text_MuxingMode_MoreInfo, "Muxed in Video #1");
            Fill(Stream_Text, StreamPos_Last, Text_Duration, Retrieve(Stream_Video, 0, Video_Duration), true);
        }
    }
    if (Stream[Stream_Audio].Parser!=NULL)
    {
        File__Analyze::Finish(Stream[Stream_Audio].Parser);
        Merge(*Stream[Stream_Audio].Parser, Stream_Audio, 0, 0);
    }
    if (Count_Get(Stream_Audio) && Retrieve_Value(Stream_Audio, 0, Audio_Format)=="PCM")
    {
        //More precise than with the time stamps
        const int64u BitRate=Retrieve_Value(Stream_Audio, 0, Audio_Channel_s_).To_int64u()*Retrieve_Value(Stream_Audio, 0, Audio_SamplingRate).To_int64u()*Retrieve_Value(Stream_Audio, 0, Audio_BitDepth).To_int64u();
        if (BitRate)
            Fill(Stream_Audio, 0, Audio_BitRate, BitRate, 10, true);
    }

    //Other tracks
    for (auto& Item : Tracks)
    {
        const stream_t StreamKind=Item.first.first;
        stream& Track=Item.second;
        if (Track.StreamPos==(size_t)-1)
        {
            if (!Count_Get(StreamKind))
                continue; //There is always a first track
            File__Analyze::Stream_Prepare(StreamKind);
            Track.StreamPos=StreamPos_Last;
            Fill(StreamKind, 0, General_ID, Stream[StreamKind].TrackId, 10, true);
            Fill(StreamKind, Track.StreamPos, General_ID, Item.first.second);
            FourCc_Fill(StreamKind, Track.StreamPos, Track.FourCc);
            if (StreamKind==Stream_Video)
                FrameRate_Fill(Track.StreamPos, Track.FrameTimes);
            if (Track.Delay!=(int32u)-1)
            {
                Fill(StreamKind, Track.StreamPos, Fill_Parameter(StreamKind, Generic_Delay), Track.Delay);
                Fill(StreamKind, Track.StreamPos, Fill_Parameter(StreamKind, Generic_Delay_Source), "Container");
            }
        }
        Streams_Finish_PerStream(StreamKind, Track.StreamPos, Track);
        if (Track.Parser)
        {
            File__Analyze::Finish(Track.Parser);
            if (StreamKind==Stream_Video)
                FrameRate_Adapt(Track.StreamPos, Track);
            Merge(*Track.Parser, StreamKind, 0, Track.StreamPos);
        }
    }

    if (Retrieve_IsEmpty(Stream_General, 0, General_Duration) && Retrieve_IsEmpty(Stream_Video, 0, Video_Duration) && meta_duration)
        Fill(Stream_General, 0, General_Duration, meta_duration, 0, true);

    //Without duration in the metadata: the streams may start and end at different times
    int32u Start=(int32u)-1, End=0;
    const auto StartEnd_Update=[&Start, &End](const stream& Item) {
        if (Item.TimeStamp!=(int32u)-1 && Item.Delay<=Item.TimeStamp)
        {
            if (Start>Item.Delay)
                Start=Item.Delay;
            if (End<Item.TimeStamp)
                End=Item.TimeStamp;
        }
    };
    for (size_t StreamKind=Stream_Video; StreamKind<=Stream_Audio; StreamKind++)
        StartEnd_Update(Stream[StreamKind]);
    for (const auto& Track : Tracks)
        StartEnd_Update(Track.second);
    if (Start<End && Retrieve_IsEmpty(Stream_General, 0, General_Duration))
        Fill(Stream_General, 0, General_Duration, End-Start);

    //Bit rate of the metadata: only if it can not be computed from the file size and the duration
    if (meta_datarate && Retrieve_IsEmpty(Stream_General, 0, General_OverallBitRate) && (File_Size==(int64u)-1 || Retrieve_IsEmpty(Stream_General, 0, General_Duration)))
        Fill(Stream_General, 0, General_OverallBitRate, meta_datarate);

    //Purge what is not needed anymore
    if (!File_Name.empty()) //Only if this is not a buffer, with buffer we can have more data
        Stream.clear();
}

//---------------------------------------------------------------------------
// Video track of the tag, NULL if this is not a known one
File_Flv::stream* File_Flv::Tag_VideoTrack_Get()
{
    if (Tag_TrackId==Stream[Stream_Video].TrackId)
        return &Stream[Stream_Video];
    const auto Track=Tracks.find(std::make_pair(Stream_Video, Tag_TrackId));
    return Track==Tracks.end()?NULL:&Track->second;
}

//---------------------------------------------------------------------------
bool File_Flv::Tracks_AreParsed()
{
    if (File_Offset+Buffer_Offset>=16*1024*1024)
        return true; //No more search of the content of these tracks
    for (const auto& Track : Tracks)
        if (!Track.second.IsParsed || Track.second.Delay==(int32u)-1 || (Track.first.first==Stream_Video && Track.second.FrameTimes.size()<=30))
            return false;
    return true;
}

//---------------------------------------------------------------------------
bool File_Flv::Tracks_HaveTimeStamp()
{
    for (const auto& Track : Tracks)
        if (Track.second.TimeStamp==(int32u)-1)
            return false;
    return true;
}

//---------------------------------------------------------------------------
void File_Flv::TimeStamp_Update(stream& Item)
{
    if (Item.Delay==(int32u)-1 && !Status[IsFilled]) //Not with a tag from the end of the file
        Item.Delay=Time;
    else if (Item.TimeStamp!=(int32u)-1 && Time>Item.TimeStamp)
        Item.Durations.push_back(Time-Item.TimeStamp);
    if (!Searching_Duration || Item.TimeStamp==(int32u)-1)
        Item.TimeStamp=Time;
}

//---------------------------------------------------------------------------
void File_Flv::FrameTime_Add(stream& Item)
{
    if (!Status[IsFilled] && Item.FrameTimes.size()<=30 && (Item.FrameTimes.empty() || Time!=Item.FrameTimes.back())) //if 2 block witht the same timestamp
        Item.FrameTimes.push_back(Time);
}

//---------------------------------------------------------------------------
void File_Flv::FrameRate_Fill(size_t StreamPos, const std::vector<int32u>& FrameTimes)
{
    if (FrameTimes.size()<2)
        return;
    std::vector<int64u> Intervals;
    for (size_t Pos=1; Pos<FrameTimes.size(); Pos++)
        Intervals.push_back(FrameTimes[Pos]-FrameTimes[Pos-1]);
    std::sort(Intervals.begin(), Intervals.end());
    if (Intervals.front()*0.9<Intervals.back() && Intervals.front()*1.1>Intervals.back())
    {
        const float Interval=((float)(FrameTimes.back()-FrameTimes.front()))/Intervals.size(); //30 frames for handling 30 fps rounding problems
        if (Interval)
        {
            Fill(Stream_Video, StreamPos, Video_FrameRate, 1000/Interval);
            Fill(Stream_Video, StreamPos, Video_FrameRate_Mode, "CFR");
        }
    }
    else
        Fill(Stream_Video, StreamPos, Video_FrameRate_Mode, "VFR");
}

//---------------------------------------------------------------------------
// With a few frames, the time stamps (in milliseconds) are less precise than the frame rate of the video stream
void File_Flv::FrameRate_Adapt(size_t StreamPos, const stream& Item)
{
    if (Item.FrameTimes.size()<2 || Item.FrameTimes.size()>30 || Retrieve_Value(Stream_Video, StreamPos, Video_FrameRate_Mode)!="CFR")
        return;
    const float64 FrameRate=Item.Parser->Retrieve_Value(Stream_Video, 0, Video_FrameRate).To_float64();
    if (!FrameRate)
        return;
    const float64 Difference=(float64)(Item.FrameTimes.back()-Item.FrameTimes.front())-(Item.FrameTimes.size()-1)*1000/FrameRate;
    if (Difference>=-1 && Difference<=1)
        Fill(Stream_Video, StreamPos, Video_FrameRate, FrameRate, 3, true);
}

//---------------------------------------------------------------------------
void File_Flv::FourCc_Fill(stream_t StreamKind, size_t StreamPos, int32u FourCc)
{
    CodecID_Fill(To_Text_CC4(FourCc), StreamKind, StreamPos, InfoCodecID_Format_Mpeg4);
    if (FourCc==0x6D703461) //mp4a
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format), "AAC", Unlimited, true, true);
    else if (Retrieve_IsEmpty(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format)))
        Fill(StreamKind, StreamPos, Fill_Parameter(StreamKind, Generic_Format), To_Text_CC4(FourCc));
}

//---------------------------------------------------------------------------
void File_Flv::Streams_Finish_PerStream(stream_t StreamKind, size_t StreamPos, stream& Item)
{
    if (Item.TimeStamp!=(int32u)-1)
    {
        //Calculating the last timestamp (last block included)
        if (!Item.Durations.empty())
        {
            int64u Durations_Total=0;
            for (size_t Pos=0; Pos<Item.Durations.size(); Pos++)
                Durations_Total+=Item.Durations[Pos];
            int32u Duration_Average=float32_int32s(((float32)Durations_Total)/Item.Durations.size());
            Item.TimeStamp+=Duration_Average;
        }

        int32u Duration=Item.TimeStamp;
        if (Item.Delay<=Duration)
            Duration-=Item.Delay;
        if (Duration) //Else there is only one tag, its duration is not known
            Fill(StreamKind, StreamPos, "Duration", Duration, 10, true);
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Flv::FileHeader_Begin()
{
    if (!File__Tags_Helper::FileHeader_Begin())
        return false;
    
    //Synchro
    if (Buffer_Offset+3>Buffer_Size)
        return false;
    if (Buffer[Buffer_Offset+0]!=0x46 //"FLV"
     || Buffer[Buffer_Offset+1]!=0x4C
     || Buffer[Buffer_Offset+2]!=0x56)
    {
        File__Analyze::Reject();
        return false;
    }
    if (Buffer_Offset+9>Buffer_Size)
        return false;

    return true;
}

//---------------------------------------------------------------------------
void File_Flv::FileHeader_Parse()
{
    //Parsing
    Element_Begin1("FLV header");
    int32u Size;
    int8u  Version, Flags;
    Skip_String(3,                                              "Signature");
    Get_B1 (Version,                                            "Version");
    Get_B1 (Flags,                                              "Flags");
        Get_Flags (Flags, 0, video_stream_Count,                "Video");
        Get_Flags (Flags, 2, audio_stream_Count,                "Audio");
    Get_B4 (Size,                                               "Size");
    if (Size>9)
        Skip_XX(Size-9,                                         "Unknown");
    Element_End0();

    FILLING_BEGIN();
        //Integrity
        if (Version==0 || Size<9)
        {
            File__Analyze::Reject();
            return;
        }

        //Filling
        File__Analyze::Accept();

        Fill(Stream_General, 0, General_Format, "Flash Video");
        if (!video_stream_Count && !audio_stream_Count)
        {
            //Both bools are unset, the streams are searched, and removed if they have no tag
            Header_NoStream=true;
            video_stream_Count=true;
            audio_stream_Count=true;
        }
        if (video_stream_Count)
        {
            File__Analyze::Stream_Prepare(Stream_Video);
            #if MEDIAINFO_DEMUX
                if (Config->Demux_ForceIds_Get())
                    Fill(Stream_Video, 0, Video_ID, 9);
            #endif //MEDIAINFO_DEMUX
            video_stream_FrameRate_Detected=false;
        }
        else
            video_stream_FrameRate_Detected=true;
        if (audio_stream_Count)
        {
            File__Analyze::Stream_Prepare(Stream_Audio);
            #if MEDIAINFO_DEMUX
                if (Config->Demux_ForceIds_Get())
                    Fill(Stream_Audio, 0, Audio_ID, 8);
            #endif //MEDIAINFO_DEMUX
        }

        if (Version>1)
        {
            File__Analyze::Finish();
            return; //Version more than 1 is not supported
        }
    FILLING_ELSE()
        File__Analyze::Reject();
    FILLING_END();
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Flv::Synchronize()
{
    if (File_Offset+Buffer_Offset+4==File_Size)
        return true; // Used by seek from end

    //Synchronizing
    while (Buffer_Offset+15<=Buffer_Size)
    {
        //Zero bytes (e.g. zeroed part of the file): at a position followed by 8 zero bytes, the body length is 0 and no tag can
        //start, only the need of more data is tested, so these positions are skipped with the same result as testing them one by one
        if (!BigEndian2int64u(Buffer+Buffer_Offset))
        {
            size_t Zeroes_End=Buffer_Offset+8;
            while (Zeroes_End<Buffer_Size && !Buffer[Zeroes_End])
                Zeroes_End++;
            size_t Zeroes_Last=Zeroes_End-8; //Last position followed by 8 zero bytes
            if (Zeroes_Last>Buffer_Size-15)
                Zeroes_Last=Buffer_Size-15;
            size_t NeedMoreData=Buffer_Size>=30?(Buffer_Size-29):0; //First position without 30 bytes from it
            if (NeedMoreData<Buffer_Offset)
                NeedMoreData=Buffer_Offset;
            if (NeedMoreData<=Zeroes_Last && File_Offset+NeedMoreData+15<File_Size && File_Offset+Buffer_Size<File_Size)
            {
                Buffer_Offset=NeedMoreData;
                return false; //Need more data
            }
            Buffer_Offset=Zeroes_Last+1;
            continue;
        }

        int32u BodyLength=BigEndian2int24u(Buffer+Buffer_Offset+5);
        if ((Buffer[Buffer_Offset  ]
            || Buffer[Buffer_Offset+1]
            || Buffer[Buffer_Offset+2]
            || Buffer[Buffer_Offset+3]>=11)
            && File_Offset+Buffer_Offset+15+BodyLength==File_Size)
            break; //Last block
        if (File_Offset+Buffer_Offset+15+BodyLength<File_Size)
        {
            if (Buffer_Offset+15+BodyLength+15>Buffer_Size && File_Offset+Buffer_Size<File_Size)
            {
                //The end of a big tag is not waited for if this tag follows a tag which has the right size
                const int64u Begin=File_Offset+Buffer_Offset;
                const int64u Size=4+(int64u)BigEndian2int32u(Buffer+Buffer_Offset);
                if (Begin!=Tag_End || (Tag_End-Tag_Begin!=Size && Tag_End-Tag_Begin!=Size+11) || Packet_NeededSize_Get(NULL, Begin, Begin+15+BodyLength)>=15+BodyLength)
                    return false; //Need more data
                PreviousTagSize_Add11=Tag_End-Tag_Begin==Size?11:0;
                break;
            }

            if (Buffer_Offset+15+BodyLength+4<=Buffer_Size //Else less than a PreviousTagSize before the end of the file
             && (Buffer[Buffer_Offset  ]
              || Buffer[Buffer_Offset+1]
              || Buffer[Buffer_Offset+2]
              || Buffer[Buffer_Offset+3]>=11)
             && (BigEndian2int32u(Buffer+Buffer_Offset+15+BodyLength)==11+BodyLength // PreviousTagSize
              || BigEndian2int32u(Buffer+Buffer_Offset+15+BodyLength)==BodyLength)) // PreviousTagSize without 11, found in some buggy files
            {
                 PreviousTagSize_Add11=(BigEndian2int32u(Buffer+Buffer_Offset+15+BodyLength)==BodyLength)?0:11;
                 break;
            }
        }

        Buffer_Offset++;
    }

    //Parsing last bytes if needed
    if (Buffer_Offset+15>Buffer_Size)
        return false;

    //Synched
    return true;
}

//---------------------------------------------------------------------------
// The next tag is just after this one
void File_Flv::Synched_Force()
{
    Synched=true;
    Synched_IsForced=true;
    if (File_Offset_FirstSynched==(int64u)-1)
        File_Offset_FirstSynched=File_Offset+Buffer_Offset; //Else the parser can not be unsynchronized
}

//---------------------------------------------------------------------------
bool File_Flv::Synched_Test()
{
    if (File_Offset+Buffer_Offset+4==File_Size)
        return true; // Used by seek from end

    //Must have enough buffer for having header
    if (Buffer_Offset+15>Buffer_Size)
        return false;

    //First tag after the start of the synchronization tests
    if (Synched_IsForced)
    {
        Synched_IsForced=false;
        switch (Buffer[Buffer_Offset+4])
        {
            case 0x00 :
            case 0x08 :
            case 0x09 :
            case 0x12 :
            case 0xFA :
                        break;
            default   :
                        Synched=false; //Not a tag
                        return true;
        }
    }

    //Quick test of synchro
    if (Buffer[Buffer_Offset  ]==0
     && Buffer[Buffer_Offset+1]==0
     && Buffer[Buffer_Offset+2]==0
     && Buffer[Buffer_Offset+3]<PreviousTagSize_Add11
     && File_Offset+Buffer_Offset>9)
    {
        if (Searching_Duration)
        {
            //Error during parsing, stopping
            File__Analyze::Finish();
            Searching_Duration=false;
            File__Analyze::GoTo(File_Size);
            return true;
        }

        Synched=false;
        return true;
    }

    //We continue
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Flv::Read_Buffer_Unsynched()
{
    if (!Searching_Duration) //If Searching_Duration, we are looking for end in inverse order, no timestamp reset
    {
        Stream[Stream_Video].TimeStamp=(int32u)-1;
        if (Stream[Stream_Video].Parser)
            Stream[Stream_Video].Parser->Open_Buffer_Unsynch();
        Stream[Stream_Audio].TimeStamp=(int32u)-1;
        if (Stream[Stream_Audio].Parser)
            Stream[Stream_Audio].Parser->Open_Buffer_Unsynch();
        for (auto& Track : Tracks)
        {
            Track.second.TimeStamp=(int32u)-1;
            if (Track.second.Parser)
                Track.second.Parser->Open_Buffer_Unsynch();
        }
    }
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Flv::Header_Parse()
{
    if (Searching_Duration && File_Offset+Buffer_Offset==File_Size-4)
    {
        Get_B4 (PreviousTagSize,                                "PreviousTagSize");

        //Filling
        Header_Fill_Code((int64u)-1, "End Of File");
        Header_Fill_Size(4);
        return;
    }

    //Parsing
    int32u BodyLength;
    int8u Type;
    DataMustAlwaysBeComplete=true;
    Get_B4 (PreviousTagSize,                                    "PreviousTagSize");
    if (File_Offset+Buffer_Offset+4<File_Size)
    {
        int32u Timestamp_Base;
        int8u  Timestamp_Extended;
        Get_B1 (Type,                                           "Type"); //Param_Info1(Type<19?Flv_Type[Type]:__T("Unknown"));
        Get_B3 (BodyLength,                                     "BodyLength");
        Get_B3 (Timestamp_Base,                                 "Timestamp_Base"); //in ms
        Get_B1 (Timestamp_Extended,                             "Timestamp_Extended"); //TimeStamp = Timestamp_Extended*0x01000000+Timestamp_Base
        Skip_B3(                                                "StreamID");

        // Check if it's just a config (muxers may put it at time stamp 0 whatever the time stamp of the first frame is), and the track.
        bool Skip_Timestamps=false;
        Tag_IsMultitrack=false;
        Tag_TrackId=0;
        if (Type==0x08 || Type==0x09)
        {
            const int8u* Body=Buffer+Buffer_Offset+(size_t)Element_Offset;
            size_t Body_Size=Buffer_Size-(Buffer_Offset+(size_t)Element_Offset);
            const bool Body_IsPartial=Body_Size<BodyLength;
            if (!Body_IsPartial)
                Body_Size=BodyLength;
            if (!ExHeader_Peek(Body, Body_Size, Type==0x09, Skip_Timestamps) && Body_IsPartial && File_Offset+Buffer_Size<File_Size) //The last tag may be truncated
            {
                Element_WaitForMoreData();
                return; //The kind of tag is not known yet
            }
        }
        if (Type==0x08 || Type==0x09)
        {
            stream& Item=Stream[Type==0x08?Stream_Audio:Stream_Video];
            if (Item.TrackId==(int16u)-1)
                Item.TrackId=Tag_TrackId;
            Time=(((int32u)Timestamp_Extended)<<24)|Timestamp_Base; //Also with a config, as the frame rate detection uses it
            if (!Skip_Timestamps && Item.TrackId==Tag_TrackId) //The other tracks are handled when their packets are parsed
                TimeStamp_Update(Item);
            DataMustAlwaysBeComplete=Type!=0x09 || Skip_Timestamps || (Tag_IsMultitrack?Tag_MultitrackType!=OneTrack:Item.TrackId!=Tag_TrackId); //The end of a big video frame is not waited for
        }

        if (Type==0)
        {
            if (Searching_Duration)
                BodyLength=0; //Only its PreviousTagSize is used, for going to the previous tag
            else
                Trusted_IsNot("Wrong type");
        }
    }
    else
    {
        Type=0;
        BodyLength=0;
    }

    //Filling
    Tag_Begin=File_Offset+Buffer_Offset;
    Tag_End=Tag_Begin+Element_Offset+BodyLength;
    Header_Fill_Code2(Type, To_Text(Type, 16));
    Header_Fill_Size(Element_Offset+BodyLength);
}

//---------------------------------------------------------------------------
void File_Flv::Data_Parse()
{
    const auto Track=Tag_VideoTrack_Get();
    if (!Packet_IsReady(Track?Track->Parser:NULL))
        return;
    video_Parser_IsInParts=false;
    if (Element_IsComplete_Get())
        DataMustAlwaysBeComplete=true;

    switch (Element_Code)
    {
        case 0x00 : Element_Name("End Of File"); break;
        case 0x08 : audio(); break;
        case 0x09 : video(); break;
        case 0x12 : meta(); break;
        case 0xFA : Rm(); break;
        case (int64u)-1 :   //When searching the last frame
                            if (8+PreviousTagSize>File_Size)
                            {
                                Searching_Duration=false;
                                Open_Buffer_Unsynch(); //There is a problem, trying to sync
                                PreviousTagSize=1024*1024;
                            }
                            File__Analyze::GoTo(File_Size-PreviousTagSize-8, "FLV");
                            return;
        default : if (Searching_Duration)
                  {
                    File__Analyze::Finish(); //This is surely a bad en of file, don't try anymore
                    return;
                  }

    }

    if (Searching_Duration)
    {
        if ((((Count_Get(Stream_Video)==0 || Stream[Stream_Video].TimeStamp!=(int32u)-1)
           && (Count_Get(Stream_Audio)==0 || Stream[Stream_Audio].TimeStamp!=(int32u)-1)
           && Tracks_HaveTimeStamp())
          || (File_Size>1024*1024*2 && File_Offset+Buffer_Offset-Header_Size-PreviousTagSize-4<File_Size-1024*1024))
         && Config->ParseSpeed<1.0)
            File__Analyze::Finish();
        else if (Element_Code==0xFA) //RM metadata have a malformed PreviousTagSize, always
        {
            //Trying to sync
            Searching_Duration=false;
            Open_Buffer_Unsynch(); //There is a problem, trying to sync
            File__Analyze::GoToFromEnd(Header_Size+Element_Size+1024*1024);
            return;
        }
        else
            File__Analyze::GoTo(File_Offset+Buffer_Offset-Header_Size-PreviousTagSize-4);
    }
    else if (Element_IsComplete_Get())
        Data_Parse_Fill(File_Offset);

    //Big video frame not needed or not parsed
    if (!Element_IsComplete_Get() && !Packet_IsInProgress() && File_GoTo==(int64u)-1)
        Packet_Parse(NULL, File_Offset+Buffer_Offset+Element_TotalSize_Get());
}

//---------------------------------------------------------------------------
void File_Flv::Packet_Parse_End()
{
    if (Searching_Duration)
        return;

    if (video_Parser_IsInParts)
    {
        const auto Track=Tag_VideoTrack_Get();
        if (Track==&Stream[Stream_Video])
            video_Parser_End();
        else if (Track)
            Track_Parse(Stream_Video, *Track, true);
    }
    Data_Parse_Fill(Tag_Begin);
}

//---------------------------------------------------------------------------
void File_Flv::Data_Parse_Fill(int64u Offset)
{
    if (!Status[IsFilled] && !video_stream_Count && !audio_stream_Count && video_stream_FrameRate_Detected && Tracks_AreParsed()
          && (!Count_Get(Stream_Video) || Stream[Stream_Video].Delay!=(int32u)-1) && (!Count_Get(Stream_Audio) || Stream[Stream_Audio].Delay!=(int32u)-1) //The first time stamps are not available after the jump
          && ((Count_Get(Stream_Video) && Count_Get(Stream_Audio)) || Stream[Stream_Video].PacketCount+Stream[Stream_Audio].PacketCount>=16) //The header may not announce a stream, so its first tags are searched
          && Offset+1024*1024*2<File_Size && Config->ParseSpeed<1.0) //All streams are parsed
    {
        Fill();

        //Trying to find the last frame for duration
        Read_Buffer_Unsynched(); //This is not synched yet, so we call directly this method instead of Open_Buffer_Unsynched
        File__Analyze::GoToFromEnd(4, "FLV");
        Searching_Duration=true;
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Flv::video()
{
    Element_Name("Video");
    Stream[Stream_Video].PacketCount++;
    Element_Info1(Stream[Stream_Video].PacketCount);

    //Stream not announced in the header, a command frame has no video data
    if (!video_stream_Count && !Count_Get(Stream_Video) && Element_Size && ((Buffer[Buffer_Offset]>>4)&0x7)!=Command && !Status[IsFilled])
    {
        video_stream_Count=true;
        video_stream_FrameRate_Detected=false;
    }

    //Handling FrameRate
    if (!video_stream_FrameRate_Detected && Tag_TrackId==Stream[Stream_Video].TrackId)
    {
        FrameTime_Add(Stream[Stream_Video]);
        if (Stream[Stream_Video].FrameTimes.size()>30)
            video_stream_FrameRate_Detected=true;
    }

    if (Element_Size==0) //Header says that video is present, but there is only one null packet
    {
        Element_Info1("Null");
        return;
    }

    //Needed?
    if (!video_stream_Count && !Tag_IsMultitrack && Config->ParseSpeed<1.0)
        return; //No more need of Video stream

    //Parsing
    int8u Codec=0, FrameType;
    Element_Begin1("Stream header");
    BS_Begin();
    Peek_S1(4, FrameType);
    auto isExVideoHeader=FrameType>>3;
    if (isExVideoHeader)
    {
        FrameType&=0x7;
        Skip_SB(                                                "isExVideoHeader");
        Skip_S1(3,                                              "videoFrameType"); Param_Info1(Flv_FrameType[FrameType]);
        ExHeader(true, FrameType==Command);
    }
    else
    {
    Skip_S1(4,                                                  "frameType"); Param_Info1(Flv_FrameType[FrameType]);
    Get_S1 (4, Codec,                                           "codecID"); Param_Info1(Flv_Codec_Video[Codec]); Element_Info1(Flv_Codec_Video[Codec]);
    BS_End();
    }
    Element_End0();

    FILLING_BEGIN();
        //Extended header: a command frame has no video data, the metadata are not parsed
        if (isExVideoHeader)
        {
            if (FrameType==Command || Tag_PacketType==Metadata)
                Skip_XX(Element_Size-Element_Offset,            "Data");
            else
                ExTracks(Stream_Video);
        }
        else
        {
            //Filling
            if (Retrieve_IsEmpty(Stream_Video, 0, Video_Format))
            {
                if (Count_Get(Stream_Video)==0)
                    File__Analyze::Stream_Prepare(Stream_Video);
                Fill(Stream_Video, 0, Video_Format, Flv_Format_Video[Codec]);
                Fill(Stream_Video, 0, Video_Format_Profile, Flv_Format_Profile_Video[Codec]);
                Fill(Stream_Video, 0, Video_Codec, Flv_Codec_Video[Codec]);
                Fill(Stream_Video, 0, Video_CodecID, Codec);
                Fill(Stream_Video, 0, Video_CodecID_Hint, Flv_CodecID_Hint_Video[Codec]);
                Fill(Stream_Video, 0, Video_ColorSpace, Flv_ColorSpace_Video[Codec]);
                if (*Flv_ColorSpace_Video[Codec]=='Y')
                    Fill(Stream_Video, 0, Video_ChromaSubsampling, "4:2:0"); //The only one supported by Sorenson Spark and VP6
                Fill(Stream_Video, 0, Video_BitDepth, 8); //FLV is not known to support another bit depth

                MustSynchronize=true; // Now, synchronization test is possible
                Synched_Force();
            }

            //Parsing video data
            video_Data(Codec);
        }
    FILLING_END();

    #if MEDIAINFO_DEMUX
        int8u Demux_Level_old=Demux_Level;
        if (Stream[Stream_Video].Parser && Stream[Stream_Video].Parser->Demux_Level==2)
            Demux_Level=4;
        Demux(Buffer+Buffer_Offset+1, (size_t)(Element_Size-1), ContentType_MainStream);
        Demux_Level=Demux_Level_old;
    #endif //MEDIAINFO_DEMUX
}

//---------------------------------------------------------------------------
void File_Flv::video_Data(int8u Codec, bool IsEx)
{
    const int8u PacketType_plus1=IsEx?(Tag_PacketType+1):0;
    switch (Codec)
    {
        case  2 : video_H263(); break;
        case  3 : video_ScreenVideo(1); break;
        case  4 : video_VP6(false); break;
        case  5 : video_VP6(true); break;
        case  6 : video_ScreenVideo(2); break;
        case  7 : video_AVC(PacketType_plus1); break;
        case 12 : video_HEVC(PacketType_plus1); break;
        default : Skip_XX(Element_Size-Element_Offset,          "Unknown");
                  video_stream_Count=false; //No more need of Video stream;
    }
}

//---------------------------------------------------------------------------
void File_Flv::video_Parser(bool UntilFilled)
{
    video_Parser_UntilFilled=UntilFilled;

    //Parsing
    if (!Element_IsComplete_Get())
    {
        video_Parser_IsInParts=true;
        Packet_Parse(Stream[Stream_Video].Parser, File_Offset+Buffer_Offset+Element_TotalSize_Get());
        return;
    }
    Open_Buffer_Continue(Stream[Stream_Video].Parser);
    video_Parser_End();
}

//---------------------------------------------------------------------------
void File_Flv::video_Parser_End()
{
    //Disabling this stream
    const auto Parser=Stream[Stream_Video].Parser;
    if ((video_Parser_UntilFilled?(Parser->Status[IsFilled] || Parser->Status[IsFinished]):(Parser->Count_Get(Stream_Video)>0))
     || Parser->File_GoTo!=(int64u)-1 || (Config->ParseSpeed<1.0 && Stream[Stream_Video].PacketCount>=300))
    {
        Parser->Open_Buffer_Unsynch();
        video_stream_Count=false;
    }
}

//---------------------------------------------------------------------------
void File_Flv::video_H263()
{
    //Parsing
    int16u Width=0, Height=0;
    int8u  Version, PictureSize, PictureType;
    bool   ExtraInformationFlag;
    BS_Begin();
    Skip_S3(17,                                                 "PictureStartCode");
    Get_S1 ( 5, Version,                                        "Version");
    if (Version>1)
    {
        BS_End();
        return;
    }
    Skip_S1( 8,                                                 "TemporalReference");
    Get_S1 ( 3, PictureSize,                                    "PictureSize"); Param_Info1(Flv_H263_PictureSize[PictureSize]);
    switch (PictureSize)
    {
        case 0 :
            Get_S2 ( 8, Width,                                  "Width");
            Get_S2 ( 8, Height,                                 "Height");
            break;
        case 1 :
            Get_S2 (16, Width,                                  "Width");
            Get_S2 (16, Height,                                 "Height");
            break;
        default :
            if (PictureSize<8)
            {
                Width=Flv_H263_WidthHeight[PictureSize][0];
                Height=Flv_H263_WidthHeight[PictureSize][1];
            }
    }
    Get_S1 ( 2, PictureType,                                    "PictureSize"); Param_Info1(Flv_H263_PictureType[PictureType]);
    Skip_SB(                                                    "DeblockingFlag");
    Skip_S1( 5,                                                 "Quantizer");
    Get_SB (    ExtraInformationFlag,                           "ExtraInformationFlag");
    while (ExtraInformationFlag)
    {
        Skip_S1( 8,                                             "ExtraInformation");
        Get_SB (    ExtraInformationFlag,                       "ExtraInformationFlag");
    }
    BS_End();

    FILLING_BEGIN();
        Fill(Stream_Video, 0, Video_Width, Width, 10, true);
        Fill(Stream_Video, 0, Video_Height, Height, 10, true);
        video_stream_Count=false; //No more need of Video stream
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Flv::video_ScreenVideo(int8u Version)
{
    //Parsing
    int16u Width, Height;
    BS_Begin();
    Info_S1( 4, BlockWidth,                                     "BlockWidth"); Param_Info1((BlockWidth+1)*16);
    Get_S2 (12, Width,                                          "ImageWidth");
    Info_S1( 4, BlockHeight,                                    "BlockHeight"); Param_Info1((BlockHeight+1)*16);
    Get_S2 (12, Height,                                         "ImageHeight");
    if (Version==2)
    {
        Skip_S1(6,                                              "Reserved");
        Skip_SB(                                                "has IFrameImage");
        Skip_SB(                                                "has PaletteInfo");
    }
    BS_End();

    FILLING_BEGIN();
        Fill(Stream_Video, 0, Video_Width, Width, 10, true);
        Fill(Stream_Video, 0, Video_Height, Height, 10, true);
        video_stream_Count=false; //No more need of Video stream
    FILLING_END();
}

//---------------------------------------------------------------------------
// From: http://wiki.multimedia.cx/index.php?title=On2_VP6
//
void File_Flv::video_VP6(bool WithAlpha)
{
    //Parsing
    int8u HorizontalAdjustment, VerticalAdjustment;
    bool  FrameMode, Marker;
    BS_Begin();
    Get_S1 ( 4, HorizontalAdjustment,                           "HorizontalAdjustment");
    Get_S1 ( 4, VerticalAdjustment,                             "VerticalAdjustment");
    if (WithAlpha)
        Skip_S3(24,                                             "OffsetToAlpha");
    Get_SB (    FrameMode,                                      "FrameMode"); Param_Info1(Flv_VP6_FrameMode[FrameMode]);
    Skip_S1( 6,                                                 "Quantization");
    Get_SB (    Marker,                                         "Marker"); Param_Info1(Flv_VP6_Marker[Marker]);
    BS_End();
    if (FrameMode)
    {
        if (Marker==1)
            Skip_B2(                                            "Offset");
    }
    else
    {
        int8u Version, Version2, Width, Height;
        BS_Begin();
        Get_S1 ( 5, Version,                                    "Version"); Param_Info1(Flv_VP6_Version[Version]);
        Get_S1 ( 2, Version2,                                   "Version2"); Param_Info1(Flv_VP6_Version2[Version2]);
        Skip_SB(                                                "Interlace");
        BS_End();
        if (Marker || Version2==0)
            Skip_B2(                                            "Offset");
        Skip_B1(                                                "MacroBlock_Height");
        Skip_B1(                                                "MacroBlock_Width");
        Get_B1 (Height,                                         "Height"); Param_Info1(To_Text(Height*16)+" pixels");
        Get_B1 (Width,                                          "Width"); Param_Info1(To_Text(Width*16)+" pixels");

        FILLING_BEGIN();
            if (Width && Height)
            {
                Fill(Stream_Video, 0, Video_Width,  Width*16-HorizontalAdjustment, 10, true);
                Fill(Stream_Video, 0, Video_Height, Height*16-VerticalAdjustment, 10, true);
            }
            video_stream_Count=false; //No more need of Video stream
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Flv::video_AVC(int8u PacketType_plus1)
{
    size_t Header_Size=(!PacketType_plus1?1:0)+((!PacketType_plus1 || PacketType_plus1==CodedFrames+1)?3:0);
    if (Element_Offset>Element_Size || Header_Size>Element_Size-Element_Offset)
    {
        Trusted_IsNot("Truncated video header");
        return;
    }
    int8u AVCPacketType;
    if (PacketType_plus1)
    {
        switch (PacketType_plus1)
        {
            case SequenceStart+1: AVCPacketType=0; break;
            case CodedFrames+1:
            case CodedFramesX+1:  AVCPacketType=1; break;
            default: AVCPacketType=-1;
        }
    }
    else
    {
    Get_B1 (AVCPacketType,                                      "AVCPacketType"); Param_Info1(Flv_AVCPacketType(AVCPacketType));
    }
    if (!PacketType_plus1 || PacketType_plus1==CodedFrames+1)
    {
    Info_B3(CompositionTime,                                    "CompositionTime"); Param_Info1(To_Text((int32s)(CompositionTime&0x800000?(CompositionTime|0xFF000000):CompositionTime))); //Signed 24-bit value
    }

    #ifdef MEDIAINFO_AVC_YES
    if (Stream[Stream_Video].Parser==NULL && (AVCPacketType==0 || AVCPacketType==1)) //Also without sequence header, the framing of the frames is probed
    {
        Stream[Stream_Video].Parser=new File_Avc;
        Open_Buffer_Init(Stream[Stream_Video].Parser);
        ((File_Avc*)Stream[Stream_Video].Parser)->FrameIsAlwaysComplete=true;
        ((File_Avc*)Stream[Stream_Video].Parser)->MustParse_SPS_PPS=true;
        ((File_Avc*)Stream[Stream_Video].Parser)->SizedBlocks=true;
        ((File_Avc*)Stream[Stream_Video].Parser)->SizedBlocks_Probe=true;
        ((File_Avc*)Stream[Stream_Video].Parser)->MustSynchronize=false;
        #if MEDIAINFO_DEMUX
            if (Config->Demux_Avc_Transcode_Iso14496_15_to_Iso14496_10_Get())
            {
                Stream[Stream_Video].Parser->Demux_Level=2; //Container
                Stream[Stream_Video].Parser->Demux_UnpacketizeContainer=true;
            }
        #endif //MEDIAINFO_DEMUX
    }
    #endif

    switch (AVCPacketType)
    {
        case 0 :
                #ifdef MEDIAINFO_AVC_YES
                    //Parsing
                    Open_Buffer_Continue(Stream[Stream_Video].Parser);

                    //Demux
                    #if MEDIAINFO_DEMUX
                        switch (Config->Demux_InitData_Get())
                        {
                            case 0 :    //In demux event
                                        Demux_Level=2; //Container
                                        Demux(Buffer+Buffer_Offset+2, (size_t)(Element_Size-2), ContentType_Header);
                                        break;
                            case 1 :    //In field
                                        {
                                        std::string Data_Raw((const char*)(Buffer+Buffer_Offset+2), (size_t)(Element_Size-2));
                                        std::string Data_Base64(Base64::encode(Data_Raw));
                                        Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                        Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                                        }
                                        break;
                            default :   ;
                        }
                    #endif //MEDIAINFO_DEMUX
                #else
                    Skip_XX(Element_Size-Element_Offset,        "AVC Data");
                    video_stream_Count=false; //Unable to parse it
                #endif
                break;
        case 1 :
                #ifdef MEDIAINFO_AVC_YES
                    video_Parser();
                #else
                    Skip_XX(Element_Size-Element_Offset,        "AVC Data");
                    video_stream_Count=false; //Unable to parse it
                #endif
                break;
        default: Skip_XX(Element_Size-Element_Offset,           "Unknown");
                 video_stream_Count=false; //Unable to parse it
    }
}

//---------------------------------------------------------------------------
// With the extended video header only: the sequence start is a VvcDecoderConfigurationRecord, the frames are NAL units prefixed by their size
void File_Flv::video_VVC(int8u PacketType)
{
    if (PacketType==CodedFrames)
    {
        if (Element_Offset>Element_Size || Element_Size-Element_Offset<3)
        {
            Trusted_IsNot("Truncated video header");
            return;
        }
        Info_B3(CompositionTime,                                "CompositionTime"); Param_Info1(To_Text((int32s)(CompositionTime&0x800000?(CompositionTime|0xFF000000):CompositionTime))); //Signed 24-bit value
    }

    switch (PacketType)
    {
        case SequenceStart:
        case CodedFrames:
        case CodedFramesX:
                #ifdef MEDIAINFO_VVC_YES
                    if (Stream[Stream_Video].Parser==NULL) //Also without sequence start, the framing of the frames is probed
                    {
                        File_Vvc* Parser=new File_Vvc;
                        Stream[Stream_Video].Parser=Parser;
                        Open_Buffer_Init(Parser);
                        Parser->FrameIsAlwaysComplete=true;
                        Parser->MustParse_VPS_SPS_PPS=PacketType==SequenceStart;
                        Parser->MustSynchronize=false;
                        Parser->SizedBlocks=true;
                        Parser->SizedBlocks_Probe=true; //Used if there is no usable configuration record
                    }

                    if (PacketType==SequenceStart)
                        Open_Buffer_Continue(Stream[Stream_Video].Parser);
                    else
                        video_Parser();
                #else
                    Skip_XX(Element_Size-Element_Offset,        "VVC Data");
                    video_stream_Count=false; //Unable to parse it
                #endif
                break;
        default: Skip_XX(Element_Size-Element_Offset,           "Unknown");
                 video_stream_Count=false; //Unable to parse it
    }
}

//---------------------------------------------------------------------------
void File_Flv::video_HEVC(int8u PacketType_plus1)
{
    size_t Header_Size=(!PacketType_plus1?1:0)+((!PacketType_plus1 || PacketType_plus1==CodedFrames+1)?3:0);
    if (Element_Offset>Element_Size || Header_Size>Element_Size-Element_Offset)
    {
        Trusted_IsNot("Truncated video header");
        return;
    }
    int8u AVCPacketType;
    if (PacketType_plus1)
    {
        switch (PacketType_plus1)
        {
            case SequenceStart+1: AVCPacketType=0; break;
            case CodedFrames+1:
            case CodedFramesX+1:  AVCPacketType=1; break;
            default: AVCPacketType=-1;
        }
    }
    else
    {
    Get_B1 (AVCPacketType,                                      "AVCPacketType"); Param_Info1(Flv_AVCPacketType(AVCPacketType));
    }
    if (!PacketType_plus1 || PacketType_plus1==CodedFrames+1)
    {
    Info_B3(CompositionTime,                                    "CompositionTime"); Param_Info1(To_Text((int32s)(CompositionTime&0x800000?(CompositionTime|0xFF000000):CompositionTime))); //Signed 24-bit value
    }

    #ifdef MEDIAINFO_HEVC_YES
    if (Stream[Stream_Video].Parser==NULL && (AVCPacketType==0 || AVCPacketType==1)) //Also without sequence header, the framing of the frames is probed
    {
        Stream[Stream_Video].Parser=new File_Hevc;
        Open_Buffer_Init(Stream[Stream_Video].Parser);
        ((File_Hevc*)Stream[Stream_Video].Parser)->FrameIsAlwaysComplete=true;
        ((File_Hevc*)Stream[Stream_Video].Parser)->MustParse_VPS_SPS_PPS=true;
        ((File_Hevc*)Stream[Stream_Video].Parser)->MustParse_VPS_SPS_PPS_FromFlv=true;
        ((File_Hevc*)Stream[Stream_Video].Parser)->MustSynchronize=false;
        ((File_Hevc*)Stream[Stream_Video].Parser)->SizedBlocks=true;
        ((File_Hevc*)Stream[Stream_Video].Parser)->SizedBlocks_Probe=true;
        #if MEDIAINFO_DEMUX
            if (Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
            {
                Stream[Stream_Video].Parser->Demux_Level=2; //Container
                Stream[Stream_Video].Parser->Demux_UnpacketizeContainer=true;
            }
        #endif //MEDIAINFO_DEMUX
    }
    #endif

    switch (AVCPacketType)
    {
        case 0 :
                #ifdef MEDIAINFO_HEVC_YES
                    //Parsing
                    Open_Buffer_Continue(Stream[Stream_Video].Parser);

                    //Demux
                    #if MEDIAINFO_DEMUX
                        switch (Config->Demux_InitData_Get())
                        {
                            case 0 :    //In demux event
                                        Demux_Level=2; //Container
                                        Demux(Buffer+Buffer_Offset+2, (size_t)(Element_Size-2), ContentType_Header);
                                        break;
                            case 1 :    //In field
                                        {
                                        std::string Data_Raw((const char*)(Buffer+Buffer_Offset+2), (size_t)(Element_Size-2));
                                        std::string Data_Base64(Base64::encode(Data_Raw));
                                        Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                        Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                                        }
                                        break;
                            default :   ;
                        }
                    #endif //MEDIAINFO_DEMUX
                #else
                    Skip_XX(Element_Size-Element_Offset,        "HEVC Data");
                    video_stream_Count=false; //Unable to parse it
                #endif
                break;
        case 1 :
                #ifdef MEDIAINFO_HEVC_YES
                    video_Parser();
                #else
                    Skip_XX(Element_Size-Element_Offset,        "HEVC Data");
                    video_stream_Count=false; //Unable to parse it
                #endif
                break;
        default: Skip_XX(Element_Size-Element_Offset,           "Unknown");
                 video_stream_Count=false; //Unable to parse it
    }
}

//---------------------------------------------------------------------------
void File_Flv::audio()
{
    Element_Name("Audio");
    Stream[Stream_Audio].PacketCount++;
    Element_Info1(Stream[Stream_Audio].PacketCount);

    if (Element_Size==0) //Header says that audio is present, but there is only one null packet
    {
        Element_Info1("Null");
        return;
    }

    //Stream not announced in the header
    if (!Count_Get(Stream_Audio) && !Status[IsFilled])
        audio_stream_Count=true;

    //Needed?
    if (!audio_stream_Count && !Tag_IsMultitrack && Config->ParseSpeed<1.0)
        return; //No more need of Audio stream

    //Parsing
    int8u  codec, sampling_rate;
    bool   is_16bit, is_stereo;
    Element_Begin1("Stream header");
    BS_Begin();
    Get_S1 (4, codec,                                           "codec"); Param_Info1(Flv_Codec_Audio[codec]); Element_Info1(Flv_Codec_Audio[codec]);
    if (codec==9) // Extended header
    {
        ExHeader(false, false);
        Element_End0();

        FILLING_BEGIN();
            ExTracks(Stream_Audio);
        FILLING_END();
        return;
    }
    Get_S1 (2, sampling_rate,                                   "sampling_rate"); Param_Info1(To_Text(Flv_SamplingRate[sampling_rate])+" Hz");
    Get_SB (   is_16bit,                                        "is_16bit"); Param_Info1(To_Text(Flv_Resolution[is_16bit])+" bits");
    Get_SB (   is_stereo,                                       "is_stereo"); Param_Info1(To_Text(Flv_Channels[is_stereo])+" channel(s)");
    BS_End();
    Element_End0();

    //Special case
    if (codec==5) //Nellymoser 8kHz mono
    {
        sampling_rate=5; //8000 Hz forced
        is_stereo=false; //Mono forced
    }

    if (codec!=10) // AAC has an header
    {
        Demux(Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size-Element_Offset), ContentType_MainStream);
    }

    FILLING_BEGIN();
        if (Retrieve_IsEmpty(Stream_Audio, 0, Audio_Format))
        {
            //Filling
            if (Count_Get(Stream_Audio)==0)
                File__Analyze::Stream_Prepare(Stream_Audio);
            if (codec!=10) //Always stereo and 44.1 kHz with AAC, whatever the content is
            {
                Fill(Stream_Audio, 0, Audio_Channel_s_, Flv_Channels[is_stereo], 10, true);
                if (sampling_rate<4)
                    Fill(Stream_Audio, 0, Audio_SamplingRate, Flv_SamplingRate[sampling_rate], 10, true);
            }
            if (codec!=2 && codec!=10 && codec!=14) //MPEG Audio and AAC are not fixed bit depth
                Fill(Stream_Audio, 0, Audio_BitDepth, Flv_Resolution[is_16bit], 10, true);
            Fill(Stream_Audio, 0, Audio_Format, Flv_Format_Audio[codec]);
            Fill(Stream_Audio, 0, Audio_Format_Profile, Flv_Format_Profile_Audio[codec]);
            Fill(Stream_Audio, 0, Audio_Codec, Flv_Codec_Audio[codec]);
            Fill(Stream_Audio, 0, Audio_CodecID, codec);
            Fill(Stream_Audio, 0, Audio_CodecID_Hint, Flv_CodecID_Hint_Audio[codec]);
            if (codec==1)
            {
                //ADPCM
                Fill(Stream_Audio, 0, Audio_Format_Settings, "ShockWave");
                Fill(Stream_Audio, 0, Audio_Format_Settings_Firm, "ShockWave");
                Fill(Stream_Audio, 0, Audio_Codec_Settings, "SWF");
                Fill(Stream_Audio, 0, Audio_Codec_Settings_Firm, "SWF");

            }

            MustSynchronize=true; // Now, synchronization test is possible
            Synched_Force();
        }

        //Parsing audio data
        audio_Data(codec);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Flv::audio_Data(int8u Codec, bool IsEx)
{
    switch (Codec)
    {
        case  2 :
        case 14 : audio_MPEG(); break;
        case 10 : audio_AAC(IsEx?(Tag_PacketType+1):0); break;
        default : Skip_XX(Element_Size-Element_Offset,          "Unknown");
                  audio_stream_Count=false; //No more need of Audio stream
    }
}

//---------------------------------------------------------------------------
void File_Flv::audio_MPEG()
{
    #if defined(MEDIAINFO_MPEGA_YES)
        if (Stream[Stream_Audio].Parser==NULL)
        {
            Stream[Stream_Audio].Parser=new File_Mpega;
            Open_Buffer_Init(Stream[Stream_Audio].Parser);
            ((File_Mpega*)Stream[Stream_Audio].Parser)->FrameIsAlwaysComplete=true;
        }

        //Parsing
        Open_Buffer_Continue(Stream[Stream_Audio].Parser);

        //Disabling this stream
        if (Stream[Stream_Audio].Parser->File_GoTo!=(int64u)-1 || Stream[Stream_Audio].Parser->Count_Get(Stream_Audio)>0)
        {
            Stream[Stream_Audio].Parser->Open_Buffer_Unsynch();
            audio_stream_Count=false;
        }
    #endif
}

//---------------------------------------------------------------------------
void File_Flv::audio_AAC(int8u PacketType_plus1)
{
    if (Element_Offset>=Element_Size)
    {
        Trusted_IsNot("Truncated AAC header");
        return;
    }
    int8u AACPacketType;
    if (PacketType_plus1)
        AACPacketType=PacketType_plus1-1; //Same values for the sequence header and the frames
    else
    {
    Get_B1 (AACPacketType,                                      "AACPacketType"); Param_Info1(Flv_AACPacketType(AACPacketType));
    }

    switch (AACPacketType)
    {
        case 0 :
                #if defined(MEDIAINFO_AAC_YES)
                    if (Stream[Stream_Audio].Parser==NULL)
                    {
                        Stream[Stream_Audio].Parser=new File_Aac;
                        ((File_Aac*)Stream[Stream_Audio].Parser)->Mode=File_Aac::Mode_AudioSpecificConfig;
                        Stream[Stream_Audio].Parser->FrameIsAlwaysComplete=true;
                        Open_Buffer_Init(Stream[Stream_Audio].Parser);
                    }

                    //Parsing
                    Open_Buffer_Continue(Stream[Stream_Audio].Parser);

                    //Demux
                    #if MEDIAINFO_DEMUX
                        switch (Config->Demux_InitData_Get())
                        {
                            case 0 :    //In demux event
                                        Demux_Level=2; //Container
                                        Demux(Buffer+Buffer_Offset+2, (size_t)(Element_Size-2), ContentType_Header);
                                        break;
                            case 1 :    //In field
                                        {
                                        std::string Data_Raw((const char*)(Buffer+Buffer_Offset+2), (size_t)(Element_Size-2));
                                        std::string Data_Base64(Base64::encode(Data_Raw));
                                        Fill(Stream_Audio, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                        Fill_SetOptions(Stream_Audio, StreamPos_Last, "Demux_InitBytes", "N NT");
                                        }
                                        break;
                            default :   ;
                        }
                    #endif //MEDIAINFO_DEMUX
                #else
                    Skip_XX(Element_Size-Element_Offset,        "AAC Data");
                    audio_stream_Count=false; //Unable to parse it
                #endif
                break;
        case 1 :
                //Parsing
                Demux(Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size-Element_Offset), ContentType_MainStream);
                if (Stream[Stream_Audio].Parser)
                {
                    Open_Buffer_Continue(Stream[Stream_Audio].Parser);

                    if (Config->ParseSpeed<1.0)
                        Stream[Stream_Audio].Parser->Open_Buffer_Unsynch(); //Next frames are not parsed
                }
                else
                    Skip_XX(Element_Size-Element_Offset,        "Decoder config is missing");
                audio_stream_Count=false; //No need of more
                break;
        default: Skip_XX(Element_Size-Element_Offset,           "Unknown");
                audio_stream_Count=false; //Unable to parse it
    }
}

//---------------------------------------------------------------------------
void File_Flv::audio_MultichannelConfig()
{
    //Parsing
    Element_Begin1("MultichannelConfig");
    int8u ChannelOrder, ChannelCount;
    Get_B1 (ChannelOrder,                                       "audioChannelOrder"); Param_Info1(ChannelOrder==0?"Unspecified":(ChannelOrder==1?"Native":(ChannelOrder==2?"Custom":"")));
    Get_B1 (ChannelCount,                                       "channelCount"); //Also in the configuration of the codec or in its frames
    if (ChannelOrder==1)
        Skip_B4(                                                "audioChannelFlags");
    if (ChannelOrder==2)
        Skip_XX(ChannelCount,                                   "audioChannelMapping");
    Element_End0();
}

//---------------------------------------------------------------------------
// Start of an audio or video tag: is it only a config, and which track (the first one if there are several tracks in the tag)
// Return value is false if there are not enough bytes
bool File_Flv::ExHeader_Peek(const int8u* Data, size_t Data_Size, bool IsVideo, bool& IsConfig)
{
    if (Data_Size<2)
        return false;
    const int8u Codec=Data[0]>>4;
    if (IsVideo?(Codec<8):(Codec!=9)) // No extended header
    {
        if (!Data[1]) // AVC, HEVC or AAC sequence header
            IsConfig=IsVideo?((Data[0]&0x0F)==7 || (Data[0]&0x0F)==12):(Codec==10);
        return true;
    }

    size_t Pos=1;
    int8u PacketType=Data[0]&0x0F;
    while (PacketType==ModEx)
    {
        if (Pos+3>Data_Size)
            return false;
        size_t Size=(size_t)Data[Pos++]+1;
        if (Size==256)
        {
            Size=(((size_t)Data[Pos]<<8)|Data[Pos+1])+1;
            Pos+=2;
        }
        Pos+=Size;
        if (Pos>=Data_Size)
            return false;
        PacketType=Data[Pos++]&0x0F;
    }
    if (PacketType==(IsVideo?(int8u)Multitrack:(int8u)Audio_Multitrack))
    {
        if (Pos+6>Data_Size)
            return false;
        PacketType=Data[Pos]&0x0F;
        Tag_IsMultitrack=true;
        Tag_MultitrackType=Data[Pos]>>4;
        Tag_TrackId=Data[Pos+5]; //After the types and the FourCC
    }
    if (IsVideo)
        IsConfig=PacketType==SequenceStart && (Codec&0x07)!=Command;
    else
        IsConfig=PacketType==SequenceStart || PacketType==Audio_MultichannelConfig;
    return true;
}

//---------------------------------------------------------------------------
// Extended header, after its first 4 bits
void File_Flv::ExHeader(bool IsVideo, bool IsCommand)
{
    //Parsing
    Tag_FourCc=0;
    Tag_MultitrackType=OneTrack;
    Tag_IsMultitrack=false;
    Get_S1 (4, Tag_PacketType,                                  IsVideo?"videoPacketType":"audioPacketType"); Param_Info1(Flv_PacketType_Get(IsVideo, Tag_PacketType));
    while (Tag_PacketType==ModEx)
    {
        BS_End();
        int8u Size_minus1;
        Get_B1 (Size_minus1,                                    "modExDataSize");
        int32u Size=(int32u)Size_minus1+1;
        if (Size==256)
        {
            int16u Size2_minus1;
            Get_B2 (Size2_minus1,                               "modExDataSize");
            Size=(int32u)Size2_minus1+1;
        }
        Skip_XX(Size,                                           "modExData");
        BS_Begin();
        Skip_S1(4,                                              "packetModExType");
        Get_S1 (4, Tag_PacketType,                              IsVideo?"videoPacketType":"audioPacketType"); Param_Info1(Flv_PacketType_Get(IsVideo, Tag_PacketType));
    }
    if (IsCommand && Tag_PacketType!=Metadata)
    {
        Skip_S1(8,                                              "videoCommand");
        BS_End();
        return;
    }
    if (Tag_PacketType==(IsVideo?(int8u)Multitrack:(int8u)Audio_Multitrack))
    {
        Tag_IsMultitrack=true;
        Get_S1 (4, Tag_MultitrackType,                          "AvMultitrackType"); Param_Info1(Flv_MultitrackType[Tag_MultitrackType]);
        Get_S1 (4, Tag_PacketType,                              IsVideo?"videoPacketType":"audioPacketType"); Param_Info1(Flv_PacketType_Get(IsVideo, Tag_PacketType));
    }
    BS_End();
    if (!Tag_IsMultitrack || Tag_MultitrackType!=ManyTracksManyCodecs)
    {
    Get_C4 (Tag_FourCc,                                         IsVideo?"videoFourCc":"audioFourCc"); Element_Info1(To_Text_CC4(Tag_FourCc));
    }
}

//---------------------------------------------------------------------------
// Content of a tag with an extended header
void File_Flv::ExTracks(stream_t StreamKind)
{
    const bool IsVideo=StreamKind==Stream_Video;
    bool& IsNeeded=IsVideo?video_stream_Count:audio_stream_Count;
    do
    {
        //Track header
        const int64u Element_Size_Save=Element_Size;
        Tag_TrackId=0;
        if (Tag_IsMultitrack)
        {
            Element_Begin1("Track header");
            if (Tag_MultitrackType==ManyTracksManyCodecs)
                Get_C4 (Tag_FourCc,                             IsVideo?"videoFourCc":"audioFourCc");
            Get_B1 (Tag_TrackId,                                IsVideo?"videoTrackId":"audioTrackId"); Element_Info1(Tag_TrackId);
            if (Tag_MultitrackType!=OneTrack)
            {
                int32u Size;
                Get_B3 (Size,                                   IsVideo?"sizeOfVideoTrack":"sizeOfAudioTrack");
                if (Size<Element_Size-Element_Offset)
                    Element_Size=Element_Offset+Size;
            }
            Element_End0();
        }

        //Track data
        stream& First=Stream[StreamKind];
        if (Tag_TrackId==First.TrackId)
        {
            if (Retrieve_IsEmpty(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Format)))
            {
                if (!Count_Get(StreamKind))
                    File__Analyze::Stream_Prepare(StreamKind);
                FourCc_Fill(StreamKind, 0, Tag_FourCc);
                MustSynchronize=true; // Now, synchronization test is possible
                Synched_Force();
            }
            if (IsNeeded || Config->ParseSpeed>=1.0)
                ExData(StreamKind);
        }
        else if (!Status[IsFilled] || Tracks.find(std::make_pair(StreamKind, Tag_TrackId))!=Tracks.end()) //Tracks only at the end of the file are ignored
        {
            stream& Track=Tracks[std::make_pair(StreamKind, Tag_TrackId)];
            Track.FourCc=Tag_FourCc;
            if (Tag_PacketType!=SequenceStart && (IsVideo || Tag_PacketType!=Audio_MultichannelConfig))
            {
                TimeStamp_Update(Track);
                if (IsVideo)
                    FrameTime_Add(Track);
            }
            if (!Status[IsFilled] && (!Track.IsParsed || Config->ParseSpeed>=1.0))
            {
                Track.PacketCount++;
                Track_Parse(StreamKind, Track);
            }
        }
        if (Element_Offset<Element_Size)
            Skip_XX(Element_Size-Element_Offset,                "Data");
        Element_Size=Element_Size_Save;
    }
    while (Tag_IsMultitrack && Tag_MultitrackType!=OneTrack && Element_Offset<Element_Size);
}

//---------------------------------------------------------------------------
// Same parsing as for the first track, with the parser of this track
// IsEnd: the end of its video frame, parsed in parts, is reached
void File_Flv::Track_Parse(stream_t StreamKind, stream& Track, bool IsEnd)
{
    stream& First=Stream[StreamKind];
    bool& IsNeeded=StreamKind==Stream_Video?video_stream_Count:audio_stream_Count;
    const bool IsNeeded_Save=IsNeeded;
    IsNeeded=true;
    std::swap(First.Parser, Track.Parser);
    std::swap(First.PacketCount, Track.PacketCount);
    if (IsEnd)
        video_Parser_End();
    else
        ExData(StreamKind);
    std::swap(First.Parser, Track.Parser);
    std::swap(First.PacketCount, Track.PacketCount);
    Track.IsParsed=!IsNeeded;
    IsNeeded=IsNeeded_Save;
}

//---------------------------------------------------------------------------
// Content of a track with an extended header
void File_Flv::ExData(stream_t StreamKind)
{
    //Content of the packet
    const bool IsVideo=StreamKind==Stream_Video;
    bool& IsNeeded=IsVideo?video_stream_Count:audio_stream_Count;
    const bool IsConfig=Tag_PacketType==SequenceStart;
    if (!IsVideo && Tag_PacketType==Audio_MultichannelConfig)
        return audio_MultichannelConfig();
    if (!IsConfig && Tag_PacketType!=CodedFrames && !(IsVideo && Tag_PacketType==CodedFramesX))
        return;

    //Parser
    File__Analyze*& Parser=Stream[StreamKind].Parser;
    if (IsVideo)
        switch (Tag_FourCc)
        {
            case 0x61766331: return video_Data(7, true); //avc1
            case 0x68766331: return video_Data(12, true); //hvc1
            case 0x76766331: return video_VVC(Tag_PacketType); //vvc1
            #if defined(MEDIAINFO_AV1_YES)
            case 0x61763031: //av01
                if (!Parser)
                {
                    File_Av1* MI=new File_Av1;
                    MI->FrameIsAlwaysComplete=true;
                    Parser=MI;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            #if defined(MEDIAINFO_VP8_YES)
            case 0x76703038: //vp08
                if (!Parser)
                {
                    Parser=new File_Vp8;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            #if defined(MEDIAINFO_VP9_YES)
            case 0x76703039: //vp09
                if (!Parser)
                {
                    File_Vp9* MI=new File_Vp9;
                    MI->fromMP4=true;
                    Parser=MI;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            default: ;
        }
    else
        switch (Tag_FourCc)
        {
            case 0x2E6D7033: return audio_Data(2, true); //.mp3
            case 0x6D703461: return audio_Data(10, true); //mp4a
            #if defined(MEDIAINFO_OPUS_YES)
            case 0x4F707573: //Opus
                if (!Parser)
                {
                    Parser=new File_Opus;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            #if defined(MEDIAINFO_AC3_YES)
            case 0x61632D33: //ac-3
            case 0x65632D33: //ec-3
                if (!Parser)
                {
                    Parser=new File_Ac3;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            #if defined(MEDIAINFO_FLAC_YES)
            case 0x664C6143: //fLaC
                if (!Parser)
                {
                    File_Flac* MI=new File_Flac;
                    MI->NoFileHeader=true;
                    Parser=MI;
                    Open_Buffer_Init(Parser);
                }
                break;
            #endif
            default: ;
        }
    if (!Parser)
    {
        IsNeeded=false; //Unable to parse it
        return;
    }

    //Parsing
    if (IsConfig)
    {
        const size_t Size=(size_t)(Element_Size-Element_Offset);
        switch (Tag_FourCc)
        {
            case 0x61763031: //av01
                Open_Buffer_OutOfBand(Parser);
                break;
            case 0x76703038: //vp08
                break; //Nothing more than in the frames
            case 0x76703039: //vp09
                if (Size>=12)
                    Skip_B4(                                    "Version / Flags"); //Some writers use the content of the MP4 box
                Open_Buffer_OutOfBand(Parser);
                break;
            case 0x664C6143: //fLaC
                if (Size==34) //STREAMINFO without its block header, some writers
                {
                    int8u STREAMINFO[38]={0x80, 0x00, 0x00, 34};
                    std::memcpy(STREAMINFO+4, Buffer+Buffer_Offset+(size_t)Element_Offset, 34);
                    Open_Buffer_Continue(Parser, STREAMINFO, 38);
                    break;
                }
                if (Size>=4)
                    Skip_C4(                                    "Signature");
                Open_Buffer_Continue(Parser);
                break;
            default:
                Open_Buffer_Continue(Parser);
        }
        return;
    }
    if (IsVideo)
        return video_Parser(true);
    Open_Buffer_Continue(Parser);

    //Disabling this stream
    if (Parser->Status[IsFilled] || Parser->Status[IsFinished] || Parser->File_GoTo!=(int64u)-1 || (Config->ParseSpeed<1.0 && Stream[StreamKind].PacketCount>=300))
    {
        Parser->Open_Buffer_Unsynch();
        IsNeeded=false;
    }
}

//---------------------------------------------------------------------------
void File_Flv::meta()
{
    Element_Name("Meta");

    //Parsing
    meta_Level=0;
    meta_Depth=0;
    meta_SCRIPTDATAOBJECT();

    if (MetaData_NotTrustable)
    {
        meta_duration=0;
        Clear(Stream_Video, 0, Video_StreamSize);
        Clear(Stream_Video, 0, Video_BitRate);
        Clear(Stream_Video, 0, Video_Bits__Pixel_Frame_);
        Clear(Stream_Audio, 0, Audio_StreamSize);
        Clear(Stream_Audio, 0, Audio_BitRate);
        Clear(Stream_General, 0, General_Duration);
        Clear(Stream_General, 0, General_OverallBitRate);
    }
}

//---------------------------------------------------------------------------
void File_Flv::meta_SCRIPTDATAOBJECT()
{
    //Parsing Value
    std::string StringData;
    meta_SCRIPTDATAVALUE(StringData);
    meta_SCRIPTDATAVALUE(StringData);
}

//---------------------------------------------------------------------------
void File_Flv::meta_SCRIPTDATAVARIABLE()
{
    std::string StringData;
    int16u StringLength;
    Element_Begin0();
    Get_B2 (StringLength,                                       "StringLength");
    Get_String(StringLength, StringData,                        "StringData");
    Element_Name(StringData.c_str());

    //Parsing Value
    meta_SCRIPTDATAVALUE(StringData);
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Flv::meta_SCRIPTDATAVALUE(const std::string &StringData)
{
    if (meta_Depth>=64)
    {
        Trusted_IsNot("Too many nested elements");
        Element_Offset=Element_Size; //Forcing the end of parsing
        return;
    }
    meta_Depth++;
    meta_SCRIPTDATAVALUE_Content(StringData);
    meta_Depth--;
}

//---------------------------------------------------------------------------
void File_Flv::meta_SCRIPTDATAVALUE_Content(const std::string &StringData)
{
    std::string StringDataModified(StringData);
    if (!StringDataModified.empty() && StringDataModified[0]=='_')
        StringDataModified.erase(StringDataModified.begin());

    //Parsing
    int8u Type;
    Get_B1 (Type,                                               "Type"); Param_Info1C((Type<0x12), Flv_TagType[Type]);
    switch (Type)
    {
        case 0x00 : //DOUBLE --> 64 bits Big endian float
            {
                float64 Value;
                Get_BF8(Value,                                 "Value");
                if (Value==0)
                    break;
                std::string ToFill;
                string ValueS;
                stream_t StreamKind=Stream_General;
                     if (StringDataModified=="width") {ToFill="Width"; StreamKind=Stream_Video; ValueS=To_Text(Value, 0); video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="height") {ToFill="Height"; StreamKind=Stream_Video; ValueS=To_Text(Value, 0); video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="duration") meta_duration=Value*1000;
                else if (StringDataModified=="audiodatarate") {ToFill="BitRate"; StreamKind=Stream_Audio; ValueS=To_Text(Value*1000, 0);}
                else if (StringDataModified=="framerate") {ToFill="FrameRate"; StreamKind=Stream_Video; ValueS=To_Text(Value, 3); video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="videoframerate") {ToFill="FrameRate"; StreamKind=Stream_Video; ValueS=To_Text(Value, 3); video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="filesize") {if (Value>=0 && Value<18446744073709551616.0) meta_filesize=(int64u)Value;}
                else if (StringDataModified=="audiosize") {ToFill="StreamSize"; StreamKind=Stream_Audio; ValueS=To_Text(Value, 0); if (Value>File_Size) MetaData_NotTrustable=true;}
                else if (StringDataModified=="videosize") {ToFill="StreamSize"; StreamKind=Stream_Video; ValueS=To_Text(Value, 0); if (Value>File_Size) MetaData_NotTrustable=true; video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="videodatarate") {ToFill="BitRate"; StreamKind=Stream_Video; ValueS=To_Text(Value*1000, 0); video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="videocodecid") {; video_stream_Count=true;} //1 file with FrameRate tag and video stream but no video present tag
                else if (StringDataModified=="audiodelay") {ToFill="Delay"; StreamKind=Stream_Audio; if (Value>0) ValueS=To_Text(Value*1000, 0);}
                else if (StringDataModified=="audiosamplerate") {ToFill="SamplingRate"; StreamKind=Stream_Audio; if (Value>0) ValueS=To_Text(Value, 0);}
                else if (StringDataModified=="audiosamplesize") {ToFill="BitDepth"; StreamKind=Stream_Audio; if (Value>0) ValueS=To_Text(Value, 0);}
                else if (StringDataModified=="totalduration") {ToFill="Duration"; StreamKind=Stream_General; ValueS=To_Text(Value*1000, 0);}
                else if (StringDataModified=="totaldatarate") {ToFill="OverallBitRate"; StreamKind=Stream_General; ValueS=To_Text(Value*1000, 0);}
                else if (StringDataModified=="totalframes") {ToFill="FrameCount"; StreamKind=Stream_Video; ValueS=To_Text(Value, 0);}
                else if (StringDataModified=="bytelength") {if (File_Size!=Value) MetaData_NotTrustable=true;}
                else if (!(StringDataModified=="datasize"
                       || StringDataModified=="lasttimestamp"
                       || StringDataModified=="lastkeyframetimestamp"
                       || StringDataModified=="lastkeyframelocation"
                       || StringDataModified=="canSeekToEnd"
                       || StringDataModified=="keyframes_times"
                       || StringDataModified=="keyframes_filepositions"
                       || StringDataModified=="aacaot"
                       || StringDataModified=="audiochannels"
                       || StringDataModified=="audiocodecid"
                       || StringDataModified=="avclevel"
                       || StringDataModified=="avcprofile"
                       || StringDataModified=="moovPosition")) {StreamKind=Stream_General; ToFill=StringData; ValueS=To_Text(Value);}
                #if MEDIAINFO_TRACE
                    if (ValueS.empty())
                        ValueS=To_Text(Value, 0);
                    Element_Info1(ValueS);
                #endif //MEDIAINFO_TRACE
                if (StreamKind==Stream_Video && ToFill=="FrameRate")
                {
                    if (Retrieve_Value(Stream_Video, 0, Video_FrameRate).To_float32()<1000 && Value>=1000)
                        ToFill.clear(); //Such incoherency was found in 1 file (e.g. 30 then 30000)
                }
                if (!ToFill.empty())
                {
                    Fill(StreamKind, 0, ToFill.c_str(), ValueS, true);
                    if (ToFill=="FrameRate")
                    {
                        video_stream_FrameRate_Detected=true;
                        Fill(StreamKind, 0, "FrameRate_Mode", "CFR", Unlimited, true, true);
                    }
                }
            }
            break;
        case 0x01 : //UI8
            {
                int8u Value;
                Get_B1 (Value,                                  "Value");
                std::string ToFill;
                     if (StringDataModified=="haskeyframes") {}
                else if (StringDataModified=="hasKeyframes") {}
                else if (StringDataModified=="hasVideo") {}
                else if (StringDataModified=="stereo") {}
                else if (StringDataModified=="canSeekToEnd") {}
                else if (StringDataModified=="hasAudio") {}
                else if (StringDataModified=="hasmetadata") {}
                else if (StringDataModified=="hasMetadata") {}
                else if (StringDataModified=="hasCuePoints") {}
                else if (StringDataModified=="canseekontime") {}
                else {ToFill=StringData;}
                Element_Info1(Value);
                Fill(Stream_General, 0, ToFill.c_str(), Value?"Yes":"No", Unlimited, true, true);
            }
            break;
        case 0x02 : //SCRIPTDATASTRING
             {
                int16u Value_Size;
                Get_B2 (Value_Size,                             "Value_Size");
                if (Value_Size)
                {
                    string Value;
                    Get_UTF8(Value_Size, Value,                 "Value");
                    size_t ToFill=(size_t)-1;
                    std::string ToFillS;
                         if (StringDataModified=="creator") {ToFill=General_Encoded_Application;}
                    else if (StringDataModified=="creationdate") {ToFill=General_Encoded_Date; Value=To_Text_Date(Value);}
                    else if (StringDataModified=="encoder") {ToFill=General_Encoded_Application;}
                    else if (StringDataModified=="Encoded_With") {ToFill=General_Encoded_Application;}
                    else if (StringDataModified=="Encoded_By") {ToFill=General_Encoded_Application;}
                    else if (StringDataModified=="metadatacreator") {ToFill=General_Tagged_Application;}
                    else if (StringDataModified=="title") {ToFill=General_Title;}
                    else if (StringDataModified=="creation_time") {ToFill=General_Encoded_Date; Value+=" UTC";}
                    else if (StringDataModified=="sourcedata") {}
                    else if (StringDataModified=="audiocodecid") {}
                    else if (StringDataModified=="videocodecid") {}
                    else if (!(StringDataModified=="major_brand"
                            || StringDataModified=="minor_version"
                            || StringDataModified=="compatible_brands"))
                        ToFillS=StringData;
                    if (Value.find('\r')!=std::string::npos)
                        Value.resize(Value.find('\r'));
                    if (Value.find('\n')!=std::string::npos)
                        Value.resize(Value.find('\n'));
                    Element_Info1(Value);
                    if (ToFill!=(size_t)-1)
                        Fill(Stream_General, 0, ToFill, Value, true);
                    else if (!ToFillS.empty())
                        Fill(Stream_General, 0, StringData.c_str(), Value, true);
                }
            }
            break;
        case 0x03 : //SCRIPTDATAOBJECT[n]
        case 0x10 : //Typed object - SCRIPTDATAOBJECT[n]
            {
                std::string StringData2;
                int16u StringLength2;
                meta_Level++;
                meta_LevelFinished[meta_Level]=false;
                while (!meta_LevelFinished[meta_Level])
                {
                    if (Element_Offset>=Element_Size)
                        break;
                    Element_Begin0();
                    Get_B2 (StringLength2,                          "StringLength2");
                    Get_String(StringLength2, StringData2,          "StringData2");
                    Element_Name(StringData2.empty()?"EndOfObject":StringData2.c_str());
                    meta_SCRIPTDATAVALUE(StringData+'_'+StringData2);
                    Element_End0();
                }
                meta_Level--;
            }
            break;
        case 0x04 : //SCRIPTDATASTRING defining the MovieClip path
            {
                int16u Value_Size;
                Get_B2 (Value_Size,                             "Value_Size");
                if (Value_Size)
                {
                    string Value;
                    Get_UTF8(Value_Size, Value,                 "Value");
                    if (Value=="unknown") Value.clear();
                    Element_Info1C((!Value.empty()), Value);
                    Fill(Stream_General, 0, StringData.c_str(), Value, true);
                }
            }
            break;
        case 0x05 : //NULL
        case 0x06 : //Undefined - NULL
        case 0x0D : //Unsupported - NULL
            break;
        case 0x07 : //UI16
            {
                int16u Value;
                Get_B2 (Value,                                  "Value");
                Element_Info1(Value);
                Fill(Stream_General, 0, StringData.c_str(), Value);
            }
            break;
        case 0x08 : //SCRIPTDATAVARIABLE[ECMAArrayLength]
            {
                int32u ECMAArrayLength;
                Get_B4 (ECMAArrayLength,                        "ECMAArrayLength");
                Element_Info1(To_Text(ECMAArrayLength)+" elements");
                Loop_CheckValue(ECMAArrayLength, 3, "ECMAArrayLength"); //Name length and type
                for (int32u Pos=0; Pos<ECMAArrayLength; Pos++)
                {
                    meta_SCRIPTDATAVARIABLE();
                    if (meta_LevelFinished[meta_Level])
                        Pos=ECMAArrayLength; //Finished
                }
            }
            break;
        case 0x09 :
            Element_Info1("EndOfObject");
            meta_LevelFinished[meta_Level]=true;
            break;
        case 0x0A : //SCRIPTDATAVARIABLE[n]
        case 0x0E : //RecordSet - SCRIPTDATAVARIABLE[n]
            {
                int32u Count;
                Get_B4 (Count,                                  "Count");
                Loop_CheckValue(Count, 1, "Count"); //Type
                for (int32u Pos=0; Pos<Count; Pos++)
                    meta_SCRIPTDATAVALUE(StringData);
            }
            break;
        case 0x0B : //SCRIPTDATADATE
            {
                float64 Value;
                Get_BF8(Value,                                 "Value");
                string ValueS;
                ValueS=To_Text_Date(float64_int64s(Value/1000, false));
                Param_Info1(ValueS);
                Skip_B2(                                        "Local_Offset_Minutes");
                std::string ToFill;
                     if (StringData=="metadatadate") {ToFill="Tagged_Date";}
                else {ToFill=StringData;}
                Element_Info1(ValueS);
                if (!ValueS.empty())
                {
                    Text_Remove(ValueS, "UTC ");
                    ValueS +=" UTC";
                }
                Fill(Stream_General, 0, ToFill.c_str(), ValueS, true);
            }
            break;
        case 0x0C : //SCRIPTDATALONGSTRING
        case 0x0F : //XML - SCRIPTDATALONGSTRING
            {
                int32u Value_Size;
                Get_B4 (Value_Size,                             "Value_Size");
                if (Value_Size)
                {
                    string Value;
                    Get_UTF16B(Value_Size, Value,               "Value");
                    std::string ToFill;
                         if (StringData=="creator") {ToFill="Encoded_Application";}
                    else if (StringData=="liveXML") {}
                    else if (StringData=="metadatacreator") {ToFill="Tagged_Application";}
                    else if (StringData=="creationdate") {ToFill="Encoded_Date"; Value=To_Text_Date(Value);}
                    else {ToFill=StringData;}
                    Element_Info1(Value);
                    if (!ToFill.empty())
                        Fill(Stream_General, 0, ToFill.c_str(), Value, true);
                }
            }
            break;
        case 0x11 : //AMF3 data
            {
                int32u TypeCode;
                Get_B4 (TypeCode,                               "AMF3 type code"); Param_Info1C((TypeCode<0x0D), Flv_Amf3Type[TypeCode]);
                switch (TypeCode)
                {
                    case 0x00 : //undefined
                    case 0x01 : //null
                    case 0x02 : //boolean-false
                    case 0x03 : //boolean-true
                        break;
                    default : //Not implemented or unknown
                        Element_Offset=Element_Size;
                }
            }
            break;
        default : //Unknown
            Element_Offset=Element_Size; //Forcing the end of parsing
    }
}

//---------------------------------------------------------------------------
void File_Flv::Rm()
{
    Element_Name("Real Media tags");

    //Creating the parser
    File_Rm MI;
    Open_Buffer_Init(&MI);

    //Parsing
    Open_Buffer_Continue(&MI);

    //Filling
    File__Analyze::Finish(&MI);
    Merge(MI, Stream_General, 0, 0);
    Fill(Stream_General, 0, General_Format, "Flash Video", Unlimited, true, true); //Not the format of the tags
}

} //NameSpace

#endif //MEDIAINFO_FLV_YES
