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
#if defined(MEDIAINFO_HLS_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Hls.h"
#include "MediaInfo/MediaInfo.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "MediaInfo/Multiple/File__ReferenceFilesHelper.h"
#if defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/File.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/FileName.h"
#include <map>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Utils
//***************************************************************************

#if defined(MEDIAINFO_REFERENCES_YES)
//---------------------------------------------------------------------------
//Attribute list (RFC 8216 section 4.2), a quoted string may contain commas
static std::map<string, string> Hls_Attributes(const string &List)
{
    std::map<string, string> Attributes;
    size_t Pos=0;
    while (Pos<List.size())
    {
        size_t Name_End=List.find_first_of("=,", Pos);
        if (Name_End==string::npos)
            break;
        string Name=List.substr(Pos, Name_End-Pos);
        Name=Text_Trim(Name);
        Pos=Name_End+1;
        if (List[Name_End]==',')
            continue; //No value
        while (Pos<List.size() && List[Pos]==' ')
            Pos++;
        string Value;
        size_t Value_End;
        if (Pos<List.size() && List[Pos]=='"')
        {
            size_t Quote_End=List.find('"', Pos+1);
            if (Quote_End==string::npos)
                Quote_End=List.size();
            Value=List.substr(Pos+1, Quote_End-Pos-1);
            Value_End=List.find(',', Quote_End);
        }
        else
        {
            Value_End=List.find(',', Pos);
            Value=List.substr(Pos, Value_End==string::npos?string::npos:(Value_End-Pos));
            Value=Text_Trim(Value);
        }
        if (!Name.empty())
            Attributes[Name]=Value;
        if (Value_End==string::npos)
            break;
        Pos=Value_End+1;
    }
    return Attributes;
}

//---------------------------------------------------------------------------
static void Hls_Info(std::map<std::string, Variant> &Infos, const char* Name, const Variant &Value)
{
    if (!Value.empty() && Infos.find(Name)==Infos.end())
        Infos[Name]=Value;
}

