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
#if defined(MEDIAINFO_EXR_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Exr.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ThirdParty/TimeCode/TimeCode.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{


//***************************************************************************
// Utils
//***************************************************************************

//---------------------------------------------------------------------------
static unsigned BCD_to_Decimal(unsigned Value)
{
    int Tens=Value>>4;
    int Units=Value&0xF;
    if (Tens>=10 || Units>=10)
        return (unsigned)-1;
    return Tens*10+Units;
}

//***************************************************************************
// Infos
//***************************************************************************

//***************************************************************************
// Const
//***************************************************************************

enum Elements
{
    Pos_FileInformation,
    Pos_GenericSection,
    Pos_IndustrySpecific,
    Pos_UserDefined,
    Pos_Padding,
    Pos_ImageData,
};

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Exr::File_Exr()
:File__Analyze()
{
    //Configuration
    ParserName="EXR";
    StreamSource=IsStream;
    PacketMustAlwaysBeComplete=false;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Exr::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "EXR");

    if (!IsSub)
    {
        TestContinuousFileNames();

        Stream_Prepare((Config->File_Names.size()>1 || Config->File_IsReferenced_Get())?Stream_Video:Stream_Image);
        if (File_Size!=(int64u)-1)
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_StreamSize), File_Size);
        if (StreamKind_Last==Stream_Video)
            Fill(Stream_Video, StreamPos_Last, Video_FrameCount, Config->File_Names.size());
    }
    else
        Stream_Prepare(StreamKind);

    //Configuration
    Buffer_MaximumSize=64*1024*1024; //Some big frames are possible (e.g YUV 4:2:2 10 bits 1080p)
}

//***************************************************************************
// Buffer
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Exr::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<4)
        return false; //Must wait for more data

    if (CC4(Buffer)!=0x762F3101) //"v/1"+1
    {
        #if MEDIAINFO_CONFORMANCE
            Header_Error=conformance::Mxf_ACESMagicNumber_Wrong;
            Header_Error_Args={{"actual", LittleEndian2int32u(Buffer)}};
        #endif //MEDIAINFO_CONFORMANCE
        Reject();
        return false;
    }

    //All should be OK...
    Accept();

    return true;
}

