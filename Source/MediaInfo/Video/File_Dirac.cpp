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
#if defined(MEDIAINFO_DIRAC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Video/File_Dirac.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
const char* Mpegv_colour_primaries(int8u colour_primaries);
const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);

//---------------------------------------------------------------------------
const char* Dirac_base_video_format(intu base_video_format)
{
    switch (base_video_format)
    {
        case   1 : return "QSIF525";
        case   2 : return "QCIF";
        case   3 : return "SIF525";
        case   4 : return "CIF";
        case   5 : return "4SIF525";
        case   6 : return "4CIF";
        case   7 : return "480i60";
        case   8 : return "576i50";
        case   9 : return "720p50";
        case  10 : return "720p60";
        case  11 : return "1080i60";
        case  12 : return "1080i50";
        case  13 : return "1080p60";
        case  14 : return "1080p60";
        case  15 : return "2K-24";
        case  16 : return "4K-24";
        case  17 : return "4K-60";
        case  18 : return "4K-50";
        case  19 : return "8K-60";
        case  20 : return "8K-50";
        case  21 : return "1080p24";
        case  22 : return "Pro486";
        default  : return "";
    }
}

//---------------------------------------------------------------------------
float32 Dirac_frame_rate(int32u frame_rate_index)
{
    switch (frame_rate_index)
    {
        case  0 : return (float32)0; //Reserved
        case  1 : return (float32)24000/(float32)1001;
        case  2 : return (float32)24;
        case  3 : return (float32)25;
        case  4 : return (float32)30000/(float32)1001;
        case  5 : return (float32)30;
        case  6 : return (float32)50;
        case  7 : return (float32)60000/(float32)1001;
        case  8 : return (float32)60;
        case  9 : return (float32)15000/(float32)1001;
        case 10 : return (float32)12.5;
        case 11 : return (float32)48;
        case 12 : return (float32)48000/(float32)1001;
        case 13 : return (float32)96;
        case 14 : return (float32)100;
        case 15 : return (float32)120000/(float32)1001;
        case 16 : return (float32)120;
        default : return (float32)0; //Unknown
    }
}

//---------------------------------------------------------------------------
float32 Dirac_pixel_aspect_ratio(int32u pixel_aspect_ratio_index)
{
    switch (pixel_aspect_ratio_index)
    {
        case  0 : return (float32)0; //Reserved
        case  1 : return (float32)1; //Reserved
        case  2 : return (float32)10/(float32)11;
        case  3 : return (float32)12/(float32)11;
        case  4 : return (float32)40/(float32)33;
        case  5 : return (float32)16/(float32)11;
        case  6 : return (float32) 4/(float32) 3;
        default : return (float32)0; //Unknown
    }
}

//---------------------------------------------------------------------------
const char* Dirac_picture_coding_mode(int32u picture_coding_mode)
{
    switch (picture_coding_mode)
    {
        case 0 : return "PPF";
        case 1 : return "Interlaced";
        default: return "";
    }
}

//---------------------------------------------------------------------------
const char* Dirac_source_sampling(int32u source_sampling)
{
    switch (source_sampling)
    {
        case 0 : return "Progressive";
        case 1 : return "Interlaced";
        default: return "";
    }
}

//---------------------------------------------------------------------------
const char* Dirac_source_sampling_Codec(int32u source_sampling)
{
    switch (source_sampling)
    {
        case 0 : return "PPF";
        case 1 : return "Interlaced";
        default: return "";
    }
}

//---------------------------------------------------------------------------
const char* Dirac_chroma_format(int32u chroma_format)
{
    switch (chroma_format)
    {
        case 0 : return "4:4:4";
        case 1 : return "4:2:2";
        case 2 : return "4:2:0";
        default: return "";
    }
}

//---------------------------------------------------------------------------
void Dirac_base_video_format(int32u   base_video_format,
                             int32u  &frame_width,
                             int32u  &frame_height,
                             int32u  &chroma_format,
                             int32u  &source_sampling,
                             int32u  &clean_width,
                             int32u  &clean_height,
                             int32u  &clean_left_offset,
                             int32u  &clean_top_offset,
                             float32 &frame_rate,
                             float32 &pixel_aspect_ratio)
{
    switch (base_video_format)
    {
        case   0 :  frame_width=640;
                    frame_height=480;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=640;
                    clean_height=480;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(1);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case   1 :  frame_width=176;
                    frame_height=120;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=176;
                    clean_height=120;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(9);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(2);
                    return;
        case   2 :  frame_width=176;
                    frame_height=144;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=176;
                    clean_height=144;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(10);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(3);
                    return;
        case   3 :  frame_width=352;
                    frame_height=240;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=352;
                    clean_height=240;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(9);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(2);
                    return;
        case   4 :  frame_width=352;
                    frame_height=288;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=352;
                    clean_height=288;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(10);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(3);
                    return;
        case   5 :  frame_width=704;
                    frame_height=480;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=704;
                    clean_height=480;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(9);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(2);
                    return;
        case   6 :  frame_width=704;
                    frame_height=576;
                    chroma_format=2;
                    source_sampling=0;
                    clean_width=704;
                    clean_height=576;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(10);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(3);
                    return;
        case   7 :  frame_width=720;
                    frame_height=480;
                    chroma_format=1;
                    source_sampling=1;
                    clean_width=704;
                    clean_height=480;
                    clean_left_offset=8;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(4);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(2);
                    return;
        case   8 :  frame_width=720;
                    frame_height=576;
                    chroma_format=1;
                    source_sampling=1;
                    clean_width=704;
                    clean_height=576;
                    clean_left_offset=8;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(3);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(3);
                    return;
        case   9 :  frame_width=1280;
                    frame_height=720;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=1280;
                    clean_height=720;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(7);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  10 :  frame_width=1280;
                    frame_height=720;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=1280;
                    clean_height=720;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(6);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  11 :  frame_width=1920;
                    frame_height=1080;
                    chroma_format=1;
                    source_sampling=1;
                    clean_width=1920;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(4);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  12 :  frame_width=1920;
                    frame_height=1080;
                    chroma_format=1;
                    source_sampling=1;
                    clean_width=1920;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(3);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  13 :  frame_width=1920;
                    frame_height=1080;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=1920;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(7);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  14 :  frame_width=1920;
                    frame_height=1080;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=1920;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(6);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  15 :  frame_width=2048;
                    frame_height=1080;
                    chroma_format=0;
                    source_sampling=0;
                    clean_width=2048;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(2);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  16 :  frame_width=4096;
                    frame_height=2160;
                    chroma_format=0;
                    source_sampling=0;
                    clean_width=4096;
                    clean_height=2160;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(2);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  17 :  frame_width=3840;
                    frame_height=2160;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=3840;
                    clean_height=2160;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(7);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  18 :  frame_width=3840;
                    frame_height=2160;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=3840;
                    clean_height=2160;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(6);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  19 :  frame_width=7680;
                    frame_height=4320;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=7680;
                    clean_height=4320;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(7);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  20 :  frame_width=7680;
                    frame_height=4320;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=7680;
                    clean_height=4320;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(6);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  21 :  frame_width=1920;
                    frame_height=1080;
                    chroma_format=1;
                    source_sampling=0;
                    clean_width=1920;
                    clean_height=1080;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(1);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(1);
                    return;
        case  22 :  frame_width=720;
                    frame_height=486;
                    chroma_format=1;
                    source_sampling=1;
                    clean_width=720;
                    clean_height=486;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate(4);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio(2);
                    return;
        default  :  frame_width=0;
                    frame_height=0;
                    chroma_format=(int32u)-1;
                    source_sampling=(int32u)-1;
                    clean_width=0;
                    clean_height=0;
                    clean_left_offset=0;
                    clean_top_offset=0;
                    frame_rate=Dirac_frame_rate((int32u)-1);
                    pixel_aspect_ratio=Dirac_pixel_aspect_ratio((int32u)-1);
                    return;
    }
}