//---------------------------------------------------------------------------
static std::string Hls_YesNo(const std::string &Value)
{
    if (Value=="YES")
        return "Yes";
    if (Value=="NO")
        return "No";
    return std::string();
}
#endif //MEDIAINFO_REFERENCES_YES

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Hls::File_Hls()
:File__Analyze(), File__HasReferences()
{
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Hls;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        Demux_EventWasSent_Accept_Specific=true;
    #endif //MEDIAINFO_DEMUX
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Hls::Streams_Finish()
{
    ReferenceFiles_Finish();

    //Duration of all the segments instead of the one of the first segment
    if (Segments_Duration)
        for (size_t StreamKind=Stream_General+1; StreamKind<Stream_Max; StreamKind++)
            for (size_t StreamPos=0; StreamPos<Count_Get((stream_t)StreamKind); StreamPos++)
            {
                const auto Duration=Fill_Parameter((stream_t)StreamKind, Generic_Duration);
                const auto Duration_First=Retrieve_Value((stream_t)StreamKind, StreamPos, Duration).To_float64();
                if (!Duration_First || Duration_First>=Segments_Duration)
                    continue;
                Fill((stream_t)StreamKind, StreamPos, Duration, Segments_Duration, 0, true);
                Clear((stream_t)StreamKind, StreamPos, Fill_Parameter((stream_t)StreamKind, Generic_FrameCount));
                Clear((stream_t)StreamKind, StreamPos, Fill_Parameter((stream_t)StreamKind, Generic_StreamSize));
                if (StreamKind==Stream_Audio)
                    Clear(Stream_Audio, StreamPos, Audio_SamplingCount);
            }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Hls::FileHeader_Begin()
{
    //Element_Size
    if (File_Size>1024*1024 || File_Size<10)
    {
        Reject("HLS");
        return false; //HLS files are not big
    }

    if (Buffer_Size<File_Size)
        return false; //Wait for complete file

    const string Document=Text_FromUTF8((const char*)Buffer, Buffer_Size);
    size_t LinesSeparator_Pos=Document.find_first_of("\r\n");
    if (LinesSeparator_Pos>File_Size-1)
    {
        Reject("HLS");
        return false;
    }
    string LinesSeparator;
    if (Document[LinesSeparator_Pos]=='\r' && LinesSeparator_Pos+1<Document.size() && Document[LinesSeparator_Pos+1]=='\n')
        LinesSeparator="\r\n";
    else if (Document[LinesSeparator_Pos]=='\r')
        LinesSeparator="\r";
    else if (Document[LinesSeparator_Pos]=='\n')
        LinesSeparator="\n";
    else
    {
        Reject("HLS");
        return false;
    }
    const text_list Lines=Text_Split_Quotes(Document, LinesSeparator.c_str());

    if (Lines.empty() || Lines[0]!="#EXTM3U")
    {
        Reject("HLS");
        return false;
    }

    Accept("HLS");
    Fill(Stream_General, 0, General_Format, "HLS");

    ReferenceFiles_Accept(this, Config);

    #if defined(MEDIAINFO_REFERENCES_YES)
    ReferenceFiles->NamesAreUris=true;
    if (!IsSub)
        ReferenceFiles->ContainerHasNoId=true;

    sequence* Sequence=new sequence;

    bool IsGroup=false;
    bool Durations_AreKnown=true;
    float64 Duration=0; //Next segment
    float64 Durations=0;
    string PreviousFile;
    std::map<string, sequence*> Variants; //A variant may be listed several times (e.g. once per group of audio renditions), it is parsed once
    std::vector<std::map<string, string> > Renditions; //Added after the variants
    for (size_t Line=0; Line<Lines.size(); Line++)
    {
        if (!Lines[Line].empty())
        {
            if (Lines[Line].find("#EXT-X-KEY:")==0)
            {
                const text_table List=Text_Table(Lines[Line].substr(11), ",", '=');
                for (size_t Pos=0; Pos<List.size(); ++Pos)
                {
                    if (Text_Table_Get(List, Pos, 0)=="METHOD")
                    {
                        if (Text_Table_Get(List, Pos, 1).find("AES-128")==0)
                        {
                            Fill(Stream_General, 0, General_Encryption_Format, "AES");
                            Fill(Stream_General, 0, General_Encryption_Length, "128");
                            Fill(Stream_General, 0, General_Encryption_Method, "Segment");
                            Fill(Stream_General, 0, General_Encryption_Mode, "CBC");
                            Fill(Stream_General, 0, General_Encryption_Padding, "PKCS7");
                            Fill(Stream_General, 0, General_Encryption_InitializationVector, "Sequence number");

                            #if MEDIAINFO_AES
                            //Trying to get the key from FileName.FileExt.key
                            if (Config->Encryption_Key_Get().empty() && RelatedFiles_CanBeSearched(File_Name))
                            {
                                File KeyFile;
                                if (KeyFile.Open(FileName::FromFolder_Get(File_Name, FileName::FullName_Get(File_Name)+__T(".key"))))
                                {
                                    if (KeyFile.Size_Get()==16)
                                    {
                                        int8u Key[16];
                                        if (KeyFile.Read(Key, 16)==16)
                                            Config->Encryption_Key_Set(Key, 16);
                                    }
                                    else
                                        Fill(Stream_General, 0, "Encryption_Key_Problem", KeyFile.Size_Get());
                                }
                            }
                            #endif
                        }
                        Fill(Stream_General, 0, General_Encryption, Text_Table_Get(List, Pos, 1));
                    }
                }
            }
            else if (Lines[Line].find("#EXT-X-STREAM-INF:")==0)
            {
                IsGroup=true;
            }
            else if (Lines[Line].find("#EXT-X-MEDIA:")==0)
            {
                Renditions.push_back(Hls_Attributes(Lines[Line].substr(13)));
            }
            else if (Lines[Line].find("#EXTINF:")==0)
            {
                Duration=Variant(Lines[Line].substr(8, Lines[Line].find(',')-8)).To_float64();
            }
            else if (Lines[Line][0]=='#')
                ;
            else
            {
                if (IsGroup)
                {
                    IsGroup=false;
                    sequence* &Variant=Variants[Lines[Line]];
                    if (!Variant)
                    {
                        Variant=Sequence;
                        Sequence->AddFileName(Lines[Line]);
                        Sequence->StreamID=ReferenceFiles->Sequences_Size()+1;
                        ReferenceFiles->AddSequence(Sequence);
                        Sequence=new sequence();
                        #if MEDIAINFO_EVENTS
                            ParserIDs[0]=MediaInfo_Parser_HlsIndex;
                            StreamIDs_Width[0]=sizeof(size_t);
                        #endif //MEDIAINFO_EVENTS
                    }
                }
                else
                {
                    if (Duration>0)
                        Durations+=Duration;
                    else
                        Durations_AreKnown=false; //e.g. -1 in a list of channels
                    Duration=0;
                    if (Lines[Line]!=PreviousFile)
                    {
                        PreviousFile=Lines[Line];
                        Sequence->AddFileName(Lines[Line]);
                    }
                }
            }
        }
    }

    if (!Sequence->FileNames.empty())
    {
        const Ztring &FirstFile=Sequence->FileNames[0];
        if (Durations_AreKnown && Sequence->FileNames.size()>1 && FirstFile.find(__T("file:")) && (FirstFile.find(__T("://"))!=string::npos || File_Name.find(__T("://"))!=string::npos))
            Segments_Duration=Durations*1000; //Only the first file of a list of URLs is read
        ReferenceFiles->AddSequence(Sequence);
        Fill(Stream_General, 0, General_Format_Profile, "Media");
    }
    else
    {
        delete Sequence;
        Fill(Stream_General, 0, General_Format_Profile, "Master");

        //Renditions with their own playlist
        for (size_t Pos=0; Pos<Renditions.size(); Pos++)
        {
            std::map<string, string> &Rendition=Renditions[Pos];
            const string &URI=Rendition["URI"];
            if (URI.empty())
                continue; //In the variant streams
            sequence* &Rendition_Sequence=Variants[URI];
            if (!Rendition_Sequence)
            {
                Rendition_Sequence=new sequence;
                Rendition_Sequence->AddFileName(URI);
                Rendition_Sequence->PathOnly=true; //The playlists of the renditions and of the variants often have the same name in their folders
                Rendition_Sequence->StreamID=ReferenceFiles->Sequences_Size()+1;
                ReferenceFiles->AddSequence(Rendition_Sequence);
                #if MEDIAINFO_EVENTS
                    ParserIDs[0]=MediaInfo_Parser_HlsIndex;
                    StreamIDs_Width[0]=sizeof(size_t);
                #endif //MEDIAINFO_EVENTS
            }

            //Metadata from the first rendition with this playlist, also if it is a variant, for the streams of the type of the rendition
            if (!Rendition_Sequence->Infos.empty())
                continue;
            const string Type=Rendition["TYPE"];
            if (Type=="AUDIO")
                Rendition_Sequence->Infos_StreamKind=Stream_Audio;
            else if (Type=="VIDEO")
                Rendition_Sequence->Infos_StreamKind=Stream_Video;
            else if (Type=="SUBTITLES")
                Rendition_Sequence->Infos_StreamKind=Stream_Text;
            else
                continue;
            Hls_Info(Rendition_Sequence->Infos, "Language", Rendition["LANGUAGE"]);
            Hls_Info(Rendition_Sequence->Infos, "Title", Rendition["NAME"]);
            Hls_Info(Rendition_Sequence->Infos, "Default", Hls_YesNo(Rendition["DEFAULT"]));
            Hls_Info(Rendition_Sequence->Infos, "Forced", Hls_YesNo(Rendition["FORCED"]));
        }
    }
    #endif //MEDIAINFO_REFERENCES_YES

    Element_Offset=File_Size;

    //All should be OK...
    Config->File_TestContinuousFileNames_Set(false);
    Config->File_TestDirectory_Set(false);
    return true;
}

} //NameSpace

#endif //MEDIAINFO_HLS_YES