//---------------------------------------------------------------------------
void File_Exr::FileHeader_Parse()
{
    //Parsing
    int32u Flags;
    int8u Version;
    bool Deep, Multipart;
    Skip_L4(                                                    "Magic number");
    Get_L1 (Version,                                            "Version field");
    //Note that bit 0 is unused
    Get_L3 (Flags,                                              "Flags");
        Skip_Flags(Flags, 1,                                    "Single tile");
        Get_Flags (Flags, 2, LongName,                          "Long name");
        Get_Flags (Flags, 3, Deep,                              "Non-image");
        Get_Flags (Flags, 4, Multipart,                         "Multipart");

    //Filling
    if (Frame_Count==0)
    {
        #if MEDIAINFO_CONFORMANCE
            Header_Version=Version|(Flags<<8);
        #endif //MEDIAINFO_CONFORMANCE
        Fill(Stream_General, 0, General_Format_Version, "Version "+std::to_string(Version));
        Fill(StreamKind_Last, 0, "Format", "EXR");
        Fill(StreamKind_Last, 0, "Format_Version", "Version "+std::to_string(Version));
        Fill(StreamKind_Last, 0, "Format_Profile", (Flags&0x02)?"Tile":"Line");
        if (Deep)
            Fill(Stream_General, 0, "Deep", "Yes");
        if (Multipart)
            Fill(Stream_General, 0, "Multipart", "Yes");
    }
    Frame_Count++;
    if (Frame_Count_NotParsedIncluded!=(int64u)-1)
        Frame_Count_NotParsedIncluded++;
    ImageData_End=IsSub?(File_Offset+Buffer_Size+Packet_RemainingSize):Config->File_Current_Size; //In a container, the image is the content of the packet
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Exr::Header_Begin()
{
    //Next image in a container or in a sequence of files
    if (ImageData_IsParsed)
    {
        if (Buffer_Offset+8>Buffer_Size)
            return false;
        if (CC4(Buffer+Buffer_Offset)!=0x762F3101) //"v/1"+1
        {
            Finish();
            return false;
        }
        name_End=(size_t)-1;
        return true;
    }

    //Name
    name_End=0;
    while (Buffer_Offset+name_End<Buffer_Size)
    {
        if (Buffer[Buffer_Offset+name_End]=='\0')
            break;
        if (name_End>(size_t)(LongName?255:31))
            break;
        name_End++;
    }
    if (Buffer_Offset+name_End>=Buffer_Size)
        return false;
    if (name_End>(size_t)(LongName?255:31))
    {
        #if MEDIAINFO_CONFORMANCE
            if (Frame_Count==1)
            {
                Header_Error=conformance::Mxf_ACESAttributeName_MoreThanMaximum;
                Header_Error_Args={{"expected", LongName?255:31}};
            }
        #endif //MEDIAINFO_CONFORMANCE
        Reject();
        return false;
    }
    if (name_End==0)
        return true;

    //Type
    type_End=0;
    while (Buffer_Offset+name_End+1+type_End<Buffer_Size)
    {
        if (Buffer[Buffer_Offset+name_End+1+type_End]=='\0')
            break;
        if (type_End>(size_t)(LongName?255:31))
            break;
        type_End++;
    }

    if (Buffer_Offset+name_End+1+type_End>=Buffer_Size)
        return false;
    if (type_End>(size_t)(LongName?255:31))
    {
        #if MEDIAINFO_CONFORMANCE
            if (Frame_Count==1)
            {
                Header_Error=conformance::Mxf_ACESAttributeTypeName_MoreThanMaximum;
                Header_Error_Args={{"attribute", string((const char*)Buffer+Buffer_Offset, name_End)}, {"expected", LongName?255:31}};
            }
        #endif //MEDIAINFO_CONFORMANCE
        Reject();
        return false;
    }

    if (Buffer_Offset+name_End+1+type_End+1+4>=Buffer_Size)
        return false;

    return true;
}

//---------------------------------------------------------------------------
void File_Exr::Header_Parse()
{
    //We actually don't need to load the whole image data, as we don't parse it
    const int64u Begin=File_Offset+Buffer_Offset;
    DataMustAlwaysBeComplete=name_End || ImageData_End<=Begin || (ImageData_End==(int64u)-1 && Packet_NeededSize_Get(NULL, Begin, ImageData_End)>=ImageData_End-Begin);

    //File header of the next image in a container or in a sequence of files
    if (name_End==(size_t)-1)
    {
        Header_Fill_Code(0, "File header");
        Header_Fill_Size(8);
        return;
    }

    //Image data
    if (name_End==0)
    {
        //Filling
        Header_Fill_Code(0, "Image data");
        Header_Fill_Size(ImageData_End-(File_Offset+Buffer_Offset));
        return;
    }

    int32u size;
    Get_String(name_End, name,                                  "name");
    Skip_B1(                                                    "zero");
    Get_String(type_End, type,                                  "type");
    Skip_B1(                                                    "zero");
    Get_L4 (size,                                               "size");

    //Filling
    Header_Fill_Code2(0, Text_FromISO_8859_1(name.c_str(), Unlimited));
    Header_Fill_Size(name_End+1+type_End+1+4+size);
}

//---------------------------------------------------------------------------
void File_Exr::Data_Parse()
{
    if (name_End==(size_t)-1)
    {
        ImageData_IsParsed=false;
        FileHeader_Parse();
        return;
    }

    #if MEDIAINFO_CONFORMANCE
        if (Frame_Count==1) //Header of the first image
        {
            if (name_End==0)
                Header_IsComplete=true;
            else
                Header_Attributes.push_back({name, type, string((const char*)Buffer+Buffer_Offset, (size_t)Element_Size)});
        }
    #endif //MEDIAINFO_CONFORMANCE

         if (name_End==0)
        ImageData();
    else if (name=="capDate" && type=="string")
        capDate();
    else if (name=="channels" && type=="chlist")
        channels();
    else if (name=="comments" && type=="string")
        text(General_Comment);
    else if (name=="compression" && type=="compression" && Element_Size==1)
        compression();
    else if (name=="dataWindow" && type=="box2i" && Element_Size==16)
        dataWindow();
    else if (name=="displayWindow" && type=="box2i" && Element_Size==16)
        displayWindow();
    else if (name=="framesPerSecond" && type=="rational" && Element_Size==8)
        framesPerSecond();
    else if (name=="owner" && type=="string")
        text(General_Owner);
    else if (name=="pixelAspectRatio" && type=="float" && Element_Size==4)
        pixelAspectRatio();
    else if ((name=="software" || name=="Software" || name=="writer") && type=="string") //Not standard, e.g. OpenImageIO and ProEXR
        text(General_Encoded_Application);
    else if (name=="timeCode" && type=="timecode" && Element_Size==8)
        timeCode();
    else if (name=="utcOffset" && type=="float" && Element_Size==4)
        utcOffset();
    else
        Skip_XX(Element_Size,                                   "value");
}

//---------------------------------------------------------------------------
void File_Exr::ImageData()
{
    const int64u End=File_Offset+Buffer_Offset+Element_TotalSize_Get();
    Skip_XX(Element_TotalSize_Get(),                            "data");
    ImageData_IsParsed=IsSub || (Config->File_Names.size()>1 && End<File_Size); //In a container or in a sequence of files

    //Stored image, if not the displayed one
    if (Frame_Count==1 && DataWindow_Width && DataWindow_Height
     && (Retrieve_Value(StreamKind_Last, 0, "Width").To_int64u()!=DataWindow_Width || Retrieve_Value(StreamKind_Last, 0, "Height").To_int64u()!=DataWindow_Height))
    {
        Fill(StreamKind_Last, 0, "Stored_Width", DataWindow_Width);
        Fill(StreamKind_Last, 0, "Stored_Height", DataWindow_Height);
    }

    //Date, with its offset if known
    if (Frame_Count==1 && !Recorded_Date.empty())
        Fill(Stream_General, 0, General_Recorded_Date, Recorded_Date+Recorded_Date_Offset);

    //Compression mode, lossless if not indicated
    bool IsLossy;
    switch (CompressionValue)
    {
        case 0x05 : IsLossy=HasPixelType[2]; break; //PXR24, 32-bit float values are converted to 24-bit
        case 0x06 :
        case 0x07 : IsLossy=HasPixelType[1]; break; //B44 and B44A, only 16-bit float values are compressed
        case 0x08 :
        case 0x09 : IsLossy=true; break; //DWAA and DWAB
        default   : IsLossy=false;
    }
    if (Frame_Count==1 && IsLossy)
        Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_Compression_Mode), "Lossy", Unlimited, true, true);

    if (!Status[IsFilled])
        Fill();
    if ((File_MayGrow() || End==(int64u)-1) && !Element_IsComplete_Get() && !Packet_RemainingSize)
        Packet_Parse(NULL, End); //The image data is not needed, but its end is
    else
        Packet_Parse_End();
}

