/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about DDS (DirectDraw Surface) files
//
// From http://msdn.microsoft.com/en-us/library/windows/desktop/bb943982%28v=vs.85%29.aspx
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
#if defined(MEDIAINFO_DDS_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Dds.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
// Values of the DXGI_FORMAT enumeration (DirectX 10 header), the formats with the same components are consecutive
struct dds_dxgi_format
{
    int8u       First;
    int8u       Last;
    const char* Profile; //Empty if not compressed
    const char* ColorSpace;
    int8u       BitDepth; //0 if not the same for all components or if compressed by block
};
static const dds_dxgi_format Dds_Dxgi_Format[]=
{
    {   1,   4, ""    , "RGBA", 32 }, //R32G32B32A32
    {   5,   8, ""    , "RGB" , 32 }, //R32G32B32
    {   9,  14, ""    , "RGBA", 16 }, //R16G16B16A16
    {  23,  25, ""    , "RGBA", 10 }, //R10G10B10A2
    {  26,  26, ""    , "RGB" ,  0 }, //R11G11B10
    {  27,  32, ""    , "RGBA",  8 }, //R8G8B8A8
    {  70,  72, "BC1" , "RGB" ,  0 },
    {  73,  75, "BC2" , "RGBA",  0 },
    {  76,  78, "BC3" , "RGBA",  0 },
    {  79,  81, "BC4" , ""    ,  0 },
    {  82,  84, "BC5" , ""    ,  0 },
    {  85,  85, ""    , "RGB" ,  0 }, //B5G6R5
    {  86,  86, ""    , "RGBA",  5 }, //B5G5R5A1
    {  87,  87, ""    , "RGBA",  8 }, //B8G8R8A8
    {  88,  88, ""    , "RGB" ,  8 }, //B8G8R8X8
    {  90,  91, ""    , "RGBA",  8 }, //B8G8R8A8
    {  92,  93, ""    , "RGB" ,  8 }, //B8G8R8X8
    {  94,  96, "BC6H", "RGB" ,  0 },
    {  97,  99, "BC7" , ""    ,  0 }, //With or without alpha
    { 115, 115, ""    , "RGBA",  4 }, //B4G4R4A4
};

//---------------------------------------------------------------------------
static const char* Dds_FourCC_Profile(int32u FourCC)
{
    switch (FourCC)
    {
        case 0x44585431 : return "BC1"; //DXT1
        case 0x44585432 :
        case 0x44585433 : return "BC2"; //DXT2, DXT3
        case 0x44585434 :
        case 0x44585435 :
        case 0x52584742 : return "BC3"; //DXT4, DXT5, RXGB
        case 0x41544931 :
        case 0x42433453 :
        case 0x42433455 : return "BC4"; //ATI1, BC4S, BC4U
        case 0x41544932 :
        case 0x42433553 :
        case 0x42433555 : return "BC5"; //ATI2, BC5S, BC5U
        default         : return "";
    }
}

//---------------------------------------------------------------------------
static int8u Dds_BitMask_Size(int32u Mask)
{
    int8u Size=0;
    for (; Mask; Mask>>=1)
        Size+=Mask&1;
    return Size;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Dds::File_Dds()
{
    //Config
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    StreamSource=IsStream;

    //Temp
    Flags=0;
    Width=0;
    Height=0;
    Depth=0;
    pfFlags=0;
    FourCC=0;
    Caps2=0;
    RGBBitCount=0;
    for (auto& BitMask : BitMasks)
        BitMask=0;
    dxgiFormat=0;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Dds::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "DDS");

    if (!IsSub)
    {
        TestContinuousFileNames();

        Stream_Prepare((Config->File_Names.size()>1 || Config->File_IsReferenced_Get())?Stream_Video:Stream_Image);
        if (File_Size!=(int64u)-1)
            Fill(StreamKind_Last, StreamPos_Last, "StreamSize", File_Size);
        if (StreamKind_Last==Stream_Video)
            Fill(Stream_Video, StreamPos_Last, Video_FrameCount, Config->File_Names.size());
        if (pfFlags&0x4) //DDPF_FOURCC
            CodecID_Fill(To_Text_CC4(FourCC), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Riff, Stream_Video);
        PixelFormat_Fill();
        if (Flags&0x2) //DDSD_HEIGHT
            Fill(StreamKind_Last, 0, "Height", Height);
        if (Flags&0x4) //DDSD_WIDTH
            Fill(StreamKind_Last, 0, "Width", Width);
        if (Caps2&0x200) //DDSCAPS2_CUBEMAP
            Fill(StreamKind_Last, 0, "Format_Settings", "Cube map");
        if (Caps2&0x200000) //DDSCAPS2_VOLUME
        {
            Fill(StreamKind_Last, 0, "Format_Settings", "Volume");
            if ((Flags&0x800000) && Depth) //DDSD_DEPTH
                Fill(StreamKind_Last, 0, "Format_Settings_SliceCount", Depth); //Depth of the volume texture
        }
    }
    else
        Stream_Prepare(StreamKind_Last);
}

