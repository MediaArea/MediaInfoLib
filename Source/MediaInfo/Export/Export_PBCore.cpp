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
#if defined(MEDIAINFO_PBCORE_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_PBCore.h"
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
string PBCore_MediaType(MediaInfo_Internal &MI)
{
         if (MI.Count_Get(Stream_Video))
        return "Video";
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
Export_PBCore::Export_PBCore ()
{
}

//---------------------------------------------------------------------------
Export_PBCore::~Export_PBCore ()
{
}

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
void PBCore_Transform(Node *Parent, MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos)
{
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

    Node* Node_EssenceTrack=Parent->Add_Child("pbcoreEssenceTrack");

    Node_EssenceTrack->Add_Child("essenceTrackType", essenceTrackType);

    //essenceTrackIdentifier
    if (!MI.Retrieve(StreamKind, StreamPos, "ID").empty())
    {
        Node_EssenceTrack->Add_Child("essenceTrackIdentifier", MI.Retrieve(StreamKind, StreamPos, "ID").To_UTF8());
        Node_EssenceTrack->Add_Child("essenceTrackIdentifierSource", "ID (Mediainfo)");
    }
    else if (!MI.Retrieve(StreamKind, StreamPos, "UniqueID").empty())
    {
        Node_EssenceTrack->Add_Child("essenceTrackIdentifier", MI.Retrieve(StreamKind, StreamPos, "UniqueID").To_UTF8());
        Node_EssenceTrack->Add_Child("essenceTrackIdentifierSource", "UniqueID (Mediainfo)");
    }
    else if (!MI.Retrieve(StreamKind, StreamPos, "StreamKindID").empty())
    {
        Node_EssenceTrack->Add_Child("essenceTrackIdentifier", MI.Retrieve(StreamKind, StreamPos, "StreamKindID").To_UTF8());
        Node_EssenceTrack->Add_Child("essenceTrackIdentifierSource", "StreamKindID (Mediainfo)");
    }

    //essenceTrackStandard
    if (StreamKind==Stream_Video)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Standard, "essenceTrackStandard");

    //essenceTrackEncoding
    if (!MI.Retrieve(StreamKind, StreamPos, "Format").empty())
    {
        string Format=MI.Retrieve(StreamKind, StreamPos, "Format").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "Format_Profile").empty())
            Format+=' '+MI.Retrieve(StreamKind, StreamPos, "Format_Profile").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "CodecID").empty())
            Format+=" ("+MI.Retrieve(StreamKind, StreamPos, "CodecID").To_UTF8()+')';
        Node_EssenceTrack->Add_Child("essenceTrackEncoding", Format);
    }

    //essenceTrackDataRate
    if (!MI.Retrieve(StreamKind, StreamPos, "BitRate").empty())
    {
        string BitRate=MI.Retrieve(StreamKind, StreamPos, "BitRate").To_UTF8();
        if (!MI.Retrieve(StreamKind, StreamPos, "BitRate_Mode").empty())
            BitRate+=' '+MI.Retrieve(StreamKind, StreamPos, "BitRate_Mode").To_UTF8();
        Node_EssenceTrack->Add_Child("essenceTrackDataRate", BitRate);
    }

    //essenceTrackFrameRate
    if (StreamKind==Stream_Video && !MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).empty())
    {
        string FrameRate=MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).To_UTF8();
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Mode).empty())
            FrameRate+=' '+MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Mode).To_UTF8();
        Node_EssenceTrack->Add_Child("essenceTrackFrameRate", FrameRate);
    }

    //essenceTrackSamplingRate
    if (StreamKind==Stream_Audio)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_SamplingRate, "essenceTrackSamplingRate");

    //essenceTrackBitDepth
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "BitDepth", "essenceTrackBitDepth", "version", std::string("PBCoreXSD_Ver_1.2_D1"));

    //essenceTrackFrameSize
    if (StreamKind==Stream_Video && !MI.Retrieve(Stream_Video, StreamPos, Video_Width).empty())
        Node_EssenceTrack->Add_Child("essenceTrackFrameSize", MI.Retrieve(Stream_Video, StreamPos, Video_Width).To_UTF8()+'x'+MI.Retrieve(Stream_Video, StreamPos, Video_Height).To_UTF8());

    //essenceTrackAspectRatio
    if (StreamKind==Stream_Video)
        Node_EssenceTrack->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_DisplayAspectRatio, "essenceTrackAspectRatio");

    //essenceTrackDuration
    Node_EssenceTrack->Add_Child_IfNotEmpty(MI, StreamKind, StreamPos, "Duration", "essenceTrackDuration");

    //essenceTrackLanguage
    if (!MI.Retrieve(StreamKind, StreamPos, "Language").empty())
        Node_EssenceTrack->Add_Child("essenceTrackLanguage", MediaInfoLib::Config.Iso639_2_Get(MI.Retrieve(StreamKind, StreamPos, "Language").To_Ztring()));

    //essenceTrackAnnotation - all fields (except *_String*) separated by |
    bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    string Temp;
    for (size_t Pos=0; Pos<MI.Count_Get(StreamKind, StreamPos); Pos++)
        if (MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name).To_UTF8().find("String")==std::string::npos && !MI.Retrieve(StreamKind, StreamPos, Pos).empty() && !(HideEnvironment && Field_IsEnvironment(MI, StreamKind, Pos)))
            Temp+=MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name).To_UTF8()+": "+MI.Retrieve(StreamKind, StreamPos, Pos).To_UTF8()+'|';
    if (!Temp.empty())
    {
        Temp.resize(Temp.size()-1);
        Node_EssenceTrack->Add_Child("essenceTrackAnnotation", Temp);
    }
}