//---------------------------------------------------------------------------
void File_Exr::Packet_Parse_End()
{
    if (Config->ParseSpeed<1.0)
        Finish();
}

//---------------------------------------------------------------------------
struct Exr_channel
{
    string name;
    int32u pixelType;
    int32u xSampling;
    int32u ySampling;
};
void File_Exr::channels()
{
    //Parsing
    std::vector<Exr_channel> ChannelList;
    while (Element_Offset+1<Element_Size)
    {
        Element_Begin1("channel");

        //Name
        size_t name_Size=0;
        while (Element_Offset+name_Size<Element_Size)
        {
            if (!Buffer[Buffer_Offset+(size_t)Element_Offset+name_Size])
                break;
            name_Size++;
        }
        name_End++;

        Exr_channel Channel;
        Get_String(name_Size, Channel.name,                 "name"); Element_Info1(Channel.name);
        Element_Offset++; //Null byte
        Get_L4 (Channel.pixelType,                          "pixel type");
        Skip_L1(                                            "pLinear");
        Skip_B3(                                            "reserved");
        Get_L4 (Channel.xSampling,                          "xSampling");
        Get_L4 (Channel.ySampling,                          "ySampling");
        if (Frame_Count==1 && Channel.pixelType<=2)
            HasPixelType[Channel.pixelType]=true;
        ChannelList.push_back(Channel);

        Element_End0();
    }

    //Filling
    if (Frame_Count!=1)
        return;

    //Channels of the image, the ones with a layer name ("layer.channel") and not about color (e.g. depth) are not considered
    auto Channel_Get=[&](const char* Name) -> const Exr_channel* {
        for (const auto& Channel : ChannelList)
            if (Channel.name==Name)
                return &Channel;
        return nullptr;
    };
    const Exr_channel* C[3]={}; //R, G, B or Y, first chroma, second chroma
    string ColorSpace, ChromaSubsampling;
    if ((C[0]=Channel_Get("R")) && (C[1]=Channel_Get("G")) && (C[2]=Channel_Get("B")))
        ColorSpace="RGB";
    else if ((C[0]=Channel_Get("Y")) && (((C[1]=Channel_Get("RY")) && (C[2]=Channel_Get("BY"))) || ((C[1]=Channel_Get("U")) && (C[2]=Channel_Get("V")))))
    {
        ColorSpace="YUV";

        //Chroma subsampling
        if (C[0]->xSampling==1 && C[0]->ySampling==1 && C[1]->xSampling==C[2]->xSampling && C[1]->ySampling==C[2]->ySampling)
        {
            switch (C[1]->xSampling)
            {
                case 1 :
                        switch (C[1]->ySampling)
                        {
                            case 1 : ChromaSubsampling="4:4:4"; break;
                            default: ;
                        }
                        break;
                case 2 :
                        switch (C[1]->ySampling)
                        {
                            case 1 : ChromaSubsampling="4:2:2"; break;
                            case 2 : ChromaSubsampling="4:2:0"; break;
                            default: ;
                        }
                        break;
                case 4 :
                        switch (C[1]->ySampling)
                        {
                            case 1 : ChromaSubsampling="4:1:1"; break;
                            case 2 : ChromaSubsampling="4:1:0"; break;
                            default: ;
                        }
                        break;
                default: ;
            }
        }
    }
    else if (C[0])
    {
        ColorSpace="Y";
        C[1]=C[2]=C[0];
    }
    if (ColorSpace.empty())
        return;
    if (Channel_Get("A"))
        ColorSpace+='A';
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_ColorSpace), ColorSpace);
    Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_ChromaSubsampling), ChromaSubsampling);
    if (C[0]->pixelType<=2 && C[0]->pixelType==C[1]->pixelType && C[0]->pixelType==C[2]->pixelType)
        Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_BitDepth), C[0]->pixelType==1?16:32); //0 = unsigned integer, 1 = half, 2 = float
}

