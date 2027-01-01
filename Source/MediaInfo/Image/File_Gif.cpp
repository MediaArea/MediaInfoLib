/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// From http://www.onicos.com/staff/iz/formats/gif.html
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
#if defined(MEDIAINFO_GIF_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Gif.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if defined(MEDIAINFO_XMP_YES)
    #include "MediaInfo/Tag/File_Xmp.h"
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Gif::Streams_Finish()
{
    if (State==State_Header)
        return;

    Stream_Prepare(DelayTime_Total?Stream_Video:Stream_Image);
    if (DelayTime_Total)
    {
        Fill(Stream_Video, 0, Video_Duration, Variant::Fraction(((int64s)DelayTime_Total)*10, 1));
        Fill(Stream_Video, 0, Video_FrameCount, Frame_Count);
    }
    Fill(StreamKind_Last, 0, "Width", Width);
    Fill(StreamKind_Last, 0, "Height", Height);
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_Format), "GIF");
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_Format_Profile), Version);
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_Codec), "GIF"+Version);
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_ColorSpace), HasTransparency?"RGBA":"RGB");
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_BitDepth), 8);
    Fill(Stream_General, 0, General_Comment, Comment);
    if (PixelAspectRatio)
        Fill(StreamKind_Last, 0, "PixelAspectRatio", Variant::Fraction(PixelAspectRatio+15, 64));
    if (RepeatCount != (int32u)-1) {
        if (RepeatCount == 0)
            Fill(StreamKind_Last, 0, "RepeatCount", "Unlimited");
        else
            Fill(StreamKind_Last, 0, "RepeatCount", RepeatCount);
    }
}

//***************************************************************************
// Static stuff
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Gif::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<3)
        return false; //Must wait for more data

    if (CC3(Buffer)!=0x474946) //"GIF"
    {
        Reject("GIF");
        return false;
    }
    if (Buffer_Size<6)
        return false; //Must wait for more data
    if (CC3(Buffer+3)!=0x383761 && CC3(Buffer+3)!=0x383961) //"87a" and "89a"
    {
        Reject("GIF");
        return false;
    }

    //All should be OK...
    Accept("GIF");
    Fill(Stream_General, 0, General_Format, "GIF");
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Gif::Read_Buffer_Continue()
{
    if (!Element_Size)
        return; //All is already parsed, the parser is called again if the parsing continues after Finish()

    const bool IsLast=File_Offset+Buffer_Offset+Element_Size>=File_Size;
    #if MEDIAINFO_TRACE
        if (!IsLast && !IsSub && Trace_Activated)
        {
            Element_WaitForMoreData(); //The trace is filled at once
            return;
        }
    #endif //MEDIAINFO_TRACE

    //Parsing
    if (State==State_Header && Element_Size>=13)
        Header();
    if (State==State_GlobalColorTable && Element_Size-Element_Offset>=3*(int64u)GlobalColorTable_Entries)
        GlobalColorTable();
    if (State>=State_Block)
        Data();
    if (IsLast && Element_Offset + 1 == Element_Size) //TODO: conformance checks
    {
        Skip_L1(                                                "Trailer");
        Finish("GIF");
        return;
    }

    //The parsed blocks are not kept
    Buffer_Offset+=(size_t)Element_Offset;
    Element_Offset=0;
    Element_WaitForMoreData();
}

//---------------------------------------------------------------------------
bool File_Gif::Block_IsComplete()
{
    const int8u* Block=Buffer+Buffer_Offset+(size_t)Element_Offset;
    const size_t Size=(size_t)(Element_Size-Element_Offset);
    switch (Block[0])
    {
        case 0x2C: //Without the image data
            if (Size<11)
                return false;
            return Size>=11+((Block[9]&0x80)?(3*((size_t)2<<(Block[9]&0x07))):0);
        case 0x21:
        {
            size_t Pos=2;
            while (Pos<Size && Block[Pos])
            {
                const bool IsXmp=Block[1]==0xFF && Block[Pos]==11 && Pos+12<=Size && !memcmp(Block+Pos+1, "XMP DataXMP", 11);
                Pos+=1+Block[Pos];
                if (IsXmp) //Not in sub-blocks, ends with 0
                {
                    const int8u* End=Pos<Size?(const int8u*)memchr(Block+Pos, 0x00, Size-Pos):NULL;
                    if (!End)
                        return false;
                    Pos+=257; //With the trailer
                    if (Pos<=(size_t)(End-Block))
                        Pos=(size_t)(End-Block)+1;
                }
            }
            return Pos<Size;
        }
        default: return true;
    }
}

