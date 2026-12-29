/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

// Period
//  AdaptationSet --> One per stream
//   SegmentTemplate (optional)
//    SegmentTimeline
//     S --> duration per segment, count of segments
//   Representation --> file name from SegmentTemplate or BaseURL
//    SegmentBase
//    SegmentList
//  Representation --> file name from BaseURL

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
#if defined(MEDIAINFO_DASHMPD_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_DashMpd.h"
#include "MediaInfo/Multiple/File__ReferenceFilesHelper.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ZenLib/FileName.h"
#if defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/File.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include "ThirdParty/tfsxml/tfsxml_tinyxml2.h"
using namespace ZenLib;
using namespace tinyxml2;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

#if defined(MEDIAINFO_REFERENCES_YES)
//---------------------------------------------------------------------------
static void DashMpd_Transform (string &Value, std::map<string, string> &Attributes)
{
    size_t Pos1=0;
    for (;;)
    {
        Pos1=Value.find('$', Pos1);
        if (Pos1==string::npos)
            break;
        size_t Pos2=Value.find('$', Pos1+1);
        if (Pos2==string::npos)
            break;
        string Name=Value.substr(Pos1+1, Pos2-Pos1-1);
        if (Name.empty())
            Value.erase(Pos1, 1);
        else
        {
            if (Name=="RepresentationID")
                Name="id";
            if (Name=="Bandwidth")
                Name="bandwidth";
            std::map<string, string>::iterator Attribute_It=Attributes.find(Name);
            if (Attribute_It!=Attributes.end())
            {
                Value.erase(Pos1, Pos2-Pos1+1);
                Value.insert(Pos1, Attribute_It->second);
            }
            else
                Pos1+=2+Name.size();
        }
    }
}

//---------------------------------------------------------------------------
static stream_t DashMpd_mimeType_StreamKind (const char* mimeType)
{
    if (!strncmp(mimeType, "video", 5))
        return Stream_Video;
    else if (!strncmp(mimeType, "audio", 5))
        return Stream_Audio;
    else if (!strncmp(mimeType, "application/ttml+xml", 20))
        return Stream_Text;
    else
        return Stream_Other;
}

//---------------------------------------------------------------------------
static string DashMpd_codecid_CodecID (const char* codecid)
{
    string CodecID;

    const string Codecs(codecid);
    size_t DotPos=Codecs.find('.');
    if (DotPos==4 && Codecs.substr(0, DotPos).find("mp4")==0)
        DotPos=Codecs.find('.', 5);
    if (DotPos==string::npos)
    {
        CodecID=Codecs;
    }
    else
    {
        CodecID=Codecs.substr(0, DotPos);
        //TODO per format, rfc 6381 //Sequence->Infos["Format_Profile"]=;
    }
    Text_Replace_All(CodecID, "0x", "");

    return CodecID;
}

//---------------------------------------------------------------------------
// Segment file found from the folder of SourceName: as listed, also with "/" as path separator outside Windows, as the names given to
// File__ReferenceFilesHelper (e.g. "video\1\seg-1.m4f" written by a Windows tool)
static bool DashMpd_Segment_Exists (const Ztring& SourceName, const Ztring& File_Name)
{
    if (File::Exists(FileName::FromFolder_Get(SourceName, File_Name)))
        return true;
    #ifndef __WINDOWS__
        if (File_Name.find(__T('\\'))!=string::npos)
        {
            Ztring Name(File_Name);
            Name.FindAndReplace(__T("\\"), __T("/"), 0, Ztring_Recursive);
            return File::Exists(FileName::FromFolder_Get(SourceName, Name));
        }
    #endif //__WINDOWS__
    return false;
}

//---------------------------------------------------------------------------
static void DashMpd_codecs_Fill (const char* codecs, sequence* Sequence)
{
    Sequence->Infos["CodecID"]=DashMpd_codecid_CodecID(codecs);

    //MPEG-4 Audio, format depends on the audio object type
    if (!strcmp(codecs, "mp4a.40.2") || !strcmp(codecs, "mp4a.40.5") || !strcmp(codecs, "mp4a.40.29"))
        Sequence->Infos["Format"]="AAC";
    else
        Sequence->Infos.erase("Format");
}