//---------------------------------------------------------------------------
void File_Exr::capDate()
{
    //Parsing
    string value;
    Get_UTF8(Element_Size, value,                               "value");

    //Filling
    if (Frame_Count==1)
    {
        if (value.size()==19 && value[4]==':' && value[7]==':') //YYYY:MM:DD hh:mm:ss
            value[4]=value[7]='-';
        Recorded_Date=value;
    }
}

//---------------------------------------------------------------------------
void File_Exr::compression ()
{
    //Parsing
    int8u value;
    Get_L1 (value,                                              "value");

    //Filling
    std::string Compression;
    switch (value)
    {
        case 0x00 : Compression="raw"; break;
        case 0x01 : Compression="RLE"; break;
        case 0x02 : Compression="ZIPS"; break;
        case 0x03 : Compression="ZIP"; break;
        case 0x04 : Compression="PIZ"; break;
        case 0x05 : Compression="PXR24"; break;
        case 0x06 : Compression="B44"; break;
        case 0x07 : Compression="B44A"; break;
        case 0x08 : Compression="DWAA"; break;
        case 0x09 : Compression="DWAB"; break;
        default   : ;
    }

    if (Frame_Count==1)
    {
        CompressionValue=value;
        Fill(StreamKind_Last, 0, "Format_Compression", Compression.c_str());
    }
}