//---------------------------------------------------------------------------
void File_Dds::PixelFormat_Fill()
{
    string Format, Profile, ColorSpace;
    int8u BitDepth=0;
    if (pfFlags&0x4) //DDPF_FOURCC
    {
        Profile=Dds_FourCC_Profile(FourCC);
        if (Profile=="BC1")
            ColorSpace="RGB";
        if (Profile=="BC2" || Profile=="BC3")
            ColorSpace="RGBA";
        if (FourCC==0x44583130) //DX10
            for (const auto& Item : Dds_Dxgi_Format)
                if (dxgiFormat>=Item.First && dxgiFormat<=Item.Last)
                {
                    Format=*Item.Profile?"DirectX TC":"Raw";
                    Profile=Item.Profile;
                    ColorSpace=Item.ColorSpace;
                    BitDepth=Item.BitDepth;
                }
    }
    else if (pfFlags&0x20) //DDPF_PALETTEINDEXED8
    {
        Format="Raw";
        ColorSpace="RGB";
        BitDepth=8;
    }
    else if (pfFlags&0x20240) //DDPF_RGB, DDPF_YUV, DDPF_LUMINANCE
    {
        Format="Raw";
        BitDepth=Dds_BitMask_Size(BitMasks[0]);
        if (pfFlags&0x20000) //DDPF_LUMINANCE
            ColorSpace="Y";
        else
        {
            ColorSpace=(pfFlags&0x40)?"RGB":"YUV";
            if (BitDepth!=Dds_BitMask_Size(BitMasks[1]) || BitDepth!=Dds_BitMask_Size(BitMasks[2]))
                BitDepth=0; //E.g. 5:6:5
        }
    }
    else if (pfFlags&0x2) //DDPF_ALPHA
    {
        Format="Raw";
        BitDepth=RGBBitCount<=32?RGBBitCount:0;
    }
    if ((pfFlags&0x1) && !ColorSpace.empty() && ColorSpace.back()!='A') //DDPF_ALPHAPIXELS
        ColorSpace+='A';

    if (!Format.empty())
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), Format, true); //More precise than the FourCC
    Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format_Profile), Profile);
    if (Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_ColorSpace)))
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_ColorSpace), ColorSpace);
    if (BitDepth)
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_BitDepth), BitDepth);
}

//***************************************************************************
// Header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Dds::FileHeader_Begin()
{
    // Minimum buffer size
    if (Buffer_Size<8)
        return false; // Must wait for more data

    // Testing
    if (Buffer[0]!=0x44 // "DDS "
     || Buffer[1]!=0x44
     || Buffer[2]!=0x53
     || Buffer[3]!=0x20
     || LittleEndian2int32u(Buffer+4)<124)
    {
        Reject();
        return false;
    }

    //All should be OK...
    return true;
}

//---------------------------------------------------------------------------
void File_Dds::FileHeader_Parse()
{
    //Parsing
    int32u Size;
    Skip_C4(                                                    "Magic");
    Get_L4 (Size,                                               "Size");
    Get_L4 (Flags,                                              "Flags");
    Get_L4 (Height,                                             "Height");
    Get_L4 (Width,                                              "Width");
    Skip_L4(                                                    "PitchOrLinearSize");
    Get_L4 (Depth,                                              "Depth");
    Skip_L4(                                                    "MipMapCount");
    Skip_XX(4*11,                                               "Reserved1");
    Element_Begin1("Pixel format");
        int32u pf_Size;
        Get_L4 (pf_Size,                                        "Size");
        if (pf_Size>=32)
        {
            Get_L4 (pfFlags,                                    "Flags");
            Get_C4 (FourCC,                                     "FourCC");
            Get_L4 (RGBBitCount,                                "RGBBitCount");
            Get_L4 (BitMasks[0],                                "RBitMask");
            Get_L4 (BitMasks[1],                                "GBitMask");
            Get_L4 (BitMasks[2],                                "BBitMask");
            Skip_L4(                                            "ABitMask");
            if (pf_Size>32)
                Skip_XX(pf_Size-32,                             "(Data)");
        }
        else if (pf_Size>4)
            Skip_XX(pf_Size-4,                                  "");
    Element_End0();
    Skip_L4(                                                    "Caps");
    Get_L4 (Caps2,                                              "Caps2");
    Skip_L4(                                                    "Caps3");
    Skip_L4(                                                    "Caps4");
    Skip_L4(                                                    "Reserved2");
    if (Size>124)
        Skip_XX(Size-124,                                       "(Data)");
    if ((pfFlags&0x4) && FourCC==0x44583130) //DX10
    {
        Element_Begin1("DirectX 10 header");
        Get_L4 (dxgiFormat,                                     "dxgiFormat");
        Skip_L4(                                                "resourceDimension");
        Skip_L4(                                                "miscFlag");
        Skip_L4(                                                "arraySize");
        Skip_L4(                                                "miscFlags2");
        Element_End0();
    }
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Dds::Read_Buffer_Unsynched()
{
    Read_Buffer_Unsynched_OneFramePerFile();
}

//---------------------------------------------------------------------------
void File_Dds::Read_Buffer_Continue()
{
    Skip_XX(File_Size-(File_Offset+Buffer_Offset),              "Data");

    FILLING_BEGIN();
        Frame_Count++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
        if (!Status[IsAccepted])
        {
            Accept();
            Fill();
            if (Config->ParseSpeed<1.0)
                Finish();
        }
    FILLING_END();
}

} //NameSpace

#endif