//---------------------------------------------------------------------------
struct template_generic
{
    sequence* Sequence;
    Ztring SourceName;
    string BaseURL;
    string initialization;
    string media;
    int64u duration;
    int64u startNumber;
    int64u duration_Max;
    int64u startNumber_Max;
    struct segmenttimeline
    {
        int64u t; //start time
        int64u d; //duration per segment
        int64u r; //repeat count

        segmenttimeline()
        {
            t=1;
            d=1;
            r=0;
        }
    };
    std::vector<segmenttimeline> SegmentTimeLines;
    std::map<string, string> Attributes_ForMedia;

    template_generic(const string &BaseURL=string(), const Ztring &SourceName=Ztring())
    {
        Sequence=new sequence;
        template_generic::BaseURL=BaseURL;
        template_generic::SourceName=SourceName;
        duration=1;
        startNumber=1;
        duration_Max=0;
        startNumber_Max=0;
    }

    template_generic(const template_generic &ToCopy)
    {
        if (this == &ToCopy)
            return;
        Sequence=new sequence;
        *Sequence=*ToCopy.Sequence;
        template_generic::BaseURL=ToCopy.BaseURL;
        template_generic::SourceName=ToCopy.SourceName;
        initialization=ToCopy.initialization;
        media=ToCopy.media;
        duration=ToCopy.duration;
        startNumber=ToCopy.startNumber;
        duration_Max=ToCopy.duration_Max;
        startNumber_Max=ToCopy.startNumber_Max;
        SegmentTimeLines=ToCopy.SegmentTimeLines;
    }

    ~template_generic()
    {
        delete Sequence;
    }

    void AdaptationSet_Attributes_Parse     (XMLElement* Item);
    void SegmentTemplate_Attributes_Parse   (XMLElement* Item);
    void SegmentTimeline_Attributes_Parse   (XMLElement* Item);
    void Representation_Attributes_Parse    (XMLElement* Item);

    void Decode (int64u& Names_Remaining_Total);
private:
    template_generic &operator =(const template_generic &);
};

void template_generic::AdaptationSet_Attributes_Parse (XMLElement* Item)
{
    //Attributes - mineType
    const char* Attribute=Item->Attribute("mimeType");
    if (Attribute)
        Sequence->StreamKind=DashMpd_mimeType_StreamKind(Attribute);

    //Attributes - codecs
    Attribute=Item->Attribute("codecs");
    if (Attribute)
        DashMpd_codecs_Fill(Attribute, Sequence);

    //Attributes - lang
    Attribute=Item->Attribute("lang");
    if (Attribute)
        Sequence->Infos["Language"]=Variant(Attribute);
}

void template_generic::SegmentTemplate_Attributes_Parse (XMLElement* Item)
{
    //Attributes - initialization
    const char* Attribute=Item->Attribute("initialization");
    if (Attribute)
    {
        initialization=File__Analyze::Text_FromUTF8(Attribute);
    }

    //Attributes - media
    Attribute=Item->Attribute("media");
    if (Attribute)
    {
        media=File__Analyze::Text_FromUTF8(Attribute);
    }

    //Attributes - duration
    Attribute=Item->Attribute("duration");
    if (Attribute)
    {
        duration=Variant(Attribute).To_int64u();
    }

    //Attributes - startNumber
    Attribute=Item->Attribute("startNumber");
    if (Attribute)
    {
        startNumber=Variant(Attribute).To_int64u();
    }
}

void template_generic::SegmentTimeline_Attributes_Parse (XMLElement* Item)
{
    segmenttimeline SegmentTimeLine;

    //Attributes - t (start time)
    const char* Attribute=Item->Attribute("t");
    if (Attribute)
    {
        SegmentTimeLine.t=Variant(Attribute).To_int64u();
    }
    else
        SegmentTimeLine.t=(int64u)-1; //Continuation of the previous segment

    //Attributes - d (duration per segment)
    Attribute=Item->Attribute("d");
    if (Attribute)
    {
        SegmentTimeLine.d=Variant(Attribute).To_int64u();
    }
    else
        SegmentTimeLine.d=duration;

    //Attributes - r (repeat count)
    Attribute=Item->Attribute("r");
    if (Attribute)
    {
        if (*Attribute=='-')
            SegmentTimeLine.r=(int64u)-1; //Negative value: repeated until the next S element, resolved by Decode()
        else
            SegmentTimeLine.r=Variant(Attribute).To_int64u();
    }

    SegmentTimeLines.push_back(SegmentTimeLine);
    if (SegmentTimeLine.r!=(int64u)-1)
    {
        duration_Max+=SegmentTimeLine.d*(SegmentTimeLine.r+1);
        startNumber_Max+=SegmentTimeLine.r+1;
    }
}

