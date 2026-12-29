/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Contributor: Dave Rice, dave@dericed.com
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
#if defined(MEDIAINFO_PBCORE_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_PBCore2.h"
#include "MediaInfo/File__Analyse_Automatic.h"
#include "MediaInfo/OutputHelpers.h"
#include <ctime>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern MediaInfo_Config Config;
//---------------------------------------------------------------------------

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
//Fields which are not in the annotations (they have their own element or are not relevant)
static const char* const PBCore2_EssenceTrack_Excluded[]=
{
    "BitDepth",
    "BitRate",
    "BitRate_Mode",
    "Bits-(Pixel*Frame)",
    "Channel(s)",
    "ChannelLayout",
    "ChannelPositions",
    "Codec",
    "Codec/CC",
    "Codec/Family",
    "Codec/Info",
    "Codec/Url",
    "CodecID",
    "CodecID/Info",
    "CodecID/Url",
    "Codec_Profile",
    "Codec_Settings",
    "Codec_Settings_CABAC",
    "Codec_Settings_Endianness",
    "Codec_Settings_Floor",
    "Codec_Settings_RefFrames",
    "Codec_Settings_Sign",
    "Colorimetry",
    "Compression_Mode",
    "Count",
    "Default",
    "Delay",
    "Delay_DropFrame",
    "Delay_Settings",
    "Delay_Source",
    "Density_Unit",
    "Density_X",
    "Density_Y",
    "DisplayAspectRatio",
    "Duration",
    "Encoded_Date",
    "Encoded_Library",
    "Forced",
    "Format",
    "Format_Compression",
    "Format_Settings",
    "Format_Settings_Packing",
    "Format/Info",
    "Format/Url",
    "Format_Commercial",
    "Format_Profile",
    "Format_Settings_Endianness",
    "Format_Settings_Sign",
    "Format_Version",
    "FrameRate",
    "FrameRate_Den",
    "FrameRate_Mode",
    "FrameRate_Num",
    "Height",
    "ID",
    "InternetMediaType",
    "Language",
    "MenuID",
    "PixelAspectRatio",
    "Resolution",
    "Sampled_Height",
    "Sampled_Width",
    "SamplingCount",
    "SamplingRate",
    "ScanType",
    "ScanOrder",
    "Standard",
    "StreamCount",
    "StreamKind",
    "StreamKindID",
    "StreamKindPos",
    "StreamOrder",
    "StreamSize_Proportion",
    "Tagged_Date",
    "UniqueID",
    "Video_Delay",
    "Video_DisplayAspectRatio",
    "Video_FrameRate",
    "Video_FrameRate_Mode",
    "Video_Height",
    "Video_Standard",
    "Video_Width",
    "Width",
};

//---------------------------------------------------------------------------
//Fields which are not in the annotations (they have their own element or are not relevant)
static const char* const PBCore2_Instantiation_Excluded[]=
{
    "AudioCount",
    "Audio_Codec_List",
    "Audio_Format_List",
    "Audio_Format_WithHint_List",
    "Audio_Language_List",
    "Codec",
    "Codec/Extensions",
    "Codec/Url",
    "CodecID",
    "CodecID/Url",
    "CodecID_Compatible",
    "CodecID_Version",
    "CompleteName",
    "com.apple.quicktime.player.movie.audio.mute",
    "Copyright",
    "Count",
    "DataSize",
    "Duration",
    "Encoded_Date",
    "Encoded_Library_Name",
    "Encoded_Library_Version",
    "FileExtension",
    "FileName",
    "FileNameExtension",
    "FileSize",
    "File_Modified_Date",
    "File_Modified_Date_Local",
    "FolderName",
    "FooterSize",
    "Format",
    "Format/Extensions",
    "Format/Url",
    "Format_Commercial",
    "Format_Profile",
    "Format_Version",
    "FrameRate",
    "HeaderSize",
    "ImageCount",
    "instantiationGenerations",
    "instantiationLocation",
    "InternetMediaType",
    "IsStreamable",
    "MenuCount",
    "OtherCount",
    "Other_Format_List",
    "Other_Format_WithHint_List",
    "Other_Language_List",
    "OverallBitRate",
    "OverallBitRate_Mode",
    "Recorded_Date",
    "StreamCount",
    "StreamKind",
    "StreamKindID",
    "StreamSize",
    "StreamSize_Proportion",
    "Tagged_Date",
    "TextCount",
    "Text_Codec_List",
    "Text_Format_List",
    "Text_Format_WithHint_List",
    "Text_Language_List",
    "UMID",
    "UniqueID",
    "VideoCount",
    "Video_Codec_List",
    "Video_Language_List",
};

