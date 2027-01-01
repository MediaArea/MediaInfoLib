/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// From http://bellard.org/bpg/bpg_spec.txt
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
#if defined(MEDIAINFO_BPG_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Bpg.h"
#if defined(MEDIAINFO_EXIF_YES)
    #include "MediaInfo/Tag/File_Exif.h"
#endif
#if defined(MEDIAINFO_ICC_YES)
    #include "MediaInfo/Tag/File_Icc.h"
#endif
#if defined(MEDIAINFO_XMP_YES)
    #include "MediaInfo/Tag/File_Xmp.h"
#endif
#include <cmath>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
static const char* Bpg_ColorSpace(int8u ColorSpace)
{
    switch (ColorSpace)
    {
        case 0:
        case 2:
        case 3:
        case 4:
        case 5: return "YUV";
        case 1: return "RGB";
        default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Bpg_matrix_coefficients(int8u ColorSpace)
{
    switch (ColorSpace)
    {
        case 0: return "BT.601";
        case 1: return "Identity";
        case 2: return "YCgCo";
        case 3: return "BT.709";
        case 4: return "BT.2020 non-constant";
        case 5: return "BT.2020 constant";
        default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Bpg_Pixel_format(int8u PixelFormat)
{
    switch (PixelFormat)
    {
        case 1 :
        case 4 : return "4:2:0";
        case 2 :
        case 5 : return "4:2:2";
        case 3 : return "4:4:4";
        default: return "";
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Bpg_Extension(int64u Tag)
{
    switch (Tag)
    {
        case 1 : return "Exif";
        case 2 : return "ICC profile";
        case 3 : return "XMP";
        case 4 : return "Thumbnail";
        case 5 : return "Animation control";
        default: return "Extension";
    }
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Static stuff
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Bpg::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<4)
        return false; //Must wait for more data

    if (CC4(Buffer) != 0x425047FB) //"BPG"
    {
        Reject("BPG");
        return false;
    }

    //All should be OK...
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Bpg::Read_Buffer_Continue()
{
    //The extension data are needed
    if (File_Offset+Buffer_Size<File_Size && Buffer_Size<0x1000000 && !Header_IsComplete())
    {
        Element_WaitForMoreData();
        return;
    }

    //Parsing
    int64u Width, Height, picture_data_length, extension_data_length=0;
    int8u  pixelformat, BitsDepth, ColorSpace;
    bool   Alpha1_flag, Alpha2_flag, ReservedZeros, limited_range_flag, ExtensionPresentFlag;
    Element_Begin1("File header");
    Skip_C4(                                                    "Magic"); // File Magic
    BS_Begin();
        Get_S1 (3, pixelformat,                                 "pixel_format"); Param_Info1(Bpg_Pixel_format(pixelformat));
        Get_SB (Alpha1_flag,                                    "Alpha1 Present Flag");
        Get_S1 (4, BitsDepth,                                   "bit_depth_minus_8");

        Get_S1(4, ColorSpace,                                   "color_space"); Param_Info1(Bpg_ColorSpace(ColorSpace)); Param_Info1(Bpg_matrix_coefficients(ColorSpace));
        Get_SB (ExtensionPresentFlag,                           "Extension Present Flag");
        Get_SB (Alpha2_flag,                                    "Alpha2 Present Flag");
        Get_SB (limited_range_flag,                             "limited_range_flag");
        Get_SB (ReservedZeros,                                  "Reserved");
    BS_End();

    Get_VS(Width,                                               "Picture Width");
    Get_VS(Height,                                              "Picture Height");
    Get_VS(picture_data_length,                                 "Picture Data Length");
    if (ExtensionPresentFlag)
        Get_VS(extension_data_length,                           "Extension Data Length");
    Element_End0();

    FILLING_BEGIN();
        Accept("BPG");

        Stream_Prepare(Stream_Image);
        Fill(Stream_Image, 0, Image_Width, Width);
        Fill(Stream_Image, 0, Image_Height, Height);
        Fill(Stream_Image, 0, Image_Format, "BPG");
        if (ColorSpace!=1) //Not RGB
            Fill(Stream_Image, 0, Image_ChromaSubsampling, Bpg_Pixel_format(pixelformat));
        string ColorSpace_Name=pixelformat?Bpg_ColorSpace(ColorSpace):"Y";
        if (Alpha1_flag)
            ColorSpace_Name+='A';
        else if (Alpha2_flag)
            ColorSpace_Name="CMYK"; //The alpha plane contains the white component
        Fill(Stream_Image, 0, Image_ColorSpace, ColorSpace_Name);
        Fill(Stream_Image, 0, Image_colour_range, limited_range_flag?"Limited":"Full");
        if (pixelformat)
            Fill(Stream_Image, 0, Image_matrix_coefficients, Bpg_matrix_coefficients(ColorSpace));
        Fill(Stream_Image, 0, Image_BitDepth, BitsDepth + 8);
        Fill(Stream_Image, 0, Image_Codec, "BPG");

        if (extension_data_length && extension_data_length<=Element_Size-Element_Offset)
            extension_data(Element_Offset+extension_data_length);
    FILLING_END();

    Finish("BPG");
}

//---------------------------------------------------------------------------
bool File_Bpg::Header_IsComplete()
{
    if (Buffer_Size-Buffer_Offset<6)
        return false;
    const bool ExtensionPresentFlag=(Buffer[Buffer_Offset+5]&0x08)!=0;
    const int Count=ExtensionPresentFlag?4:3; //Width, height, size of the picture, size of the extension
    size_t Pos=Buffer_Offset+6;
    int64u Value=0;
    for (int i=0; i<Count; i++)
    {
        Value=0;
        for (;;)
        {
            if (Pos>=Buffer_Size)
                return false;
            Value=(Value<<7)|(Buffer[Pos]&0x7F);
            if (!(Buffer[Pos++]&0x80))
                break;
        }
    }
    return !ExtensionPresentFlag || Value<=Buffer_Size-Pos;
}

//---------------------------------------------------------------------------
void File_Bpg::extension_data(int64u End)
{
    while (Element_Offset<End)
    {
        int64u Tag, Size;
        Element_Begin0();
        Get_VS(Tag,                                             "Tag"); Element_Name(Bpg_Extension(Tag));
        Get_VS(Size,                                            "Length");
        if (Element_Offset>End || Size>End-Element_Offset)
        {
            Element_End0();
            break;
        }
        if (Tag==1 && Size && Buffer[Buffer_Offset+(size_t)Element_Offset]==0x00)
        {
            Skip_B1(                                            "Padding"); //Written by the first versions of the encoder
            Size--;
        }
        const auto Parse=[&](File__Analyze& MI)
        {
            Open_Buffer_Init(&MI);
            Open_Buffer_Continue(&MI, (size_t)Size);
            Open_Buffer_Finalize(&MI);
        };
        switch (Tag)
        {
            #if defined(MEDIAINFO_EXIF_YES)
            case 1:
                {
                File_Exif MI;
                Parse(MI);
                Merge_Tags(MI, Tags_Exif);
                Merge(MI, Stream_Image, 0, 0, false);
                }
                break;
            #endif
            #if defined(MEDIAINFO_ICC_YES)
            case 2:
                {
                File_Icc MI;
                MI.StreamKind=Stream_Image;
                MI.IsAdditional=true;
                Parse(MI);
                Merge(MI, Stream_Image, 0, 0, false);
                }
                break;
            #endif
            #if defined(MEDIAINFO_XMP_YES)
            case 3:
                {
                File_Xmp MI;
                Parse(MI);
                Merge_Tags(MI, Tags_Xmp);
                }
                break;
            #endif
            default: Skip_XX(Size,                              "Data");
        }
        Element_End0();
    }
}

} //NameSpace

#endif