//---------------------------------------------------------------------------
Ztring Export_PBCore::Transform(MediaInfo_Internal &MI)
{
    bool HideFileName=MediaInfoLib::Config.Inform_HideEnvironment_Get() && Field_IsEnvironment(MI, Stream_General, General_CompleteName);

    Node Node_Main("PBCoreDescriptionDocument");
    Node_Main.Add_Attribute("xsi:schemaLocation", "http://www.pbcore.org/PBCore/PBCoreNamespace.html http://www.pbcore.org/PBCore/PBCoreXSD_Ver_1-2-1.xsd");
    Node_Main.Add_Attribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
    Node_Main.Add_Attribute("xmlns", "http://www.pbcore.org/PBCore/PBCoreNamespace.html");
    Node* Node_Identifier = Node_Main.Add_Child("pbcoreIdentifier");
    Node_Identifier->Add_Child("identifier", "***");
    Node_Identifier->Add_Child("identifierSource", "***");

    Node_Main.Add_Child("pbcoreTitle")->Add_Child("title", "***");

    Node* Node_Description = Node_Main.Add_Child("pbcoreDescription");
    Node_Description->Add_Child("description", "***");
    Node_Description->Add_Child("descriptionType", "***");
    
    Node* Node_Instantiation = Node_Main.Add_Child("pbcoreInstantiation");
    
    //pbcoreFormatID
    Node* Node_FormatID = Node_Instantiation->Add_Child("pbcoreFormatID");
    //formatIdentifier
    Node_FormatID->Add_Child("formatIdentifier", HideFileName?string():MI.Retrieve(Stream_General, 0, General_FileName).To_UTF8());
    //formatIdentifierSource
    Node_FormatID->Add_Child("formatIdentifierSource", "File Name", "version", "PBCoreXSD_Ver_1.2_D1");

    //formatDigital
    //TODO: how to implement formats without Media Type?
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
    Node_Instantiation->Add_Child("formatDigital", Format);

    //formatLocation
    Node_Instantiation->Add_Child("formatLocation", HideFileName?string():MI.Retrieve(Stream_General, 0, General_CompleteName).To_UTF8());

    //dateCreated
    if (!MI.Retrieve(Stream_General, 0, General_Encoded_Date).empty())
    {
        string dateCreated=MI.Retrieve(Stream_General, 0, General_Recorded_Date).To_UTF8();
        Text_Replace(dateCreated, "UTC", "-");
        Text_Replace(dateCreated, " ", "T");
        dateCreated+='Z';
        Node_Instantiation->Add_Child("dateCreated", dateCreated);
    }

    //dateIssued
    if (!MI.Retrieve(Stream_General, 0, General_Recorded_Date).empty())
    {
        string dateIssued=MI.Retrieve(Stream_General, 0, General_Recorded_Date).To_UTF8();
        Text_Replace(dateIssued, "UTC", "-");
        Text_Replace(dateIssued, " ", "T");
        dateIssued+='Z';
        Node_Instantiation->Add_Child("dateIssued", dateIssued);
    }

    //formatMediaType
    Node_Instantiation->Add_Child("formatMediaType", PBCore_MediaType(MI).empty()?string("application/octet-stream"):PBCore_MediaType(MI), "version", "PBCoreXSD_Ver_1.2_D1");

    //formatGenerations
    Node_Instantiation->Add_Child("formatGenerations", "","version", "PBCoreXSD_Ver_1.2_D1");

    //formatFileSize
    Node_Instantiation->Add_Child_IfNotEmpty(MI, Stream_General, 0, General_FileSize, "formatFileSize");

    //formatTimeStart
    if (!MI.Retrieve(Stream_Video, 0, Video_Delay_Original_String3).empty())
        Node_Instantiation->Add_Child("formatTimeStart", MI.Retrieve(Stream_Video, 0, Video_Delay_Original_String3).To_UTF8());
    else if (!MI.Retrieve(Stream_Video, 0, Video_Delay_String3).empty())
        Node_Instantiation->Add_Child("formatTimeStart", MI.Retrieve(Stream_Video, 0, Video_Delay_String3).To_UTF8());

    //formatDuration
    Node_Instantiation->Add_Child_IfNotEmpty(MI, Stream_General, 0, General_Duration_String3, "formatDuration");

    //formatDataRate
    if (!MI.Retrieve(Stream_General, 0, General_OverallBitRate).empty())
    {
        string formatDataRate=MI.Retrieve(Stream_General, 0, General_OverallBitRate).To_UTF8();
        if (!MI.Retrieve(Stream_General, 0, General_OverallBitRate_Mode).empty())
            formatDataRate+=' '+MI.Retrieve(Stream_General, 0, General_OverallBitRate_Mode).To_UTF8();
        Node_Instantiation->Add_Child("formatDataRate", formatDataRate);
    }

    //formatTracks
    Node_Instantiation->Add_Child("formatTracks", Ztring::ToZtring(MI.Count_Get(Stream_Video)+MI.Count_Get(Stream_Audio)+MI.Count_Get(Stream_Image)+MI.Count_Get(Stream_Text)).To_UTF8());

    string ToReturn;

    //Streams
    for (size_t StreamKind=Stream_General+1; StreamKind<Stream_Max; StreamKind++)
        for (size_t StreamPos=0; StreamPos<MI.Count_Get((stream_t)StreamKind); StreamPos++)
            PBCore_Transform(Node_Instantiation, MI, (stream_t)StreamKind, StreamPos);

    ToReturn+=To_XML(Node_Main, 0, true, true);

    size_t Pos=ToReturn.find("<PBCoreDescriptionDocument");
    if(Pos!=string::npos)
        ToReturn.insert(Pos, "<!-- Warning: MediaInfo outputs only pbcoreInstantiation, other mandatory PBCore data is junk -->\n");

    return Export_ToZtring(ToReturn);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
