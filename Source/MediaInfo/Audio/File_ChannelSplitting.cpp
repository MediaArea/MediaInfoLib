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
#if defined(MEDIAINFO_SMPTEST0337_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_ChannelSplitting.h"
#if defined(MEDIAINFO_SMPTEST0337_YES)
    #include "MediaInfo/Audio/File_SmpteSt0337.h"
#endif
#if defined(MEDIAINFO_PCM_YES)
    #include "MediaInfo/Audio/File_Pcm.h"
#endif
#if MEDIAINFO_EVENTS
    #include "MediaInfo/MediaInfo_Events.h"
#endif //MEDIAINFO_EVENTS
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Constants
//***************************************************************************

static const size_t Chunk_Size=64*1024;

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

File_ChannelSplitting::File_ChannelSplitting()
:File_Pcm_Base()
{
    //Configuration
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=0; // MediaInfo_Parser_ChannelSplitting;
        StreamIDs_Width[0]=1;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        Demux_Level=2; //Container
    #endif //MEDIAINFO_DEMUX
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(0); //Container1
    #endif //MEDIAINFO_TRACE
    StreamSource=IsStream;
    PacketMustAlwaysBeComplete=false;

    //In
    BitDepth=0;
    Sign='\0';
    SamplingRate=0;
    Aligned=false;
    Common=NULL;
    Channel_Total=1;

    //Temp
    FrameInfo_IsSent=false;
    Samples_Count=0;
}

