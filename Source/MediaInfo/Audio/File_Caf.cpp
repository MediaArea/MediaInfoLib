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
#if defined(MEDIAINFO_CAF_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_Caf.h"
#if defined(MEDIAINFO_MPEG4_YES)
    #include "MediaInfo/Multiple/File_Mpeg4_Descriptors.h"
#endif
#if defined(MEDIAINFO_AC3_YES)
    #include "MediaInfo/Audio/File_Ac3.h"
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

const char* Mpeg4_chan(int16u Ordering);
const char* Mpeg4_chan_Layout(int16u Ordering);
#if defined(MEDIAINFO_MPEG4_YES)
std::string Mpeg4_chan_ChannelDescription(int64u ChannelLabels);
std::string Mpeg4_chan_ChannelDescription_Layout(int32u ChannelLabel);
#endif

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace Elements
{
    const int64u chan=0x6368616E;
    const int64u data=0x64617461;
    const int64u desc=0x64657363;
    const int64u free=0x66726565;
    const int64u info=0x696E666F;
    const int64u kuki=0x6B756B69;
    const int64u pakt=0x70616B74;
    const int64u uuid=0x75756964;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Caf::File_Caf()
:File__Analyze()
{
    DataMustAlwaysBeComplete=false;
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Caf::FileHeader_Begin()
{
    //Synchro
    if (4>Buffer_Size)
        return false;
    if (Buffer[0]!=0x63 //"caff"
     || Buffer[1]!=0x61
     || Buffer[2]!=0x66
     || Buffer[3]!=0x66)
    {
        Reject();
        return false;
    }
    if (8>Buffer_Size)
        return false;

    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Caf::FileHeader_Parse()
{
    //Parsing
    int16u FileVersion;
    Skip_C4(                                                    "FileType");
    Get_B2 (FileVersion,                                        "FileVersion");
    Skip_B2(                                                    "FileFlags");

    FILLING_BEGIN();
        Accept();
        Fill(Stream_General, 0, General_Format, "CAF");
        Fill(Stream_General, 0, General_Format_Version, "Version "+std::to_string(FileVersion));
        Stream_Prepare(Stream_Audio);

        if (FileVersion!=1)
            Finish(); //Version 0 or 2+ are not supported
    FILLING_END();
}

//***************************************************************************
// Buffer
//***************************************************************************

//---------------------------------------------------------------------------
void File_Caf::Header_Parse()
{
    //Parsing
    int64u  ChunkSize;
    int32u  ChunkType;
    Get_B4 (ChunkType,                                          "ChunkType");
    Get_B8(ChunkSize,                                           "ChunkSize");
    if (ChunkType==Elements::data && ChunkSize==(int64u)-1 && File_Size!=(int64u)-1)
        ChunkSize=File_Size-(File_Offset+Buffer_Offset+12); //Unknown size, up to the end of the file

    //Filling
    Header_Fill_Code2(ChunkType, To_Text_CC4(ChunkType));
    Header_Fill_Size(12+ChunkSize);
}

//---------------------------------------------------------------------------
void File_Caf::Data_Parse()
{
    if (Element_Code!=Elements::data && !Element_IsComplete_Get())
    {
        Element_WaitForMoreData();
        return;
    }

    #define ELEMENT_CASE(_NAME, _DETAIL) \
        case Elements::_NAME : Element_Name(_DETAIL); _NAME(); break;

    //Parsing
    switch (Element_Code)
    {
        ELEMENT_CASE(chan, "Channel Layout");
        ELEMENT_CASE(data, "Audio Data");
        ELEMENT_CASE(desc, "Audio Description");
        ELEMENT_CASE(free, "Free");
        ELEMENT_CASE(info, "Information");
        ELEMENT_CASE(kuki, "Magic Cookie");
        ELEMENT_CASE(pakt, "Packet Table");
        ELEMENT_CASE(uuid, "User-Defined Chunk");
        default :
            Skip_XX(Element_Size,                               "Data");
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Caf::chan()
{
    //Parsing
    vector<int32u> ChannelLabels;
    int32u ChannelLayoutTag, ChannelBitmap, NumberChannelDescriptions;
    Get_B4 (ChannelLayoutTag,                                   "ChannelLayoutTag");
    Get_B4 (ChannelBitmap,                                      "ChannelBitmap");
    Get_B4 (NumberChannelDescriptions,                          "NumberChannelDescriptions");
    for (int32u i=0; i<NumberChannelDescriptions && Element_Offset+20<=Element_Size; i++)
    {
        int32u ChannelLabel;
        Element_Begin1("ChannelDescription");
        Get_B4 (ChannelLabel,                                   "ChannelLabel");
        Skip_B4(                                                "ChannelFlags");
        Skip_BF4(                                               "Coordinates (0)");
        Skip_BF4(                                               "Coordinates (1)");
        Skip_BF4(                                               "Coordinates (2)");
        Element_End0();
        ChannelLabels.push_back(ChannelLabel);
    }

    FILLING_BEGIN();
        string ChannelPositions, ChannelLayout;
        const int16u Ordering=(int16u)(ChannelLayoutTag>>16);
        if (Ordering>1)
        {
            ChannelPositions=Mpeg4_chan(Ordering);
            ChannelLayout=Mpeg4_chan_Layout(Ordering);
        }
        #if defined(MEDIAINFO_MPEG4_YES)
        else
        {
            if (Ordering) //The channels are in the bitmap, bit n is the channel label n+1
            {
                ChannelLabels.clear();
                for (int32u Bit=0; Bit<18; Bit++)
                    if (ChannelBitmap&(1<<Bit))
                        ChannelLabels.push_back(Bit+1);
            }
            int64u Labels=0;
            bool Labels_IsValid=true;
            for (const auto& ChannelLabel : ChannelLabels)
            {
                if (ChannelLabel<64)
                    Labels|=((int64u)1)<<ChannelLabel;
                else
                    Labels_IsValid=false;
                if (!ChannelLayout.empty())
                    ChannelLayout+=' ';
                ChannelLayout+=Mpeg4_chan_ChannelDescription_Layout(ChannelLabel);
            }
            ChannelPositions=Labels_IsValid?Mpeg4_chan_ChannelDescription(Labels):ChannelLayout;
        }
        #endif //defined(MEDIAINFO_MPEG4_YES)
        if (!ChannelPositions.empty() && !ChannelLayout.empty())
        {
            Fill(Stream_Audio, 0, Audio_ChannelPositions, ChannelPositions, true, true);
            Fill(Stream_Audio, 0, Audio_ChannelLayout, ChannelLayout, true, true);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Caf::data()
{
    //Parsing
    Skip_B4(                                                    "EditCount");
    Skip_XX(Element_Size-Element_Offset,                        "Data");

    int64u Size=Element_TotalSize_Get();
    if (Size<=4)
        return;
    Size-=4; //EditCount
    Fill(Stream_Audio, 0, Retrieve_IsEmpty(Stream_Audio, 0, Audio_Source_Duration)?Audio_StreamSize:Audio_Source_StreamSize, Size);

    //TODO: put this code in the common section Streams_Finish_StreamOnly()
    int64u BitRate=Retrieve_Value(Stream_Audio, 0, "BitRate");
    if (!Retrieve_IsEmpty(Stream_Audio, 0, Audio_Source_Duration))
    {
        if (!BitRate)
            if (const int64u Source_Duration=Retrieve_Value(Stream_Audio, 0, Audio_Source_Duration).To_int64u())
                Fill(Stream_Audio, 0, Audio_BitRate, (Variant(Size)*8*1000/Source_Duration).Rounded());
    }
    else if (BitRate && Retrieve_IsEmpty(Stream_Audio, 0, Audio_Duration))
        Fill(Stream_Audio, 0, Audio_Duration, Size*8*1000/BitRate);
}

//---------------------------------------------------------------------------
void File_Caf::desc()
{
    //Parsing
    float64 SampleRate;
    int32u  FormatID, FormatFlags, BytesPerPacket, FramesPerPacket, ChannelsPerFrame, BitsPerChannel;
    Get_BF8(SampleRate,                                         "SampleRate");
    Get_C4 (FormatID,                                           "FormatID");
    Get_B4 (FormatFlags,                                        "FormatFlags");
    Get_B4 (BytesPerPacket,                                     "BytesPerPacket");
    Get_B4 (FramesPerPacket,                                    "FramesPerPacket");
    Get_B4 (ChannelsPerFrame,                                   "ChannelsPerFrame");
    Get_B4 (BitsPerChannel,                                     "BitsPerChannel");

    FILLING_BEGIN();
        if (SampleRate)
            Fill(Stream_Audio, 0, Audio_SamplingRate, SampleRate);
        CodecID_Fill(To_Text_CC4(FormatID), Stream_Audio, 0, InfoCodecID_Format_Mpeg4);
        if (ChannelsPerFrame)
            Fill(Stream_Audio, 0, Audio_Channel_s_, ChannelsPerFrame);
        if (BitsPerChannel && Retrieve_IsEmpty(Stream_Audio, 0, Audio_BitDepth))
            Fill(Stream_Audio, 0, Audio_BitDepth, BitsPerChannel);
        if (BytesPerPacket && SampleRate && FramesPerPacket)
            Fill(Stream_Audio, 0, Audio_BitRate, SampleRate*BytesPerPacket*8/FramesPerPacket);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Caf::free()
{
    //Parsing
    Skip_XX(Element_Size,                                       "Junk");
}

//---------------------------------------------------------------------------
void File_Caf::info()
{
    if (Element_Size<4)
        return;

    //Parsing
    int32u NumEntries;
    Get_B4 (NumEntries,                                         "NumEntries");
    std::map<string, string> ListList;
    const int8u* Buffer_Max = Buffer+(size_t)(Buffer_Offset+Element_Size);
    while (Element_Offset<Element_Size)
    {
        const int8u* Buffer_Begin = Buffer+(size_t)(Buffer_Offset+Element_Offset);
        const int8u* Buffer_Middle = Buffer_Begin;
        while (Buffer_Middle<Buffer_Max && *Buffer_Middle)
            ++Buffer_Middle;
        const int8u* Buffer_End = Buffer_Middle + 1;
        while (Buffer_End<Buffer_Max && *Buffer_End)
            ++Buffer_End;

        string Key, Value;
        Get_UTF8(Buffer_Middle-Buffer_Begin, Key,               "Key");
        Skip_B1 (                                               "Zero");
        Get_UTF8(Buffer_End-(Buffer_Middle+1), Value,           "Value");
        if (Buffer_End!=Buffer_Max)
            Skip_B1 (                                           "Zero");

        ListList[Key]=Value;
    }

    if (ListList.size()!=NumEntries)
        return;

    for (std::map<string, string>::iterator Item=ListList.begin(); Item!=ListList.end(); ++Item)
        Fill(Stream_General, 0, Item->first.c_str(), Item->second);
}

//---------------------------------------------------------------------------
void File_Caf::kuki()
{
    const Ztring Format=Retrieve(Stream_Audio, 0, Audio_Format);
    if (Format==__T("ALAC"))
    {
        kuki_alac();
        return;
    }

    //Parsing
    #if defined(MEDIAINFO_MPEG4_YES)
        if ((Format==__T("AAC") || Format==__T("USAC")) && Element_Size && Buffer[Buffer_Offset]==0x03) //ES_Descriptor
        {
            File_Mpeg4_Descriptors MI;
            MI.KindOfStream=Stream_Audio;
            MI.PosOfStream=0;
            Open_Buffer_Init(&MI);
            Open_Buffer_Continue(&MI);
            Open_Buffer_Finalize(&MI);
            FILLING_BEGIN();
                Fill(Stream_Audio, 0, Audio_BitRate_Nominal, MI.Retrieve(Stream_Audio, 0, Audio_BitRate));
                MI.Clear(Stream_Audio, 0, Audio_BitRate); //The real value is computed from the size of the content
                MI.Clear(Stream_Audio, 0, Audio_CodecID);
                Merge(MI, Stream_Audio, 0, 0, false);
                if (MI.Parser)
                {
                    Open_Buffer_Finalize(MI.Parser);
                    MI.Parser->Clear(Stream_Audio, 0, Audio_CodecID);
                    Merge(*MI.Parser, Stream_Audio, 0, 0);
                }
            FILLING_END();
            return;
        }
    #endif //defined(MEDIAINFO_MPEG4_YES)
    #if defined(MEDIAINFO_AC3_YES)
        if ((Format==__T("AC-3") || Format==__T("E-AC-3")) && Element_Size>8)
        {
            int32u Name;
            Skip_B4(                                            "Size");
            Get_C4 (Name,                                       "Name");
            if (Name==0x64616333 || Name==0x64656333) //"dac3", "dec3"
            {
                File_Ac3 MI;
                Open_Buffer_Init(&MI);
                (Name==0x64616333?MI.MustParse_dac3:MI.MustParse_dec3)=true;
                Open_Buffer_Continue(&MI);
                Open_Buffer_Finalize(&MI);
                FILLING_BEGIN();
                    Merge(MI, Stream_Audio, 0, 0, false);
                FILLING_END();
                return;
            }
        }
    #endif //defined(MEDIAINFO_AC3_YES)
    Skip_XX(Element_Size-Element_Offset,                        "Data");
}

//---------------------------------------------------------------------------
void File_Caf::kuki_alac()
{
    //Parsing
    int8u  bitDepth, numChannels;
    int32u avgBitRate, sampleRate, channelLayoutTag{};
    Skip_B4(                                                    "frameLength");
    Skip_B1(                                                    "compatibleVersion (0)");
    Get_B1 (bitDepth,                                           "bitDepth");
    Skip_B1(                                                    "pb");
    Skip_B1(                                                    "mb");
    Skip_B1(                                                    "kb");
    Get_B1 (numChannels,                                        "numChannels");
    Skip_B2(                                                    "maxRun");
    Skip_B4(                                                    "maxFrameBytes");
    Get_B4 (avgBitRate,                                         "avgBitRate");
    Get_B4 (sampleRate,                                         "sampleRate");
    if (Element_Size - Element_Offset >= 24) {
        int32u size, id;
        Peek_B4(size);
        Element_Offset += 4;
        Peek_B4(id);
        Element_Offset -= 4;
        if (size >= 24 && id == 0x6368616E) { // chan
            Skip_B4(                                            "channelLayoutInfoSize");
            Skip_C4(                                            "channelLayoutInfoID");
            Skip_B4(                                            "versionFlags");
            Get_B4 (channelLayoutTag,                           "channelLayoutTag");
            Skip_B4(                                            "reserved1");
            Skip_B4(                                            "reserved2");
        }
    }

    FILLING_BEGIN_PRECISE();
        if (bitDepth)
            Fill(Stream_Audio, 0, Audio_BitDepth, bitDepth, 10, true);
        if (numChannels)
            Fill(Stream_Audio, 0, Audio_Channel_s_, numChannels, 10, true);
        if (avgBitRate)
            Fill(Stream_Audio, 0, Audio_BitRate_Nominal, avgBitRate, 10, true);
        if (sampleRate)
            Fill(Stream_Audio, 0, Audio_SamplingRate, sampleRate, 10, true);

        if (channelLayoutTag > 0x10000) {
            int16u Ordering = (channelLayoutTag & 0xFFFF0000) >> 16;
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, Mpeg4_chan(Ordering), Unlimited, true, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, Mpeg4_chan_Layout(Ordering), Unlimited, true, true);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Caf::pakt()
{
    //Parsing
    int64u  NumberPackets, NumberValidFrames;
    int32u  PrimingFrames, RemainderFrames;
    Get_B8 (NumberPackets,                                      "NumberPackets");
    Get_B8 (NumberValidFrames,                                  "NumberValidFrames");
    Get_B4 (PrimingFrames,                                      "PrimingFrames");
    Get_B4 (RemainderFrames,                                    "RemainderFrames");
    Skip_XX(Element_Size-Element_Offset,                        "Packet sizes");

    FILLING_BEGIN();
        const Variant SampleRate=Retrieve_Value(Stream_Audio, 0, Audio_SamplingRate);
        Fill(Stream_Audio, 0, Audio_FrameCount, NumberPackets);
        Fill(Stream_Audio, 0, Audio_Duration, (Variant(NumberValidFrames)*1000/SampleRate).WithDecimals(0));
        if (PrimingFrames && RemainderFrames)
            Fill(Stream_Audio, 0, Audio_Source_Duration, (Variant(PrimingFrames+NumberValidFrames+RemainderFrames)*1000/SampleRate).WithDecimals(0));
        Fill(Stream_Audio, 0, Audio_Delay, (Variant(PrimingFrames)*1000/SampleRate).WithDecimals(0));
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Caf::uuid()
{
    //Parsing
    Skip_UUID(                                                  "UUID");
    Skip_XX(Element_Size-Element_Offset,                        "Data");
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_CAF_YES