void template_generic::Representation_Attributes_Parse (XMLElement* Item)
{
    //Attributes - id
    const char* Attribute=Item->Attribute("id");
    if (Attribute)
    {
        const string ID(Attribute);
        if (!ID.empty() && ID.find_first_not_of("0123456789")==string::npos)
            Sequence->StreamID=Variant(ID).To_int64u();
    }

    //Attributes - bandwidth
    Attribute=Item->Attribute("bandwidth");
    if (Attribute)
    {
        Sequence->Infos["BitRate"]=Variant(Attribute);
    }

    //Attributes - frame size
    Attribute=Item->Attribute("width");
    if (Attribute)
    {
        Sequence->Infos["Width"]=Variant(Attribute);
    }
    Attribute=Item->Attribute("height");
    if (Attribute)
    {
        Sequence->Infos["Height"]=Variant(Attribute);
    }

    //Attributes - mineType
    Attribute=Item->Attribute("mimeType");
    if (Attribute)
        Sequence->StreamKind=DashMpd_mimeType_StreamKind(Attribute);

    //Attributes - codecs
    Attribute=Item->Attribute("codecs");
    if (Attribute)
        DashMpd_codecs_Fill(Attribute, Sequence);

    //Attributes - lang
    Attribute=Item->Attribute("lang");
    if (Attribute)
        Sequence->Infos["Language"]=Variant(Attribute);

    //Attributes - Saving all attributes
    for (const XMLAttribute* Attribute_Item=Item->FirstAttribute(); Attribute_Item; Attribute_Item=Attribute_Item->Next())
    {
        Attributes_ForMedia[File__Analyze::Text_FromUTF8(Attribute_Item->Name())]=File__Analyze::Text_FromUTF8(Attribute_Item->Value());
    }
}