//---------------------------------------------------------------------------
// Presets of the signal range
struct dirac_signal_range
{
    int32u  luma_offset;
    int32u  luma_excursion;
};
static const dirac_signal_range Dirac_signal_range[]=
{
    {    0,     0 }, //Custom
    {    0,   255 }, //8-bit full range
    {   16,   219 }, //8-bit video
    {   64,   876 }, //10-bit video
    {  256,  3504 }, //12-bit video
    {    0,  1023 }, //10-bit full range (VC-2)
    {    0,  4095 }, //12-bit full range (VC-2)
    { 4096, 56064 }, //16-bit video (VC-2)
    {    0, 65535 }, //16-bit full range (VC-2)
};
static const int32u Dirac_signal_range_Size=sizeof(Dirac_signal_range)/sizeof(*Dirac_signal_range);

//---------------------------------------------------------------------------
int32u Dirac_base_video_format_signal_range(int32u base_video_format)
{
    if (base_video_format<=6)
        return 1;
    if (base_video_format==15 || base_video_format==16)
        return 4;
    if (base_video_format<=22)
        return 3;
    return 0;
}

//---------------------------------------------------------------------------
// Presets of the colour specification (values of ITU-T H.273)
struct dirac_colour_spec
{
    int8u   colour_primaries;
    int8u   transfer_characteristics;
    int8u   matrix_coefficients;
};
static const dirac_colour_spec Dirac_colour_spec[]=
{
    { 1,  1,  1 }, //Custom, default values are the ones of HDTV
    { 6,  1,  6 }, //SDTV 525
    { 5,  1,  6 }, //SDTV 625
    { 1,  1,  1 }, //HDTV
    { 2,  2,  2 }, //D-Cinema, not indicated
    { 9,  1,  9 }, //UHDTV (VC-2)
    { 9, 16,  9 }, //HDR-TV PQ (VC-2)
    { 9, 18,  9 }, //HDR-TV HLG (VC-2)
};
static const int32u Dirac_colour_spec_Size=sizeof(Dirac_colour_spec)/sizeof(*Dirac_colour_spec);
static const int8u Dirac_colour_primaries[]=
{
    1, //HDTV
    6, //SDTV 525
    5, //SDTV 625
    10, //D-Cinema
    9, //UHDTV (VC-2)
};
static const int8u Dirac_matrix_coefficients[]=
{
    1, //HDTV
    6, //SDTV
    8, //Reversible
    0, //RGB (VC-2)
    9, //UHDTV (VC-2)
};
static const int8u Dirac_transfer_characteristics[]=
{
    1, //TV gamma
    12, //Extended gamut
    8, //Linear
    17, //D-Cinema
    16, //PQ (VC-2)
    18, //HLG (VC-2)
};

//---------------------------------------------------------------------------
int32u Dirac_base_video_format_colour_spec(int32u base_video_format)
{
    switch (base_video_format)
    {
        case   1 :
        case   3 :
        case   5 :
        case   7 :
        case  22 : return 1;
        case   2 :
        case   4 :
        case   6 :
        case   8 : return 2;
        case   0 :
        case   9 :
        case  10 :
        case  11 :
        case  12 :
        case  13 :
        case  14 :
        case  21 : return 3;
        default  : return 4; //Not indicated
    }
}

