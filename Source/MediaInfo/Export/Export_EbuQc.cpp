/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Conformance messages as an EBU QC Report
// https://github.com/ebu/qc (qc.xsd, namespace tag:qc.ebu.ch,2026-04)
//
// The Profile has one check mode Item per stream, the item of the place of
// its messages: the structure of the file (Wrapper Format Structure, or
// CPL / Packing List / Asset Map Validation for these files, CPL Validation
// for an IMF OPL), the syntax of each video and image stream (Video Coding
// Syntax), of each audio stream (Audio Coding Syntax), the format of each
// text stream (Subtitles File Format). A message whose item is not the one
// of its place is in an Item of its own item for the same stream. The items
// of the places and of the messages are in MediaInfo_Conformance_EbuQc.h,
// shared with the catalog of the messages. An Item fails if there is at
// least one error in it, warnings and information messages do not change
// the result.
// Audio streams with ADM metadata have also the ADM items of the catalogue:
// ADM Profile & Level (profiles checked by MediaInfo), ADM Version, ADM
// Programme Count, and the other element counts when a profile limit is not
// met (the messages about them give the count and the limit). These items are
// used as a check only when there is a message about them: without message the
// expected value is not known (e.g. MediaInfo does not know the limits of all
// the profiles), so they are used as a report, with the value but without
// result.
// Each ItemResult has the Outputs of the EBU QC Catalogue for this Item
// (errors as a string list, one per line) and one vendor specific Output
// per message ("-PRIVATE-MediaInfo-<message identifier>"), with
// its level as Severity (1 information, 2 warning, 3 error) and its
// details as child Outputs, the locations having a time having a Locator.
// The items having the same subject as a message but not the ones it is
// reported in (e.g. because they need a value expected by the user) are in
// its details ("RelatedItems", one per line), they have no result.
// Start and End of the Locators are in seconds with 3 decimals, as computed
// by MediaInfo for the conformance messages (time stamps of the stream,
// e.g. including the delay of a time code, so not always relative to the
// start of the playback): TimingExtensionMediaPlaybackEditUnits, which
// would mean a count from the start of the playback, is not used.
//
// With the Conformance_EbuQcCards option, the HTML output shows next to each
// conformance message the picture of the card of its item drawn by
// qc.ebu.io (picture, title and 4 lines), linked to the page of the item.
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
#if defined(MEDIAINFO_EBUQC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_EbuQc.h"
#include "MediaInfo/File__Analyse_Automatic.h"
#include "MediaInfo/MediaInfo_Conformance.h"
#include "MediaInfo/OutputHelpers.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <ctime>
#include <map>
#include <random>

using namespace std;

//---------------------------------------------------------------------------