//***************************************************************************
// Blocks
//***************************************************************************

//---------------------------------------------------------------------------
void File_Gif::Header()
{
    //Parsing
    int8u  BackgroundColorIndex, Resolution, GCT_Size;
    bool GCT_Flag, Sort;
    Element_Begin1("Header");
        Skip_UTF8 (3,                                           "Header");
        Get_UTF8  (3, Version,                                  "Version");
    Element_End0();
    Element_Begin1("Logical Screen");
        Get_L2 (Width,                                          "Logical Screen Width");
        Get_L2 (Height,                                         "Logical Screen Height");
        BS_Begin();
        Get_SB (   GCT_Flag,                                    "Global Color Table Flag");
        Get_S1 (3, Resolution,                                  "Color Resolution");
        Get_SB (   Sort,                                        "Sort Flag to Global Color Table");
        Get_S1 (3, GCT_Size,                                    "Size of Global Color Table"); const int16u GCT_Entries = 2 << GCT_Size; Param_Info1(To_Text(GCT_Entries));
        BS_End();
        Get_L1 (BackgroundColorIndex,                           "Background Color Index");
        Get_L1 (PixelAspectRatio,                               "Pixel Aspect Ratio");
    Element_End0();

    GlobalColorTable_Entries=GCT_Entries;
    State=GCT_Flag?State_GlobalColorTable:State_Block;
}

//---------------------------------------------------------------------------
void File_Gif::GlobalColorTable()
{
    Element_Begin1("Global Color Table");
    for (int16u i = 0; i < GlobalColorTable_Entries; ++i) {
        Skip_Hexa(3,                                            "RGB Triplet");
    }
    Element_End0();

    State=State_Block;
}