//---------------------------------------------------------------------------
void File_Exr::dataWindow ()
{
    //Parsing
    int32u xMin, yMin, xMax, yMax;
    Get_L4 (xMin,                                               "xMin");
    Get_L4 (yMin,                                               "yMin");
    Get_L4 (xMax,                                               "xMax");
    Get_L4 (yMax,                                               "yMax");

    //Filling
    if (Frame_Count==1)
    {
        DataWindow_Width=(int64u)((int32s)xMax-(int32s)xMin)+1;
        DataWindow_Height=(int64u)((int32s)yMax-(int32s)yMin)+1;
    }
}

//---------------------------------------------------------------------------
void File_Exr::displayWindow ()
{
    //Parsing
    int32u xMin, yMin, xMax, yMax;
    Get_L4 (xMin,                                               "xMin");
    Get_L4 (yMin,                                               "yMin");
    Get_L4 (xMax,                                               "xMax");
    Get_L4 (yMax,                                               "yMax");

    //Filling
    if (Frame_Count==1)
    {
        Fill(StreamKind_Last, 0, "Width", xMax-xMin+1);
        Fill(StreamKind_Last, 0, "Height", yMax-yMin+1);
    }
}

//---------------------------------------------------------------------------
void File_Exr::framesPerSecond()
{
    //Parsing
    int32u n, d;
    Get_L4 (n,                                                  "n");
    Get_L4 (d,                                                  "d");

    //Filling
    if (Frame_Count==1)
        Fill(StreamKind_Last, 0, "FrameRate", Variant(n)/d);
}

//---------------------------------------------------------------------------
void File_Exr::pixelAspectRatio ()
{
    //Parsing
    float value;
    Get_LF4(value,                                              "value");

    //Filling
    if (Frame_Count==1)
        Fill(StreamKind_Last, 0, "PixelAspectRatio", value?value:1, 3);
}

//---------------------------------------------------------------------------
void File_Exr::text(size_t Parameter)
{
    //Parsing
    string value;
    Get_UTF8(Element_Size, value,                               "value");

    //Filling
    if (Frame_Count==1)
        Fill(Stream_General, 0, Parameter, value);
}

//---------------------------------------------------------------------------
void File_Exr::timeCode ()
{
    //Parsing
    int32u timeAndFlags;
    Get_L4 (timeAndFlags,                                       "timeAndFlags");
    Skip_L4(                                                    "userData");

    //Filling
    //21HHhhhh0MMMmmmmfSSSsssscdFFffff
    auto HH = BCD_to_Decimal((timeAndFlags >> 24) & 0x3F);
    auto MM = BCD_to_Decimal((timeAndFlags >> 16) & 0x7F);
    auto SS = BCD_to_Decimal((timeAndFlags >>  8) & 0x7F);
    auto FF = BCD_to_Decimal((timeAndFlags      ) & 0x3F);
    auto Field =            ((timeAndFlags >> 15 ) & 0x01);
    auto Drop =             ((timeAndFlags >>  6 ) & 0x01);
    TimeCode TC(HH, MM, SS, FF, 99, TimeCode::flags().DropFrame(Drop).Field(Field));
    if (Frame_Count==1)
        Fill(StreamKind_Last, 0, "TimeCode", TC.ToString());
}

//---------------------------------------------------------------------------
void File_Exr::utcOffset()
{
    //Parsing
    float value;
    Get_LF4(value,                                              "value"); //In seconds, to add to capDate for having UTC

    //Filling
    if (Frame_Count==1 && value>=-14*3600 && value<=14*3600)
    {
        int Minutes=(int)(value/60);
        Recorded_Date_Offset=Minutes>0?'-':'+';
        if (Minutes<0)
            Minutes=-Minutes;
        for (int Value : {Minutes/60, Minutes%60})
        {
            if (Recorded_Date_Offset.size()>1)
                Recorded_Date_Offset+=':';
            Recorded_Date_Offset+='0'+Value/10;
            Recorded_Date_Offset+='0'+Value%10;
        }
    }
}

} //NameSpace

#endif //MEDIAINFO_EXR_YES