namespace MediaInfoLib
{
//---------------------------------------------------------------------------
extern MediaInfo_Config Config;
//---------------------------------------------------------------------------

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
Export_EbuQc::Export_EbuQc ()
{
}

//---------------------------------------------------------------------------
Export_EbuQc::~Export_EbuQc ()
{
}

//***************************************************************************
// Catalogue
//***************************************************************************

//---------------------------------------------------------------------------
// EBU QC Items used, with their Inputs and Outputs as defined in the EBU QC Catalogue (https://qc.ebu.io)
struct ebuqc_item
{
    const char* EBUQCID;
    const char* EBUQCName;
    const char* EBUQCVersion;
    const char* Input_Format;   // Input with the format the stream is checked against
    const char* Output_Format;  // Output with the format of the stream
    const char* Output_Valid;   // Boolean output, true if there is no error
    const char* Output_Errors;  // String list output with the errors
    const char* AnalysisMethod;
};
enum ebuqc_item_id
{
    Item_WrapperFormatStructure,
    Item_CplValidation,
    Item_PackingListValidation,
    Item_AssetMapValidation,
    Item_VideoCodingSyntax,
    Item_AudioCodingSyntax,
    Item_SubtitlesFileFormat,
    Item_AdmProfileLevel,
    Item_AdmVersion,
    Item_AdmProgrammeCount,
    Item_AdmContentCount,
    Item_AdmObjectCount,
    Item_AdmPackFormatCount,
    Item_AdmChannelFormatCount,
    Item_AdmTrackUIDCount,
    Item_AdmStreamFormatCount,
    Item_AdmTrackFormatCount,
    Item_Max
};
static const ebuqc_item EbuQc_Items[] =
{
    { "0020W", "Wrapper Format Structure", "4.0", "WrapperFormatStructureExpected", nullptr, "CheckResult", "WrapperFormatStructureErrors", "measurement" },
    { "0405W", "CPL Validation", "1.0", nullptr, nullptr, "CheckResult", "ConformanceErrors", "measurement" },
    { "0404W", "Packing List Validation", "1.1", nullptr, nullptr, "CheckResult", "ConformanceErrors", "measurement" },
    { "0402W", "Asset Map Validation", "1.1", nullptr, nullptr, "CheckResult", nullptr, "measurement" }, // ConformanceErrors needs a Locator
    { "0036F", "Video Coding Syntax", "2.0", "VIdeoCodingSyntaxExpected", nullptr, nullptr, "VIdeoCodingSyntaxReported", "measurement" },
    { "0006F", "Audio Coding Syntax", "2.0", "AudioCodecSyntax", nullptr, "AudioCodecSyntaxType", "AudioCodecSyntaxViolation", "measurement" },
    { "0072F", "Subtitles File Format", "1.0", nullptr, "SubtitleFileTypeReported", "SubtitleFileTypeSyntaxValid", nullptr, "measurement" },
    // ADM items: Inputs and Outputs set per test (see Adm_Tests())
    { "0180F", "ADM Profile & Level", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0198F", "ADM Version", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0181F", "ADM Programme Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0182F", "ADM Content Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0183F", "ADM Object Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0184F", "ADM Pack Format Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0185F", "ADM Channel Format Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0186F", "ADM Track UID Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0187F", "ADM Stream Format Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
    { "0229F", "ADM Track Format Count", "1.0", nullptr, nullptr, nullptr, nullptr, "readout" },
};
static_assert(sizeof(EbuQc_Items)/sizeof(*EbuQc_Items)==Item_Max, "");

//---------------------------------------------------------------------------
static ebuqc_item_id Item_Find(const char* EBUQCID)
{
    for (size_t i=0; i<Item_Max; i++)
        if (!strcmp(EbuQc_Items[i].EBUQCID, EBUQCID))
            return (ebuqc_item_id)i;
    return Item_Max;
}

//---------------------------------------------------------------------------
// Item of the place of the messages (MediaInfo_Conformance_EbuQc.h)
struct ebuqc_place
{
    stream_t        StreamKind;
    const char*     Format;     // Empty for any format
    const char*     Item;
};
static const ebuqc_place EbuQc_Places[] =
{
    #define EBUQC_PLACE(_Stream, _Format, _Item) { Stream_##_Stream, _Format, _Item },
    #define EBUQC_MESSAGE(_Id, _Item, _Argument, _Value)
    #define EBUQC_RELATED_FORMAT(_Format, _Item)
    #define EBUQC_RELATED(_Id, _Item)
    #define EBUQC_RELATED_ARG(_Id, _Item, _Argument, _Value)
    #include "MediaInfo/MediaInfo_Conformance_EbuQc.h"
    #undef EBUQC_RELATED_ARG
    #undef EBUQC_RELATED
    #undef EBUQC_RELATED_FORMAT
    #undef EBUQC_MESSAGE
    #undef EBUQC_PLACE
};

//---------------------------------------------------------------------------
static ebuqc_item_id Place_Item_Get(stream_t StreamKind, const string& Format)
{
    for (const auto& Place : EbuQc_Places)
        if (Place.StreamKind==StreamKind && (!*Place.Format || Format==Place.Format))
        {
            const auto Item=Item_Find(Place.Item);
            if (Item!=Item_Max)
                return Item;
        }
    return Item_WrapperFormatStructure; //Not expected, each stream kind has a line for any format
}

//---------------------------------------------------------------------------
// Item of the place of the messages of a stream, the messages of the other and menu streams are in the item of the file
static ebuqc_item_id Place_Item_Get(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos)
{
    if (StreamKind==Stream_Other || StreamKind==Stream_Menu)
    {
        StreamKind=Stream_General;
        StreamPos=0;
    }
    return Place_Item_Get(StreamKind, MI.Get(StreamKind, StreamPos, __T("Format")).To_UTF8());
}

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
// Item of a message (MediaInfo_Conformance_EbuQc.h)
struct ebuqc_message_item
{
    conformance::id Id;         // Not used, for checking that the identifier exists
    const char*     Name;
    const char*     Item;
    const char*     Argument;   // Empty for all the arguments
    const char*     Value;
};
static const ebuqc_message_item EbuQc_MessageItems[] =
{
    #define EBUQC_PLACE(_Stream, _Format, _Item)
    #define EBUQC_MESSAGE(_Id, _Item, _Argument, _Value) { conformance::_Id, #_Id, _Item, _Argument, _Value },
    #define EBUQC_RELATED_FORMAT(_Format, _Item)
    #define EBUQC_RELATED(_Id, _Item)
    #define EBUQC_RELATED_ARG(_Id, _Item, _Argument, _Value)
    #include "MediaInfo/MediaInfo_Conformance_EbuQc.h"
    #undef EBUQC_RELATED_ARG
    #undef EBUQC_RELATED
    #undef EBUQC_RELATED_FORMAT
    #undef EBUQC_MESSAGE
    #undef EBUQC_PLACE
};

//---------------------------------------------------------------------------
// ADM element counts: item, prefix of the Input and Output names
struct ebuqc_adm_count
{
    ebuqc_item_id   Item;
    const char*     Name;
};
static const ebuqc_adm_count EbuQc_AdmCounts[] =
{
    { Item_AdmProgrammeCount, "Programme" },
    { Item_AdmContentCount, "Content" },
    { Item_AdmObjectCount, "Object" },
    { Item_AdmPackFormatCount, "PackFormat" },
    { Item_AdmChannelFormatCount, "ChannelFormat" },
    { Item_AdmTrackUIDCount, "TrackUID" },
    { Item_AdmStreamFormatCount, "StreamFormat" },
    { Item_AdmTrackFormatCount, "TrackFormat" },
};
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
static const char* const Vendor_Prefix="-PRIVATE-MediaInfo-";
static const char* const Level_Names[]={ "Error", "Warning", "Information" };
static const char* const Level_Fields[]={ "ConformanceErrors", "ConformanceWarnings", "ConformanceInfos" };
static const char* const Level_Severities[]={ "3", "2", "1" };
static const char* const MaxSeverity="3";

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
static string Uuid_Create()
{
    static mt19937_64 Generator([]()
    {
        random_device Device;
        seed_seq Seed{ (uint64_t)Device(), (uint64_t)Device(), (uint64_t)chrono::high_resolution_clock::now().time_since_epoch().count() };
        return mt19937_64(Seed);
    }());
    uint64_t Values[2]={ Generator(), Generator() };
    Values[0]=(Values[0]&0xFFFFFFFFFFFF0FFFULL)|0x0000000000004000ULL; // Version 4
    Values[1]=(Values[1]&0x3FFFFFFFFFFFFFFFULL)|0x8000000000000000ULL; // Variant 1
    static const char Hex[]="0123456789abcdef";
    string Result("urn:uuid:");
    for (int i=0; i<32; i++)
    {
        if (i==8 || i==12 || i==16 || i==20)
            Result+='-';
        Result+=Hex[(Values[i/16]>>(60-(i%16)*4))&0xF];
    }
    return Result;
}

//---------------------------------------------------------------------------
static string DateTime_Now()
{
    Ztring DateTime; DateTime.Date_From_Seconds_1970((int32u)time(NULL));
    DateTime.FindAndReplace(__T("UTC "), Ztring());
    DateTime.FindAndReplace(__T(" "), __T("T"));
    DateTime+=__T('Z');
    return DateTime.To_UTF8();
}

//---------------------------------------------------------------------------
// Name of an Input or Output: letters, digits and '-' only
static string Name_Sanitize(const string& Value)
{
    string Result;
    for (const auto C : Value)
    {
        if ((C>='0' && C<='9') || (C>='A' && C<='Z') || (C>='a' && C<='z'))
            Result+=C;
        else if (!Result.empty() && Result.back()!='-')
            Result+='-';
    }
    while (!Result.empty() && Result.back()=='-')
        Result.pop_back();
    return Result;
}

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
// Seconds ("1.234", see Conformance_Seconds()) to milliseconds, for comparing times; -1 if not a positive time
static int64s Milliseconds_Get(const string& Seconds)
{
    if (Seconds.empty())
        return -1;
    int64s Result=0;
    int Fraction=-1;
    for (const auto C : Seconds)
    {
        if (C=='.')
        {
            if (Fraction>=0)
                return -1;
            Fraction=0;
            continue;
        }
        if (C<'0' || C>'9')
            return -1;
        if (Fraction>=3)
            continue;
        if (Fraction>=0)
            Fraction++;
        Result=Result*10+(C-'0');
    }
    if (Fraction<0)
        Fraction=0;
    for (; Fraction<3; Fraction++)
        Result*=10;
    return Result;
}

//---------------------------------------------------------------------------
static string Location_Description(const conformance::location& Location)
{
    string Result;
    const auto Append=[&](const char* Name, const char* Name_Range, const string& First, const string& First_Sub, const string& Last, const string& Last_Sub, bool IsHex)
    {
        if (First.empty())
            return;
        if (!Result.empty())
            Result+=", ";
        const auto Value=[&](const string& Main, const string& Sub)
        {
            string Text=IsHex?("0x"+Ztring::ToZtring(Ztring().From_UTF8(Main).To_int64u(), 16).To_UTF8()):Main;
            if (!Sub.empty())
                Text+='.'+Sub;
            return Text;
        };
        Result+=Last.empty()?Name:Name_Range;
        Result+=' ';
        Result+=Value(First, First_Sub);
        if (!Last.empty())
        {
            Result+="..";
            Result+=Value(Last, Last_Sub);
        }
    };
    if (Location.IsConfiguration)
        Result+="configuration";
    Append("frame", "frames", Location.Frame, Location.SubFrame, Location.Frame_Last, Location.SubFrame_Last, false);
    Append("time", "times", Location.Time, string(), Location.Time_Last, string(), false);
    Append("offset", "offsets", Location.Offset, string(), Location.Offset_Last, string(), true);
    return Result;
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Messages
//***************************************************************************

//---------------------------------------------------------------------------
struct ebuqc_message
{
    size_t          Level;
    string          Field;      // Field without the level, e.g. "MXF PartitionPack KAGSize"
    string          Text;       // Text of the field if there is no structured data
    string          Track;      // Stream the message is about, if not the stream of the Item
    #if MEDIAINFO_CONFORMANCE
        conformance::data Data;
        bool        HasData=false;
    #endif //MEDIAINFO_CONFORMANCE
};

//---------------------------------------------------------------------------
// Message saying that the next messages are not listed (Conformance_Limit option)
#if MEDIAINFO_CONFORMANCE
static bool Message_IsMore(const ebuqc_message& Message)
{
    if (!Message.HasData)
        return false;
    return Message.Data.Name.find("_Messages_MoreThanLimit")!=string::npos; //With a qualifier for the level, if any
}
#else //MEDIAINFO_CONFORMANCE
static bool Message_IsMore(const ebuqc_message&)
{
    return false;
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
// Track of a stream: its ID, no Track (the whole file) if it has no ID
static string Track_Get(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos)
{
    return MI.Get(StreamKind, StreamPos, __T("ID")).To_UTF8();
}

//---------------------------------------------------------------------------
class ebuqc_messages_reader
{
public:
    static void Get(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, vector<ebuqc_message>& Messages, const string& Track=string(), size_t Pos_Begin=0, size_t Pos_End=(size_t)-1);
};

// Messages of the fields of a stream, or of the fields from Pos_Begin to Pos_End (excluded)
void ebuqc_messages_reader::Get(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, vector<ebuqc_message>& Messages, const string& Track, size_t Pos_Begin, size_t Pos_End)
{
    const auto Count=MI.Count_Get(StreamKind, StreamPos);
    #if MEDIAINFO_CONFORMANCE
        const auto Count_Static=MediaInfoLib::Config.Info_Get(StreamKind).size();
    #endif //MEDIAINFO_CONFORMANCE
    for (size_t Pos=Pos_Begin; Pos<Count && Pos<Pos_End; Pos++)
    {
        const auto Name=MI.Get(StreamKind, StreamPos, Pos, Info_Name).To_UTF8();
        size_t Level=0;
        for (; Level<Conformance_Max; Level++)
        {
            const auto Level_Field_Size=strlen(Level_Fields[Level]);
            if (Name.size()>Level_Field_Size && Name[Level_Field_Size]==' ' && !Name.compare(0, Level_Field_Size, Level_Fields[Level]))
                break;
        }
        if (Level>=Conformance_Max)
            continue;
        auto Field=Name.substr(strlen(Level_Fields[Level])+1);

        //Structured data
        #if MEDIAINFO_CONFORMANCE
            vector<conformance::data> Datas;
            if (Pos>=Count_Static && (size_t)StreamKind<MI.Stream_More.size() && StreamPos<MI.Stream_More[StreamKind].size() && Pos-Count_Static<MI.Stream_More[StreamKind][StreamPos].size())
            {
                const auto& Line=MI.Stream_More[StreamKind][StreamPos][Pos-Count_Static];
                if (Line.size()>Info_Max)
                    Datas=conformance::Data_Parse(Line[Info_Max].To_UTF8());
            }
            if (!Datas.empty())
            {
                for (auto& Data : Datas)
                {
                    ebuqc_message Message;
                    Message.Level=Level;
                    Message.Field=Field;
                    Message.Track=Track;
                    Message.Data=std::move(Data);
                    Message.HasData=true;
                    Messages.push_back(std::move(Message));
                }
                continue;
            }
        #endif //MEDIAINFO_CONFORMANCE

        //Text only, parent fields excluded
        const auto Text=MI.Get(StreamKind, StreamPos, Pos, Info_Text).To_UTF8();
        if (Text.empty() || Text=="Yes")
            continue;
        if (Pos+1<Count)
        {
            const auto Next=MI.Get(StreamKind, StreamPos, Pos+1, Info_Name).To_UTF8();
            if (Next.size()>Name.size() && Next[Name.size()]==' ' && !Next.compare(0, Name.size(), Name))
                continue;
        }
        ebuqc_message Message;
        Message.Level=Level;
        Message.Field=std::move(Field);
        Message.Text=Text;
        Message.Track=Track;
        Messages.push_back(std::move(Message));
    }
}

//***************************************************************************
// Report
//***************************************************************************

//---------------------------------------------------------------------------
struct ebuqc_test
{
    ebuqc_item_id   Item;
    string          InstanceId;
    string          Track;      // Empty for the whole file
    string          Format;
    vector<pair<string, string> > Inputs;  // Inputs and Outputs of the catalogue not in ebuqc_item (name, value)
    vector<pair<string, string> > Outputs;
    vector<ebuqc_message> Messages;
    bool            IsReport=false; // Report mode: value without expected value nor result
};

//---------------------------------------------------------------------------
static void Output_Add(Node* Parent, const string& Name, const string& Value)
{
    auto Output=Parent->Add_Child("Output");
    Output->Add_Child("Name", Name);
    Output->Add_Child("Value", Value);
}

//---------------------------------------------------------------------------
static void Message_Outputs(Node* Outputs, const ebuqc_message& Message, const string& EBUQCID, map<string, size_t>& Names)
{
    //Name, from the message identifier. Outputs with the same name must have different positions (Track here), a number is added to the
    //name of the next messages with the same identifier in the same stream (e.g. same message with other arguments)
    string Name;
    #if MEDIAINFO_CONFORMANCE
        if (Message.HasData)
            Name=Name_Sanitize(Message.Data.Name);
    #endif //MEDIAINFO_CONFORMANCE
    if (Name.empty())
        Name=Name_Sanitize(Message.Field);
    Name.insert(0, Vendor_Prefix);
    auto& Name_Count=Names[Name+'\n'+Message.Track];
    Name_Count++;
    if (Name_Count>1)
        Name+='-'+to_string(Name_Count);

    auto Output=Outputs->Add_Child("Output");
    Output->Add_Child("Name", Name);
    if (!Message.Track.empty())
        Output->Add_Child("Track", Message.Track);
    Output->Add_Child("Severity", string(Level_Severities[Message.Level]));

    //Details
    const auto Detail_Add=[&](const char* Detail_Name, const string& Value)
    {
        if (!Value.empty())
            Output_Add(Output, Vendor_Prefix+string(Detail_Name), Value);
    };
    Detail_Add("Level", Level_Names[Message.Level]);
    Detail_Add("Field", Message.Field);
    #if MEDIAINFO_CONFORMANCE
    if (Message.HasData)
    {
        const auto& Data=Message.Data;
        Detail_Add("Text", Data.Text);
        Detail_Add("Actual", Data.Actual);
        Detail_Add("Expected", Data.Expected);
        for (const auto& Arg : Data.Args)
        {
            if ((Arg.first=="actual" && Arg.second==Data.Actual) || (Arg.first=="expected" && Arg.second==Data.Expected))
                continue; // Already there
            const auto Arg_Name=Name_Sanitize(Arg.first);
            if (!Arg_Name.empty())
                Detail_Add(("Arg-"+Arg_Name).c_str(), Arg.second);
        }
        Detail_Add("AdditionalConstraint", Data.AdditionalConstraint);
        Detail_Add("StreamID", Data.StreamID);
        string Related;
        for (const auto Item : conformance::EbuQc_Related_Get(Data.Name, Data.Args))
            if (Item!=EBUQCID)
            {
                if (!Related.empty())
                    Related+='\n';
                Related+=Item;
            }
        Detail_Add("RelatedItems", Related);

        //Locations with a time: one Output per time range; others: one Output with all of them
        struct location_timed
        {
            int64s      Start;
            int64s      End;
            string      Start_Text;
            string      End_Text;
            string      Description;
        };
        vector<location_timed> Locations_Timed;
        string Locations_Others;
        for (const auto& Location : Data.Locations)
        {
            const auto Description=Location_Description(Location);
            if (Description.empty())
                continue;
            const auto& End_Text=Location.Time_Last.empty()?Location.Time:Location.Time_Last;
            const auto Start=Milliseconds_Get(Location.Time);
            const auto End=Milliseconds_Get(End_Text);
            if (Start>=0 && End>=Start)
            {
                bool IsMerged=false;
                for (auto& Location_Timed : Locations_Timed)
                    if (Location_Timed.Start==Start && Location_Timed.End==End)
                    {
                        Location_Timed.Description+=" + "+Description;
                        IsMerged=true;
                    }
                if (!IsMerged)
                    Locations_Timed.push_back({ Start, End, Location.Time, End_Text, Description });
            }
            else
            {
                if (!Locations_Others.empty())
                    Locations_Others+=" + ";
                Locations_Others+=Description;
            }
        }
        for (const auto& Location_Timed : Locations_Timed)
        {
            auto Child=Output->Add_Child("Output");
            Child->Add_Child("Name", Vendor_Prefix+string("Location"));
            auto Locator=Child->Add_Child("Locator");
            Locator->Add_Child("Start", Location_Timed.Start_Text);
            Locator->Add_Child("End", Location_Timed.End_Text);
            Child->Add_Child("Value", Location_Timed.Description);
        }
        Detail_Add("Position", Locations_Others);
        if (Data.Locations_More)
            Detail_Add("MoreLocations", "true");
    }
    else
    #else //MEDIAINFO_CONFORMANCE
        (void)EBUQCID; // Only for the messages with data
    #endif //MEDIAINFO_CONFORMANCE
        Detail_Add("Text", Message.Text);
}

//---------------------------------------------------------------------------
static string Message_Summary(const ebuqc_message& Message)
{
    string Result=Message.Field;
    if (!Message.Track.empty())
        Result.insert(0, "ID "+Message.Track+": ");
    Result+=": ";
    #if MEDIAINFO_CONFORMANCE
        if (Message.HasData)
        {
            Result+=Message.Data.Text;
            return Result;
        }
    #endif //MEDIAINFO_CONFORMANCE
    Result+=Message.Text;
    return Result;
}

//---------------------------------------------------------------------------
static void Item_Add(Node* Items, const ebuqc_test& Test)
{
    const auto& Item=EbuQc_Items[Test.Item];
    auto Node_Item=Items->Add_Child("Item");
    Node_Item->Add_Child("EBUQCID", string(Item.EBUQCID));
    Node_Item->Add_Child("EBUQCName", string(Item.EBUQCName));
    Node_Item->Add_Child("EBUQCVersion", string(Item.EBUQCVersion));
    Node_Item->Add_Child("InstanceId", Test.InstanceId);
    Node_Item->Add_Child("UsedAs", string(Test.IsReport?"report":"check"));
    if (!Test.Track.empty())
        Node_Item->Add_Child("Track", Test.Track);
    Node_Item->Add_Child("Scopes");
    auto Inputs=Node_Item->Add_Child("Inputs");
    if (Item.Input_Format)
    {
        auto Input=Inputs->Add_Child("Input");
        Input->Add_Child("Name", string(Item.Input_Format));
        Input->Add_Child("Value", Test.Format);
    }
    for (const auto& Test_Input : Test.Inputs)
    {
        auto Input=Inputs->Add_Child("Input");
        Input->Add_Child("Name", Test_Input.first);
        Input->Add_Child("Value", Test_Input.second);
    }
}

//---------------------------------------------------------------------------
static bool ItemResult_Add(Node* ItemResults, const ebuqc_test& Test)
{
    const auto& Item=EbuQc_Items[Test.Item];
    size_t Counts[Conformance_Max]={};
    bool HasMore[Conformance_Max]={};
    for (const auto& Message : Test.Messages)
    {
        if (Message_IsMore(Message))
            HasMore[Message.Level]=true;
        else
            Counts[Message.Level]++;
    }
    const auto IsValid=!Counts[Conformance_Error] && !HasMore[Conformance_Error];

    auto Node_ItemResult=ItemResults->Add_Child("ItemResult");
    Node_ItemResult->Add_Child("EBUQCID", string(Item.EBUQCID));
    Node_ItemResult->Add_Child("EBUQCName", string(Item.EBUQCName));
    Node_ItemResult->Add_Child("EBUQCVersion", string(Item.EBUQCVersion));
    Node_ItemResult->Add_Child("InstanceId", Test.InstanceId);
    Node_ItemResult->Add_Child("AnalysisMethodUsed", string(Item.AnalysisMethod));
    Node_ItemResult->Add_Child("ExecutionStatus", string("complete"));
    if (!Test.IsReport)
        Node_ItemResult->Add_Child("CheckResult", string(IsValid?"true":"false"));
    string Description;
    static const char* const Count_Names[][2]={ { "error", "errors" }, { "warning", "warnings" }, { "information message", "information messages" } };
    for (size_t Level=0; Level<Conformance_Max; Level++)
        if (Counts[Level] || HasMore[Level])
        {
            if (!Description.empty())
                Description+=", ";
            Description+=to_string(Counts[Level])+' '+Count_Names[Level][Counts[Level]!=1];
            if (HasMore[Level])
                Description+=" (and more, not listed)";
        }
    Node_ItemResult->Add_Child("ResultDescription", Test.IsReport?string("Value read, not checked"):(Description.empty()?string("No conformance message"):Description));
    if (!Test.Messages.empty())
        Node_ItemResult->Add_Child("MaxSeverity", string(MaxSeverity));
    Node_ItemResult->Add_Child("DetectionMethod", string("automatic"));

    //Outputs of the catalogue
    auto Outputs=Node_ItemResult->Add_Child("Outputs");
    if (Item.Output_Format)
        Output_Add(Outputs, Item.Output_Format, Test.Format);
    if (Item.Output_Valid)
        Output_Add(Outputs, Item.Output_Valid, IsValid?"true":"false");
    if (Item.Output_Errors)
    {
        string Errors;
        for (const auto& Message : Test.Messages)
            if (Message.Level==Conformance_Error)
            {
                if (!Errors.empty())
                    Errors+='\n';
                Errors+=Message_Summary(Message);
            }
        Output_Add(Outputs, Item.Output_Errors, Errors);
    }
    for (const auto& Test_Output : Test.Outputs)
        Output_Add(Outputs, Test_Output.first, Test_Output.second);

    //Vendor specific outputs, one per message
    map<string, size_t> Names;
    for (const auto& Message : Test.Messages)
        Message_Outputs(Outputs, Message, Item.EBUQCID, Names);

    return IsValid;
}

//***************************************************************************
// Items of the messages
//***************************************************************************

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
static string Arg_Get(const conformance::data& Data, const char* Name)
{
    for (const auto& Arg : Data.Args)
        if (Arg.first==Name)
            return Arg.second;
    return string();
}

//---------------------------------------------------------------------------
static bool Item_IsAdm(ebuqc_item_id Item)
{
    return Item>=Item_AdmProfileLevel && Item<=Item_AdmTrackFormatCount;
}

//---------------------------------------------------------------------------
// Item of a message, Place_Item (the item of its place) if it has none. ADM items are used only for a stream with ADM
// metadata (their Inputs and Outputs come from it), the messages are in the item of their place else.
static ebuqc_item_id Message_Item_Get(const ebuqc_message& Message, ebuqc_item_id Place_Item, bool Adm)
{
    if (!Message.HasData)
        return Place_Item;
    for (const auto& Line : EbuQc_MessageItems)
        if (Message.Data.Name==Line.Name && (!*Line.Argument || Arg_Get(Message.Data, Line.Argument)==Line.Value))
        {
            const auto Item=Item_Find(Line.Item);
            if (Item==Item_Max || (!Adm && Item_IsAdm(Item)))
                return Place_Item;
            return Item;
        }
    return Place_Item;
}

//---------------------------------------------------------------------------
// Test of an item for a track, created if requested
static ebuqc_test* Test_Get(vector<ebuqc_test>& Tests, ebuqc_item_id Item, const string& Track, bool Create)
{
    for (auto& Test : Tests)
        if (Test.Item==Item && Test.Track==Track)
            return &Test;
    if (!Create)
        return nullptr;
    Tests.emplace_back();
    Tests.back().Item=Item;
    Tests.back().Track=Track;
    return &Tests.back();
}

//---------------------------------------------------------------------------
// Messages having an item different from the one of their place are moved to a test of this item, for the same track
static void Messages_Route(ebuqc_test& Test, vector<ebuqc_test>& Tests, bool Adm)
{
    vector<ebuqc_message> Messages;
    for (auto& Message : Test.Messages)
    {
        const auto Item=Message_Item_Get(Message, Test.Item, Adm);
        if (Item==Test.Item)
            Messages.push_back(std::move(Message));
        else
            Test_Get(Tests, Item, Test.Track, true)->Messages.push_back(std::move(Message));
    }
    Test.Messages=std::move(Messages);
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// ADM
//***************************************************************************

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
// ADM version as in the ADM catalogue items (version attribute of audioFormatExtended, e.g. "ITU-R_BS.2076-2")
static string Adm_Version(const string& Version)
{
    if (Version.empty() || Version.find_first_not_of("0123456789")!=string::npos)
        return Version;
    return "ITU-R_BS.2076-"+Version;
}

//---------------------------------------------------------------------------
// ADM version of an audio stream ("ADM, Version 2", not the one of "S-ADM, Version 1"), empty if it has no ADM metadata
static string Adm_Version_Get(MediaInfo_Internal &MI, size_t StreamPos)
{
    const auto Metadata_Format=MI.Get(Stream_Audio, StreamPos, __T("Metadata_Format")).To_UTF8();
    static const char Version_Prefix[]="ADM, Version ";
    auto Version_Pos=Metadata_Format.find(Version_Prefix);
    while (Version_Pos!=string::npos && Version_Pos && Metadata_Format[Version_Pos-1]=='-')
        Version_Pos=Metadata_Format.find(Version_Prefix, Version_Pos+1);
    if (Version_Pos==string::npos)
        return string();
    Version_Pos+=sizeof(Version_Prefix)-1;
    return Adm_Version(Metadata_Format.substr(Version_Pos, Metadata_Format.find_first_of(", ", Version_Pos)-Version_Pos));
}

//---------------------------------------------------------------------------
// ADM metadata of an audio stream: Inputs and Outputs of the ADM items of the catalogue for its profiles, its version
// and its element counts, in the tests having the messages about them (see Messages_Route()). Without message the value
// is only reported, no Input: nothing says that MediaInfo has a constraint for it
static void Adm_Tests(MediaInfo_Internal &MI, size_t StreamPos, const string& Version, const string& Track, vector<ebuqc_test>& Tests)
{
    //Profiles
    string Profiles;
    for (size_t i=0;; i++)
    {
        const auto Profile=MI.Get(Stream_Audio, StreamPos, Ztring().From_UTF8("AdmProfile AdmProfile"+to_string(i))).To_UTF8();
        if (Profile.empty())
            break;
        if (!Profiles.empty())
            Profiles+='\n';
        Profiles+=Profile;
    }
    if (Profiles.empty())
        Profiles=MI.Get(Stream_Audio, StreamPos, __T("AdmProfile")).To_UTF8();

    //Profile & Level, when there is a profile (the profiles signaled are the ones the stream is checked against)
    if (auto Test_Profile=Test_Get(Tests, Item_AdmProfileLevel, Track, !Profiles.empty()))
    {
        Test_Profile->IsReport=Test_Profile->Messages.empty();
        if (!Test_Profile->IsReport)
            Test_Profile->Inputs.emplace_back("ProfilesAndLevelsExpected", Profiles.empty()?string("ADM_ITU2076"):Profiles);
        Test_Profile->Outputs.emplace_back("ProfilesAndLevels", Profiles);
    }

    //Version, the expected one is in the messages, or is the read one if they do not have it
    auto& Test_Version=*Test_Get(Tests, Item_AdmVersion, Track, true);
    Test_Version.IsReport=Test_Version.Messages.empty();
    vector<string> Versions_Expected;
    for (const auto& Message : Test_Version.Messages)
    {
        bool HasExpected=false;
        for (const auto& Arg : Message.Data.Args)
            if (!Arg.first.compare(0, 8, "expected"))
            {
                Versions_Expected.push_back(Adm_Version(Arg.second));
                HasExpected=true;
            }
        if (!HasExpected && !Message.Data.Expected.empty())
            Versions_Expected.push_back(Adm_Version(Message.Data.Expected));
    }
    if (Versions_Expected.empty())
        Versions_Expected.push_back(Version);
    string Versions;
    for (const auto& Version_Expected : Versions_Expected)
        if (('\n'+Versions+'\n').find('\n'+Version_Expected+'\n')==string::npos)
        {
            if (!Versions.empty())
                Versions+='\n';
            Versions+=Version_Expected;
        }
    if (!Test_Version.IsReport)
        Test_Version.Inputs.emplace_back("ADMVersionExpected", Versions);
    Test_Version.Outputs.emplace_back("ADMVersion", Version);

    //Counts, when a limit is not met (the count and the limit are known from the message) and the programme count when there is a profile
    for (const auto& Count : EbuQc_AdmCounts)
    {
        string Min, Max, Actual;
        auto Test_Count=Test_Get(Tests, Count.Item, Track, false);
        if (Test_Count)
        {
            for (const auto& Message : Test_Count->Messages)
            {
                auto& Limit=Message.Data.Name.find("LessThan")!=string::npos?Min:Max;
                if (Limit.empty())
                    Limit=Arg_Get(Message.Data, "expected");
                if (Actual.empty())
                    Actual=Arg_Get(Message.Data, "actual");
            }
        }
        else if (Count.Item==Item_AdmProgrammeCount && !Profiles.empty())
        {
            Actual=MI.Get(Stream_Audio, StreamPos, __T("NumberOfProgrammes")).To_UTF8();
            if (!Actual.empty())
                Test_Count=Test_Get(Tests, Count.Item, Track, true);
        }
        if (!Test_Count)
            continue;
        Test_Count->IsReport=Test_Count->Messages.empty();
        const string Name(Count.Name);
        if (!Min.empty())
            Test_Count->Inputs.emplace_back(Name+"CountMinExpected", Min);
        if (!Max.empty())
            Test_Count->Inputs.emplace_back(Name+"CountMaxExpected", Max);
        Test_Count->Outputs.emplace_back(Name+"Count", Actual);
    }
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
Ztring Export_EbuQc::Transform(MediaInfo_Internal &MI)
{
    const auto HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    const auto DateTime=DateTime_Now();

    //Tests
    vector<ebuqc_test> Tests;
    if (MI.Count_Get(Stream_General))
    {
        const auto Format=MI.Get(Stream_General, 0, General_Format).To_UTF8();
        ebuqc_test Test;
        Test.Item=Place_Item_Get(Stream_General, Format);
        Test.Format=Format=="MXF"?string("ST377-1"):Format;
        ebuqc_messages_reader::Get(MI, Stream_General, 0, Test.Messages);
        for (const auto StreamKind : { Stream_Other, Stream_Menu })
            for (size_t StreamPos=0; StreamPos<MI.Count_Get(StreamKind); StreamPos++)
                ebuqc_messages_reader::Get(MI, StreamKind, StreamPos, Test.Messages, Track_Get(MI, StreamKind, StreamPos));
        vector<ebuqc_test> Tests_Items;
        #if MEDIAINFO_CONFORMANCE
            Messages_Route(Test, Tests_Items, false);
        #endif //MEDIAINFO_CONFORMANCE
        Tests.push_back(std::move(Test));
        for (auto& Test_Item : Tests_Items)
            Tests.push_back(std::move(Test_Item));
    }
    for (const auto StreamKind : { Stream_Video, Stream_Audio, Stream_Text, Stream_Image })
        for (size_t StreamPos=0; StreamPos<MI.Count_Get(StreamKind); StreamPos++)
        {
            ebuqc_test Test;
            Test.Track=Track_Get(MI, StreamKind, StreamPos);
            Test.Format=MI.Get(StreamKind, StreamPos, __T("Format")).To_UTF8();
            Test.Item=Place_Item_Get(StreamKind, Test.Format);
            ebuqc_messages_reader::Get(MI, StreamKind, StreamPos, Test.Messages);
            vector<ebuqc_test> Tests_Items; //Tests of the items of the messages not in the item of their place, and ADM items
            #if MEDIAINFO_CONFORMANCE
                const auto Adm_Version=StreamKind==Stream_Audio?Adm_Version_Get(MI, StreamPos):string();
                Messages_Route(Test, Tests_Items, !Adm_Version.empty());
                if (!Adm_Version.empty())
                    Adm_Tests(MI, StreamPos, Adm_Version, Test.Track, Tests_Items);
                stable_sort(Tests_Items.begin(), Tests_Items.end(), [](const ebuqc_test& A, const ebuqc_test& B) { return A.Item<B.Item; });
            #endif //MEDIAINFO_CONFORMANCE
            Tests.push_back(std::move(Test));
            for (auto& Test_Item : Tests_Items)
                Tests.push_back(std::move(Test_Item));
        }
    for (auto& Test : Tests)
        Test.InstanceId=Uuid_Create();

    //Content
    string ContentId;
    if (MI.Count_Get(Stream_General))
    {
        if (HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_CompleteName))
            ContentId=MI.Get(Stream_General, 0, General_FileNameExtension).To_UTF8();
        else
            ContentId=MI.Get(Stream_General, 0, General_CompleteName).To_UTF8();
    }
    const auto ContentId_Add=[&](Node* Parent)
    {
        Parent->Add_Child("ContentId")->Add_Child("ContentIdentifier")->Add_Child("ID", ContentId);
    };

    //Report
    Node Node_Report("Report");
    Node_Report.Add_Attribute("xmlns", "tag:qc.ebu.ch,2026-04");
    Node_Report.Add_Child("ReportId", Uuid_Create());
    Node_Report.Add_Child("ExecutionStatus", string(Tests.empty()?"error":"complete"));
    if (Tests.empty())
        Node_Report.Add_Child("ErrorDescription", string("The file could not be parsed"));
    auto Node_CheckResult=Tests.empty()?nullptr:Node_Report.Add_Child("CheckResult");
    ContentId_Add(&Node_Report);
    Node_Report.Add_Child("LastModifiedDateTime", DateTime);
    auto Node_ToolInformation=Node_Report.Add_Child("ToolInformation");
    const string Url=string("http")+(MediaInfoLib::Config.Https_Get()?"s":"")+"://mediaarea.net/MediaInfo";
    Node_ToolInformation->Add_Child("ToolID", Url);
    Node_ToolInformation->Add_Child("ToolName", string("MediaInfoLib"));
    Node_ToolInformation->Add_Child("Vendor", string("MediaArea"));
    if (!HideEnvironment)
        Node_ToolInformation->Add_Child("Version", MediaInfoLib::Config.Info_Version_Get().SubString(__T(" - v"), Ztring()).To_UTF8());

    //Profile
    auto Node_Profile=Node_Report.Add_Child("Profile");
    Node_Profile->Add_Child("ID", Uuid_Create());
    Node_Profile->Add_Child("Name", string("MediaInfo conformance checks"));
    ContentId_Add(Node_Profile);
    if (!Tests.empty())
        Node_Profile->Add_Child("CheckResultRule", string("AND"));
    Node_Profile->Add_Child("Description", string("Conformance of the file and of its streams to the specifications of their formats, as checked by MediaInfoLib"));
    Node_Profile->Add_Child("Scopes");
    auto Node_Items=Node_Profile->Add_Child("Items");
    for (const auto& Test : Tests)
        Item_Add(Node_Items, Test);
    Node_Profile->Add_Child("ItemDefinitions");

    //Results
    auto Node_ItemResults=Node_Report.Add_Child("ItemResults");
    bool IsValid=true;
    for (const auto& Test : Tests)
        if (!ItemResult_Add(Node_ItemResults, Test))
            IsValid=false;
    if (Node_CheckResult)
        Node_CheckResult->Value=IsValid?"true":"false";

    Ztring ToReturn;
    ToReturn.From_UTF8(To_XML(Node_Report, 0, true, true));

    //Carriage return
    if (MediaInfoLib::Config.LineSeparator_Get()!=__T("\n"))
        ToReturn.FindAndReplace(__T("\n"), MediaInfoLib::Config.LineSeparator_Get(), 0, Ztring_Recursive);

    return ToReturn;
}

//***************************************************************************
// HTML cards
//***************************************************************************

//---------------------------------------------------------------------------
// Style of the cards, in the head of the HTML output: the cards next to the text of the message
const char* Export_EbuQc::Html_Style()
{
    return
        "      .EbuQc { display: flex; justify-content: space-between; align-items: center; gap: 8px; }\n"
        "      .EbuQcCard { flex: none; }\n"
        "      .EbuQcCard img { display: block; }\n";
}

//---------------------------------------------------------------------------
static string Html_Escape(const char* Value)
{
    string Result;
    for (; *Value; Value++)
        switch (*Value)
        {
            case '&': Result+="&amp;"; break;
            case '<': Result+="&lt;"; break;
            case '>': Result+="&gt;"; break;
            case '"': Result+="&quot;"; break;
            default : Result+=*Value;
        }
    return Result;
}

//---------------------------------------------------------------------------
// Cards of the items of the messages of a field, the items of the EBU QC output, one card per item; empty if the field
// is not a conformance message. A card is the picture of the card of the version of the item used drawn by qc.ebu.io
// (278x386 pixels, shown at 180x250), linked to the page of this version.
Ztring Export_EbuQc::Html_Cards(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, size_t Pos)
{
    vector<ebuqc_message> Messages;
    ebuqc_messages_reader::Get(MI, StreamKind, StreamPos, Messages, string(), Pos, Pos+1);
    if (Messages.empty())
        return Ztring();

    //Items
    vector<ebuqc_item_id> Items;
    const auto Place_Item=Place_Item_Get(MI, StreamKind, StreamPos);
    #if MEDIAINFO_CONFORMANCE
        const auto Adm=StreamKind==Stream_Audio && !Adm_Version_Get(MI, StreamPos).empty();
        for (const auto& Message : Messages)
        {
            const auto Item=Message_Item_Get(Message, Place_Item, Adm);
            if (find(Items.begin(), Items.end(), Item)==Items.end())
                Items.push_back(Item);
        }
    #else //MEDIAINFO_CONFORMANCE
        Items.push_back(Place_Item); //Text only messages, in the item of their place
    #endif //MEDIAINFO_CONFORMANCE

    //Cards
    string Result;
    for (const auto Item : Items)
    {
        const auto& Item_Info=EbuQc_Items[Item];
        string Version(Item_Info.EBUQCVersion); //"4.0" in the URL of a version is "4-0-0"
        if (count(Version.begin(), Version.end(), '.')==1)
            Version+=".0";
        replace(Version.begin(), Version.end(), '.', '-');
        const auto Url=string("https://qc.ebu.io/items/")+Item_Info.EBUQCID+"/versions/"+Version+'/';
        Result+="            <a class=\"EbuQcCard\" href=\""+Url+"\"><img src=\""+Url+"image/card/small/\" width=\"180\" height=\"250\" alt=\""+Item_Info.EBUQCID+" v"+Item_Info.EBUQCVersion+' '+Html_Escape(Item_Info.EBUQCName)+"\"></a>\n";
    }
    return Ztring().From_UTF8(Result);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