//---------------------------------------------------------------------------
// Compression mode of a picture, the highest one of the parsed pictures is kept
enum dirac_compression_mode : int8u
{
    Dirac_CompressionMode_None,
    Dirac_CompressionMode_Lossless, //Quantisers of 0
    Dirac_CompressionMode_Unknown,  //Quantisation indexes not read
    Dirac_CompressionMode_Lossy,
};

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Dirac::File_Dirac()
:File__Analyze()
{
    //Configuration
    MustSynchronize=true;
    StreamSource=IsStream;

    PacketMustAlwaysBeComplete=false;

    //In
    Frame_Count_Valid=1;
    Ignore_End_of_Sequence=false;

    //Temp
    picture_RemainingSize=0;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Dirac::Streams_Fill()
{
    Stream_Prepare(Stream_Video);
    Fill(Stream_Video, 0, Video_Format, (IsVc2 && !HasDiracOnlyPicture)?"VC-2":"Dirac");
    Fill(Stream_Video, 0, Video_Codec, (IsVc2 && !HasDiracOnlyPicture)?"VC-2":"Dirac");

    if (clean_width)
        Fill(Stream_Video, StreamPos_Last, Video_Width, clean_width);
    if (clean_height)
        Fill(Stream_Video, StreamPos_Last, Video_Height, clean_height);
    if (pixel_aspect_ratio)
    {
        Fill(Stream_Video, 0, Video_PixelAspectRatio, pixel_aspect_ratio, 3, true);
        if (clean_height!=0)
            Fill(Stream_Video, StreamPos_Last, Video_DisplayAspectRatio, ((float)clean_width)/clean_height*pixel_aspect_ratio, 3, true);
    }
    if (frame_rate)
        Fill(Stream_Video, StreamPos_Last, Video_FrameRate, frame_rate);
    if (luma_excursion)
    {
        int8u BitDepth=0;
        while (luma_excursion>>BitDepth)
            BitDepth++;
        Fill(Stream_Video, 0, Video_BitDepth, BitDepth);
        Fill(Stream_Video, 0, Video_colour_range, luma_offset?"Limited":"Full");
    }
    Fill(Stream_Video, 0, Video_ColorSpace, (matrix_coefficients==2 && chroma_format && chroma_format<=2)?"YUV":Mpegv_matrix_coefficients_ColorSpace(matrix_coefficients));
    Fill(Stream_Video, 0, Video_ChromaSubsampling, Dirac_chroma_format(chroma_format));
    Fill(Stream_Video, 0, Video_colour_primaries, Mpegv_colour_primaries(colour_primaries));
    Fill(Stream_Video, 0, Video_transfer_characteristics, Mpegv_transfer_characteristics(transfer_characteristics));
    Fill(Stream_Video, 0, Video_matrix_coefficients, Mpegv_matrix_coefficients(matrix_coefficients));
    Fill(Stream_Video, 0, Video_ScanType, Dirac_source_sampling(source_sampling));
    Fill(Stream_Video, 0, Video_Interlacement, Dirac_source_sampling_Codec(source_sampling));
}

//---------------------------------------------------------------------------
void File_Dirac::Streams_Finish()
{
    //Lossless only if every picture is parsed, an encoder with a rate control codes simple pictures (e.g. black) without quantisation in a lossy stream
    if (Compression_Mode==Dirac_CompressionMode_Lossy || (Compression_Mode==Dirac_CompressionMode_Lossless && Config->ParseSpeed>=1))
        Fill(Stream_Video, 0, Video_Compression_Mode, Compression_Mode==Dirac_CompressionMode_Lossless?"Lossless":"Lossy", Unlimited, true, true);

    //Purge what is not needed anymore
    if (!File_Name.empty()) //Only if this is not a buffer, with buffer we can have more data
        Streams.clear();
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Dirac::Synchronize()
{
    static const int8u Sync_Pattern[5] = { 'B', 'B', 'C', 'D', 0x00 };

    //Synchronizing
    while (Buffer_Size - Buffer_Offset >= 5)
    {
        const size_t Candidate_End = Buffer_Size - 4;
        const int8u* Sync = (const int8u*)memchr(Buffer + Buffer_Offset, Sync_Pattern[0], Candidate_End - Buffer_Offset);
        if (!Sync)
        {
            Buffer_Offset = Candidate_End;
            break;
        }
        Buffer_Offset = (size_t)(Sync - Buffer);

        if (!memcmp(Sync + 1, Sync_Pattern + 1, 4))
        {
            // Checking the next frame start
            if (Buffer_Size - Buffer_Offset <= 9)
                return false; //Need more data
            const auto Size = BigEndian2int32u(Buffer + Buffer_Offset + 5);
            if (Size >= 13 && Size <= 1024)
            {
                if (Buffer_Size - Buffer_Offset <= Size)
                    return false; //Need more data
                const size_t Next_Available = Buffer_Size - Buffer_Offset - Size;
                char Previous_Size[4];
                int32u2BigEndian(Previous_Size, Size);
                if (!memcmp(Sync + Size, Sync_Pattern, Next_Available < 4 ? Next_Available : 4)
                 && (Next_Available <= 9 || !memcmp(Sync + Size + 9, Previous_Size, Next_Available < 13 ? Next_Available - 9 : 4)))
                {
                    if (Next_Available < 13)
                        return false; //Need more data
                    return true; //Synched is OK
                }
            }
        }

        Buffer_Offset++;
    }

    //Parsing last bytes if needed
    while (Buffer_Offset < Buffer_Size
        && memcmp(Buffer + Buffer_Offset, Sync_Pattern, Buffer_Size - Buffer_Offset))
    {
        Buffer_Offset++;
    }

    return false;
}

//---------------------------------------------------------------------------
bool File_Dirac::Synched_Test()
{
    //Next data of the current picture
    if (picture_RemainingSize)
        return true;

    //Must have enough buffer for having header
    if (Buffer_Offset+4>Buffer_Size)
        return false;

    //Quick test of synchro
    if (CC4(Buffer+Buffer_Offset)!=0x42424344) //"BBCD"
        Synched=false;

    //Quick search
    if (Synched && !Header_Parser_QuickSearch())
        return false;

    //We continue
    return true;
}

//---------------------------------------------------------------------------
void File_Dirac::Synched_Init()
{
    //Temp
    Next_Parse_Offset=0;
    version_major=0;
    IsVc2=false;
    HasDiracOnlyPicture=false;
    Compression_Mode=Dirac_CompressionMode_None;
    Dirac_base_video_format((int32u)-1, frame_width, frame_height, chroma_format, source_sampling,
                            clean_width, clean_height, clean_left_offset, clean_top_offset,
                            frame_rate, pixel_aspect_ratio);
    luma_offset=0;
    luma_excursion=0;
    colour_primaries=2;
    transfer_characteristics=2;
    matrix_coefficients=2;

    //Default stream values
    Streams.resize(0x100);
    Streams[0x00].Searching_Payload=true; //Sequence header
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Dirac::Read_Buffer_Unsynched()
{
    picture_RemainingSize=0;
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Dirac::Header_Parse()
{
    //Next data of the current picture
    if (picture_RemainingSize)
    {
        Header_Fill_Code2(picture_Parse_Code, To_Text_CC1(picture_Parse_Code));
        Header_Parse_Part(picture_RemainingSize);
        return;
    }

    //Parsing
    int32u Previous_Parse_Offset;
    int8u  Parse_Code;
    Skip_C4(                                                    "Parse Info Prefix");
    Get_B1 (Parse_Code,                                         "Parse Code");
    Get_B4 (Next_Parse_Offset,                                  "Next Parse Offset");
    Get_B4 (Previous_Parse_Offset,                              "Previous Parse Offset");

    //Filling
    Header_Fill_Code2(Parse_Code, To_Text_CC1(Parse_Code));
    DataMustAlwaysBeComplete=true;
    if (!Next_Parse_Offset && (Parse_Code&0x08) && !Element_IsWaitingForMoreData()) //Picture from a real-time encoder which does not know its size
    {
        if (!Header_Parser_Fill_Size() && !Packet_WaitForEnd())
            Element_WaitForMoreData();
        return;
    }
    const int64u Size=(Parse_Code==0x10 && Next_Parse_Offset==0)?13:Next_Parse_Offset; //Speacial case if this is the End Of Sequence
    if (Size>Element_Size && Parse_Code && !Element_IsWaitingForMoreData() && Element_HeadIsEnough(Buffer_Offset)) //Not for a sequence header
    {
        if (Size>Packet_Element_Size_Get() && Packet_WaitForEnd()) //Cut by the end of the packet
            return;
        const bool IsFragment=(Parse_Code==0xCC && version_major>=3) || Parse_Code==0xEC;
        if ((Parse_Code&0x08) && !IsFragment && (!Packet_RemainingSize || picture_HasQuantIndexes(Parse_Code)))
        {
            picture_Parse_Code=Parse_Code;
            Header_Parse_Part(Size);
            return;
        }
        DataMustAlwaysBeComplete=!Packet_RemainingSize; //Only the start is parsed
    }
    Header_Fill_Size(Size);
}

//---------------------------------------------------------------------------
// Picture without its end in the buffer, the element is its data in the buffer
void File_Dirac::Header_Parse_Part(int64u Size)
{
    int64u Part_Size=Buffer_Size-Buffer_Offset;
    if (Part_Size<Size && !Packet_RemainingSize && File_Offset+Buffer_Size<File_Size)
        Part_Size--; //Kept for the end of the stream, if the end of the picture never comes
    if (Part_Size>Size)
        Part_Size=Size;
    if (!Part_Size)
    {
        Element_WaitForMoreData();
        return;
    }
    Header_Fill_Size(Part_Size);
    picture_RemainingSize=Size-Part_Size;
}

//---------------------------------------------------------------------------
bool File_Dirac::Header_Parser_Fill_Size()
{
    //Look for the next parse info prefix
    if (Buffer_Offset_Temp==0) //Buffer_Offset_Temp is not 0 if the previous bytes were already searched
        Buffer_Offset_Temp=Buffer_Offset+13;
    while (Buffer_Offset_Temp+4<=Buffer_Size)
    {
        const int8u* Prefix=(const int8u*)memchr(Buffer+Buffer_Offset_Temp, 'B', Buffer_Size-3-Buffer_Offset_Temp);
        if (!Prefix)
        {
            Buffer_Offset_Temp=Buffer_Size-3;
            break;
        }
        Buffer_Offset_Temp=(size_t)(Prefix-Buffer);
        if (CC4(Prefix)==0x42424344) //"BBCD"
            break;
        Buffer_Offset_Temp++;
    }

    //Must wait more data?
    if (Buffer_Offset_Temp+4>Buffer_Size)
    {
        if (FrameIsInBuffer() || Config->IsFinishing || File_Offset+Buffer_Size==File_Size)
            Buffer_Offset_Temp=Buffer_Size; //No other parse info header
        else
            return false;
    }

    //OK, we continue
    Header_Fill_Size(Buffer_Offset_Temp-Buffer_Offset);
    Buffer_Offset_Temp=0;
    return true;
}

//---------------------------------------------------------------------------
bool File_Dirac::Header_Parser_QuickSearch()
{
    for (;;) 
    {
        if (Buffer_Size - Buffer_Offset <= 8)
            return false;

        //Getting start_code
        auto prefix_and_start_code = BigEndian2int40u(Buffer + Buffer_Offset);
        auto prefix = prefix_and_start_code >> 8;
        if (prefix != 0x42424344) break; //"BBCD"
        auto start_code = prefix_and_start_code & 0xFF;

        //Searching start
        if (Streams[start_code].Searching_Payload)
            return true;

        //Getting size
        auto Size = BigEndian2int32u(Buffer + Buffer_Offset + 5);
        if (Size <= 8) break;
        if (Size > Buffer_Size - Buffer_Offset)
        {
            if (Packet_RemainingSize)
                Buffer_Offset += Size; //The next data is from there
            return false;
        }
        Buffer_Offset += Size;
    }

    Synched=false;
    return Synchronize();
}

//---------------------------------------------------------------------------
void File_Dirac::Data_Parse()
{
    //Parsing
    switch (Element_Code)
    {
        case 0x00 : Sequence_header(); break;
        case 0x10 : End_of_Sequence(); break;
        case 0x20 : Auxiliary_data(); break;
        case 0x30 : Padding_data(); break;
        case 0x0C : Intra_Reference_Picture(); break;
        case 0x08 : Intra_Non_Reference_Picture(); break;
        case 0x4C : Intra_Reference_Picture_No(); break;
        case 0x48 : Intra_Non_Reference_Picture_No(); break;
        case 0x0D : Inter_Reference_Picture_1(); break;
        case 0x0E : Inter_Reference_Picture_2(); break;
        case 0x09 : Inter_Non_Reference_Picture_1(); break;
        case 0x0A : Inter_Non_Reference_Picture_2(); break;
        case 0xCC : if (version_major<3) Reference_Picture_Low(); else Low_Delay_Picture_Fragment(); break;
        case 0x88 : //Low delay of encoders older than VC-2
        case 0xC8 : Intra_Non_Reference_Picture_Low(); break;
        case 0xE8 : High_Quality_Picture(); break;
        case 0xEC : High_Quality_Picture_Fragment(); break;
        default   : Reserved();
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
// Packet "00"
void File_Dirac::Sequence_header()
{
    Element_Name("Sequence header");

    //Parsing
    int32u version_minor, profile, level, base_video_format;
    BS_Begin();
    Get_UI(version_major,                                       "version major");
    Get_UI(version_minor,                                       "version minor");
    Get_UI(profile,                                             "profile");
    Get_UI(level,                                               "level");

    if (version_major<=3)
    {
        Get_UI(base_video_format,                               "base video format"); //Param_Info1(Dirac_base_video_format(base_video_format));
        Dirac_base_video_format(base_video_format, frame_width, frame_height, chroma_format, source_sampling,
                                clean_width, clean_height, clean_left_offset, clean_top_offset,
                                frame_rate, pixel_aspect_ratio);
        int32u signal_range_index=Dirac_base_video_format_signal_range(base_video_format);
        luma_offset=Dirac_signal_range[signal_range_index].luma_offset;
        luma_excursion=Dirac_signal_range[signal_range_index].luma_excursion;
        int32u colour_spec_index=Dirac_base_video_format_colour_spec(base_video_format);
        bool custom_dimensions_flag;
        TEST_SB_GET (custom_dimensions_flag,                    "custom dimensions flag");
            Get_UI (frame_width,                                "frame width");
            Get_UI (frame_height,                               "frame height");
        TEST_SB_END();
        TEST_SB_SKIP(                                           "custom chroma format flag");
            Get_UI (chroma_format,                              "chroma format"); Param_Info1(Dirac_chroma_format(chroma_format));
        TEST_SB_END();
        TEST_SB_SKIP(                                           "custom scan format flag");
            Get_UI (source_sampling,                            "source sampling"); Param_Info1(Dirac_source_sampling(source_sampling));
        TEST_SB_END();
        TEST_SB_SKIP(                                           "frame rate flag");
            int32u frame_rate_index;
            Get_UI (frame_rate_index,                           "index"); Param_Info1(Dirac_frame_rate(frame_rate_index));
            if (frame_rate_index==0)
            {
                int32u frame_rate_numer, frame_rate_denom;
                Get_UI (frame_rate_numer,                       "frame rate numer");
                Get_UI (frame_rate_denom,                       "frame rate denom");
                if (Element_IsOK() && !frame_rate_numer)
                    Fill_Conformance(conformance::Dirac_SequenceHeaderValue_NotPermitted0, {{"name", "frame_rate_numer"}});
                if (Element_IsOK() && !frame_rate_denom)
                    Fill_Conformance(conformance::Dirac_SequenceHeaderValue_NotPermitted0, {{"name", "frame_rate_denom"}});
                frame_rate=(frame_rate_numer && frame_rate_denom)?((float32)frame_rate_numer)/((float32)frame_rate_denom):0;
            }
            else
                frame_rate=Dirac_frame_rate(frame_rate_index);
        TEST_SB_END();
        TEST_SB_SKIP(                                           "pixel aspect ratio flag");
            int32u pixel_aspect_ratio_index;
            Get_UI (pixel_aspect_ratio_index,                   "index"); Param_Info1(Dirac_pixel_aspect_ratio(pixel_aspect_ratio_index));
            if (pixel_aspect_ratio_index==0)
            {
                int32u pixel_aspect_ratio_numer, pixel_aspect_ratio_denom;
                Get_UI (pixel_aspect_ratio_numer,               "pixel aspect ratio numer");
                Get_UI (pixel_aspect_ratio_denom,               "pixel aspect ratio denom");
                if (Element_IsOK() && !pixel_aspect_ratio_numer)
                    Fill_Conformance(conformance::Dirac_SequenceHeaderValue_NotPermitted0, {{"name", "pixel_aspect_ratio_numer"}});
                if (Element_IsOK() && !pixel_aspect_ratio_denom)
                    Fill_Conformance(conformance::Dirac_SequenceHeaderValue_NotPermitted0, {{"name", "pixel_aspect_ratio_denom"}});
                pixel_aspect_ratio=(pixel_aspect_ratio_numer && pixel_aspect_ratio_denom)?((float32)pixel_aspect_ratio_numer)/((float32)pixel_aspect_ratio_denom):0;
            }
            else
                pixel_aspect_ratio=Dirac_pixel_aspect_ratio(pixel_aspect_ratio_index);
        TEST_SB_END();
        TESTELSE_SB_SKIP(                                       "custom clean area flag");
            Get_UI (clean_width,                                "clean width");
            Get_UI (clean_height,                               "clean height");
            Get_UI (clean_left_offset,                          "clean left offset");
            Get_UI (clean_top_offset,                           "clean top offset");
        TESTELSE_SB_ELSE(                                       "custom clean area flag");
            //The clean area of the base video format is kept, except with custom dimensions which it does not fit (some encoders write custom dimensions only)
            if (custom_dimensions_flag)
            {
                clean_width=frame_width;
                clean_height=frame_height;
            }
        TESTELSE_SB_END();
        TEST_SB_SKIP(                                           "custom signal range flag");
            Get_UI(signal_range_index,                          "index");
            if (signal_range_index==0)
            {
                Get_UI(luma_offset,                             "luma offset");
                Get_UI(luma_excursion,                          "luma excursion");
                Skip_UI(                                        "chroma offset");
                Skip_UI(                                        "chroma excursion");
            }
            else
            {
                luma_offset=signal_range_index<Dirac_signal_range_Size?Dirac_signal_range[signal_range_index].luma_offset:0;
                luma_excursion=signal_range_index<Dirac_signal_range_Size?Dirac_signal_range[signal_range_index].luma_excursion:0;
            }
        TEST_SB_END();
        int32u colour_primaries_index=(int32u)-1, matrix_coefficients_index=(int32u)-1, transfer_characteristics_index=(int32u)-1;
        TEST_SB_SKIP(                                           "custom colour spec flag");
            Get_UI(colour_spec_index,                           "index");
            if (colour_spec_index==0)
            {
                TEST_SB_SKIP(                                   "custom colour primaries flag");
                    Get_UI(colour_primaries_index,              "custom colour primaries index");
                TEST_SB_END();
                TEST_SB_SKIP(                                   "colour matrix flag");
                    Get_UI(matrix_coefficients_index,           "colour matrix index");
                TEST_SB_END();
                TEST_SB_SKIP(                                   "custom transfer function flag");
                    Get_UI(transfer_characteristics_index,      "custom transfer function index");
                TEST_SB_END();
            }
        TEST_SB_END();
        if (colour_spec_index>=Dirac_colour_spec_Size)
            colour_spec_index=4; //Not indicated
        colour_primaries=Dirac_colour_spec[colour_spec_index].colour_primaries;
        transfer_characteristics=Dirac_colour_spec[colour_spec_index].transfer_characteristics;
        matrix_coefficients=Dirac_colour_spec[colour_spec_index].matrix_coefficients;
        if (colour_primaries_index!=(int32u)-1)
            colour_primaries=colour_primaries_index<sizeof(Dirac_colour_primaries)?Dirac_colour_primaries[colour_primaries_index]:2;
        if (transfer_characteristics_index!=(int32u)-1)
            transfer_characteristics=transfer_characteristics_index<sizeof(Dirac_transfer_characteristics)?Dirac_transfer_characteristics[transfer_characteristics_index]:2;
        if (matrix_coefficients_index!=(int32u)-1)
            matrix_coefficients=matrix_coefficients_index<sizeof(Dirac_matrix_coefficients)?Dirac_matrix_coefficients[matrix_coefficients_index]:2;
        Info_UI(picture_coding_mode,                            "picture coding mode"); Param_Info1(Dirac_picture_coding_mode(picture_coding_mode));
        BS_End();
    }
    else
    {
        BS_End();
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
    }

    FILLING_BEGIN();
        //Version 1 of Dirac is VC-2, version 3 and the high quality profile exist only in VC-2
        if (version_major==1 || version_major>=3 || profile==3)
            IsVc2=true;

        //Autorisation of other streams
        Streams[0x10].Searching_Payload=true; //End_of_Sequence
        Streams[0x20].Searching_Payload=true; //Auxiliary_data
        Streams[0x30].Searching_Payload=true; //Padding_data
        Streams[0x0C].Searching_Payload=true; //Intra_Reference_Picture
        Streams[0x08].Searching_Payload=true; //Intra_Non_Reference_Picture
        Streams[0x4C].Searching_Payload=true; //Intra_Reference_Picture_No
        Streams[0x48].Searching_Payload=true; //Intra_Non_Reference_Picture_No
        Streams[0x0D].Searching_Payload=true; //Inter_Reference_Picture_1
        Streams[0x0E].Searching_Payload=true; //Inter_Reference_Picture_2
        Streams[0x09].Searching_Payload=true; //Inter_Non_Reference_Picture_1
        Streams[0x0A].Searching_Payload=true; //Inter_Non_Reference_Picture_2
        Streams[0xCC].Searching_Payload=true; //Reference_Picture_Low
        Streams[0x88].Searching_Payload=true; //Intra_Non_Reference_Picture_Low (encoders older than VC-2)
        Streams[0xC8].Searching_Payload=true; //Intra_Non_Reference_Picture_Low
        Streams[0xE8].Searching_Payload=true; //High_Quality_Picture
        Streams[0xEC].Searching_Payload=true; //High_Quality_Picture_Fragment
    FILLING_END();
}

//---------------------------------------------------------------------------
// Packet "10"
void File_Dirac::End_of_Sequence()
{
    Element_Name("End of Sequence");

    //Parsing
    if (!Ignore_End_of_Sequence)
    {
        NextCode_Clear();
        Accept("Dirac");
        Finish("Dirac");
    }
}

//---------------------------------------------------------------------------
// Packet "20"
void File_Dirac::Auxiliary_data()
{
    Element_Name("Auxiliary data");

    //Parsing
    Skip_XX(Element_Size,                                       "Auxiliary data");
}

//---------------------------------------------------------------------------
// Packet "30"
void File_Dirac::Padding_data()
{
    Element_Name("Padding data");

    //Parsing
    Skip_XX(Element_Size,                                       "Padding data");
}

//---------------------------------------------------------------------------
// Packet "0C"
void File_Dirac::Intra_Reference_Picture()
{
    Element_Name("Intra Reference Picture");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "08"
void File_Dirac::Intra_Non_Reference_Picture()
{
    Element_Name("Intra Non Reference Picture");

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "4C"
void File_Dirac::Intra_Reference_Picture_No()
{
    Element_Name("Intra Reference Picture (no arithmetic coding)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "48"
void File_Dirac::Intra_Non_Reference_Picture_No()
{
    Element_Name("Intra Non Reference Picture (no arithmetic coding)");

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "0D"
void File_Dirac::Inter_Reference_Picture_1()
{
    Element_Name("Inter Reference Picture (1 picture)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "0E"
void File_Dirac::Inter_Reference_Picture_2()
{
    Element_Name("Inter Reference Picture (2 pictures)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "09"
void File_Dirac::Inter_Non_Reference_Picture_1()
{
    Element_Name("Inter Non Reference Picture (1 picture)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "0A"
void File_Dirac::Inter_Non_Reference_Picture_2()
{
    Element_Name("Inter Non Reference Picture (2 pictures)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "CC"
void File_Dirac::Reference_Picture_Low()
{
    Element_Name("Reference Picture (low-delay)");
    HasDiracOnlyPicture=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "CC", from version 3
void File_Dirac::Low_Delay_Picture_Fragment()
{
    Element_Name("Low Delay Picture Fragment");

    //Parsing
    picture_fragment();
}

//---------------------------------------------------------------------------
// Packet "C8"
void File_Dirac::Intra_Non_Reference_Picture_Low()
{
    Element_Name("Intra Non Reference Picture (low-delay)");

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "E8"
void File_Dirac::High_Quality_Picture()
{
    Element_Name("High Quality Picture");
    IsVc2=true;

    //Parsing
    picture();
}

//---------------------------------------------------------------------------
// Packet "EC"
void File_Dirac::High_Quality_Picture_Fragment()
{
    Element_Name("High Quality Picture Fragment");
    IsVc2=true;

    //Parsing
    picture_fragment();
}

//---------------------------------------------------------------------------
void File_Dirac::Reserved()
{
    Element_Name("Reserved");

    Skip_XX(Element_Size,                                       "Unknown");
}

//---------------------------------------------------------------------------
void File_Dirac::picture(bool IsFragment)
{
    //Parsing
    if (Header_Size) //Else it is the next data of the picture
    {
        if (IsFragment || !picture_HasQuantIndexes((int8u)Element_Code) || !quant_indexes_Init())
            Quant_Indexes=quant_indexes();
    }
    if (Quant_Indexes.Count || Quant_Indexes.Skip)
        quant_indexes_Read(Buffer+Buffer_Offset+(size_t)Element_Offset, Element_Size-Element_Offset);
    bool IsCut=Next_Parse_Offset?(Next_Parse_Offset>Header_Size+Element_Size):(Buffer_Offset+(size_t)Element_Size+4>Buffer_Size || CC4(Buffer+Buffer_Offset+(size_t)Element_Size)!=0x42424344); //Size unknown: cut if no parse info prefix follows it
    Skip_XX(Element_Size-Element_Offset,                        "Data");
    if (picture_RemainingSize || !Header_Size)
    {
        if (picture_RemainingSize && (Packet_RemainingSize || File_Offset+Buffer_Offset+Element_Size<File_Size))
            return; //The next data is needed
        IsCut=picture_RemainingSize!=0;
        picture_RemainingSize=0;
    }

    FILLING_BEGIN();
        const int8u Mode=Compression_Mode_Get(IsCut);
        if (Compression_Mode<Mode)
            Compression_Mode=Mode;

        //Counting
        if (File_Offset+Buffer_Offset+Element_Size==File_Size)
            Frame_Count_Valid=Frame_Count; //Finalize frames in case of there are less than Frame_Count_Valid frames

        //Name
        Element_Info1(To_Text(Frame_Count));

        //Filling only if not already done
        Frame_Count++;
        Frame_Count_InThisBlock++;
        if (Frame_Count>=Frame_Count_Valid && Count_Get(Stream_Video)==0)
        {
            NextCode_Clear();
            Accept("Dirac");
            Finish("Dirac");
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Dirac::picture_fragment()
{
    //Parsing
    int16u fragment_slice_count;
    Skip_B4(                                                    "picture number");
    Skip_B2(                                                    "fragment data length");
    Get_B2 (fragment_slice_count,                               "fragment slice count");
    if (fragment_slice_count)
    {
        Skip_B2(                                                "fragment x offset");
        Skip_B2(                                                "fragment y offset");
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }

    //First fragment of a picture, with its transform parameters
    picture(true);
}

//---------------------------------------------------------------------------
// Quantisation indexes of inter pictures are after the motion data, not read; version 0 is from software before the specification, with another picture syntax
bool File_Dirac::picture_HasQuantIndexes(int8u Parse_Code)
{
    return !(Parse_Code&0x03) && version_major && version_major<=3;
}

//---------------------------------------------------------------------------
// Compression mode from the quantisation indexes, read without decoding the coefficients
// Read without the element functions: a picture not as expected is accepted as before, the parser synchronizing again only on a sequence header
// The start of the picture is parsed here, false if the quantisation indexes can not be read
bool File_Dirac::quant_indexes_Init()
{
    const int8u* Data=Buffer+Buffer_Offset+(size_t)Element_Offset;
    const int64u Data_Size=Element_Size-Element_Offset;
    const int64u BitSize=Data_Size*8;
    int64u BitPos=4*8; //After the picture number
    const bool IsComplete=Next_Parse_Offset==Header_Size+Element_Size+picture_RemainingSize; //Else the data unit is cut or its size is unknown, and a count bigger than its data is not malformed
    auto GetBit=[&]() -> bool {
        if (BitPos>=BitSize)
        {
            BitPos=BitSize+1; //Out of data, ending the codes
            return true;
        }
        bool Value=(Data[(size_t)(BitPos>>3)]>>(7-(BitPos&7)))&1;
        BitPos++;
        return Value;
    };
    auto GetUInt=[&]() -> int32u {
        int32u Value=1;
        while (!GetBit())
        {
            Value<<=1;
            if (GetBit())
                Value++;
        }
        return Value-1;
    };
    auto Align=[&]() {
        BitPos=(BitPos+7)&~(int64u)7;
    };
    auto Remain=[&]() -> int64u {
        return BitPos<BitSize?BitSize-BitPos+picture_RemainingSize*8:0;
    };
    auto Loop_IsOK=[&](int64u Count, int64u RemainingSize, int64u MinBlockSize, const char* Name) -> bool {
        if (BitPos>BitSize) //Out of data, the count is not from the stream
            return false;
        if (!IsComplete)
            return Count<=RemainingSize/MinBlockSize;
        int64u Count_Max=Count;
        Loop_CheckValue(Count_Max, RemainingSize, MinBlockSize, Name);
        return Count_Max==Count;
    };

    //Picture header
    if ((Element_Code&0x0C)==0x0C) //Retired picture of a reference picture
    {
        if (GetUInt())
            GetBit();
        Align();
    }

    //Transform parameters
    GetUInt(); //Wavelet index
    int32u dwt_depth=GetUInt(), dwt_depth_ho=0, slices_x=0, slices_y=0;
    Quant_Indexes=quant_indexes();
    if (version_major>=3)
    {
        if (GetBit())
            GetUInt(); //Horizontal only wavelet index
        if (GetBit())
            dwt_depth_ho=GetUInt();
    }
    bool IsSliced=(Element_Code&0x88)==0x88; //Low delay or high quality
    if (!IsSliced)
    {
        if (GetBit()) //Spatial partition
        {
            int64u Levels=(int64u)dwt_depth+1;
            if (!Loop_IsOK(Levels, Remain(), 2, "codeblocks"))
                return false;
            for (int64u Level=0; Level<Levels; Level++)
            {
                GetUInt();
                GetUInt();
            }
            if (GetUInt()) //Codeblock mode 1, quantisation offsets of the codeblocks are in the coefficient data
                return false;
        }
    }
    else
    {
        slices_x=GetUInt();
        slices_y=GetUInt();
        if (Element_Code&0x20) //High quality
        {
            Quant_Indexes.slice_prefix_bytes=GetUInt();
            Quant_Indexes.slice_size_scaler=GetUInt();
        }
        else
        {
            Quant_Indexes.slice_bytes_numerator=GetUInt();
            Quant_Indexes.slice_bytes_denominator=GetUInt();
        }
        if (GetBit()) //Custom quantisation matrix
        {
            int64u Values=1+(int64u)dwt_depth_ho+3*(int64u)dwt_depth;
            if (!Loop_IsOK(Values, Remain(), 1, "quant_matrix"))
                return false;
            Quant_Indexes.quant_matrix_min=(int32u)-1;
            for (int64u Pos=0; Pos<Values; Pos++)
            {
                int32u Value=GetUInt();
                if (Quant_Indexes.quant_matrix_min>Value)
                    Quant_Indexes.quant_matrix_min=Value;
            }
        }
    }
    Align();
    if (BitPos>BitSize)
        return false;

    //Transform data
    const int64u TransformData_Size=Remain()/8;
    int64u MinBlockSize;
    Quant_Indexes.Skip=BitPos/8;
    if (!IsSliced)
    {
        Quant_Indexes.Syntax=quant_indexes::Subbands;
        Quant_Indexes.Count=3*(1+3*(int64u)dwt_depth);
        MinBlockSize=1;
    }
    else
    {
        Quant_Indexes.Count=(int64u)slices_x*slices_y;
        if (Element_Code&0x20) //High quality
        {
            Quant_Indexes.Syntax=quant_indexes::Slices_HighQuality;
            MinBlockSize=(int64u)Quant_Indexes.slice_prefix_bytes+4;
            if (Quant_Indexes.Count)
                Quant_Indexes.Skip+=Quant_Indexes.slice_prefix_bytes;
        }
        else if (Quant_Indexes.slice_bytes_denominator && Quant_Indexes.slice_bytes_numerator>=Quant_Indexes.slice_bytes_denominator) //Low delay, slices of 1 byte or more
        {
            Quant_Indexes.Syntax=quant_indexes::Slices_LowDelay;
            MinBlockSize=Quant_Indexes.slice_bytes_numerator/Quant_Indexes.slice_bytes_denominator;
        }
        else
            return false;
    }
    return !IsComplete || Loop_IsOK(Quant_Indexes.Count, TransformData_Size, MinBlockSize, IsSliced?"slices":"subbands");
}

//---------------------------------------------------------------------------
// The quantiser of a subband or a slice is its index minus the quantisation matrix value
void File_Dirac::quant_indexes_Read(const int8u* Data, int64u Size)
{
    auto& Q=Quant_Indexes;
    auto QuantIndex=[&](int32u Value) {
        if (Value>Q.quant_matrix_min)
            Q.Mode=Dirac_CompressionMode_Lossy;
        else if (Q.Mode==Dirac_CompressionMode_None)
            Q.Mode=Dirac_CompressionMode_Lossless;
    };

    while (Q.Count && Q.Skip<Size)
    {
        Data+=(size_t)Q.Skip;
        Size-=Q.Skip;
        const int8u Value=*Data;
        Q.Skip=1;
        switch (Q.Syntax)
        {
            case quant_indexes::Subbands:
                for (int8u Mask=0x80; Mask; Mask>>=1)
                {
                    const bool Bit=(Value&Mask)!=0;
                    if (Q.Code_IsValue)
                    {
                        Q.Code_Value=(Q.Code_Value<<1)|(Bit?1:0);
                        Q.Code_IsValue=false;
                        continue;
                    }
                    if (!Bit)
                    {
                        Q.Code_IsValue=true;
                        continue;
                    }

                    //End of the code
                    const int32u Code=Q.Code_Value-1;
                    Q.Code_Value=1;
                    if (Q.Step)
                        QuantIndex(Code);
                    else
                    {
                        Q.Subband_Size=Code;
                        if (Code)
                        {
                            Q.Step++;
                            continue;
                        }
                    }
                    Q.Step=0;
                    Q.Skip+=Q.Subband_Size;
                    Q.Count--;
                    break;
                }
                break;
            case quant_indexes::Slices_LowDelay:
                QuantIndex(Value>>1);
                Q.Skip=(Q.Pos+1)*Q.slice_bytes_numerator/Q.slice_bytes_denominator-Q.Pos*Q.slice_bytes_numerator/Q.slice_bytes_denominator;
                Q.Pos++;
                Q.Count--;
                break;
            case quant_indexes::Slices_HighQuality:
                if (!Q.Step)
                    QuantIndex(Value);
                else
                    Q.Skip+=(int64u)Q.slice_size_scaler*Value;
                if (Q.Step<3)
                    Q.Step++;
                else
                {
                    Q.Step=0;
                    Q.Count--;
                    if (Q.Count)
                        Q.Skip+=Q.slice_prefix_bytes;
                }
                break;
        }
    }
    Q.Skip=Q.Skip>Size?(Q.Skip-Size):0;
}

//---------------------------------------------------------------------------
// A picture whose indexes are not all read is lossy if its data unit is cut by the end of the data and a quantiser read is not 0, else unknown:
// a data unit not cut but shorter than its subbands or slices may come from data shifted by a lost packet, its indexes are not trusted
int8u File_Dirac::Compression_Mode_Get(bool IsCut)
{
    if (Quant_Indexes.Count || Quant_Indexes.Skip)
        return (IsCut && Quant_Indexes.Mode==Dirac_CompressionMode_Lossy)?Dirac_CompressionMode_Lossy:Dirac_CompressionMode_Unknown;
    return Quant_Indexes.Mode==Dirac_CompressionMode_None?(int8u)Dirac_CompressionMode_Unknown:Quant_Indexes.Mode;
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_DIRAC_YES