//---------------------------------------------------------------------------
void File_Gif::Data()
{
    Element_Begin1("Data");
        if (State==State_ImageData)
            Image_Data();
        if (State==State_Unknown)
            Element_Offset=Element_Size-1;
        while (State==State_Block && Element_Offset+1<Element_Size && (Config->IsFinishing || Block_IsComplete())) //The last byte of the file is the trailer, and the last block may be truncated
        {
            Element_Begin0();
                int8u Label;
                Get_L1(Label,                                       "Label");
                switch (Label)
                {
                    case 0x2C:
                    {
                        Element_Name("Table-Based Image");
                        Param_Info1("Image Separator");
                        Element_Begin1("Image Descriptor");
                        Skip_L2(                                    "Image Left Position");
                        Skip_L2(                                    "Image Top Position");
                        Skip_L2(                                    "Image Width");
                        Skip_L2(                                    "Image Height");
                        bool GCT_Flag;
                        int8u GCT_Size;
                        BS_Begin();
                        Get_SB (   GCT_Flag,                        "Local Color Table Flag");
                        Skip_SB(                                    "Interlace Flag");
                        Skip_SB(                                    "Sort Flag");
                        Skip_SB(                                    "Reserved");
                        Skip_SB(                                    "Reserved");
                        Get_S1 (3, GCT_Size,                        "Size of Local Color Table"); const int16u GCT_Entries = 2 << GCT_Size; Param_Info1(To_Text(GCT_Entries));
                        BS_End();
                        Element_End0();
                        if (GCT_Flag) {
                            Element_Begin1("Local Color Table");
                            for (int16u i = 0; i < GCT_Entries; ++i) {
                                Skip_Hexa(3,                        "RGB Triplet");
                            }
                            Element_End0();
                        }
                        Element_Begin1("Image Data");
                        Skip_L1(                                    "LZW Minimum Code Size");
                        Image_Data();
                        Element_End0();
                        break;
                    }
                    case 0x21:
                    {
                        Element_Name("Extension");
                        Param_Info1("Extension Introducer");
                        Get_L1 (Label,                              "Extension Label");
                        Element_Begin1("Extension");
                        string ApplicationIdentifier;
                        int32u ApplicationAuthenticationCode{};
                        while (Element_Offset<Element_Size)
                        {
                            int8u Size;
                            Get_L1(Size,                            "Block Size");
                            if (!Size)
                                break;
                            switch (Label)
                            {
                                case 0xFF :
                                    if (Size == 11)
                                    {
                                        Get_String(8, ApplicationIdentifier, "Application Identifier");
                                        Get_B3(ApplicationAuthenticationCode, "Application Authentication Code");
                                        if (ApplicationIdentifier == "XMP Data" && ApplicationAuthenticationCode == 0x584D50) {
                                            auto Element_Offset_Save = Element_Offset;
                                            int8u peek{ 0xFF };
                                            while (peek != 0x00 && Element_Offset < Element_Size) {
                                                Peek_B1(peek);
                                                ++Element_Offset;
                                            }
                                            auto XMP_size = Element_Offset - Element_Offset_Save;
                                            Element_Offset = Element_Offset_Save;
                                            if (XMP_size > 257) {
                                                #if defined(MEDIAINFO_XMP_YES)
                                                File_Xmp MI;
                                                Open_Buffer_Init(&MI);
                                                Open_Buffer_Continue(&MI, XMP_size - 257);
                                                Open_Buffer_Finalize(&MI);
                                                Merge_Tags(MI, Tags_Xmp);
                                                #else
                                                Skip_UTF8(XMP_size - 257, "XMP metadata");
                                                #endif
                                            }
                                            Skip_XX(257,            "Trailer");
                                        }
                                        break;
                                    }
                                    if (Size == 3) {
                                        if (ApplicationIdentifier == "NETSCAPE" && ApplicationAuthenticationCode == 0x322E30) {
                                            int8u subblockid;
                                            Get_L1(subblockid,      "Sub-block ID");
                                            if (subblockid == 0x01) {
                                                int16u LoopCount;
                                                Get_L2(LoopCount,   "Loop count");
                                                RepeatCount = LoopCount;
                                            }
                                            else {
                                                Skip_L2(            "(Unknown)");
                                            }
                                            break;
                                        }
                                    }
                                    [[fallthrough]];
                                case 0xF9 :
                                    if (Size==4)
                                    {
                                        Element_Info1("Graphic Control Extension");
                                        int8u Flags;
                                        Get_L1 (Flags,              "Flags");
                                            Skip_Flags(Flags, 0,    "Transparent Color Flag");
                                        if (Flags&1)
                                            HasTransparency=true;
                                        int16u DelayTime;
                                        Get_L2 (DelayTime,          "Delay Time");
                                        Skip_L1(                    "Transparent Color Index");
                                        DelayTime_Total+=DelayTime;
                                        Frame_Count++;
                                        break;
                                    }
                                    [[fallthrough]];
                                default:
                                    if (Label==0xFE)
                                    {
                                        string Value;
                                        Get_UTF8(Size, Value,       "Comment Data");
                                        Comment+=Value;
                                        break;
                                    }
                                    Skip_XX(Size,                   "Data Values");
                            }
                        }
                        Element_End0();
                        break;
                    }
                    default: ;
                        if (Element_Offset<Element_Size)
                            Skip_XX(Element_Size-Element_Offset-1,  "Unknown");
                        State=State_Unknown;
                }
            Element_End0();
        }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Gif::Image_Data()
{
    State=State_ImageData;
    while (Element_Offset<Element_Size)
    {
        if (Element_Offset+1+Buffer[Buffer_Offset+(size_t)Element_Offset]>Element_Size)
            return; //To be continued with more data
        int8u Size;
        Get_L1(Size,                                            "Block Size");
        if (!Size)
        {
            State=State_Block;
            return;
        }
        Skip_XX(Size,                                           "Data Values");
    }
}

} //NameSpace

#endif
