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
#if defined(MEDIAINFO_VORBISCOM_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Tag/File_VorbisCom.h"
#include "ThirdParty/base64/base64.h"
#include <algorithm>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
extern std::string Id3v2_PictureType(int8u Type);
extern std::string ExtensibleWave_ChannelMask (int32u ChannelMask); //In Multiple/File_Riff_Elements.cpp
extern std::string ExtensibleWave_ChannelMask2 (int32u ChannelMask); //In Multiple/File_Riff_Elements.cpp
extern std::string ExtensibleWave_ChannelMask_ChannelLayout(int32u ChannelMask); //In Multiple/File_Riff_Elements.cpp

//---------------------------------------------------------------------------
const char* VorbisCom_ToIgnore[]=
{
    "BUYCDURL",
    "MUSICBRAINZ_ALBUMID",
    "MUSICBRAINZ_ALBUMARTISTID",
    "MUSICBRAINZ_ARTISTID",
    "MUSICBRAINZ_TRACKID",
    "MUSICBRAINZ_DISCID",
    "NULL",
    "REPLAYGAIN_REFERENCE_LOUDNESS",
};
bool VorbisCom_CheckToIgnore(const string& Key)
{
    for (const auto ToIgnore : VorbisCom_ToIgnore)
        if (ToIgnore==Key)
            return true;
    return false;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_VorbisCom::File_VorbisCom()
    :File__Analyze(), user_comment_list_length{}
{
    //In
    StreamKind_Specific=Stream_General;
    StreamKind_Multiple=Stream_General;
    StreamKind_Common  =Stream_General;
    SamplingRate=0;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_VorbisCom::Streams_Fill()
{
    if (!Performers.empty())
    {
        Fill(StreamKind_Common,   0, "Performer", Text_Join(Performers, ";"));
    }

    if (!Artists.empty() && Artists!=Performers)
    {
        Fill(StreamKind_Common,   0, Performers.empty()?"Performer":"Composer", Text_Join(Artists));
    }

    if (!Accompaniments.empty() && Accompaniments!=Artists && Accompaniments!=Performers)
    {
        Fill(StreamKind_Common,   0, "Accompaniment", Text_Join(Accompaniments, ";"));
    }

    if (!AlbumArtists.empty())
    {
        Fill(StreamKind_Common,   0, (Performers==Artists || Performers.empty())?"Album/Performer":"Album/Composer", Text_Join(AlbumArtists));
    }

    if (!Encoded_Date.empty() && !Encoded_Time.empty())
        Fill(StreamKind_Common, 0, "Encoded_Date", Encoded_Date+' '+Encoded_Time);

    if (SamplingRate && !TimeReference_High.empty() && !TimeReference_Low.empty())
    {
        int64u TimeReference=Variant(TimeReference_High).To_int64u()*0x100000000LL+Variant(TimeReference_Low).To_int64u();
        Fill(StreamKind_Specific, 0, "Delay", (Variant(TimeReference)*1000/SamplingRate).WithDecimals(6));
        Fill(StreamKind_Specific, 0, "Delay_Source", "Container (bext)");
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
void File_VorbisCom::FileHeader_Parse()
{
    //Parsing
    string vendor_string;
    int32u vendor_length;
    Get_L4 (vendor_length,                                      "vendor_length");
    Get_UTF8(vendor_length, vendor_string,                      "vendor_string");
    Get_L4 (user_comment_list_length,                           "user_comment_list_length");

    FILLING_BEGIN();
        Accept("VorbisCom");

        if (Count_Get(Stream_General)==0)
            Stream_Prepare(Stream_General);
        if (StreamKind_Specific!=Stream_General)
            Stream_Prepare(StreamKind_Specific);
        if (StreamKind_Multiple!=Stream_General && StreamKind_Multiple!=StreamKind_Specific)
            Stream_Prepare(StreamKind_Multiple);

        //vendor_string
        if (StreamKind_Specific!=Stream_Audio && vendor_string.find("Xiph.Org libVorbis")==0)
            vendor_string.clear(); //string was set "by default"
        string Library_Name, Library_Version, Library_Date;
        string vendor_string_Without=vendor_string; Text_Replace_All(vendor_string_Without, ";", "");
        Library_Version=MediaInfoLib::Config.Library_Get(InfoLibrary_Format_VorbisCom, vendor_string_Without, InfoLibrary_Version);
        Library_Date=MediaInfoLib::Config.Library_Get(InfoLibrary_Format_VorbisCom, vendor_string_Without, InfoLibrary_Date);
        if (Library_Version.empty())
        {
            if (vendor_string.find(" I ")!=std::string::npos)
            {
                Library_Name=Text_SubString(vendor_string, "", " I ");
                Library_Date=Text_SubString(vendor_string, " I ", "");
                if (Library_Date.size()>9)
                {
                    Library_Version=Library_Date.substr(9, std::string::npos);
                    if (Library_Version.find('(')==std::string::npos)
                    {
                        Text_Replace_All(Library_Version, " ", ".");
                        Library_Date.resize(8);
                    }
                }
            }
            else if (vendor_string.size()>9 && Variant(string(vendor_string.substr(vendor_string.size()-8, std::string::npos))).To_int32u()>20000000)
            {
                Library_Name=vendor_string.substr(0, vendor_string.size()-9);
                Library_Date=vendor_string.substr(vendor_string.size()-8, std::string::npos);
                if (!Library_Name.empty())
                {
                    std::string::size_type Pos=Library_Name.rfind(' ');
                    if (Pos<Library_Name.size()-2 && Library_Name[Pos+1]>='0' && Library_Name[Pos+1]<='9')
                    {
                        Library_Version=Library_Name.substr(Pos+1, std::string::npos);
                        Library_Name.resize(Pos);
                    }
                }
            }
            else if (vendor_string.find("aoTuV ")!=std::string::npos)
            {
                Library_Name="aoTuV";
                Library_Version=Text_SubString(vendor_string, "aoTuV ", "[");
                Library_Date=Text_SubString(vendor_string, "[", "]");
            }
            else if (vendor_string.find("Lancer ")!=std::string::npos)
            {
                Library_Name="Lancer";
                Library_Date=Text_SubString(vendor_string, "[", "]");
            }
            if (Library_Version.empty())
                Library_Version=Library_Date;
            if (Library_Date.size()==8)
            {
                Library_Date.insert(6, 1, '-');
                Library_Date.insert(4, 1, '-');
            }
        }
        if (vendor_string.find("libFLAC")!=std::string::npos) Library_Name="libFLAC";
        if (vendor_string.find("libVorbis I")!=std::string::npos) Library_Name="libVorbis";
        if (vendor_string.find("libTheora I")!=std::string::npos) Library_Name="libTheora";
        if (vendor_string.find("AO; aoTuV")==0) Library_Name="aoTuV";
        if (vendor_string.find("BS; Lancer")==0) Library_Name="Lancer";

        Fill(StreamKind_Specific, 0, "Encoded_Library", vendor_string);
        Fill(StreamKind_Specific, 0, "Encoded_Library_Name", Library_Name);
        Fill(StreamKind_Specific, 0, "Encoded_Library_Version", Library_Version);
        Fill(StreamKind_Specific, 0, "Encoded_Library_Date", Library_Date);
    FILLING_END();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_VorbisCom::Header_Parse()
{
    //Parsing
    int32u user_comment_length;
    Get_L4 (user_comment_length,                                "length");

    //Filling
    Header_Fill_Size(Element_Offset+user_comment_length);
}

//---------------------------------------------------------------------------
void File_VorbisCom::Data_Parse()
{
    user_comment_list_length--;

    //Parsing
    string comment;
    Get_UTF8(Element_Size, comment,                             "comment");
    if (Element_Size && comment.empty())
    {
        Element_Offset=0; //Retry
        Get_ISO_8859_1(Element_Size, comment,                   "comment");
    }
    Element_Name(comment);

    FILLING_BEGIN_PRECISE();
        string Key=Text_SubString(comment, "", "=");
        Key=Text_UpperCase(Key);
        string Value=Text_SubString(comment, "=", "");

             if (Key=="ADDED_TIMESTAMP")        Fill(StreamKind_Common,   0, "Added_Date", To_Text_Date_1601(Variant(Value).To_int64u()/1000));
        else if (Key=="ALBUM ARTIST")           { if (Text_Find_NoCase(AlbumArtists, Value)==(size_t)-1) AlbumArtists.push_back(Value); } //Same value may be in both ALBUM ARTIST and ALBUMARTIST
        else if (Key=="ALBUM")                  Fill(StreamKind_Common,   0, "Album", Value);
        else if (Key=="ALBUM_COMMENT")          Fill(StreamKind_Common,   0, "Comment", Value);
        else if (Key=="ALBUMARTIST")            { if (Text_Find_NoCase(AlbumArtists, Value)==(size_t)-1) AlbumArtists.push_back(Value); } //Same value may be in both ALBUM ARTIST and ALBUMARTIST
        else if (Key=="ARRANGER")               Fill(StreamKind_Common,   0, "Arranger", Value);
        else if (Key=="ARTIST")                 Artists.push_back(Value);
        else if (Key=="AUTHOR")                 Fill(StreamKind_Common,   0, "WrittenBy", Value);
        else if (Key=="BWFVERSION")             // bext
        {
            Fill(Stream_General, 0, "bext_Present", "Yes");
            Fill_SetOptions(Stream_General, 0, "bext_Present", "N NT");
            Fill(Stream_General, 0, "bext_Version", Value);
            Fill_SetOptions(Stream_General, 0, "bext_Version", "N NIY");
        }
        else if (Key=="CLASS")                  Fill(StreamKind_Common,   0, "ContentType", Value);
        else if (Key=="CODINGHISTORY")          Fill(StreamKind_Common,   0, "Encoded_Library_Settings", Value); // bext
        else if (Key=="COMPOSER")               Fill(StreamKind_Common,   0, "Composer", Value);
        else if (Key=="COMMENT")                Fill(StreamKind_Common,   0, "Comment", Value);
        else if (Key=="COMMENTS")               Fill(StreamKind_Common,   0, "Comment", Value);
        else if (Key=="CONDUCTOR")              Fill(StreamKind_Common,   0, "Conductor", Value);
        else if (Key=="CONTACT")                Fill(StreamKind_Common,   0, "Publisher", Value);
        else if (Key=="COPYRIGHT")              Fill(StreamKind_Common,   0, "Copyright", Value);
        else if (Key=="DATE")                   Fill(StreamKind_Common,   0, "Recorded_Date", Value, true);
        else if (Key=="DATE-EXT")               Encoded_Date=Value; // bext
        else if (Key=="DESCRIPTION")            Fill(StreamKind_Common,   0, "Description", Value);
        else if (Key=="DISC")
        {
            auto SlashPos=Value.find('/');
            if (SlashPos!=Error)
            {
                auto Position_Total=Value.substr(SlashPos + 1);
                auto Position=Value.substr(0, SlashPos);
                {if (Position_Total!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position_Total).To_UTF8()) Fill(Stream_General, 0, General_Part_Position_Total, Position_Total);}
                {if (Position!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position).To_UTF8()) Fill(Stream_General, 0, General_Part_Position, Position);}
            }
            else
                {if (Value!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position).To_UTF8()) Fill(Stream_General, 0, General_Part_Position, Value);}
        }
        else if (Key=="DISCNUMBER")             {if (Value!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position).To_UTF8()) Fill(StreamKind_Common,   0, General_Part_Position, Value, true);}
        else if (Key=="DISCSUBTITLE")           Fill(StreamKind_Common,   0, General_Part, Value, true);
        else if (Key=="DISCTOTAL")              {if (Value!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position_Total).To_UTF8()) Fill(StreamKind_Common,   0, General_Part_Position_Total, Value);}
        else if (Key=="ENCODEDBY")              Fill(StreamKind_Common,   0, "EncodedBy", Value);
        else if (Key=="ENCODED-BY")             Fill(StreamKind_Common,   0, "EncodedBy", Value);
        else if (Key=="ENCODER")                Fill(StreamKind_Common,   0, "Encoded_Application", Value);
        else if (Key=="ENCODER_OPTIONS")        Fill(StreamKind_Specific, 0, "Encoded_Library_Settings", Value);
        else if (Key=="ENCODED_USING")          Fill(StreamKind_Common,   0, "Encoded_Application", Value);
        else if (Key=="ENCODER_URL")            Fill(StreamKind_Common,   0, "Encoded_Application/Url", Value);
        else if (Key=="ENSEMBLE")               Accompaniments.push_back(Value);
        else if (Key=="GENRE")                  Fill(StreamKind_Common,   0, "Genre", Value);
        else if (Key=="FIRST_PLAYED_TIMESTAMP") Fill(StreamKind_Common,   0, "Played_First_Date", To_Text_Date_1601(Variant(Value).To_int64u()/10000));
        else if (Key=="ISRC")                   Fill(StreamKind_Multiple, 0, "ISRC", Value);
        else if (Key=="LABEL")                  Fill(StreamKind_Common,   0, "Label", Value);
        else if (Key=="LANGUAGE")               {if (Value.find("Director")==0) Fill(StreamKind_Specific, 0, "Language_More", Value); else if (!Text_SubString(Value, "[", "]").empty()) Fill(StreamKind_Specific, 0, "Language", Text_SubString(Value, "[", "]")); else Fill(StreamKind_Specific, 0, "Language", Value);}
        else if (Key=="LAST_PLAYED_TIMESTAMP")  Fill(StreamKind_Multiple, 0, "Played_Last_Date", To_Text_Date_1601(Variant(Value).To_int64u()/10000));
        else if (Key=="LICENCE")                Fill(StreamKind_Common,   0, "TermsOfUse", Value);
        else if (Key=="LICENSE")                Fill(StreamKind_Common,   0, "TermsOfUse", Value);
        else if (Key=="LYRICS")                 Fill(StreamKind_Common,   0, "Lyrics", Value);
        else if (Key=="LWING_GAIN")             Fill(StreamKind_Multiple, 0, "ReplayGain_Gain", Variant(Value).To_float64(), 2);
        else if (Key=="LOCATION")               Fill(StreamKind_Common,   0, "Recorded/Location", Value);
        else if (Key=="LYRICIST")               Fill(StreamKind_Common,   0, "Lyricist", Value);
        else if (Key=="MUSICBRAINZ_SORTNAME")   Fill(StreamKind_Common,   0, "Performer/Sort", Value);
        else if (Key=="ORGANIZATION")           Fill(StreamKind_Common,   0, "Producer", Value);
        else if (Key=="ORIGINATOR")             Fill(StreamKind_Common,   0, "Producer", Value);
        else if (Key=="PERFORMER")              Performers.push_back(Value);
        else if (Key=="PLAY_COUNT")             Fill(StreamKind_Multiple, 0, "Played_Count", Variant(Value).To_int64u());
        else if (Key=="PUBLISHER")              Fill(StreamKind_Common,   0, "Publisher", Value);
        else if (Key=="RATING")
        {
            //No scale in the specification: 1 to 5 (e.g. foobar2000) or 1 to 100 (e.g. MediaMonkey, MusicBee)
            const auto Rating=Variant(Value).To_float64();
            if (Value.find_first_not_of("0123456789.")!=string::npos || Rating<=0 || Rating>100)
                Fill(StreamKind_Multiple, 0, "Rating", Value);
            else if (Rating<=5)
                Fill_Rating(StreamKind_Multiple, 0, Rating, Value, 5);
            else
                Fill_Rating(StreamKind_Multiple, 0, Rating/20, Value, 100);
        }
        else if (Key=="REPLAYGAIN_ALBUM_GAIN")  Fill(StreamKind_Common,   0, "Album_ReplayGain_Gain", Variant(Value).To_float64(), 2);
        else if (Key=="REPLAYGAIN_ALBUM_PEAK")  Fill(StreamKind_Common,   0, "Album_ReplayGain_Peak", Variant(Value).To_float64(), 6);
        else if (Key=="REPLAYGAIN_TRACK_GAIN")  Fill(StreamKind_Specific, 0, "ReplayGain_Gain",       Variant(Value).To_float64(), 2);
        else if (Key=="REPLAYGAIN_TRACK_PEAK")  Fill(StreamKind_Specific, 0, "ReplayGain_Peak",       Variant(Value).To_float64(), 6);
        else if (Key=="REFERENCE")              Fill(StreamKind_Common,   0, "Producer_Reference", Value);
        else if (Key=="TITLE")                  Fill(StreamKind_Common,   0, "Title", Value);
        else if (Key=="TIME")                   Encoded_Time=Value; // bext
        else if (Key=="TIMEREFHIGH")            TimeReference_High=Value; // bext
        else if (Key=="TIMEREFLOW")             TimeReference_Low=Value; // bext
        else if (Key=="TOTALTRACKS")            {if (Value!=Retrieve_Value(StreamKind_Common, 0, "Track/Position_Total").To_UTF8()) Fill(StreamKind_Common,   0, "Track/Position_Total", Value);}
        else if (Key=="TOTALDISCS")             {if (Value!=Retrieve_Value(StreamKind_Common, 0, General_Part_Position_Total).To_UTF8()) Fill(StreamKind_Common,   0, General_Part_Position_Total, Value);}
        else if (Key=="TRACK_COMMENT")          Fill(StreamKind_Multiple, 0, "Comment", Value);
        else if (Key=="TRACKNUMBER")            Fill(StreamKind_Multiple, 0, "Track/Position", Value);
        else if (Key=="TRACKTOTAL")             {if (Value!=Retrieve_Value(StreamKind_Common, 0, "Track/Position_Total").To_UTF8()) Fill(StreamKind_Multiple, 0, "Track/Position_Total", Value);}
        else if (Key=="UMID")                   // bext
        {
            const auto UMID=Text_Split(Value, ',');
            if (UMID.size()==32 || UMID.size()==64)
            {
                Value.clear();
                for (const auto& V : UMID)
                    Value+=To_Text_CC1((int8u)Variant(V).To_int64u());
                if (Value.find_first_not_of('0')!=string::npos)
                    Fill(StreamKind_Common, 0, "UMID", "0x"+Value);
            }
        }
        else if (Key=="VERSION")                Fill(StreamKind_Common,   0, "Track_More", Value);
        else if (Key=="BPM")                    Fill(StreamKind_Common,   0, "BPM", Value);
        else if (Key=="WAVEFORMATEXTENSIBLE_CHANNEL_MASK")
        {
            //This is an hexadecimal value
            if (Value.size()>2 && Value.size()<10 && Value[0]=='0' && (Value[1]=='x' || Value[1]=='X'))
            {
                int32u ValueI=0;
                for (size_t Pos=2; Pos<Value.size(); Pos++)
                {
                    ValueI*=16;
                    if (Value[Pos]>='0' && Value[Pos]<='9')
                        ValueI+=Value[Pos]-'0';
                    else if (Value[Pos]>='A' && Value[Pos]<='F')
                        ValueI+=10+Value[Pos]-'A';
                    else if (Value[Pos]>='a' && Value[Pos]<='f')
                        ValueI+=10+Value[Pos]-'a';
                    else
                        break;
                }
                Fill(Stream_Audio, 0, Audio_ChannelPositions, ExtensibleWave_ChannelMask(ValueI));
                Fill(Stream_Audio, 0, Audio_ChannelPositions_String2, ExtensibleWave_ChannelMask2(ValueI));
                Fill(Stream_Audio, 0, Audio_ChannelLayout, ExtensibleWave_ChannelMask_ChannelLayout(ValueI));
            }
        }
        else if (Key=="VALID_BITS")
        {
            if (Variant(Value).To_int64u())
            {
                // Not related to bit depth, only a detected value, see http://forum.doom9.org/showthread.php?t=125966&page=680 // Fill(Stream_Audio, 0, Audio_BitDepth, Value);
                Fill(Stream_Audio, 0, Audio_BitDepth_Detected, Value);
            }
        }
        else if (Key=="HDCD")                   { if (Value != "0") { Fill(Stream_Audio, 0, "HDCD", "Yes"); } }
        else if (Key=="YEAR")                   {if (Value!=Retrieve_Value(StreamKind_Common,   0, "Recorded_Date").To_UTF8()) Fill(StreamKind_Common,   0, "Recorded_Date", Value);}
        else if (Key=="METADATA_BLOCK_PICTURE") //Used by some conversion tools from FLAC
        {
            std::string Data_Raw(Base64::decode(Value));
            auto Buffer_Save=Buffer;
            auto Buffer_Offset_Save=Buffer_Offset;
            auto Buffer_Size_Save=Buffer_Size;
            auto Element_Offset_Save=Element_Offset;
            auto Element_Size_Save=Element_Size;
            Buffer=(const int8u*)Data_Raw.c_str();
            Buffer_Offset=0;
            Buffer_Size=Data_Raw.size();
            Element_Offset=0;
            Element_Size=Buffer_Size;
            PICTURE();
            Buffer=Buffer_Save;
            Buffer_Offset=Buffer_Offset_Save;
            Buffer_Size=Buffer_Size_Save;
            Element_Offset=Element_Offset_Save;
            Element_Size=Element_Size_Save;
        }
        else if (Key.find("COVERART")==0)
        {
            if (Key.rfind("COVERARTMIME", 0)==0)
                Covers[Key.substr(12)].Mime=Value;
            if (Key.rfind("COVERARTFILELINK", 0)==0)
                Covers[Key.substr(16)].Link=Value;
            if (Key.rfind("COVERARTTYPE", 0)==0)
                Covers[Key.substr(12)].Type=Id3v2_PictureType(Variant(Value).To_int8u()).c_str();
            if (Key.rfind("COVERART", 0)==0 && (Key.size()==8 || (Key[8]>='0' && Key[8]<='9')))
                Covers[Key.substr(8)].Data=Base64::decode(Value);
        }
        else if (Key.find("CHAPTER")==0)
        {
            if (Count_Get(Stream_Menu)==0)
            {
                Stream_Prepare(Stream_Menu);
                Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_Begin, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
            }
            const bool IsName=Key.find("NAME")!=Error;
            chapter& Chapter=Chapters[Text_SubString(Key, "CHAPTER", IsName?"NAME":"")]; //The name is not always right after the time of its chapter
            if (IsName)
            {
                while (!Value.empty() && (Value.back()=='\n' || Value.back()=='\r' || Value.back()==' ')) //Some chapters names have extra characters, not needed
                    Value.pop_back();
                Chapter.Name=Value;
            }
            else
                Chapter.Time=Value;
            if (!Chapter.Time.empty() && !Chapter.Name.empty())
                Fill(Stream_Menu, 0, Chapter.Time.c_str(), Chapter.Name);
            Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_End, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
        }
        else if (VorbisCom_CheckToIgnore(Key))
        {
            #if MEDIAINFO_ADVANCED
                Fill(Stream_General, 0, Key.c_str(), Value);
                Fill_SetOptions(Stream_General, 0, Key.c_str(), "N NTY");
            #endif //MEDIAINFO_ADVANCED
        }
        else                                Fill(Stream_General, 0, Text_SubString(comment, "", "=").c_str(), Value);
    FILLING_END();

    if (user_comment_list_length==0)
    {
        for (const auto& Cover : Covers)
        {
            if (!Cover.second.Data.empty())
            {
                auto Buffer_Save=Buffer;
                auto Buffer_Offset_Save=Buffer_Offset;
                auto Buffer_Size_Save=Buffer_Size;
                auto Element_Offset_Save=Element_Offset;
                auto Element_Size_Save=Element_Size;
                Buffer=(const int8u*)Cover.second.Data.c_str();
                Buffer_Offset=0;
                Buffer_Size=Cover.second.Data.size();
                Element_Offset=0;
                Element_Size=Buffer_Size;
                Attachment("CoverArt", {}, Cover.second.Type, Cover.second.Mime, true);
                Buffer=Buffer_Save;
                Buffer_Offset=Buffer_Offset_Save;
                Buffer_Size=Buffer_Size_Save;
                Element_Offset=Element_Offset_Save;
                Element_Size=Element_Size_Save;
            }
            else if (!Cover.second.Link.empty())
            {
                auto Type_String = "Type_" + Cover.second.Type;
                auto Type_String2 = MediaInfoLib::Config.Language_Get(Type_String);
                if (Type_String2 == Type_String)
                    Type_String2 = Cover.second.Type;

                Fill(Stream_General, 0, General_Cover, "Yes");
                Fill(Stream_General, 0, General_Cover_Description, Cover.second.Link);
                Fill(Stream_General, 0, General_Cover_Mime, Cover.second.Mime);
                Fill(Stream_General, 0, General_Cover_Type, Type_String2);
                Fill(Stream_General, 0, General_Cover_Data, "file://" + Cover.second.Link);
            }
        }
        Finish("VorbisCom");
    }
}