File_ChannelSplitting::~File_ChannelSplitting()
{
    delete Common; //Common=NULL;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_ChannelSplitting::Streams_Fill()
{
    size_t TotalChannelsCount=0;
    size_t PcmChannelsCount=0;
    size_t AdmChannelsCount=0;
    for (int c=0; c<2; c++)
    {
        TotalChannelsCount+=Common->SplittedChannels[c].size();
        PcmChannelsCount+=Common->SplittedChannels[c].size();
        for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
        {
            std::vector<File__Analyze*>& Parsers=Common->SplittedChannels[c][i]->Parsers;

            if (Parsers.size()!=1)
                continue;
            Fill(Parsers[0]);
            if (Parsers[0]->Count_Get(Stream_Audio))
            {
                PcmChannelsCount--;
                const Variant Metadata_Format=Parsers[0]->Retrieve(Stream_Audio, 0, "Metadata_Format");
                if (Metadata_Format.Text_StartsWith("ADM") || Metadata_Format.Text_StartsWith("S-ADM"))
                    AdmChannelsCount++;
            }
        }
    }
    if (PcmChannelsCount+AdmChannelsCount==TotalChannelsCount)
    {
        File_Pcm Parser;
        Parser.Codec=Codec;
        Parser.Sign=Sign;
        Parser.BitDepth=BitDepth;
        Parser.Channels=Channel_Total;
        Parser.SamplingRate=SamplingRate;
        Parser.Endianness=Endianness;
        Open_Buffer_Init(&Parser);
        Parser.Accept();
        Fill(&Parser);
        Merge(Parser);

        for (int c=0; c<2; c++)
            for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
            {
                std::vector<File__Analyze*>& Parsers=Common->SplittedChannels[c][i]->Parsers;

                Merge(*Parsers[0], Stream_Audio, 0, 0);
            }
        return;
    }

    Fill(Stream_General, 0, General_Format, "ChannelSplitting");
    StreamSource_IsShared=true;

    for (size_t i=0; i<Common->SplittedChannels[1].size(); i++)
    {
        std::vector<File__Analyze*>& Parsers=Common->SplittedChannels[1][i]->Parsers;

        if (Parsers.size()!=1)
            continue;
        Fill(Parsers[0]);

        if (!Parsers[0]->Status[IsAccepted])
        {
            for (int j=0; j<2; j++)
            {
                File_Pcm Parser;
                Parser.Codec=Codec;
                Parser.Sign=Sign;
                Parser.BitDepth=BitDepth;
                Parser.Channels=1;
                Parser.SamplingRate=SamplingRate;
                Parser.Endianness=Endianness;
                Open_Buffer_Init(&Parser);
                Parser.Accept();
                Fill(&Parser);
                size_t Pos=Count_Get(Stream_Audio);
                Merge(Parser);
                Fill(Stream_Audio, Pos, Audio_ID, i*2+1+j);
                Fill(Stream_Audio, Pos, Audio_MuxingMode, "Multiple");
            }
            continue;
        }

        size_t Pos=Count_Get(Stream_Audio);
        Merge(*Parsers[0]);
        for (size_t j=0; j<Parsers[0]->Count_Get(Stream_Audio); j++)
        {
            string ID=To_Text(i*2+1)+" / "+To_Text(i*2+2);
            const string ID_Parser=Parsers[0]->Retrieve_Value(Stream_Audio, j, Audio_ID).To_UTF8();
            if (!ID_Parser.empty())
            {
                ID+='-';
                ID+=ID_Parser;
            }
            Fill(Stream_Audio, Pos+j, Audio_ID, ID, true);
            string MuxingMode="Multiple";
            const string MuxingMode_Parser=Parsers[0]->Retrieve_Value(Stream_Audio, j, Audio_MuxingMode).To_UTF8();
            if (!MuxingMode_Parser.empty())
            {
                MuxingMode+=" / ";
                MuxingMode+=MuxingMode_Parser;
            }
            Fill(Stream_Audio, Pos+j, Audio_MuxingMode, MuxingMode, true);
        }
    }
}

//---------------------------------------------------------------------------
void File_ChannelSplitting::Streams_Finish()
{
    //Blocks of the container, not frames of the first stream
    Frame_Count=(int64u)-1;

    for (int c=0; c<2; c++)
        for (size_t i = 0; i<Common->SplittedChannels[c].size(); i++)
        {
            std::vector<File__Analyze*>& Parsers=Common->SplittedChannels[c][i]->Parsers;
        
            if (Parsers.size()!=1)
                continue;

            Finish(Parsers[0]);
        }
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_ChannelSplitting::Read_Buffer_Init()
{
    if (Common==NULL)
    {
        if (Channel_Total<2 || (BitDepth!=16 && BitDepth!=24 && BitDepth!=32))
        {
            Reject();
            return;
        }

        //Common
        Common=new common;
        for (int c=0; c<2; c++)
        {
            Common->SplittedChannels[c].resize(Channel_Total/(1+c));

            for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
            {
                Common->SplittedChannels[c][i]=new common::channel;
                std::vector<File__Analyze*>& Parsers=Common->SplittedChannels[c][i]->Parsers;

                //SMPTE ST 337
                {
                    File_SmpteSt0337* Parser=new File_SmpteSt0337;
                    Parser->BitDepth=BitDepth;
                    Parser->Endianness=Endianness;
                    Parser->Channels=(int8u)(1+c);
                    Parser->Aligned=Aligned;
                    Parsers.push_back(Parser);
                }

                // PCM // TODO (currently no demux)

                //for all parsers
                for (size_t Pos=0; Pos<Parsers.size(); Pos++)
                {
                    #if MEDIAINFO_DEMUX
                        if (Config->Demux_Unpacketize_Get())
                        {
                            Parsers[Pos]->Demux_UnpacketizeContainer=true;
                            Parsers[Pos]->Demux_Level=2; //Container
                            Demux_Level=4; //Intermediate
                        }
                    #endif //MEDIAINFO_DEMUX
                    Element_Code=i+1;
                    Open_Buffer_Init(Parsers[Pos]);
                }
            }
        }
    }
}

//---------------------------------------------------------------------------
// Samples of a pair of channels, to each channel and to the pair
template<size_t BytesPerSample>
static void ChannelSplitting_Copy(const int8u* Source, size_t Frame_Count, size_t BytesPerFrame, File_ChannelSplitting::common::channel* Channel0, File_ChannelSplitting::common::channel* Channel1, File_ChannelSplitting::common::channel* Pair)
{
    int8u* Dest0=Channel0->Buffer+Channel0->Buffer_Size;
    int8u* Dest1=Channel1->Buffer+Channel1->Buffer_Size;
    int8u* DestPair=Pair->Buffer+Pair->Buffer_Size;
    for (size_t f=0; f<Frame_Count; f++)
    {
        std::memcpy(Dest0, Source, BytesPerSample);
        std::memcpy(Dest1, Source+BytesPerSample, BytesPerSample);
        std::memcpy(DestPair, Source, BytesPerSample*2);
        Dest0+=BytesPerSample;
        Dest1+=BytesPerSample;
        DestPair+=BytesPerSample*2;
        Source+=BytesPerFrame;
    }
    Channel0->Buffer_Size+=Frame_Count*BytesPerSample;
    Channel1->Buffer_Size+=Frame_Count*BytesPerSample;
    Pair->Buffer_Size+=Frame_Count*BytesPerSample*2;
}

//---------------------------------------------------------------------------
void File_ChannelSplitting::Read_Buffer_Continue()
{
    //Handling of multiple frames in one block
    if (Buffer_Size==0 && Status[IsAccepted])
    {
        Read_Buffer_Continue_Parse();
        return;
    }

    if (!Common)
        return;

    const size_t BytesPerFrame=Channel_Total*(BitDepth/8);
    const size_t Frame_Count_Total=Buffer_Size/BytesPerFrame;
    Samples_Count+=Frame_Count_Total;
    Buffer_Offset=0;
    Skip_XX(Frame_Count_Total*BytesPerFrame,                    "Channel grouping data");
    Element_Offset=0;

    //Parsing by chunks, for limiting the size of the buffers of the channels
    size_t Frame_Count_Max=Chunk_Size/BytesPerFrame;
    #if MEDIAINFO_TRACE
        if (Config_Trace_Level) //The trace shows the block as a whole
            Frame_Count_Max=Frame_Count_Total;
    #endif //MEDIAINFO_TRACE
    #if MEDIAINFO_DEMUX
        if (Config_Demux) //The block is sent as a whole
            Frame_Count_Max=Frame_Count_Total;
    #endif //MEDIAINFO_DEMUX
    if (!Packet_IsContinued)
        FrameInfo_IsSent=false;
    const auto Frame_Count_NotParsedIncluded_Save=Frame_Count_NotParsedIncluded;
    size_t Frame_Pos=0;
    do
    {
        const size_t Frame_Count_ToCopy=Frame_Count_Total-Frame_Pos<Frame_Count_Max?(Frame_Count_Total-Frame_Pos):Frame_Count_Max;
        Buffer_Offset=Frame_Pos*BytesPerFrame;
        Channels_Copy(Frame_Count_ToCopy);
        Frame_Pos+=Frame_Count_ToCopy;
        if (FrameInfo_IsSent)
            Frame_Count_NotParsedIncluded=(int64u)-1; //The parsers go on with their own count
        else
            FrameInfo_Send();
        AllFilled=true;
        AllFinished=true;
        SplittedChannels_c=0;
        SplittedChannels_i=0;
        Read_Buffer_Continue_Parse(Frame_Pos>=Frame_Count_Total && !Packet_RemainingSize);
        Frame_Count_NotParsedIncluded=Frame_Count_NotParsedIncluded_Save;
    }
    while (Frame_Pos<Frame_Count_Total);
    Buffer_Offset=Frame_Count_Total*BytesPerFrame;
    Element_WaitForMoreData();
}

//---------------------------------------------------------------------------
void File_ChannelSplitting::FrameInfo_Send()
{
    for (int c=0; c<2; c++)
        for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
        {
            common::channel* SplittedChannel=Common->SplittedChannels[c][i];

            for (size_t Pos=0; Pos<SplittedChannel->Parsers.size(); Pos++)
            {
                if (FrameInfo_Next.DTS!=(int64u)-1)
                    SplittedChannel->Parsers[Pos]->FrameInfo = FrameInfo_Next; //AES3 parse has its own buffer management
                else if (FrameInfo.DTS!=(int64u)-1)
                    SplittedChannel->Parsers[Pos]->FrameInfo = FrameInfo;
            }
        }
    FrameInfo=frame_info();
    FrameInfo_IsSent=true;
}

//---------------------------------------------------------------------------
// From Buffer_Offset
void File_ChannelSplitting::Channels_Copy(size_t Frame_Count_ToCopy)
{
    //Size of buffer
    bool OddChannelCount=Channel_Total&1;
    size_t PairCount=Channel_Total/2;
    size_t BytesPerSample=BitDepth/8;
    size_t BytesToCopy=Channel_Total*BytesPerSample;
    for (int c=0; c<2; c++)
        for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
        {
            common::channel* SplittedChannel=Common->SplittedChannels[c][i];

            if (Frame_Count_ToCopy*BytesPerSample*(1+c)>SplittedChannel->Buffer_Size_Max)
                SplittedChannel->resize(Frame_Count_ToCopy*BytesPerSample*(1+c));
            SplittedChannel->Buffer_Size=0;
        }

    //Copying to splitted channels
    vector<common::channel*>& SplittedChannels0=Common->SplittedChannels[0];
    vector<common::channel*>& SplittedChannels1=Common->SplittedChannels[1];
    for (size_t i=0; i<PairCount; i++)
    {
        common::channel* SplittedChannel00=SplittedChannels0[i*2];
        common::channel* SplittedChannel01=SplittedChannels0[i*2+1];
        common::channel* SplittedChannel1= SplittedChannels1[i];

        // Copy first channel data, second channel data, and both (interleaved with paired channel)
        const int8u* Source=Buffer+Buffer_Offset+i*2*BytesPerSample;
        switch (BytesPerSample)
        {
            case 2 : ChannelSplitting_Copy<2>(Source, Frame_Count_ToCopy, BytesToCopy, SplittedChannel00, SplittedChannel01, SplittedChannel1); break;
            case 3 : ChannelSplitting_Copy<3>(Source, Frame_Count_ToCopy, BytesToCopy, SplittedChannel00, SplittedChannel01, SplittedChannel1); break;
            default: ChannelSplitting_Copy<4>(Source, Frame_Count_ToCopy, BytesToCopy, SplittedChannel00, SplittedChannel01, SplittedChannel1); break;
        }
    }
    if (OddChannelCount)
    {
        common::channel* SplittedChannel00=SplittedChannels0[Channel_Total-1];
        const int8u* Source=Buffer+Buffer_Offset+PairCount*2*BytesPerSample;
        int8u* Dest=SplittedChannel00->Buffer+SplittedChannel00->Buffer_Size;
        for (size_t f=0; f<Frame_Count_ToCopy; f++)
        {
            std::memcpy(Dest, Source, BytesPerSample);
            Dest+=BytesPerSample;
            Source+=BytesToCopy;
        }
        SplittedChannel00->Buffer_Size+=Frame_Count_ToCopy*BytesPerSample;
    }
}

//---------------------------------------------------------------------------
// IsBlockEnd: false if there is more data in the block, the status of the parsers is tested only at its end
void File_ChannelSplitting::Read_Buffer_Continue_Parse(bool IsBlockEnd)
{
    for (; SplittedChannels_c<2; SplittedChannels_c++)
    {
        for (; SplittedChannels_i<Common->SplittedChannels[SplittedChannels_c].size(); SplittedChannels_i++)
        {
            common::channel* SplittedChannel=Common->SplittedChannels[SplittedChannels_c][SplittedChannels_i];

            for (size_t Pos=0; Pos<SplittedChannel->Parsers.size(); Pos++)
            {
                Element_Code=SplittedChannels_i*2+1;
                #if MEDIAINFO_DEMUX
                    Demux(Buffer+Buffer_Offset, Buffer_Size-Buffer_Offset, ContentType_MainStream);
                #endif //MEDIAINFO_EVENTS
                Open_Buffer_Continue(SplittedChannel->Parsers[Pos], SplittedChannel->Buffer, SplittedChannel->Buffer_Size, false);

                //Multiple parsers
                if (SplittedChannel->Parsers.size()>1)
                {
                    //Test if valid
                    if (!Status[IsAccepted] && SplittedChannel->Parsers[SplittedChannel->Parsers.size()-1]->Frame_Count+1 >= ((File_Pcm*)SplittedChannel->Parsers[SplittedChannel->Parsers.size()-1])->Frame_Count_Valid)
                    {
                        //Rejecting here, else the parser may emit a frame before we detect that we want to reject the stream because there are no PCM stream (not handled here)
                        Reject();
                        return;
                    }
                    if (!SplittedChannel->Parsers[Pos]->Status[IsAccepted] && SplittedChannel->Parsers[Pos]->Status[IsFinished])
                    {
                        delete static_cast<MediaInfoLib::File__Analyze*>(*(SplittedChannel->Parsers.begin()+Pos));
                        SplittedChannel->Parsers.erase(SplittedChannel->Parsers.begin()+Pos);
                        Pos--;
                    }
                    else if (SplittedChannel->Parsers.size()>1 && SplittedChannel->Parsers[Pos]->Status[IsAccepted])
                    {
                        if (Pos==SplittedChannel->Parsers.size()-1)
                            SplittedChannel->IsPcm=true; //Last parser is PCM
                        
                        File__Analyze* Parser=SplittedChannel->Parsers[Pos];
                        for (size_t Pos2=0; Pos2<SplittedChannel->Parsers.size(); Pos2++)
                        {
                            if (Pos2!=Pos)
                                delete static_cast<MediaInfoLib::File__Analyze*>(*(SplittedChannel->Parsers.begin()+Pos2));
                        }
                        SplittedChannel->Parsers.clear();
                        SplittedChannel->Parsers.push_back(Parser);
                    }
                }
            }
            if (!IsBlockEnd)
                continue;
            if (!Status[IsAccepted] && !SplittedChannel->IsPcm && SplittedChannel->Parsers.size()==1 && SplittedChannel->Parsers[0]->Status[IsAccepted])
                Accept();

            //Once data bursts are found in some channels, the other channels are PCM if there is no sync after 1 s (the first
            //sync of the data bursts is at most 0.5 s after the start in the known files), else they are parsed up to the end
            if (Status[IsAccepted] && Config->ParseSpeed<1.0 && !SplittedChannel->IsPcm && SplittedChannel->Parsers.size()==1 && !SplittedChannel->Parsers[0]->Status[IsAccepted] && !SplittedChannel->Parsers[0]->Status[IsFinished] && !SplittedChannel->Parsers[0]->Synched && Samples_Count>=(SamplingRate?SamplingRate:48000))
                Reject(SplittedChannel->Parsers[0]);
            if (SplittedChannel->IsPcm || SplittedChannel->Parsers.size()!=1 || (!SplittedChannel->Parsers[0]->Status[IsFinished] && !SplittedChannel->Parsers[0]->Status[IsFilled]))
                AllFilled=false;
            if (SplittedChannel->IsPcm || SplittedChannel->Parsers.size()!=1 || !SplittedChannel->Parsers[0]->Status[IsFinished])
                AllFinished=false;

            #if MEDIAINFO_DEMUX
                if (Config->Demux_EventWasSent)
                {
                    SplittedChannels_i++;
                    return;
                }
            #endif //MEDIAINFO_DEMUX
        }
        SplittedChannels_i=0;
    }
    if (!IsBlockEnd)
        return;
    Frame_Count++;
    if (!Status[IsFilled] && AllFilled)
        Fill();
    if (!Status[IsFinished] && AllFinished)
        Finish();
}

//---------------------------------------------------------------------------
void File_ChannelSplitting::Read_Buffer_Unsynched()
{
    if (!Common)
        return;

    for (int c=0; c<2; c++)
        for (size_t i=0; i<Common->SplittedChannels[c].size(); i++)
        {
            common::channel* SplittedChannel=Common->SplittedChannels[c][i];

            for (size_t Pos=0; Pos<SplittedChannel->Parsers.size(); Pos++)
                if (SplittedChannel->Parsers[Pos])
                    SplittedChannel->Parsers[Pos]->Open_Buffer_Unsynch();
        }
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_SMPTEST0337_YES