//---------------------------------------------------------------------------
static bool PBCore2_IsExcluded(const string& Name, const char* const* Excluded, size_t Excluded_Size)
{
    if (Name.find("String")!=string::npos)
        return true;
    for (size_t Pos=0; Pos<Excluded_Size; Pos++)
        if (Name==Excluded[Pos])
            return true;
    return false;
}

//---------------------------------------------------------------------------
string PBCore2_MediaType(MediaInfo_Internal &MI)
{
    if (MI.Count_Get(Stream_Video))
        return "Moving Image";
    else if (MI.Count_Get(Stream_Audio))
        return "Sound";
    else if (MI.Count_Get(Stream_Image))
        return "Static Image";
    else if (MI.Count_Get(Stream_Text))
        return "Text";
    else
        return string();
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
Export_PBCore2::Export_PBCore2 ()
{
}

//---------------------------------------------------------------------------
Export_PBCore2::~Export_PBCore2 ()
{
}

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
void PBCore2_Transform(Node *Parent, MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos)
{
string ToReturn;
    //Menu: only if TimeCode
    if (StreamKind==Stream_Menu && MI.Retrieve(Stream_Menu, StreamPos, Menu_Format)!="TimeCode")
        return;

    //essenceTrackType
    string essenceTrackType;
    switch (StreamKind)
    {
        case Stream_Video:
            essenceTrackType="Video";
            break;
        case Stream_Audio:
            essenceTrackType="Audio";
            break;
        case Stream_Image:
            essenceTrackType="Image";
            break;
        case Stream_Text:
            {
            string Format=MI.Retrieve(Stream_Text, StreamPos, Text_Format).To_UTF8();
            if (Format=="EIA-608" || Format=="EIA-708")
                essenceTrackType="CC";
            else
                essenceTrackType="Text";
            }
            break;
        case Stream_Menu:
            if (MI.Retrieve(Stream_Menu, StreamPos, Menu_Format)=="TimeCode")
            {
                essenceTrackType="TimeCode";
                break;
            }
            else
                return; //Not supported
        default:            return; //Not supported
    }

    Node* Node_EssenceTrack=Parent->Add_Child("instantiationEssenceTrack");

    Node_EssenceTrack->Add_Child("essenceTrackType", essenceTrackType);

    //essenceTrackIdentifier
    if (!MI.Retrieve(StreamKind, StreamPos, "ID").empty())
    {
        Node* Child=Node_EssenceTrack->Add_Child("essenceTrackIdentifier", MI.Retrieve(StreamKind, StreamPos, "ID").To_UTF8());
        Child->Add_Attribute("source", std::string("ID"));
        string id_annotation;
        if (!MI.Retrieve(StreamKind, StreamPos, "Default").empty())
            id_annotation+=" default:"+MI.Retrieve(StreamKind, StreamPos, "Default").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Forced").empty())
            id_annotation+=" forced:"+MI.Retrieve(StreamKind, StreamPos, "Forced").To_UTF8();
        id_annotation=id_annotation.erase(0,1);
        if (!id_annotation.empty())
            Child->Add_Attribute("annotation", id_annotation);
    }
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "UniqueID", "essenceTrackIdentifier", "source", std::string("UniqueID"));
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "MenuID", "essenceTrackIdentifier", "source", std::string("MenuID"));
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "StreamKindID", "essenceTrackIdentifier", "source", std::string("StreamKindID (MediaInfo)"));
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "StreamOrder", "essenceTrackIdentifier", "source", std::string("StreamOrder (MediaInfo)"));

    //essenceTrackStandard
    if (StreamKind==Stream_Video)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Standard, "essenceTrackStandard");

    //essenceTrackEncoding
    if (!MI.Retrieve(StreamKind, StreamPos, "Format").empty())
    {
        Node* Child=Node_EssenceTrack->Add_Child("essenceTrackEncoding", MI.Retrieve(StreamKind, StreamPos, "Format").To_UTF8());
        if (!MI.Retrieve(StreamKind, StreamPos, "CodecID").empty())
        {
            Child->Add_Attribute("source", "codecid");
            Child->Add_Attribute("ref", MI.Retrieve(StreamKind, StreamPos, "CodecID").To_UTF8());
        }
        Child->Add_Attribute_IfNotEmpty(MI, StreamKind, StreamPos, "Format_Version", "version");

        string encoding_annotation;
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Profile").empty())
            encoding_annotation+=" profile:"+MI.Retrieve(StreamKind, StreamPos, "Format_Profile").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Endianness").empty())
            encoding_annotation+=" endianness:"+MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Endianness").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Sign").empty())
            encoding_annotation+=" signedness:"+MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Sign").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Packing").empty())
            encoding_annotation+=" packing:"+MI.Retrieve(StreamKind, StreamPos, "Format_Settings_Packing").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Compression").empty())
            encoding_annotation+=" compression:"+MI.Retrieve(StreamKind, StreamPos, "Format_Compression").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Compression_Mode").empty())
            encoding_annotation+=" compression_mode:"+MI.Retrieve(StreamKind, StreamPos, "Compression_Mode").To_UTF8();
        encoding_annotation=encoding_annotation.erase(0,1);
        if (!encoding_annotation.empty())
            Child->Add_Attribute("annotation", encoding_annotation);
    }

    //essenceTrackDataRate
    if (!MI.Retrieve(StreamKind, StreamPos, "BitRate").empty())
    {
        Node* Child=Node_EssenceTrack->Add_Child("essenceTrackDataRate", MI.Retrieve(StreamKind, StreamPos, "BitRate").To_UTF8());
        Child->Add_Attribute("unitsOfMeasure", "bit/second");
        Child->Add_Attribute_IfNotEmpty(MI, StreamKind, StreamPos, "BitRate_Mode", "annotation");
    }

    //essenceTrackFrameRate
    if (StreamKind==Stream_Video && !MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).empty())
    {
        Node* Child=Node_EssenceTrack->Add_Child("essenceTrackFrameRate", MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).To_UTF8());

        string frame_rate_annotation;
        if (!MI.Retrieve(StreamKind, StreamPos, "Video_FrameRate_Mode").empty())
            frame_rate_annotation+=" mode:"+MI.Retrieve(StreamKind, StreamPos, "Video_FrameRate_Mode").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "FrameRate_Num").empty())
            frame_rate_annotation+=" rational_frame_rate:"+MI.Retrieve(StreamKind, StreamPos, "FrameRate_Num").To_UTF8()+"/"+MI.Retrieve(StreamKind, StreamPos, "FrameRate_Den").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "ScanOrder").empty())
            frame_rate_annotation+=" interlacement:"+MI.Retrieve(StreamKind, StreamPos, "ScanOrder").To_UTF8();
        else if (!MI.Retrieve(StreamKind, StreamPos, "ScanType").empty())
            frame_rate_annotation+=" interlacement:"+MI.Retrieve(StreamKind, StreamPos, "ScanType").To_UTF8();
        frame_rate_annotation=frame_rate_annotation.erase(0,1);
        if (!frame_rate_annotation.empty())
            Child->Add_Attribute("annotation", frame_rate_annotation);
    }

    //essenceTrackSamplingRate
    if (StreamKind==Stream_Audio)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_SamplingRate, "essenceTrackSamplingRate", "unitsOfMeasure", std::string("Hz"));

    //essenceTrackBitDepth
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "BitDepth", "essenceTrackBitDepth");

    //essenceTrackFrameSize
    if (!MI.Retrieve(StreamKind, StreamPos, "Width").empty())
    {
        string framesize;
        framesize=MI.Retrieve(StreamKind, StreamPos, "Width").To_UTF8();
        framesize+="x";
        framesize+=MI.Retrieve(StreamKind, StreamPos, "Height").To_UTF8();
        Node_EssenceTrack->Add_Child("essenceTrackFrameSize", framesize);
    }

    //essenceTrackAspectRatio
    if (StreamKind==Stream_Video)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_DisplayAspectRatio, "essenceTrackAspectRatio");

    //essenceTrackTimeStart
    if (StreamKind==Stream_Video)
    {
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Delay_Original_String4).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Delay_Original_String4, "essenceTrackTimeStart", "source", std::string("from encoding"));
        else if (!MI.Retrieve(Stream_Video, StreamPos, Video_Delay_Original_String3).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Delay_Original_String3, "essenceTrackTimeStart", "source", std::string("from encoding"));
        else if (!MI.Retrieve(Stream_Video, StreamPos, Video_Delay_String4).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Delay_String4, "essenceTrackTimeStart", "source", MI.Retrieve(Stream_Video, StreamPos, Video_Delay_Source).To_UTF8());
        else if (!MI.Retrieve(Stream_Video, StreamPos, Video_Delay_String3).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Delay_String3, "essenceTrackTimeStart", "source", MI.Retrieve(Stream_Video, StreamPos, Video_Delay_Source).To_UTF8());
    }
    else if (StreamKind==Stream_Audio)
    {
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_Original_String4).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Delay_Original_String4, "essenceTrackTimeStart", "source", std::string("from encoding"));
        else if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_Original_String3).empty())
            Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Delay_Original_String3, "essenceTrackTimeStart", "source", std::string("from encoding"));
        else if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_String4).empty())
        {
            Node* Child=Node_EssenceTrack->Add_Child("essenceTrackTimeStart", MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_String4).To_UTF8());
            Child->Add_Attribute_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Delay_Source, "source");
        }
        else if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_String3).empty())
        {
            Node* Child=Node_EssenceTrack->Add_Child("essenceTrackTimeStart", MI.Retrieve(Stream_Audio, StreamPos, Audio_Delay_String3).To_UTF8());
            Child->Add_Attribute_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Delay_Source, "source");
        }
    }

    //essenceTrackDuration
    if (!MI.Retrieve(StreamKind, StreamPos, "Duration_String4").empty())
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "Duration_String4", "essenceTrackDuration");
    else
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "Duration_String3", "essenceTrackDuration");

    //essenceTrackLanguage
    if (!MI.Retrieve(StreamKind, StreamPos, "Language").empty())
        Node_EssenceTrack->Add_Child("essenceTrackLanguage", MediaInfoLib::Config.Iso639_2_Get(MI.Retrieve(StreamKind, StreamPos, "Language").To_Ztring()));

    //essenceTrackAnnotation - all fields (except *_String* and a blacklist)
    for (size_t Pos=0; Pos<MI.Count_Get(StreamKind, StreamPos); Pos++)
        if (
            !MI.Retrieve(StreamKind, StreamPos, Pos).empty() &&
            !PBCore2_IsExcluded(MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name).To_UTF8(), PBCore2_EssenceTrack_Excluded, sizeof(PBCore2_EssenceTrack_Excluded)/sizeof(*PBCore2_EssenceTrack_Excluded))
            )
                Node_EssenceTrack->Add_Child("essenceTrackAnnotation", MI.Retrieve(StreamKind, StreamPos, Pos).To_UTF8(),
                    "annotationType", MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name).To_UTF8());
}