//---------------------------------------------------------------------------
void File_VorbisCom::PICTURE()
{
    //Parsing
    //Copy of File_Flac::PICTURE()
    int32u PictureType, MimeType_Size, Description_Size, Data_Size;
    string MimeType, Description;
    Get_B4 (PictureType,                                        "Picture type"); Element_Info1(Id3v2_PictureType((int8u)PictureType));
    Get_B4 (MimeType_Size,                                      "MIME type size");
    Get_UTF8(MimeType_Size, MimeType,                           "MIME type");
    Get_B4 (Description_Size,                                   "Description size");
    Get_UTF8(Description_Size, Description,                     "Description");
    Skip_B4(                                                    "Width");
    Skip_B4(                                                    "Height");
    Skip_B4(                                                    "Color depth");
    Skip_B4(                                                    "Number of colors used");
    Get_B4 (Data_Size,                                          "Data size");
    if (Element_Offset+Data_Size>Element_Size)
        return; //There is a problem
    auto Element_Size_Save=Element_Size;
    Element_Size=Element_Offset+Data_Size;

    //Filling
    Attachment("FLAC Picture", Description, Id3v2_PictureType(PictureType).c_str(), MimeType, true);

    Element_Size=Element_Size_Save;
    Skip_XX(Element_Size-Element_Offset,                        "(Unknown)");
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_VORBISCOM_YES