//---------------------------------------------------------------------------
void template_generic::Decode(int64u& Names_Remaining_Total)
{
    //initialization - URL decoding, template adaptation and add it
    if (!initialization.empty())
    {
        DashMpd_Transform(initialization, Attributes_ForMedia);
        Sequence->AddFileName(BaseURL+initialization);
    }

    //media - URL decoding, template adaptation and add it
    if (!media.empty())
    {
        DashMpd_Transform(media, Attributes_ForMedia);
        size_t Index_Pos=media.find("$Index");
        size_t Index_StringSize=5;
        if (Index_Pos==string::npos)
        {
            Index_Pos=media.find("$Number");
            Index_StringSize++;
        }
        int8u Index_Size=1;
        size_t Index_Length=1+Index_StringSize+1;
        if (Index_Pos!=string::npos)
        {
            size_t Index_Pos_End=media.find('$', Index_Pos+1+Index_StringSize);
            if (Index_Pos_End!=string::npos && Index_Pos+1+Index_StringSize+2<Index_Pos_End && media[Index_Pos+1+Index_StringSize]=='%' && media[Index_Pos+1+Index_StringSize+1]=='0')
            {
                Index_Size=Variant(media.substr(Index_Pos+1+Index_StringSize+2, Index_Pos_End-(Index_Pos+1+Index_StringSize+2))).To_int8u();
                Index_Length=Index_Pos_End-Index_Pos+1;
            }
            else if (Index_Pos_End==string::npos || Index_Pos+1+Index_StringSize!=Index_Pos_End)
                Index_Pos=string::npos;
        }
        size_t Time_Pos=media.find("$Time$");
        if (Index_Pos!=string::npos || Time_Pos!=string::npos)
        {
            string Media_Name(media);
            if (Index_Pos!=string::npos)
            {
                Media_Name.erase(Index_Pos, Index_Length);
                if (Time_Pos!=string::npos && Time_Pos>Index_Pos)
                    Time_Pos-=Index_Length;
            }
            if (Time_Pos!=string::npos)
            {
                Media_Name.erase(Time_Pos, 6);
                if (Index_Pos!=string::npos && Index_Pos>Time_Pos)
                    Index_Pos-=6;
            }
            if (SegmentTimeLines.empty())
            {
                int64u Index_Pos_Temp=startNumber;
                for (;;)
                {
                    string Media_Name_Temp(Media_Name);
                    string Index=To_Text(Index_Pos_Temp);
                    if (Index.size()<Index_Size)
                        Index.insert(0, Index_Size-Index.size(), '0');
                    if (Index_Pos!=(size_t)-1)
                        Media_Name_Temp.insert(Index_Pos, Index);
                    else
                        Media_Name_Temp.insert(Time_Pos, Index);

                    string File_Name=BaseURL+Media_Name_Temp;
                    if (!RelatedFiles_CanBeSearched(SourceName) || !DashMpd_Segment_Exists(SourceName, Variant::To_Ztring(File_Name)))
                        break;
                    Sequence->AddFileName(File_Name);
                    Index_Pos_Temp++;
                }
            }
            else
            {
                int64u SegmentTimeLines_duration=0;
                int64u SegmentTimeLines_startNumber=startNumber;
                int64u Names_Remaining=Names_Remaining_Total?Names_Remaining_Total:1; //At least the first segment, else the stream is not listed
                for (size_t SegmentTimeLines_Pos=0; SegmentTimeLines_Pos<SegmentTimeLines.size() && Names_Remaining; SegmentTimeLines_Pos++)
                {
                    const segmenttimeline& SegmentTimeLine=SegmentTimeLines[SegmentTimeLines_Pos];
                    if (SegmentTimeLine.t!=(int64u)-1)
                        SegmentTimeLines_duration=SegmentTimeLine.t;
                    int64u r=SegmentTimeLine.r;
                    if (r==(int64u)-1)
                    {
                        //Repeated until the start time of the next S element, else the end of the period is not known (only 1 segment)
                        r=0;
                        if (SegmentTimeLines_Pos+1<SegmentTimeLines.size())
                        {
                            int64u t_Next=SegmentTimeLines[SegmentTimeLines_Pos+1].t;
                            if (t_Next!=(int64u)-1 && SegmentTimeLine.d && t_Next>SegmentTimeLines_duration)
                            {
                                r=(t_Next-SegmentTimeLines_duration+SegmentTimeLine.d-1)/SegmentTimeLine.d;
                                if (r)
                                    r--;
                            }
                        }
                    }
                    if (r>=Names_Remaining)
                        r=Names_Remaining-1;
                    Names_Remaining-=r+1;
                    for (int64u Pos=0; Pos<=r; Pos++)
                    {
                        string Media_Name_Temp(Media_Name);
                        size_t Time_Pos_Temp=Time_Pos;
                        if (Index_Pos!=string::npos)
                        {
                            string Index=To_Text(SegmentTimeLines_startNumber);
                            if (Index.size()<Index_Size)
                                Index.insert(0, Index_Size-Index.size(), '0');
                            Media_Name_Temp.insert(Index_Pos, Index);
                            if (Time_Pos!=string::npos && Time_Pos>Index_Pos)
                                Time_Pos_Temp+=Index.size();
                        }
                        if (Time_Pos_Temp!=string::npos)
                        {
                            string Time=To_Text(SegmentTimeLines_duration);
                            Media_Name_Temp.insert(Time_Pos_Temp, Time);
                        }

                        Sequence->AddFileName(BaseURL+Media_Name_Temp);
                        SegmentTimeLines_duration+=SegmentTimeLines[SegmentTimeLines_Pos].d;
                        SegmentTimeLines_startNumber++;
                    }
                }
                if (Names_Remaining_Total)
                    Names_Remaining_Total=Names_Remaining;
            }
        }
        else
            Sequence->AddFileName(BaseURL+media);
    }
}
#endif //MEDIAINFO_REFERENCES_YES

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_DashMpd::File_DashMpd()
:File__Analyze()
{
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_DashMpd;
        StreamIDs_Width[0]=16;
    #endif //MEDIAINFO_EVENTS
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_DashMpd::FileHeader_Begin()
{
    XMLDocument document;
    if (!FileHeader_Begin_XML(document))
       return false;

    {
        XMLElement* Root=document.FirstChildElement("MPD");
        if (Root)
        {
            const char* Attribute=Root->Attribute("xmlns");
            if (Attribute==NULL
             || (strcmp(Attribute, "urn:mpeg:DASH:schema:MPD:2011")
              && strcmp(Attribute, "urn:mpeg:dash:schema:mpd:2011") //Some muxers use lower case version
              && strcmp(Attribute, "urn:3GPP:ns:PSS:AdaptiveHTTPStreamingMPD:2009")))
            {
                Reject("DashMpd");
                return false;
            }

            Accept("DashMpd");
            Fill(Stream_General, 0, General_Format, "DASH MPD");
            Config->File_ID_OnlyRoot_Set(false);

            ReferenceFiles_Accept(this, Config);

            #if defined(MEDIAINFO_REFERENCES_YES)
            ReferenceFiles->NamesAreUris=true;
            //Parsing main elements
            string BaseURL;
            int64u Names_Remaining=0x10000; //Segment names from the segment timelines of the whole file, limit against malformed repeat counts

            for (XMLElement* Root_Item=Root->FirstChildElement(); Root_Item; Root_Item=Root_Item->NextSiblingElement())
            {
                //Common information
                if (string(Root_Item->Value())=="BaseURL")
                {
                    if (BaseURL.empty()) //Using the first one
                        BaseURL=File__Analyze::Text_FromUTF8(Root_Item->GetText());
                }

                //Period
                if (string(Root_Item->Value())=="Period")
                {
                    for (XMLElement* Period_Item=Root_Item->FirstChildElement(); Period_Item; Period_Item=Period_Item->NextSiblingElement())
                    {
                        //AdaptationSet (=a stream)
                        if (string(Period_Item->Value())=="AdaptationSet")
                        {
                            template_generic Template_Generic(BaseURL, File_Name);

                            Template_Generic.AdaptationSet_Attributes_Parse(Period_Item);

                            //Sub
                            for (XMLElement* AdaptationSet_Item=Period_Item->FirstChildElement(); AdaptationSet_Item; AdaptationSet_Item=AdaptationSet_Item->NextSiblingElement())
                            {
                                //SegmentTemplate
                                if (string(AdaptationSet_Item->Value())=="SegmentTemplate")
                                {
                                    Template_Generic.SegmentTemplate_Attributes_Parse(AdaptationSet_Item);

                                    //Sub
                                    for (XMLElement* SegmentTemplate_Item=AdaptationSet_Item->FirstChildElement(); SegmentTemplate_Item; SegmentTemplate_Item=SegmentTemplate_Item->NextSiblingElement())
                                    {
                                        //SegmentTimeline
                                        if (string(SegmentTemplate_Item->Value())=="SegmentTimeline")
                                        {
                                            //Sub
                                            for (XMLElement* SegmentTimeline_Item=SegmentTemplate_Item->FirstChildElement(); SegmentTimeline_Item; SegmentTimeline_Item=SegmentTimeline_Item->NextSiblingElement())
                                            {
                                                //SegmentTimeline
                                                if (string(SegmentTimeline_Item->Value())=="S")
                                                {
                                                    Template_Generic.SegmentTimeline_Attributes_Parse(SegmentTimeline_Item);
                                                }
                                            }
                                        }
                                    }
                                }

                                //Representation
                                if (string(AdaptationSet_Item->Value())=="Representation")
                                {
                                    template_generic Template_Generic_PerRepresentation(Template_Generic);

                                    Template_Generic_PerRepresentation.Representation_Attributes_Parse(AdaptationSet_Item);

                                    //Sub
                                    for (XMLElement* Representation_Item=AdaptationSet_Item->FirstChildElement(); Representation_Item; Representation_Item=Representation_Item->NextSiblingElement())
                                    {
                                        //BaseURL
                                        if (string(Representation_Item->Value())=="BaseURL")
                                        {
                                            Template_Generic_PerRepresentation.Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Representation_Item->GetText()));
                                        }

                                        //SegmentTemplate
                                        if (string(Representation_Item->Value())=="SegmentTemplate")
                                        {
                                            Template_Generic_PerRepresentation.SegmentTemplate_Attributes_Parse(Representation_Item);
                                        }

                                        //SegmentBase
                                        if (string(Representation_Item->Value())=="SegmentBase")
                                        {
                                            //Sub
                                            for (XMLElement* SegmentBase_Item=Representation_Item->FirstChildElement(); SegmentBase_Item; SegmentBase_Item=SegmentBase_Item->NextSiblingElement())
                                            {
                                                //Initialization
                                                if (string(SegmentBase_Item->Value())=="Initialization")
                                                {
                                                    Attribute=SegmentBase_Item->Attribute("sourceURL");
                                                    if (Attribute)
                                                        Template_Generic_PerRepresentation.Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Attribute));
                                                }
                                            }
                                        }

                                        //SegmentList
                                        if (string(Representation_Item->Value())=="SegmentList")
                                        {
                                            //Sub
                                            for (XMLElement* SegmentBase_Item=Representation_Item->FirstChildElement(); SegmentBase_Item; SegmentBase_Item=SegmentBase_Item->NextSiblingElement())
                                            {
                                                //Initialization
                                                if (string(SegmentBase_Item->Value())=="Initialization")
                                                {
                                                    Attribute=SegmentBase_Item->Attribute("sourceURL");
                                                    if (Attribute)
                                                        Template_Generic_PerRepresentation.Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Attribute));
                                                }

                                                //SegmentURL
                                                if (string(SegmentBase_Item->Value())=="SegmentURL")
                                                {
                                                    bool IsSupported=true;
                                                    Attribute=SegmentBase_Item->Attribute("mediaRange");
                                                    if (Attribute)
                                                    {
                                                        size_t Length=strlen(Attribute);
                                                        if (Length<2
                                                         || Attribute[0]!='0'
                                                         || Attribute[1]!='-')
                                                            IsSupported=false; //Currently, we do not support ranges
                                                    }

                                                    Attribute=SegmentBase_Item->Attribute("media");
                                                    if (Attribute && IsSupported)
                                                        Template_Generic_PerRepresentation.Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Attribute));
                                                }
                                            }
                                        }
                                    }

                                    Template_Generic_PerRepresentation.Decode(Names_Remaining);
                                    ReferenceFiles->AddSequence(Template_Generic_PerRepresentation.Sequence);
                                    Template_Generic_PerRepresentation.Sequence=NULL; //Ownership transfered
                                }
                            }
                        }

                        //Representation (=a stream)
                        if (string(Period_Item->Value())=="Representation")
                        {
                            sequence* Sequence=new sequence;
                            bool HasSegmentInfo=false;

                            //Attributes - mineType
                            Attribute=Period_Item->Attribute("mimeType");
                            if (Attribute)
                                Sequence->StreamKind=DashMpd_mimeType_StreamKind(Attribute);

                            //Attributes - codecs
                            Attribute=Period_Item->Attribute("codecs");
                            if (Attribute)
                                DashMpd_codecs_Fill(Attribute, Sequence);

                            //Attributes - lang
                            Attribute=Period_Item->Attribute("lang");
                            if (Attribute)
                                Sequence->Infos["Language"]=Variant(Attribute);

                            //Sub
                            for (XMLElement* AdaptationSet_Item=Period_Item->FirstChildElement(); AdaptationSet_Item; AdaptationSet_Item=AdaptationSet_Item->NextSiblingElement())
                            {
                                //SegmentInfo
                                if (string(AdaptationSet_Item->Value())=="SegmentInfo")
                                {
                                    HasSegmentInfo=true;
                                    //Sub
                                    for (XMLElement* SegmentInfo_Item=AdaptationSet_Item->FirstChildElement(); SegmentInfo_Item; SegmentInfo_Item=SegmentInfo_Item->NextSiblingElement())
                                    {
                                        //InitialisationSegmentURL
                                        if (string(SegmentInfo_Item->Value())=="InitialisationSegmentURL")
                                        {
                                            Attribute=SegmentInfo_Item->Attribute("sourceURL");
                                            if (Attribute)
                                                Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Attribute));
                                        }

                                        //Url
                                        if (string(SegmentInfo_Item->Value())=="Url")
                                        {
                                            Attribute=SegmentInfo_Item->Attribute("sourceURL");
                                            if (Attribute)
                                                Sequence->AddFileName(BaseURL+File__Analyze::Text_FromUTF8(Attribute));
                                        }
                                    }
                                }
                            }
                            if (HasSegmentInfo)
                                ReferenceFiles->AddSequence(Sequence);
                            else
                                delete Sequence;
                        }
                    }
                }
            }
            #endif //MEDIAINFO_REFERENCES_YES
        }
        else
        {
            Reject("DashMpd");
            return false;
        }
    }

    Element_Offset=File_Size;

    //All should be OK...
    return true;
}

} //NameSpace

#endif //MEDIAINFO_DASHMPD_YES

