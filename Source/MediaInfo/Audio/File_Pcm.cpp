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
#if defined(MEDIAINFO_PCM_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_Pcm.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include <cstring>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
static const char* Smpte_St0302_ChannelsPositions(int8u Channels)
{
    switch (Channels)
    {
        case  2 : return "Front: L R";                                  //2 channels
        case  4 : return "Front: L C R, LFE";                           //4 channels
        case  6 : return "Front: L C R, Side: L R, LFE";                //6 channels
        case  8 : return "Front: L C R, Side: L R, Back: L R, LFE";     //8 channels
        default : return "";
    }
}

//---------------------------------------------------------------------------
static const char* Smpte_St0302_ChannelsPositions2(int8u Channels)
{
    switch (Channels)
    {
        case  2 : return "2/0/0";                                       //2 channels
        case  4 : return "3/0/0.1";                                     //4 channels
        case  6 : return "3/2/0.1";                                     //6 channels
        case  8 : return "3/2/2.1";                                     //8 channels
        default : return "";
    }
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Pcm::File_Pcm()
:File_Pcm_Base()
{
    //Configuration
    ParserName="PCM";
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Pcm;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    StreamSource=IsStream;
    PTS_DTS_Needed=true;
    PacketMustAlwaysBeComplete=false;

    //In
    Frame_Count_Valid=16;
    BitDepth=0;
    BitDepth_Significant=0;
    Channels=0;
    SamplingRate=0;
    Sign='\0';

    //Temp
    Auro_Size=0;
    Auro_Detected=false;
    #if MEDIAINFO_CONFORMANCE
    IsNotSilence=false;
    #endif
}

//***************************************************************************
// Out
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Pcm::IsComplete() const
{
    if (!Status[IsAccepted])
        return false;
    if (BitDepth==24 && Channels && (Endianness=='L' || !Endianness) && !Auro_Detected)
        return false; //Auro-3D detection not done
    #if MEDIAINFO_CONFORMANCE
    if (Config->ParseSpeed>=1 && !IsNotSilence)
        return false; //Silence detection
    #endif
    return true;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Pcm::Streams_Fill()
{
    if (Count_Get(Stream_Audio)==0)
    {
        Stream_Prepare(Stream_Audio);
        Fill(Stream_Audio, 0, Audio_Format, "PCM");
        Fill(Stream_Audio, 0, Audio_Codec, "PCM");
    }

    //Microsoft WaveFormatEx to Waveformat
    if (Codec.size() == 36 && Codec.find("0000")==0 && Codec.substr(8)=="-0000-0010-8000-00AA00389B71")
    {
        Codec.resize(8);
        Text_TrimLeft(Codec, '0');
    }

    //Filling
    string Firm, ITU, Law;
         if (Codec=="EVOB")             {Firm="";      Endianness='B';            Sign='S';}                        //PCM Signed 16 bits Big Endian, Interleavement is for 2 samples*2 channels L0-1/L0-0/R0-1/R0-0/L1-1/L1-0/R1-1/R1-0/L0-2/R0-2/L1-2/R1-2, http://wiki.multimedia.cx/index.php?title=PCM
    else if (Codec=="VOB")              {Firm="";      Endianness='B';            Sign='S';}                        //PCM Signed 16 bits Big Endian, Interleavement is for 2 samples*2 channels L0-1/L0-0/R0-1/R0-0/L1-1/L1-0/R1-1/R1-0/L0-2/R0-2/L1-2/R1-2, http://wiki.multimedia.cx/index.php?title=PCM
    else if (Codec=="M2TS")             {Firm="";      Endianness='B';            Sign='S';}                        //PCM Signed         Big Endian
    else if (Codec=="A_PCM/FLOAT/IEEE") {Firm="";      Endianness='L';            Sign='F';}
    else if (Codec=="A_PCM/INT/BIG")    {Firm="";      Endianness='B';}
    else if (Codec=="A_PCM/INT/LIT")    {Firm="";      Endianness='L';}
    else if (Codec=="A_PCM/INT/LITTLE") {Firm="";      Endianness='L';}
    else if (Codec=="A_PCM/INT/FLOAT")  {Firm="";      Endianness='B';            Sign='F';}
    else if (Codec=="fl32" || Codec=="FL32") {if (!Endianness) Endianness='B';    Sign='F'; BitDepth=32;}
    else if (Codec=="fl64" || Codec=="FL64") {if (!Endianness) Endianness='B';    Sign='F'; BitDepth=64;}
    else if (Codec=="fpcm")             {  if (!Endianness) Endianness='B';            Sign='F';}
    else if (Codec=="in24")             {  if (!Endianness) Endianness='B'; if (!Sign) Sign='S'; BitDepth=24;}
    else if (Codec=="in32")             {  if (!Endianness) Endianness='B'; if (!Sign) Sign='S'; BitDepth=32;}
    else if (Codec=="42n1")             {                   Endianness='L';            Sign='S'; BitDepth=24;} //AIFF-C of libsndfile
    else if (Codec=="23ni")             {                   Endianness='L';            Sign='S'; BitDepth=32;} //AIFF-C of libsndfile
    else if (Codec=="raw ")             {  if (!Endianness) Endianness='L';            Sign='U';}
    else if (Codec=="twos")             {                   Endianness='B';            Sign='S';}
    else if (Codec=="sowt")             {                   Endianness='L';            Sign='S';}
    else if (Codec=="lpcm")             {  if (!Endianness) Endianness='B'; if (!Sign) Sign='S';}
    else if (Codec=="SWF ADPCM")        {Firm="SWF";}
    else if (Codec=="1")                {   if (BitDepth)
                                                {
                                                    if (BitDepth>8)
                                                    {            Endianness='L';            Sign='S';}
                                                    else
                                                    {                                       Sign='U';}
                                                }
                                            }
    else if (Codec=="2")                {Firm="Microsoft";}
    else if (Codec=="3")                {                   Endianness='F';}
    else if (Codec=="6" || Codec=="102" || Codec=="alaw" || Codec=="ALAW") {Law="A-Law";}
    else if (Codec=="7" || Codec=="ulaw" || Codec=="ULAW") {Law="U-Law";}
    else if (Codec=="10")               {Firm="OKI";}
    else if (Codec=="11")               {Firm="Intel";}
    else if (Codec=="12")               {Firm="Mediaspace";}
    else if (Codec=="13")               {Firm="Sierra";}
    else if (Codec=="14")               {Firm="Antex";}
    else if (Codec=="17")               {Firm="Dialogic";}
    else if (Codec=="18")               {Firm="Mediavision";}
    else if (Codec=="20")               {Firm="Yamaha";}
    else if (Codec=="33")               {Firm="Antex";}
    else if (Codec=="36")               {Firm="DSP Solution";}
    else if (Codec=="38")               {Firm="Natural MicroSystems";}
    else if (Codec=="39")               {Firm="Crystal Semiconductor";}
    else if (Codec=="3B")               {Firm="Rockwell";}
    else if (Codec=="40")               {Firm="Antex Electronics";}
    else if (Codec=="42")               {Firm="IBM";}
    else if (Codec=="45")               {Firm="Microsoft"; ITU="G.726";}
    else if (Codec=="64")               {Firm="Apicom"; ITU="G.726";}
    else if (Codec=="65")               {Firm="Apicom"; ITU="G.722";}
    else if (Codec=="85")               {Firm="DataFusion Systems"; ITU="G.726";}
    else if (Codec=="8B")               {Firm="Infocom"; ITU="G.721";}
    else if (Codec=="97")               {Firm="ZyXEL";}
    else if (Codec=="100")              {Firm="Rhetorex";}
    else if (Codec=="125")              {Firm="Sanyo";}
    else if (Codec=="140")              {Firm="Dictaphone"; ITU="G.726";}
    else if (Codec=="170")              {Firm="Unisys";}
    else if (Codec=="171")              {Firm="Unisys"; Law="U-Law";}
    else if (Codec=="172")              {Firm="Unisys"; Law="A-Law";}
    else if (Codec=="175")              {Firm="SyCom"; ITU="G.726";}
    else if (Codec=="178")              {Firm="Knownledge";}
    else if (Codec=="200")              {Firm="Creative";}
    else if (Codec=="210")              {Firm="Uher";}
    else if (Codec=="285")              {Firm="Norcom Voice Systems";}
    else if (Codec=="1001")             {Firm="Olivetti";}
    else if (Codec=="1C03")             {Firm="Lucent"; ITU="G.723";}
    else if (Codec=="1C0C")             {Firm="Lucent"; ITU="G.723";}
    else if (Codec=="4243")             {ITU="G.726";}
    else if (Codec=="A105")             {ITU="G.726";}
    else if (Codec=="A107")             {ITU="G.726";}

    //G.711 is companded, the sign and the endianness set by default by the containers are for linear samples, the bit depth may be the one after decoding
    if (!Law.empty())
    {
        BitDepth=8;
        BitDepth_Significant=0;
        Endianness='\0';
        Sign='\0';
        Fill(Stream_Audio, 0, Audio_Format_Profile, Law);
        #if MEDIAINFO_CONFORMANCE
        IsNotSilence=true; //Bytes of value 0 are not silence
        #endif
    }

    //Format
    if (Sign=='F' || Endianness=='F')
        Fill(Stream_Audio, 0, Audio_Format_Profile, "Float");
    Fill(Stream_Audio, 0, Audio_Codec_String, "PCM");
    Fill(Stream_Audio, 0, Audio_Codec_Family, "PCM");
    Fill(Stream_Audio, 0, Audio_BitRate_Mode, "CBR");

    //SamplingRate
    if (SamplingRate)
        Fill(Stream_Audio, 0, Audio_SamplingRate, SamplingRate);

    //Firm
    Fill(Stream_Audio, 0, Audio_Format_Settings, Firm);
    Fill(Stream_Audio, 0, Audio_Format_Settings_Firm, Firm);
    Fill(Stream_Audio, 0, Audio_Codec_Settings, Firm);
    Fill(Stream_Audio, 0, Audio_Codec_Settings_Firm, Firm);

    //Endianess
    const char* Value;
    switch (Endianness)
    {
        case 'B': Value="Big"; break;
        case 'L': Value="Little"; break;
        default : Value="";
    }
    Fill(Stream_Audio, 0, Audio_Format_Settings, Value);
    Fill(Stream_Audio, 0, Audio_Format_Settings_Endianness, Value);
    Fill(Stream_Audio, 0, Audio_Codec_Settings, Value);
    Fill(Stream_Audio, 0, Audio_Codec_Settings_Endianness, Value);

    //Sign
    switch (Sign)
    {
        case 'S': Value="Signed"; break;
        case 'U': Value="Unsigned"; break;
        default : Value="";
    }
    Fill(Stream_Audio, 0, Audio_Format_Settings, Value);
    Fill(Stream_Audio, 0, Audio_Format_Settings_Sign, Value);
    Fill(Stream_Audio, 0, Audio_Codec_Settings, Value);
    Fill(Stream_Audio, 0, Audio_Codec_Settings_Sign, Value);

    //ITU
    Fill(Stream_Audio, 0, Audio_Format_Settings, ITU);
    Fill(Stream_Audio, 0, Audio_Format_Settings_ITU, ITU);
    Fill(Stream_Audio, 0, Audio_Codec_Settings, ITU);
    Fill(Stream_Audio, 0, Audio_Codec_Settings_ITU, ITU);

    //BitDepth
    if (BitDepth_Significant)
    {
        Fill(Stream_Audio, 0, Audio_BitDepth, BitDepth_Significant);
        Fill(Stream_Audio, 0, Audio_BitDepth_Stored, BitDepth);
    }
    else if (BitDepth)
        Fill(Stream_Audio, 0, Audio_BitDepth, BitDepth);

    //Channels
    if (Channels)
        Fill(Stream_Audio, 0, Audio_Channel_s_, Channels);

    //Bit rate
    if (SamplingRate && BitDepth && Channels)
    {
        bool HasPadding=BitDepth_Significant && BitDepth_Significant<BitDepth;
        Fill(Stream_Audio, 0, Audio_BitRate, SamplingRate*(HasPadding?BitDepth_Significant:BitDepth)*Channels);
        if (HasPadding)
            Fill(Stream_Audio, 0, Audio_BitRate_Encoded, SamplingRate*BitDepth*Channels); //With the padding of the stored size
    }

    //ChannelsPositions
    if (Codec=="SMPTE ST 337")
    {
        Fill(Stream_Audio, 0, Audio_ChannelPositions, Smpte_St0302_ChannelsPositions(Channels));
        Fill(Stream_Audio, 0, Audio_ChannelPositions_String2, Smpte_St0302_ChannelsPositions2(Channels));
    }
}

//---------------------------------------------------------------------------
void File_Pcm::Streams_Finish()
{
    //No frames in PCM!
    Frame_Count=(int64u)-1;
    Frame_Count_NotParsedIncluded=(int64u)-1;

    if (!Auro_Detected)
        Auro_Detect(); //Less than the wanted duration was parsed

    #if MEDIAINFO_CONFORMANCE
    if (Config->ParseSpeed>=1 && !IsNotSilence)
    {
        Fill(Stream_Audio, 0, "ConformanceInfos", "1");
        Fill_Conformance_Field(Stream_Audio, 0, conformance::Pcm_Silence_Present);
    }
    #endif
}

//***************************************************************************
// Auro-3D
//***************************************************************************

//---------------------------------------------------------------------------
void File_Pcm::Auro_Detect()
{
    Auro_Detected=true;
    if (!Auro.Layout.empty() && Auro_Size>=1000*3*(size_t)Channels)
        Fill(Stream_Audio, 0, Audio_Format_Commercial_IfAny, std::string("Auro-3D (")+Text_FromUTF8(Auro.Layout)+")");
    Auro=Auro_Detector(); //Memory is freed
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Pcm::Read_Buffer_Continue()
{
    #if MEDIAINFO_DEMUX
        if (Demux_UnpacketizeContainer && !Frame_Count && !Status[IsAccepted])
        {
            if (Demux_Items.size()<Frame_Count_Valid)
            {
                demux_item Item;
                Item.DTS=FrameInfo_Next.Buffer_Offset_End!=(int64u)-1?FrameInfo_Next.DTS:FrameInfo.DTS;
                Item.DUR=FrameInfo_Next.Buffer_Offset_End!=(int64u)-1?FrameInfo_Next.DUR:FrameInfo.DUR;
                Item.Size=Buffer_Size;
                for (size_t i=0; i<Demux_Items.size(); i++)
                    Item.Size-=Demux_Items[i].Size;
                Demux_Items.push_back(Item);
            }
            if (Demux_Items.size()<Frame_Count_Valid)
            {
                Element_WaitForMoreData();
                return;
            }
            Accept();
        }
    #endif //MEDIAINFO_DEMUX
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Pcm::FileHeader_Begin()
{
    if (!Frame_Count_Valid)
    {
        Accept();
        Finish();
    }

    if (Frame_Count_Valid==16 && Config->ParseSpeed<0.5)
        Frame_Count_Valid=1;

    return true;
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Pcm::Header_Parse()
{
    //Filling
    Header_Fill_Code(0, "Block");
    #if MEDIAINFO_DEMUX
        if (!Demux_Items.empty())
        {
            FrameInfo.DTS=Demux_Items[0].DTS;
            FrameInfo.DUR=Demux_Items[0].DUR;
            Element_Size=Demux_Items[0].Size;
            if (Frame_Count_NotParsedIncluded!=(int64u)-1 && Frame_Count_NotParsedIncluded>=Demux_Items.size()-1)
                Frame_Count_NotParsedIncluded-=Demux_Items.size()-1;
            Demux_Items.pop_front();
        }
    #endif //MEDIAINFO_DEMUX

    if (BitDepth*Channels/8)
    {
        int64u Size=(Element_Size/(BitDepth*Channels/8))*(BitDepth*Channels/8); //A complete sample
        if (Element_Size && Size==0)
        {
            Element_WaitForMoreData();
            return;
        }
        Header_Fill_Size(Size);
    }
    else
        Header_Fill_Size(Element_Size); // Unknown sample size
}

//---------------------------------------------------------------------------
void File_Pcm::Data_Parse()
{
    #if MEDIAINFO_DEMUX
        FrameInfo.PTS=FrameInfo.DTS;
        Demux_random_access=true;
        Element_Code=(int64u)-1;

        if (BitDepth==20 && Endianness=='L' && Config->Demux_PCM_20bitTo16bit_Get())
        {
            size_t Info_Offset=(size_t)Element_Size;
            const int8u* Info=Buffer+Buffer_Offset;
            size_t Info2_Size=Info_Offset*4/5;
            int8u* Info2=new int8u[Info2_Size];
            size_t Info2_Pos=0;
            size_t Info_Pos=0;

            //Removing bits 3-0 (Little endian)
            // Dest  : 20LE / L1L0 L3L2 R0L4 R2R1 R4R3
            // Source:        L2L1 L4L3 R2R1 R4R2
            while (Info_Pos+5<=Info_Offset)
            {
                Info2[Info2_Pos  ] =(Info[Info_Pos+1]<<4  ) | (Info[Info_Pos+0]>>4  );
                Info2[Info2_Pos+1] =(Info[Info_Pos+2]<<4  ) | (Info[Info_Pos+1]>>4  );
                Info2[Info2_Pos+2] = Info[Info_Pos+3]                                ;
                Info2[Info2_Pos+3] = Info[Info_Pos+4]                                ;

                Info2_Pos+=4;
                Info_Pos+=5;
            }

            Demux(Info2, Info2_Pos, ContentType_MainStream);

            delete[] Info2;
        }
        else if (BitDepth==20 && Endianness=='L' && Config->Demux_PCM_20bitTo24bit_Get())
        {
            size_t Info_Offset=(size_t)Element_Size;
            const int8u* Info=Buffer+Buffer_Offset;
            size_t Info2_Size=Info_Offset*6/5;
            int8u* Info2=new int8u[Info2_Size];
            size_t Info2_Pos=0;
            size_t Info_Pos=0;

            //Padding bits 3-0 (Little endian)
            // Dest  : 20LE / L1L0 L3L2 R0L4 R2R1 R4R3
            // Source:        L0XX L2L1 L4L3 R0XX R2R1 R4R2
            while (Info_Pos+5<=Info_Offset)
            {
                Info2[Info2_Pos  ] = Info[Info_Pos+0]<<4                             ;
                Info2[Info2_Pos+1] =(Info[Info_Pos+1]<<4  ) | (Info[Info_Pos+0]>>4  );
                Info2[Info2_Pos+2] =(Info[Info_Pos+2]<<4  ) | (Info[Info_Pos+1]>>4  );
                Info2[Info2_Pos+3] = Info[Info_Pos+2]&0xF0                           ;
                Info2[Info2_Pos+4] = Info[Info_Pos+3]                                ;
                Info2[Info2_Pos+5] = Info[Info_Pos+4]                                ;

                Info2_Pos+=6;
                Info_Pos+=5;
            }

            Demux(Info2, Info2_Pos, ContentType_MainStream);

            delete[] Info2;
        }
        else
        {
            Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_MainStream);
        }
        if (Frame_Count_NotParsedIncluded!=(int64u)-1 && !Demux_Items.empty())
            Frame_Count_NotParsedIncluded+=Demux_Items.size()-1;
    #endif //MEDIAINFO_DEMUX

    //Parsing
    Skip_XX(Element_Size,                                       "Data"); //It is impossible to detect... Default is no detection, only filling

    if (!Packet_IsContinued) //Once per block
    {
        int64u Size=Element_Size;
        if (Packet_RemainingSize)
        {
            //All the complete samples of the block
            Size=Buffer_Size-Buffer_Offset+Packet_RemainingSize;
            if (BitDepth*Channels/8)
                Size-=Size%(BitDepth*Channels/8);
        }
        if (BitDepth && Channels && SamplingRate)
            FrameInfo.DUR=Size*1000000000*8/BitDepth/Channels/SamplingRate;
        if (FrameInfo.DUR!=(int64u)-1)
        {
            if (FrameInfo.DTS!=(int64u)-1)
                FrameInfo.DTS+=FrameInfo.DUR;
            if (FrameInfo.PTS!=(int64u)-1)
                FrameInfo.PTS+=FrameInfo.DUR;
        }
        else
        {
            FrameInfo.DTS=(int64u)-1;
            FrameInfo.PTS=(int64u)-1;
        }
        Frame_Count++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
    }
    if (BitDepth==24 && Channels && (Endianness=='L' || !Endianness) && !Auro_Detected && Element_Size)
    {
        const size_t frame_bytes=3*(size_t)Channels;
        if ((size_t)Element_Size%frame_bytes==0)
        {
            //About 2 seconds of audio are enough (Auro-3D data repeats about 50 times per second)
            size_t target_size=frame_bytes*(SamplingRate?SamplingRate*2:96000);
            const size_t max_auro_size=4*1024*1024;
            if (target_size>max_auro_size)
                target_size=max_auro_size/frame_bytes*frame_bytes;
            size_t to_add=(size_t)Element_Size;
            if (to_add>target_size-Auro_Size)
                to_add=target_size-Auro_Size;
            Auro.Parse(Buffer+Buffer_Offset, to_add, Channels);
            Auro_Size+=to_add;
            if (Auro_Size>=target_size)
                Auro_Detect();
        }
    }
    if ((!Status[IsAccepted] && Frame_Count>=Frame_Count_Valid) || File_Offset+Buffer_Size>=File_Size)
    {
        Accept();
        Fill();
    }
    #if MEDIAINFO_CONFORMANCE
    if (Config->ParseSpeed>=1 && !IsNotSilence)
    {
        size_t Mask=0;
        const int8u* Current=Buffer+Buffer_Offset;
        auto End=Buffer+Buffer_Offset+(size_t)Element_Size;
        while ((size_t)(End-Current)>=sizeof(size_t))
        {
            size_t Value;
            memcpy(&Value, Current, sizeof(Value));
            Mask|=Value;
            Current+=sizeof(Value);
        }
        while (Current<End)
        {
            Mask|=*Current;
            Current++;
        }
        if (Mask)
            IsNotSilence=true;
    }
    #endif
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_PCM_YES