//---------------------------------------------------------------------------
Ztring Export_PBCore2::Transform(MediaInfo_Internal &MI, version Version)
{
    string ToReturn;
    bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    bool HideFileName=HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_CompleteName);

    Node Node_Main("pbcoreInstantiationDocument");
    if (Version==Version_2_0)
        Node_Main.Add_Attribute("xsi:schemaLocation", "http://www.pbcore.org/PBCore/PBCoreNamespace.html http://pbcore.org/xsd/pbcore-2.0.xsd");
    else
        Node_Main.Add_Attribute("xsi:schemaLocation", "http://www.pbcore.org/PBCore/PBCoreNamespace.html https://raw.githubusercontent.com/WGBH/PBCore_2.1/master/pbcore-2.1.xsd"); //TODO: better URL
    Node_Main.Add_Attribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
    Node_Main.Add_Attribute("xmlns", "http://www.pbcore.org/PBCore/PBCoreNamespace.html");

    //instantiationIdentifier
    string instantiationIdentifier=MI.Retrieve(Stream_General, 0, General_FileName).To_UTF8();
    if (!MI.Retrieve(Stream_General, 0, General_FileExtension).empty())
       instantiationIdentifier+="."+MI.Retrieve(Stream_General, 0, General_FileExtension).To_UTF8();
    if (HideFileName)
        instantiationIdentifier.clear(); //Mandatory

    Node_Main.Add_Child("instantiationIdentifier", instantiationIdentifier, "source", "File Name");

    // call UniqueID as SegmentUID for Matroska, else UniqueID
    if (MI.Retrieve(Stream_General, 0, General_Format)=="Matroska")
      Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_UniqueID, "instantiationIdentifier", "source", std::string("SegmentUID"));
    else if (MI.Retrieve(Stream_General, 0, General_Format)=="P2 Clip")
      Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_UniqueID, "instantiationIdentifier", "source", std::string("GlobalClipID"));
    else if (MI.Retrieve(Stream_General, 0, General_Format)=="Windows Media")
      Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_UniqueID, "instantiationIdentifier", "source", std::string("WM/UniqueFileIdentifier"));
    else
      Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_UniqueID, "instantiationIdentifier", "source", std::string("UniqueID"));

    // get final cut uuids as instantiation identifiers
    Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, "Media/UUID", "instantiationIdentifier", "source", std::string("com.apple.finalcutstudio.media.uuid"));

    // get broadcast wave umids as instantiation identifiers
    Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, "UMID", "instantiationIdentifier", "source", std::string("UMID"));

    //instantiationDates
    //dateIssued
    if (!MI.Retrieve(Stream_General, 0, General_Recorded_Date).empty())
    {
        string dateIssued=MI.Retrieve(Stream_General, 0, General_Recorded_Date).To_UTF8();
        Text_Replace(dateIssued, "UTC", "");
        Text_Replace(dateIssued, " ", "T");
        if (dateIssued.size()>=13)
            dateIssued+='Z';
        Node_Main.Add_Child("instantiationDate", dateIssued, "dateType", "recorded");
    }

    //dateFileModified
    string dateModified=MI.Retrieve(Stream_General, 0, General_File_Modified_Date).To_UTF8();
    if (!dateModified.empty() && !(HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_File_Modified_Date)))
    {
        Text_Replace(dateModified, " UTC", "Z");
        Text_Replace(dateModified, " ", "T");
        Node_Main.Add_Child("instantiationDate", dateModified, "dateType", "file modification");
    }

    //dateEncoder
    string dateEncoded=MI.Retrieve(Stream_General, 0, General_Encoded_Date).To_UTF8();
    if (!dateEncoded.empty())
    {
        Text_Replace(dateEncoded, " UTC", "Z");
        Text_Replace(dateEncoded, " ", "T");
        Node_Main.Add_Child("instantiationDate", dateEncoded, "dateType", "encoded");
    }

    //dateTagged
    string dateTagged=MI.Retrieve(Stream_General, 0, General_Tagged_Date).To_UTF8();
    if (!dateTagged.empty())
    {
        Text_Replace(dateTagged, " UTC", "Z");
        Text_Replace(dateTagged, " ", "T");
        Node_Main.Add_Child("instantiationDate", dateTagged, "dateType", "tagged");
    }

    //instantiationDimensions
    if (!MI.Retrieve(Stream_Image, 0, "Density_X").empty())
    {
        string dimensions;
        dimensions=MI.Retrieve(Stream_Image, 0, "Density_X").To_UTF8();
        dimensions+="x";
        dimensions+=MI.Retrieve(Stream_Image, 0, "Density_Y").To_UTF8();
        Node* Child=Node_Main.Add_Child("instantiationDimensions", dimensions);
        Child->Add_Attribute_IfNotEmpty(MI, Stream_Image, 0, "Density_Unit", "unitsOfMeasure");
    }

    //instantiationDigital
    string Format;
    if (!MI.Retrieve(Stream_General, 0, General_InternetMediaType).empty())
        Format=string(MI.Retrieve(Stream_General, 0, General_InternetMediaType).To_UTF8());
    else if (MI.Count_Get(Stream_Video))
        Format="video/x-"+Text_LowerCase(MI.Retrieve(Stream_General, 0, "Format").To_UTF8());
    else if (MI.Count_Get(Stream_Image))
        Format="image/x-"+Text_LowerCase(MI.Retrieve(Stream_General, 0, "Format").To_UTF8());
    else if (MI.Count_Get(Stream_Audio))
        Format="audio/x-"+Text_LowerCase(MI.Retrieve(Stream_General, 0, "Format").To_UTF8());
    else
        Format="application/x-"+Text_LowerCase(MI.Retrieve(Stream_General, 0, "Format").To_UTF8());
    Node_Main.Add_Child("instantiationDigital", Format);

    //instantiationStandard
    string formatStandard=MI.Retrieve(Stream_General, 0, General_Format).To_UTF8();
    if (!MI.Retrieve(Stream_General, 0, General_Format_Commercial_IfAny).empty())
        formatStandard+=" ("+MI.Retrieve(Stream_General, 0, General_Format_Commercial_IfAny).To_UTF8()+")";
    Node* Child=Node_Main.Add_Child("instantiationStandard", formatStandard);
    Child->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, General_Format_Profile, "profile");
    Child->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, General_Format_Version, "annotation");

    //instantiationLocation
    if (!MI.Retrieve(Stream_General, 0, "instantiationLocation").empty())
        Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, "instantiationLocation", "instantiationLocation");
    else
        Node_Main.Add_Child("instantiationLocation", HideFileName?string():MI.Retrieve(Stream_General, 0, General_CompleteName).To_UTF8()); //Mandatory

    //instantiationMediaType
    if (!PBCore2_MediaType(MI).empty())
        Node_Main.Add_Child("instantiationMediaType", PBCore2_MediaType(MI));

    //instantiationGenerations
    if (!MI.Retrieve(Stream_General, 0, "instantiationGenerations").empty())
        Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, "instantiationGenerations", "instantiationGenerations");

    //instantiationFileSize
    Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_FileSize, "instantiationFileSize", "unitsOfMeasure", std::string("byte"));

    //instantiationTimeStart
    if (!MI.Retrieve(Stream_General, 0, General_Delay_String4).empty())
        Node_Main.Add_Child("instantiationTimeStart", MI.Retrieve(Stream_General, 0, General_Delay_String4).To_UTF8());
    else if (!MI.Retrieve(Stream_General, 0, General_Delay_String3).empty())
        Node_Main.Add_Child("instantiationTimeStart", MI.Retrieve(Stream_General, 0, General_Delay_String3).To_UTF8());

    //instantiationDuration
    //TODO add annotation if duration/source_duration mismatch
    if (!MI.Retrieve(Stream_General, 0, General_Duration_String4).empty())
        Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_Duration_String4, "instantiationDuration");
    else
        Node_Main.Add_Child_IfNotEmpty(MI, Stream_General, 0, General_Duration_String3, "instantiationDuration");

    //instantiationDataRate
    if (!MI.Retrieve(Stream_General, 0, General_OverallBitRate).empty())
    {
        Node* Child=Node_Main.Add_Child("instantiationDataRate", MI.Retrieve(Stream_General, 0, General_OverallBitRate).To_UTF8(), "unitsOfMeasure", "bit/second");
        Child->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, General_OverallBitRate_Mode, "annotation");
    }

    //instantiationTracks
    Node_Main.Add_Child("instantiationTracks", Ztring::ToZtring(MI.Count_Get(Stream_Video)+
        MI.Count_Get(Stream_Audio)+ MI.Count_Get(Stream_Image)+ MI.Count_Get(Stream_Text)).To_UTF8());

    //instantiationChannelConfiguration
    string channelConfiguration;
    for (size_t StreamKind=Stream_Audio; StreamKind<Stream_Max; StreamKind++)
        for (size_t StreamPos=0; StreamPos<MI.Count_Get((stream_t)StreamKind); StreamPos++)
            if (MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_) == "1")
            {
                channelConfiguration+=", Track " + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).To_UTF8()) + ": " + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_).To_UTF8()) + " channel";
                if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).empty())
                    channelConfiguration+=" (" + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).To_UTF8()) + ")";
            }
            else if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_).empty())
            {
                channelConfiguration+=", Track " + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).To_UTF8()) + ": " + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_).To_UTF8()) + " channels";
                if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).empty())
                    channelConfiguration+=" (" + string(MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).To_UTF8()) + ")";
            }
    channelConfiguration=channelConfiguration.erase(0,2);
    if (!channelConfiguration.empty())
        Node_Main.Add_Child("instantiationChannelConfiguration", channelConfiguration);

    //Streams
    for (size_t StreamKind=Stream_General+1; StreamKind<Stream_Max; StreamKind++)
        for (size_t StreamPos=0; StreamPos<MI.Count_Get((stream_t)StreamKind); StreamPos++)
            PBCore2_Transform(&Node_Main, MI, (stream_t)StreamKind, StreamPos);

    //instantiationRights
    if (!MI.Retrieve(Stream_General, 0, General_Copyright).empty())
    {
        Node* instantiationRights=Node_Main.Add_Child("instantiationRights");
        instantiationRights->Add_Child("rightsSummary", MI.Retrieve(Stream_General, 0, General_Copyright).To_UTF8(), "annotation", "embedded copyright statement");
    }

    //instantiationAnnotations
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_General, 0); Pos++)
        if (
            !MI.Retrieve(Stream_General, 0, Pos).empty() &&
            !PBCore2_IsExcluded(MI.Retrieve(Stream_General, 0, Pos, Info_Name).To_UTF8(), PBCore2_Instantiation_Excluded, sizeof(PBCore2_Instantiation_Excluded)/sizeof(*PBCore2_Instantiation_Excluded)) &&
            MI.Retrieve(Stream_General, 0, Pos, Info_Name).To_UTF8().find("_Format_List")==std::string::npos &&
            MI.Retrieve(Stream_General, 0, Pos, Info_Name).To_UTF8().find("_Format_WithHint_List")==std::string::npos &&
            !(HideEnvironment && Field_IsEnvironment(MI, Stream_General, Pos))
            )
                Node_Main.Add_Child("instantiationAnnotation", MI.Retrieve(Stream_General, 0, Pos).To_UTF8(),
                    "annotationType", MI.Retrieve(Stream_General, 0, Pos, Info_Name).To_UTF8());

    ToReturn+=To_XML(Node_Main, 0, true, true);

    return Export_ToZtring(ToReturn);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
