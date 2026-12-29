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
#if defined(MEDIAINFO_EBUCORE_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_EbuCorePlus.h"
#include "MediaInfo/Export/Export_EbuCore.h"
#include "MediaInfo/File__Analyse_Automatic.h"
#include "MediaInfo/OutputHelpers.h"
#include <ctime>
#include <string>
#include <utility>
#include <vector>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern MediaInfo_Config Config;
//---------------------------------------------------------------------------

//***************************************************************************
// JSON-LD tree
//***************************************************************************

namespace
{

//---------------------------------------------------------------------------
class jnode
{
public:
    enum kind
    {
        Kind_Object,
        Kind_Array,
        Kind_String,
        Kind_Literal, // Number or boolean, written as is
    };

    explicit jnode(kind Kind_=Kind_Object) : Kind(Kind_) {}
    jnode(kind Kind_, const string& Value_) : Kind(Kind_), Value(Value_) {}
    jnode(const jnode&) = delete;
    jnode& operator=(const jnode&) = delete;
    ~jnode()
    {
        for (size_t i=0; i<Members.size(); i++)
            delete Members[i].second;
        for (size_t i=0; i<Items.size(); i++)
            delete Items[i];
    }

    kind Kind;
    string Value;
    vector<pair<string, jnode*> > Members;
    vector<jnode*> Items;

    // Member with this key, if any
    jnode* Find(const string& Key) const
    {
        for (size_t i=0; i<Members.size(); i++)
            if (Members[i].first==Key)
                return Members[i].second;
        return nullptr;
    }

    // Add a value; a second value with the same key makes an array
    jnode* Set(const string& Key, jnode* Child)
    {
        jnode* Existing=Find(Key);
        if (!Existing)
        {
            Members.emplace_back(Key, Child);
            return Child;
        }
        if (Existing->Kind!=Kind_Array)
        {
            jnode* Array=new jnode(Kind_Array);
            Array->Items.push_back(Existing);
            for (size_t i=0; i<Members.size(); i++)
                if (Members[i].first==Key)
                    Members[i].second=Array;
            Existing=Array;
        }
        Existing->Items.push_back(Child);
        return Child;
    }

    // Add an object, with its @type
    jnode* Object(const string& Key, const char* Type=nullptr)
    {
        jnode* Child=Set(Key, new jnode(Kind_Object));
        if (Type)
            Child->String("@type", string(Type));
        return Child;
    }

    // Add an object in an array, even if it is alone
    jnode* ArrayItem(const string& Key, const char* Type=nullptr)
    {
        jnode* Array=Find(Key);
        if (!Array)
            Array=Set(Key, new jnode(Kind_Array));
        jnode* Child=new jnode(Kind_Object);
        Array->Items.push_back(Child);
        if (Type)
            Child->String("@type", string(Type));
        return Child;
    }

    void String(const string& Key, const string& Value_)
    {
        if (!Value_.empty())
            Set(Key, new jnode(Kind_String, Value_));
    }
    void Literal(const string& Key, const string& Value_)
    {
        if (!Value_.empty())
            Set(Key, new jnode(Kind_Literal, Value_));
    }
    void Boolean(const string& Key, bool Value_)
    {
        Literal(Key, Value_?"true":"false");
    }
    void Typed(const string& Key, const string& Value_, const char* Type)
    {
        if (Value_.empty())
            return;
        jnode* Child=Object(Key);
        Child->String("@value", Value_);
        Child->String("@type", string(Type));
    }

    bool Empty() const
    {
        return Members.empty() && Items.empty();
    }
};

//---------------------------------------------------------------------------
void ToJson(string& Out, const jnode& Node, size_t Level)
{
    switch (Node.Kind)
    {
        case jnode::Kind_String:
            Out+='"';
            Out+=JSON_Encode(Node.Value);
            Out+='"';
            return;
        case jnode::Kind_Literal:
            Out+=Node.Value;
            return;
        case jnode::Kind_Array:
            Out+='[';
            for (size_t i=0; i<Node.Items.size(); i++)
            {
                Out+=i?",\n":"\n";
                Out.append((Level+1)*2, ' ');
                ToJson(Out, *Node.Items[i], Level+1);
            }
            Out+='\n';
            Out.append(Level*2, ' ');
            Out+=']';
            return;
        case jnode::Kind_Object:
            Out+='{';
            for (size_t i=0; i<Node.Members.size(); i++)
            {
                Out+=i?",\n":"\n";
                Out.append((Level+1)*2, ' ');
                Out+='"';
                Out+=JSON_Encode(Node.Members[i].first);
                Out+="\": ";
                ToJson(Out, *Node.Members[i].second, Level+1);
            }
            Out+='\n';
            Out.append(Level*2, ' ');
            Out+='}';
            return;
    }
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
// JSON number grammar, so the value can be written without quotes
bool IsJsonNumber(const string& Value)
{
    size_t i=0;
    const size_t Size=Value.size();
    if (i<Size && Value[i]=='-')
        i++;
    if (i>=Size || Value[i]<'0' || Value[i]>'9')
        return false;
    if (Value[i]=='0')
        i++;
    else
        while (i<Size && Value[i]>='0' && Value[i]<='9')
            i++;
    if (i<Size && Value[i]=='.')
    {
        i++;
        if (i>=Size || Value[i]<'0' || Value[i]>'9')
            return false;
        while (i<Size && Value[i]>='0' && Value[i]<='9')
            i++;
    }
    if (i<Size && (Value[i]=='e' || Value[i]=='E'))
    {
        i++;
        if (i<Size && (Value[i]=='+' || Value[i]=='-'))
            i++;
        if (i>=Size || Value[i]<'0' || Value[i]>'9')
            return false;
        while (i<Size && Value[i]>='0' && Value[i]<='9')
            i++;
    }
    return i==Size;
}

//---------------------------------------------------------------------------
// Number, or numbers if MediaInfo lists several values ("48000 / 24000"), else string
void Number(jnode* Parent, const string& Key, const string& Value)
{
    if (Value.empty())
        return;
    string Value8=Value;
    vector<string> Parts;
    for (size_t Begin=0;;)
    {
        size_t End=Value8.find(" / ", Begin);
        Parts.push_back(Value8.substr(Begin, End==string::npos?string::npos:End-Begin));
        if (End==string::npos)
            break;
        Begin=End+3;
    }
    for (size_t i=0; i<Parts.size(); i++)
        if (!IsJsonNumber(Parts[i]))
        {
            Parent->String(Key, Value8);
            return;
        }
    for (size_t i=0; i<Parts.size(); i++)
        Parent->Literal(Key, Parts[i]);
}

//---------------------------------------------------------------------------
void Number_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, size_t Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Number(Parent, Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}
void Number_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, const char* Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Number(Parent, Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}

//---------------------------------------------------------------------------
void String_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, size_t Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Parent->String(Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}
void String_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, const char* Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Parent->String(Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}

//---------------------------------------------------------------------------
// Boolean if the value is yes/no or true/false (any case), else string (e.g. AS-11 "Not tested")
void Boolean(jnode* Parent, const string& Key, const string& Value)
{
    if (Value.empty())
        return;
    string Value_Lower(Value);
    Value_Lower=Text_LowerCase(Value_Lower);
    if (Value_Lower=="yes" || Value_Lower=="true")
        Parent->Boolean(Key, true);
    else if (Value_Lower=="no" || Value_Lower=="false")
        Parent->Boolean(Key, false);
    else
        Parent->String(Key, Value);
}

//---------------------------------------------------------------------------
void Boolean_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, size_t Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Boolean(Parent, Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}
void Boolean_IfNotEmpty(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, const char* Field, const string& Key)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    Boolean(Parent, Key, MI.Retrieve(StreamKind, StreamPos, Field).To_UTF8());
}

//---------------------------------------------------------------------------
// ec:Identifier with ec:identifierValue
jnode* Identifier(jnode* Parent, const string& Key, const string& Value)
{
    if (Value.empty())
        return nullptr;
    jnode* Child=Parent->Object(Key, "ec:Identifier");
    Child->String("ec:identifierValue", Value);
    return Child;
}

//---------------------------------------------------------------------------
// skos:Concept based class (ec:Format and its sub-classes, ec:TrackPurpose...) with its label
jnode* Concept(jnode* Parent, const string& Key, const char* Type, const string& Label)
{
    if (Label.empty())
        return nullptr;
    jnode* Child=Parent->Object(Key, Type);
    Child->String("skos:prefLabel", Label);
    return Child;
}

//---------------------------------------------------------------------------
// ec:Language with its code
void Language(jnode* Parent, const string& Key, const string& Code)
{
    if (Code.empty())
        return;
    jnode* Child=Parent->Object(Key, "ec:Language");
    Child->String("skos:notation", Code);
}

//---------------------------------------------------------------------------
// Size of the language prefix of a MediaInfo text ("en:" in "en:Chapter 1"), 0 if none
size_t LanguagePrefix_Size(const string& Value)
{
    size_t i=0;
    while (i<Value.size() && Value[i]>='a' && Value[i]<='z')
        i++;
    if (i<2 || i>3)
        return 0;
    if (i<Value.size() && Value[i]=='-')
    {
        i++;
        while (i<Value.size() && ((Value[i]>='a' && Value[i]<='z') || (Value[i]>='A' && Value[i]<='Z') || (Value[i]>='0' && Value[i]<='9') || Value[i]=='-'))
            i++;
    }
    if (i>=Value.size() || Value[i]!=':' || i+1>=Value.size())
        return 0;
    return i+1;
}

//---------------------------------------------------------------------------
// Text, as JSON-LD language-tagged strings if MediaInfo shows the languages ("en:Chapter 1 - fr:Chapitre 1")
void LangString(jnode* Parent, const string& Key, const string& Value)
{
    if (Value.empty())
        return;
    vector<string> Parts;
    for (size_t Begin=0;;)
    {
        size_t End=Value.find(" - ", Begin);
        Parts.push_back(Value.substr(Begin, End==string::npos?string::npos:End-Begin));
        if (End==string::npos)
            break;
        Begin=End+3;
    }
    for (size_t i=0; i<Parts.size(); i++)
        if (!LanguagePrefix_Size(Parts[i]))
        {
            //Not a list of texts per language
            Parts.clear();
            Parts.push_back(Value);
            break;
        }
    for (size_t i=0; i<Parts.size(); i++)
    {
        size_t Prefix=LanguagePrefix_Size(Parts[i]);
        if (!Prefix)
        {
            Parent->String(Key, Parts[i]);
            continue;
        }
        jnode* Child=Parent->Object(Key);
        Child->String("@value", string(Parts[i].substr(Prefix)));
        Child->String("@language", string(Parts[i].substr(0, Prefix-1)));
    }
}

//---------------------------------------------------------------------------
// ec:MimeType from the Internet media type
void MimeType(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    const string Value=MI.Retrieve(StreamKind, StreamPos, "InternetMediaType").To_UTF8();
    if (Value.empty())
        return;
    jnode* Child=Parent->Object("ec:hasMimeType", "ec:MimeType");
    Child->String("skos:notation", Value);
}

//---------------------------------------------------------------------------
// Hash values, one sub-property of ec:hashValue per algorithm
void Hashes(jnode* Parent, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    static const char* const Names[][2]=
    {
        { "MD5", "mi:md5" },
        { "SHA-1", "mi:sha1" },
        { "SHA-224", "mi:sha224" },
        { "SHA-256", "mi:sha256" },
        { "SHA-384", "mi:sha384" },
        { "SHA-512", "mi:sha512" },
    };
    for (size_t i=0; i<sizeof(Names)/sizeof(Names[0]); i++)
    {
        //Computed by MediaInfo on the whole file (--File_Hash), else stored in the file
        string Value;
        if (StreamKind==Stream_General)
            Value=MI.Retrieve(StreamKind, StreamPos, string(Names[i][0])+"_Generated").To_UTF8();
        if (Value.empty())
            Value=MI.Retrieve(StreamKind, StreamPos, Names[i][0]).To_UTF8();
        Parent->String(Names[i][1], Value);
    }
}

//---------------------------------------------------------------------------
// Ancillary data (SMPTE ST 291) identification of what MediaInfo finds, from the ancillary data parser
struct anc_info
{
    const char* Standard; // Muxing mode after "Ancillary data / "
    const char* Format; // Format of the stream, if the standard has several data identifiers
    int8u DID;
    int8u SDID; // 0 if several are possible
};
const anc_info Anc_Infos[]=
{
    { "CDP", nullptr, 0x61, 0x01 },
    { "SMPTE ST 334", "EIA-608", 0x61, 0x02 },
    { "SMPTE ST 334", "Program description", 0x62, 0x01 },
    { "SMPTE ST 334", "Data broadcast", 0x62, 0x02 },
    { "SMPTE ST 334", "VBI data", 0x62, 0x03 },
    { "SMPTE ST 353", nullptr, 0x08, 0x0C },
    { "SMPTE ST 305", nullptr, 0x40, 0x01 },
    { "SMPTE ST 348", nullptr, 0x40, 0x02 },
    { "SMPTE ST 427", nullptr, 0x40, 0x00 },
    { "SMPTE ST 352", nullptr, 0x41, 0x01 },
    { "SMPTE ST 2016", nullptr, 0x41, 0x06 },
    { "SMPTE ST 2010", nullptr, 0x41, 0x07 },
    { "SMPTE ST 2031", nullptr, 0x41, 0x08 },
    { "OP-47 / SDP", nullptr, 0x43, 0x02 },
    { "OP-47 / Multipacket", nullptr, 0x43, 0x03 },
    { "RDD 18", nullptr, 0x43, 0x05 },
    { "SMPTE RP 223", nullptr, 0x44, 0x44 },
    { "SMPTE ST 2020", nullptr, 0x45, 0x00 },
    { "SMPTE ST 2051", nullptr, 0x46, 0x01 },
    { "RDD 8", nullptr, 0x50, 0x01 },
    { "CCIS", nullptr, 0x5F, 0x00 },
    { "SMPTE RP 188", nullptr, 0x60, 0x60 },
    { "SMPTE RP 196", "LTC", 0x64, 0x64 },
    { "SMPTE RP 196", "VITC", 0x64, 0x7F },
};

//---------------------------------------------------------------------------
// ec:AncillaryData properties of a stream carried in ancillary data, false if it is not
bool Ancillary(jnode* Track, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    const string MuxingMode=MI.Retrieve(StreamKind, StreamPos, "MuxingMode").To_UTF8();
    size_t Anc_Pos=MuxingMode.find("Ancillary data");
    if (Anc_Pos==string::npos)
        return false;
    Track->String("@type", string("ec:AncillaryData"));

    //Format of the ancillary data
    string Standard;
    if (MuxingMode.compare(Anc_Pos+14, 3, " / ")==0)
        Standard=MuxingMode.substr(Anc_Pos+17);
    Concept(Track, "ec:hasAncillaryDataFormat", "ec:AncillaryDataFormat", Standard);

    //Data identifiers
    const string Standard8=Standard;
    const string Format8=MI.Retrieve(StreamKind, StreamPos, "Format").To_UTF8();
    for (size_t i=0; i<sizeof(Anc_Infos)/sizeof(Anc_Infos[0]); i++)
        if (Standard8==Anc_Infos[i].Standard && (!Anc_Infos[i].Format || Format8==Anc_Infos[i].Format))
        {
            Track->Literal("ec:DID", to_string(Anc_Infos[i].DID));
            if (Anc_Infos[i].SDID)
                Track->Literal("ec:SDID", to_string(Anc_Infos[i].SDID));
            break;
        }

    //Wrapping types (SMPTE ST 436-1), before "Ancillary data" in the muxing mode ("VANC field 1 / Ancillary data / CDP")
    static const char* const WrappingTypes[][2]=
    {
        { "VANC frame", "0x01" },
        { "VANC field 1", "0x02" },
        { "VANC field 2", "0x03" },
        { "VANC progressive frame", "0x04" },
        { "HANC frame", "0x11" },
        { "HANC field 1", "0x12" },
        { "HANC field 2", "0x13" },
        { "HANC progressive frame", "0x14" },
    };
    const string WrappingType=Anc_Pos>=3?MuxingMode.substr(0, Anc_Pos-3):string();
    for (size_t Begin=0; Begin<WrappingType.size();)
    {
        size_t End=WrappingType.find(" + ", Begin);
        if (End==string::npos)
            End=WrappingType.size();
        const string Name=string(WrappingType.substr(Begin, End-Begin));
        jnode* Child=Concept(Track, "ec:hasWrappingType", "ec:WrappingType", Name);
        for (size_t i=0; Child && i<sizeof(WrappingTypes)/sizeof(WrappingTypes[0]); i++)
            if (Name==WrappingTypes[i][0])
                Child->String("skos:notation", string(WrappingTypes[i][1]));
        Begin=End+3;
    }

    //Line number, in the ID ("Line9")
    const string ID=MI.Retrieve(StreamKind, StreamPos, "ID").To_UTF8();
    size_t Line_Pos=ID.find("Line");
    if (Line_Pos!=string::npos)
    {
        size_t End=Line_Pos+4;
        while (End<ID.size() && ID[End]>='0' && ID[End]<='9')
            End++;
        if (End>Line_Pos+4)
            Track->Literal("ec:lineNumber", string(ID.substr(Line_Pos+4, End-Line_Pos-4)));
    }
    return true;
}

//---------------------------------------------------------------------------
// Replace the @type of a node
void Type_Replace(jnode* Node, const char* Type)
{
    for (size_t i=0; i<Node->Members.size(); i++)
        if (Node->Members[i].first=="@type")
        {
            delete Node->Members[i].second;
            Node->Members[i].second=new jnode(jnode::Kind_String, Type);
        }
}

//---------------------------------------------------------------------------
// Display aspect ratio, as a value and as an image format ("16x9")
void AspectRatio(jnode* Track, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    const string AspectRatio=MI.Retrieve(StreamKind, StreamPos, "DisplayAspectRatio").To_UTF8();
    if (AspectRatio.empty())
        return;
    const string AspectRatio_String=MI.Retrieve(StreamKind, StreamPos, "DisplayAspectRatio/String").To_UTF8();
    const bool IsRatio=AspectRatio_String.find(':')!=string::npos;
    Track->String("ec:aspectRatio", IsRatio?AspectRatio_String:AspectRatio);
    if (IsRatio)
    {
        //Written as in the examples of the EBUCore+ ontology ("4x3", "16x9")
        string ImageFormat(AspectRatio_String);
        Text_Replace(ImageFormat, ":", "x");
        Concept(Track, "ec:hasImageFormat", "ec:ImageFormat", ImageFormat);
    }
}

//---------------------------------------------------------------------------
// ec:Format sub-class with its version
jnode* Format(jnode* Parent, const string& Key, const char* Type, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    jnode* Child=Concept(Parent, Key, Type, MI.Retrieve(StreamKind, StreamPos, "Format").To_UTF8());
    if (!Child)
        return nullptr;
    string Version=MI.Retrieve(StreamKind, StreamPos, "Format_Version").To_UTF8();
    if (!Version.empty())
    {
        Text_Replace(Version, "Version ", string());
        Identifier(Child, "ec:hasFormatVersionId", Version);
    }
    return Child;
}

//---------------------------------------------------------------------------
// EBU classification scheme term, as an identifier of the format
void Format_CS(jnode* Format_Node, int32u TermID, const char* CS, const string& Name)
{
    if (!Format_Node || !TermID)
        return;
    string TermID_String=to_string(TermID/10000);
    if (TermID%10000)
    {
        TermID_String+='.';
        TermID_String+=to_string((TermID%10000)/100);
        if (TermID%100)
        {
            TermID_String+='.';
            TermID_String+=to_string(TermID%100);
        }
    }
    jnode* Child=Format_Node->Object("ec:hasFormatId", "ec:Identifier");
    Child->String("ec:identifierValue", string("http://www.ebu.ch/metadata/cs/")+CS+".xml#"+TermID_String);
    Child->String("ec:name", Name);
}

//---------------------------------------------------------------------------
// ec:Codec sub-class from codec ID and commercial name
void Codec(jnode* Parent, const string& Key, const char* Type, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos)
{
    const string CodecID=MI.Retrieve(StreamKind, StreamPos, "CodecID").To_UTF8();
    const string Commercial=MI.Retrieve(StreamKind, StreamPos, "Format_Commercial_IfAny").To_UTF8();
    if (CodecID.empty() && Commercial.empty())
        return;
    jnode* Child=Parent->Object(Key, Type);
    Identifier(Child, "ec:hasIdentifier", CodecID);
    Child->String("ec:name", Commercial);
}

//---------------------------------------------------------------------------
// Track identifier, name and language
void Track_Common(jnode* Track, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, bool WithLanguage)
{
    Identifier(Track, "ec:hasIdentifier", MI.Retrieve(StreamKind, StreamPos, "ID").To_UTF8());
    Track->String("ec:name", MI.Retrieve(StreamKind, StreamPos, "Title").To_UTF8());
    if (WithLanguage)
        Language(Track, "ec:hasLanguage", MI.Retrieve(StreamKind, StreamPos, "Language").To_UTF8());
}

//---------------------------------------------------------------------------
// Bit rate mode in EBUCore terms
string BitRateMode(const string& Value)
{
    if (Value=="CBR")
        return "constant";
    if (Value=="VBR")
        return "variable";
    return Value;
}

//---------------------------------------------------------------------------
// ec:TimeCode
void TimeCode(jnode* Parent, const string& Key, const string& Value)
{
    if (Value.empty())
        return;
    jnode* Child=Parent->Object(Key, "ec:TimeCode");
    Child->String("ec:timecodeExpression", Value);
}

//---------------------------------------------------------------------------
bool IsDigits(const string& Value, size_t Begin, size_t Count)
{
    if (Begin+Count>Value.size())
        return false;
    for (size_t i=Begin; i<Begin+Count; i++)
        if (Value[i]<'0' || Value[i]>'9')
            return false;
    return true;
}

//---------------------------------------------------------------------------
// time:Instant from a MediaInfo date ("2020-01-31 12:34:56 UTC", "2020-01-31", "2020"...)
void Instant(jnode* Parent, const string& Key, const string& Value_)
{
    if (Value_.empty())
        return;
    string Value=Value_;
    jnode* Child=Parent->Object(Key, "time:Instant");

    // Time zone
    bool UTC=false;
    if (Value.size()>4 && Value.compare(0, 4, "UTC ")==0)
    {
        Value.erase(0, 4);
        UTC=true;
    }
    if (Value.size()>4 && Value.compare(Value.size()-4, 4, " UTC")==0)
    {
        Value.erase(Value.size()-4);
        UTC=true;
    }
    if (Value.size()>1 && Value[Value.size()-1]=='Z')
    {
        Value.erase(Value.size()-1);
        UTC=true;
    }
    string Offset;
    if (Value.size()>16+6 && (Value[Value.size()-6]=='+' || Value[Value.size()-6]=='-') && IsDigits(Value, Value.size()-5, 2) && Value[Value.size()-3]==':' && IsDigits(Value, Value.size()-2, 2))
    {
        Offset=Value.substr(Value.size()-6);
        Value.erase(Value.size()-6);
    }

    // Date
    bool IsYear=Value.size()>=4 && IsDigits(Value, 0, 4);
    bool IsYearMonth=IsYear && Value.size()>=7 && Value[4]=='-' && IsDigits(Value, 5, 2);
    bool IsDate=IsYearMonth && Value.size()>=10 && Value[7]=='-' && IsDigits(Value, 8, 2);
    if (IsYear && Value.size()==4)
        return Child->Typed("time:inXSDgYear", Value, "xsd:gYear");
    if (IsYearMonth && Value.size()==7)
        return Child->Typed("time:inXSDgYearMonth", Value, "xsd:gYearMonth");
    if (IsDate && Value.size()==10)
        return Child->Typed("time:inXSDDate", Value, "xsd:date");

    // Date and time
    if (IsDate && Value.size()>=19 && (Value[10]==' ' || Value[10]=='T') && IsDigits(Value, 11, 2) && Value[13]==':' && IsDigits(Value, 14, 2) && Value[16]==':' && IsDigits(Value, 17, 2))
    {
        size_t End=19;
        if (End<Value.size() && Value[End]=='.')
        {
            End++;
            while (End<Value.size() && Value[End]>='0' && Value[End]<='9')
                End++;
        }
        if (End==Value.size() && Value[Value.size()-1]!='.')
        {
            Value[10]='T';
            if (UTC)
                return Child->Typed("time:inXSDDateTimeStamp", Value+'Z', "xsd:dateTimeStamp");
            if (!Offset.empty())
                return Child->Typed("time:inXSDDateTimeStamp", Value+Offset, "xsd:dateTimeStamp");
            return Child->Typed("time:inXSDDateTime", Value, "xsd:dateTime");
        }
    }

    // Unknown format, kept as is
    Child->String("rdfs:label", Value_);
}

//---------------------------------------------------------------------------
// ISO 8601 duration from milliseconds
string IsoDuration(const string& Duration_ms)
{
    float64 DurationS=Variant::From_Text(Duration_ms).To_float64()/1000;
    if (Duration_ms.empty() || DurationS<0 || DurationS>=18446744073709551616.0) //Seconds as int64u
        return string();
    int64u Seconds=(int64u)DurationS;
    int64u DurationH=Seconds/(60*60);
    int64u DurationM=Seconds/60%60;
    DurationS-=Seconds; //Fractional part, exact
    DurationS+=Seconds%60;
    string Duration("PT");
    if (DurationH)
        Duration+=Ztring::ToZtring(DurationH).To_UTF8()+'H';
    if (DurationM)
        Duration+=Ztring::ToZtring(DurationM).To_UTF8()+'M';
    Duration+=Ztring::ToZtring(DurationS, 3).To_UTF8()+'S';
    return Duration;
}

//---------------------------------------------------------------------------
// Duration of a track, as time and as a count of frames or samples
void Track_Duration(jnode* Track, MediaInfo_Internal& MI, stream_t StreamKind, size_t StreamPos, const char* Count_Field)
{
    const string Duration=IsoDuration(MI.Retrieve(StreamKind, StreamPos, "Duration").To_UTF8());
    if (!Duration.empty())
        Track->Object("ec:hasDuration", "ec:NormalPlayTime")->String("ec:isoDuration", Duration);
    const string Count=MI.Retrieve(StreamKind, StreamPos, Count_Field).To_UTF8();
    if (!Count.empty() && IsJsonNumber(Count))
        Track->Object("ec:hasDuration", "ec:EditUnitCount")->Literal("ec:editUnitNumbering", Count);
}

//---------------------------------------------------------------------------
// Other stream position of a format
size_t Other_Find(MediaInfo_Internal& MI, const char* Format)
{
    size_t Pos=(size_t)-1;
    for (size_t i=0; i<MI.Count_Get(Stream_Other); i++)
        if (MI.Retrieve(Stream_Other, i, Other_Format)==Format)
            Pos=i;
    return Pos;
}

//---------------------------------------------------------------------------
string Other_Get(MediaInfo_Internal& MI, size_t Pos, const char* Field)
{
    if (Pos==(size_t)-1)
        return string();
    return MI.Retrieve(Stream_Other, Pos, Field).To_UTF8();
}

//***************************************************************************
// Streams
//***************************************************************************

//---------------------------------------------------------------------------
void Transform_Video(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos, size_t As11_UkDpp_Pos)
{
    jnode* Track=Parent->ArrayItem("ec:hasVideoTrack", "ec:VideoTrack");
    Track_Common(Track, MI, Stream_Video, StreamPos, false);
    Track->Literal("ec:videoTrackNumber", to_string(StreamPos+1));

    //Format
    jnode* Format_Node=Format(Track, "ec:hasVideoEncodingFormat", "ec:VideoEncodingFormat", MI, Stream_Video, StreamPos);
    int32u TermID=EbuCore_VideoCompressionCodeCS_termID(MI, StreamPos);
    if (TermID)
        Format_CS(Format_Node, TermID, "ebu_VideoCompressionCodeCS", VideoCompressionCodeCS_Name(TermID, MI, StreamPos));
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_Format_Profile, "ec:videoEncodingProfile");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_Format_Level, "ec:videoEncodingLevel");
    Codec(Track, "ec:hasVideoCodec", "ec:VideoCodec", MI, Stream_Video, StreamPos);
    MimeType(Track, MI, Stream_Video, StreamPos);
    Track_Duration(Track, MI, Stream_Video, StreamPos, "FrameCount");

    //Frame size (coded size if present, as in EBUCore 1.8)
    const string Width_Original=MI.Retrieve(Stream_Video, StreamPos, Video_Width_Original).To_UTF8();
    Number(Track, "ec:frameWidth", Width_Original.empty()?MI.Retrieve(Stream_Video, StreamPos, Video_Width).To_UTF8():Width_Original);
    const string Height_Original=MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).To_UTF8();
    Number(Track, "ec:frameHeight", Height_Original.empty()?MI.Retrieve(Stream_Video, StreamPos, Video_Height).To_UTF8():Height_Original);
    Number(Track, "mi:lines", Height_Original);

    //Frame rate, as a rational if known
    const string FrameRate_Num=MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Num).To_UTF8();
    const string FrameRate_Den=MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Den).To_UTF8();
    if (!FrameRate_Num.empty() && !FrameRate_Den.empty() && FrameRate_Den!="1")
        Track->String("ec:frameRate", FrameRate_Num+'/'+FrameRate_Den);
    else if (!FrameRate_Num.empty())
        Track->String("ec:frameRate", FrameRate_Num);
    else
        String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_FrameRate, "ec:frameRate");

    //Aspect ratio
    AspectRatio(Track, MI, Stream_Video, StreamPos);
    const string AFD=MI.Retrieve(Stream_Video, StreamPos, Video_ActiveFormatDescription).To_UTF8();
    if (!AFD.empty())
    {
        jnode* Child=Track->Object("ec:hasDisplayAspectRatio", "ec:ActiveFormatDescriptorCode");
        Child->String("skos:notation", AFD);
        Child->String("skos:prefLabel", MI.Retrieve(Stream_Video, StreamPos, Video_ActiveFormatDescription_String).To_UTF8());
    }

    //Bit rate
    Number_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_BitRate, "ec:videoBitRate");
    Number_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_BitRate_Maximum, "ec:videoBitRateMax");
    const string BitRate_Mode=MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Mode).To_UTF8();
    if (!BitRate_Mode.empty())
        Track->String("ec:videoBitRateMode", BitRateMode(BitRate_Mode));

    //Scan
    string ScanType=MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).To_UTF8();
    if (!ScanType.empty())
    {
        if (ScanType=="MBAFF")
            ScanType="Interlaced";
        ScanType=Text_LowerCase(ScanType);
        Track->String("ec:scanningFormat", ScanType);
    }
    string ScanOrder=MI.Retrieve(Stream_Video, StreamPos, Video_ScanOrder).To_UTF8();
    if (!ScanOrder.empty())
    {
        if (ScanOrder=="TFF")
            ScanOrder="top";
        else if (ScanOrder=="BFF")
            ScanOrder="bottom";
        else if (ScanOrder.find("Pulldown")!=string::npos)
            ScanOrder="pulldown";
        Track->String("mi:scanningOrder", ScanOrder);
    }

    //Picture
    Number_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_BitDepth, "ec:bitDepth");
    Concept(Track, "ec:hasStandard", "ec:Standard", MI.Retrieve(Stream_Video, StreamPos, Video_Standard).To_UTF8());
    Concept(Track, "ec:hasColourSpace", "ec:ColourSpace", MI.Retrieve(Stream_Video, StreamPos, Video_ColorSpace).To_UTF8());
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_ChromaSubsampling, "mi:ChromaSubsampling");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "colour_primaries", "mi:colour_primaries");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "transfer_characteristics", "mi:transfer_characteristics");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "matrix_coefficients", "mi:matrix_coefficients");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "colour_range", "mi:colour_range");
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_MultiView_Count).empty())
        Track->Boolean("mi:flag_3D", true);

    //GOP, N is the distance between 2 I-frames
    const string GOP=MI.Retrieve(Stream_Video, StreamPos, Video_Format_Settings_GOP).To_UTF8();
    if (!GOP.empty())
    {
        size_t N_Pos=GOP.find("N=");
        if (N_Pos!=string::npos)
        {
            string N=GOP.substr(N_Pos+2);
            size_t N_End=N.find_first_not_of("0123456789");
            if (N_End!=string::npos)
                N.resize(N_End);
            if (!N.empty())
                Track->Literal("ec:iFrameSize", N);
        }
        Track->String("mi:GOP", GOP);
    }

    //Encoding
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "Encoded_Library/String", "mi:WritingLibrary");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "coder_type", "mi:coder_type");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "ErrorDetectionType", "mi:ErrorDetectionType");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "MaxSlicesCount", "mi:MaxSlicesCount");
    String_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_Compression_Mode, "mi:Compression_Mode");
    if (MI.Retrieve(Stream_Video, StreamPos, Video_Format)=="AVC")
    {
        Boolean_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_Format_Settings_CABAC, "mi:CABAC");
        if (!ScanType.empty())
            Track->Boolean("mi:MBAFF", MI.Retrieve(Stream_Video, StreamPos, Video_ScanType)=="MBAFF");
    }
    Number_IfNotEmpty(Track, MI, Stream_Video, StreamPos, Video_StreamSize, "mi:StreamSize");
    Hashes(Track, MI, Stream_Video, StreamPos);

    //Track flags
    Boolean_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "Default", "mi:Default");
    Boolean_IfNotEmpty(Track, MI, Stream_Video, StreamPos, "Forced", "mi:Forced");

    //AS-11 UK DPP
    String_IfNotEmpty(Track, MI, Stream_Other, As11_UkDpp_Pos, "FpaManufacturer", "mi:FPAManufacturer");
    String_IfNotEmpty(Track, MI, Stream_Other, As11_UkDpp_Pos, "FpaVersion", "mi:FPAVersion");
    Boolean_IfNotEmpty(Track, MI, Stream_Other, As11_UkDpp_Pos, "FpaPass", "mi:FPAPass");
    String_IfNotEmpty(Track, MI, Stream_Other, As11_UkDpp_Pos, "VideoComments", "mi:VideoComments");
}

//---------------------------------------------------------------------------
void Transform_Audio(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos, size_t As11_Core_Pos, size_t As11_UkDpp_Pos)
{
    jnode* Track=Parent->ArrayItem("ec:hasAudioTrack", "ec:AudioTrack");
    Track_Common(Track, MI, Stream_Audio, StreamPos, true);
    Track->Literal("ec:audioTrackNumber", to_string(StreamPos+1));

    //Format
    jnode* Format_Node=Format(Track, "ec:hasAudioEncodingFormat", "ec:AudioEncodingFormat", MI, Stream_Audio, StreamPos);
    int32u TermID=EbuCore_AudioCompressionCodeCS_termID(MI, StreamPos);
    if (TermID)
        Format_CS(Format_Node, TermID, "ebu_AudioCompressionCodeCS", EbuCore_AudioCompressionCodeCS_Name(TermID, MI, StreamPos));
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_Format_Profile, "ec:audioEncodingProfile");
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_Format_Level, "ec:audioEncodingLevel");
    Codec(Track, "ec:hasAudioCodec", "ec:AudioCodec", MI, Stream_Audio, StreamPos);
    MimeType(Track, MI, Stream_Audio, StreamPos);
    Track_Duration(Track, MI, Stream_Audio, StreamPos, "SamplingCount");

    //Configuration
    String_IfNotEmpty(Track, MI, Stream_Other, As11_Core_Pos, "AudioTrackLayout", "ec:audioTrackConfiguration");
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_SamplingRate, "ec:sampleRate");
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_BitDepth, "ec:sampleSize");
    const string Sign=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Settings_Sign).To_UTF8();
    if (MI.Retrieve(Stream_Audio, StreamPos, Audio_Format)=="PCM" && MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Profile)=="Float")
        Track->String("ec:sampleType", string("float"));
    else if (Sign=="Signed")
        Track->String("ec:sampleType", string("signed integer"));
    else if (Sign=="Unsigned")
        Track->String("ec:sampleType", string("unsigned integer"));
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_BitRate, "ec:audioBitRate");
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_BitRate_Maximum, "ec:audioBitRateMax");
    const string BitRate_Mode=MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Mode).To_UTF8();
    if (!BitRate_Mode.empty())
        Track->String("ec:audioBitRateMode", BitRateMode(BitRate_Mode));
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_Channel_s_, "ec:totalNumberOfAudioChannels");
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_ChannelPositions, "mi:ChannelPositions");
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_ChannelLayout, "mi:ChannelLayout");
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_Format_Settings_Endianness, "mi:Endianness");
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_Format_Settings_Wrapping, "mi:Wrapping");
    Number_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, Audio_StreamSize, "mi:StreamSize");
    Hashes(Track, MI, Stream_Audio, StreamPos);
    String_IfNotEmpty(Track, MI, Stream_Audio, StreamPos, "MD5_Unencoded", "mi:md5Unencoded");

    //AS-11 UK DPP
    String_IfNotEmpty(Track, MI, Stream_Other, As11_UkDpp_Pos, "AudioComments", "mi:AudioComments");
}

//---------------------------------------------------------------------------
void Transform_Text(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    jnode* Track=Parent->ArrayItem("ec:hasDataTrack", "ec:DataTrack");
    Track_Common(Track, MI, Stream_Text, StreamPos, true);
    Format(Track, "ec:hasDataFormat", "ec:CaptioningFormat", MI, Stream_Text, StreamPos);
    Codec(Track, "ec:hasCodec", "ec:Codec", MI, Stream_Text, StreamPos);
    MimeType(Track, MI, Stream_Text, StreamPos);
    if (Ancillary(Track, MI, Stream_Text, StreamPos))
        Type_Replace(Track, "ec:AncillaryData"); //Sub-class of ec:DataTrack
}

//---------------------------------------------------------------------------
// Image (still picture, cover...)
void Transform_Image(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    jnode* Track=Parent->ArrayItem("ec:hasTrack", "ec:Track");
    Track->String("@type", string("ec:Picture"));
    Track_Common(Track, MI, Stream_Image, StreamPos, true);
    Concept(Track, "ec:hasTrackPurpose", "ec:TrackPurpose", MI.Retrieve(Stream_Image, StreamPos, "Type").To_UTF8());
    Format(Track, "ec:hasEncodingFormat", "ec:EncodingFormat", MI, Stream_Image, StreamPos);
    String_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_Format_Profile, "ec:encodingProfile");
    Codec(Track, "ec:hasImageCodec", "ec:ImageCodec", MI, Stream_Image, StreamPos);
    MimeType(Track, MI, Stream_Image, StreamPos);
    Number_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_Width, "ec:frameWidth");
    Number_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_Height, "ec:frameHeight");
    AspectRatio(Track, MI, Stream_Image, StreamPos);
    Number_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_BitDepth, "ec:bitDepth");
    Concept(Track, "ec:hasColourSpace", "ec:ColourSpace", MI.Retrieve(Stream_Image, StreamPos, Image_ColorSpace).To_UTF8());
    String_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_ChromaSubsampling, "mi:ChromaSubsampling");
    String_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_Compression_Mode, "mi:Compression_Mode");
    Number_IfNotEmpty(Track, MI, Stream_Image, StreamPos, Image_StreamSize, "mi:StreamSize");
    Hashes(Track, MI, Stream_Image, StreamPos);
}

//---------------------------------------------------------------------------
// Data carried in ancillary data, not otherwise described
void Transform_AncillaryData(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    jnode* Track=Parent->ArrayItem("ec:hasDataTrack", "ec:AncillaryData");
    Identifier(Track, "ec:hasIdentifier", MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8());
    String_IfNotEmpty(Track, MI, Stream_Other, StreamPos, Other_Title, "ec:name");
    Format(Track, "ec:hasDataFormat", "ec:DataFormat", MI, Stream_Other, StreamPos);
    Ancillary(Track, MI, Stream_Other, StreamPos);
    Type_Replace(Track, "ec:AncillaryData");
}

//---------------------------------------------------------------------------
// Chapters
void Transform_Chapters(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    const size_t Begin=(size_t)MI.Retrieve(Stream_Menu, StreamPos, Menu_Chapters_Pos_Begin).To_int64u();
    const size_t End=(size_t)MI.Retrieve(Stream_Menu, StreamPos, Menu_Chapters_Pos_End).To_int64u();
    const int64u Delay=(int64u)MI.Retrieve(Stream_Menu, StreamPos, Menu_Delay).To_float64(); //Start of the menu in the file (e.g. DVD title)
    for (size_t Pos=Begin; Pos<End; Pos++)
    {
        //Start time ("01:02:03.456")
        const string Time=MI.Retrieve(Stream_Menu, StreamPos, Pos, Info_Name).To_UTF8();
        size_t H_End=Time.find(':');
        if (H_End==string::npos || !H_End || !IsDigits(Time, 0, H_End) || Time.size()<H_End+10 || !IsDigits(Time, H_End+1, 2) || Time[H_End+3]!=':' || !IsDigits(Time, H_End+4, 2) || Time[H_End+6]!='.' || !IsDigits(Time, H_End+7, 3))
            continue;
        int64u Start=((stoull(Time.substr(0, H_End))*60+stoull(Time.substr(H_End+1, 2)))*60+stoull(Time.substr(H_End+4, 2)))*1000+stoull(Time.substr(H_End+7, 3));
        jnode* Fragment=Parent->ArrayItem("ec:hasMediaFragment", "ec:MediaFragment");
        Fragment->Object("ec:hasStart", "ec:NormalPlayTime")->String("ec:isoDuration", IsoDuration(Ztring::ToZtring(Delay+Start).To_UTF8()));

        //Name, if not only the start time
        const string Text=MI.Retrieve(Stream_Menu, StreamPos, Pos, Info_Text).To_UTF8();
        if (Text!=Time.substr(0, H_End+10))
            LangString(Fragment, "ec:name", Text);
    }
}

//---------------------------------------------------------------------------
void Transform_TimeCode(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    jnode* Track=Parent->ArrayItem("ec:hasTimecodeTrack", "ec:TimecodeTrack");

    //Identifier, with the MXF purpose in the ID moved to the track purpose
    string ID=MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8();
    string Purpose;
    if (ID.find("-Material")!=string::npos)
    {
        Text_Replace(ID, "-Material", string());
        Purpose="Material";
    }
    else if (ID.find("-Source")!=string::npos)
    {
        Text_Replace(ID, "-Source", string());
        Purpose="Source";
    }
    Identifier(Track, "ec:hasIdentifier", ID);
    String_IfNotEmpty(Track, MI, Stream_Other, StreamPos, Other_Title, "ec:name");
    Concept(Track, "ec:hasTrackPurpose", "ec:TrackPurpose", Purpose);
    Format(Track, "ec:hasFormat", "ec:Format", MI, Stream_Other, StreamPos);
    TimeCode(Track, "ec:hasStart", MI.Retrieve(Stream_Other, StreamPos, Other_TimeCode_FirstFrame).To_UTF8());
    Ancillary(Track, MI, Stream_Other, StreamPos); //Also an ec:AncillaryData
    if (!ID.empty())
        Track->Boolean("mi:Stripped", MI.Retrieve(Stream_Other, StreamPos, "TimeCode_Stripped")=="Yes");
}

//---------------------------------------------------------------------------
void Transform_Metadata(jnode* Parent, MediaInfo_Internal& MI, size_t StreamPos)
{
    jnode* Track=Parent->ArrayItem("ec:hasMetadataTrack", "ec:MetadataTrack");
    Identifier(Track, "ec:hasIdentifier", MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8());
    String_IfNotEmpty(Track, MI, Stream_Other, StreamPos, Other_Title, "ec:name");
    Format(Track, "ec:hasFormat", "ec:DataFormat", MI, Stream_Other, StreamPos);
    Ancillary(Track, MI, Stream_Other, StreamPos); //Also an ec:AncillaryData
}

//---------------------------------------------------------------------------
// Rights from the tags
void Transform_Rights(jnode* Work, MediaInfo_Internal& MI)
{
    //Copyright
    const string Copyright=MI.Retrieve(Stream_General, 0, General_Copyright).To_UTF8();
    const string Copyright_Url=MI.Retrieve(Stream_General, 0, General_Copyright_Url).To_UTF8();
    if (!Copyright.empty() || !Copyright_Url.empty())
    {
        jnode* Child=Work->Object("ec:hasCopyright", "ec:Copyright");
        Child->String("ec:rightsExpression", Copyright);
        Child->Typed("ec:rightsLink", Copyright_Url, "xsd:anyURI");
    }
    const string Producer_Copyright=MI.Retrieve(Stream_General, 0, General_Producer_Copyright).To_UTF8();
    if (!Producer_Copyright.empty())
    {
        jnode* Child=Work->Object("ec:hasCopyright", "ec:Copyright");
        Child->String("ec:rightsExpression", Producer_Copyright);
        Concept(Child, "ec:hasObjectType", "skos:Concept", "producer copyright");
    }

    //Licence
    const string TermsOfUse=MI.Retrieve(Stream_General, 0, General_TermsOfUse).To_UTF8();
    if (!TermsOfUse.empty())
        Work->Object("ec:hasLicensing", "ec:Licensing")->String("ec:rightsExpression", TermsOfUse);

    //Owner
    const string Owner=MI.Retrieve(Stream_General, 0, General_Owner).To_UTF8();
    if (!Owner.empty())
        Work->Object("ec:hasRights", "ec:Rights")->Object("ec:hasRightsHolder", "ec:Agent")->String("ec:name", Owner);

    //Legal rating
    const string LawRating=MI.Retrieve(Stream_General, 0, General_LawRating).To_UTF8();
    if (!LawRating.empty())
    {
        jnode* Child=Work->Object("ec:hasRating", "ec:AudienceRating");
        Child->String("ec:ratingValue", LawRating);
        Child->String("ec:description", MI.Retrieve(Stream_General, 0, General_LawRating_Reason).To_UTF8());
    }
}

//---------------------------------------------------------------------------
// Loudness of the programme (BWF), true if present
bool Transform_Loudness(jnode* Work, MediaInfo_Internal& MI)
{
    static const char* const Fields[][2]=
    {
        { "LoudnessValue", "ec:loudnessIntegratedLoudness" },
        { "LoudnessRange", "ec:loudnessRange" },
        { "MaxTruePeakLevel", "ec:loudnessMaxTruepeak" },
        { "MaxMomentaryLoudness", "ec:loudnessMaxMomentary" },
        { "MaxShortTermLoudness", "ec:loudnessMaxShortTerm" },
    };
    for (size_t StreamPos=0; StreamPos<MI.Count_Get(Stream_Audio); StreamPos++)
    {
        bool IsPresent=false;
        for (size_t i=0; i<sizeof(Fields)/sizeof(Fields[0]); i++)
            if (!MI.Retrieve(Stream_Audio, StreamPos, Fields[i][0]).empty())
                IsPresent=true;
        if (!IsPresent)
            continue;
        for (size_t i=0; i<sizeof(Fields)/sizeof(Fields[0]); i++)
            Number_IfNotEmpty(Work, MI, Stream_Audio, StreamPos, Fields[i][0], Fields[i][1]);
        return true; //Only one programme
    }
    return false;
}

//---------------------------------------------------------------------------
// Editorial object from AS-11 descriptive metadata, rights and loudness
void Transform_Work(jnode* Resource, MediaInfo_Internal& MI, size_t As11_Core_Pos, size_t As11_Segmentation_Pos, size_t As11_UkDpp_Pos)
{
    jnode* Programme=new jnode(jnode::Kind_Object);
    vector<const char*> Types;
    if (As11_Core_Pos!=(size_t)-1 || As11_Segmentation_Pos!=(size_t)-1 || As11_UkDpp_Pos!=(size_t)-1)
        Types.push_back("ec:Programme");

    //Titles
    const string ProgrammeTitle=Other_Get(MI, As11_Core_Pos, "ProgrammeTitle");
    const string EpisodeTitleNumber=Other_Get(MI, As11_Core_Pos, "EpisodeTitleNumber");
    const string SeriesTitle=Other_Get(MI, As11_Core_Pos, "SeriesTitle");
    Programme->String("ec:title", ProgrammeTitle.empty()?EpisodeTitleNumber:ProgrammeTitle);
    if (!SeriesTitle.empty())
    {
        jnode* Child=Programme->ArrayItem("ec:hasAlternativeTitle", "ec:AlternativeTitle");
        Child->String("ec:title", SeriesTitle);
        Child->Object("ec:hasObjectType")->String("@id", string("ec:seriesTitle"));
    }
    if (!ProgrammeTitle.empty() && !EpisodeTitleNumber.empty())
    {
        jnode* Child=Programme->ArrayItem("ec:hasAlternativeTitle", "ec:AlternativeTitle");
        Child->String("ec:title", EpisodeTitleNumber);
        Concept(Child, "ec:hasObjectType", "skos:Concept", "EPISODE TITLE NUMBER");
    }

    //Description
    Programme->String("ec:synopsis", Other_Get(MI, As11_UkDpp_Pos, "Synopsis"));
    Boolean_IfNotEmpty(Programme, MI, Stream_Other, As11_UkDpp_Pos, "ProductPlacement", "mi:ProductPlacement");
    Concept(Programme, "ec:hasGenre", "ec:Genre", Other_Get(MI, As11_UkDpp_Pos, "Genre"));

    //Identifiers
    const string ProductionNumber=Other_Get(MI, As11_UkDpp_Pos, "ProductionNumber");
    if (!ProductionNumber.empty())
    {
        jnode* Child=Programme->ArrayItem("ec:hasIdentifier", "ec:Identifier");
        Child->String("ec:identifierValue", ProductionNumber);
        Concept(Child, "ec:hasObjectType", "ec:IdentifierType", "PRODUCTION NUMBER");
    }
    const string OtherIdentifier=Other_Get(MI, As11_UkDpp_Pos, "OtherIdentifier");
    if (!OtherIdentifier.empty())
    {
        jnode* Child=Programme->ArrayItem("ec:hasIdentifier", "ec:Identifier");
        Child->String("ec:identifierValue", OtherIdentifier);
        const string OtherIdentifierType=Other_Get(MI, As11_UkDpp_Pos, "OtherIdentifierType");
        Concept(Child, "ec:hasObjectType", "ec:IdentifierType", OtherIdentifierType.empty()?string("INTERNAL IDENTIFIER"):OtherIdentifierType);
    }

    //Agents
    const string ContactEmail=Other_Get(MI, As11_UkDpp_Pos, "ContactEmail");
    const string ContactTelephoneNumber=Other_Get(MI, As11_UkDpp_Pos, "ContactTelephoneNumber");
    if (!ContactEmail.empty() || !ContactTelephoneNumber.empty())
    {
        jnode* Child=Programme->Object("ec:hasContact", "ec:Contact");
        Child->String("ec:agentEmailAddress", ContactEmail);
        Child->String("ec:agentTelephoneNumber", ContactTelephoneNumber);
    }
    static const char* const Roles[][2]=
    {
        { "Originator", "originator" },
        { "Distributor", "distributor" },
    };
    for (size_t i=0; i<sizeof(Roles)/sizeof(Roles[0]); i++)
    {
        const string Name=Other_Get(MI, As11_UkDpp_Pos, Roles[i][0]);
        if (Name.empty())
            continue;
        jnode* Child=Programme->ArrayItem("ec:hasContributor", "ec:Involvement");
        Child->Object("ec:hasAgent", "ec:Organisation")->String("ec:name", Name);
        Concept(Child, "ec:hasObjectType", "skos:Concept", Roles[i][1]);
    }

    //Rights
    const string CopyrightYear=Other_Get(MI, As11_UkDpp_Pos, "CopyrightYear");
    if (!CopyrightYear.empty())
        Instant(Programme->Object("ec:hasCopyright", "ec:Copyright"), "ec:hasStartDateTime", CopyrightYear);

    //Languages
    static const char* const Languages[][2]=
    {
        { "PrimaryAudioLanguage", "mi:PrimaryAudioLanguage" },
        { "SecondaryAudioLanguage", "mi:SecondaryAudioLanguage" },
        { "TertiaryAudioLanguage", "mi:TertiaryAudioLanguage" },
        { "ProgrammeTextLanguage", "mi:ProgrammeTextLanguage" },
    };
    for (size_t i=0; i<sizeof(Languages)/sizeof(Languages[0]); i++)
    {
        size_t Pos=i?As11_UkDpp_Pos:As11_Core_Pos; //Primary is in AS-11 Core, others in UK DPP
        Language(Programme, Languages[i][1], Other_Get(MI, Pos, Languages[i][0]));
    }

    //Duration and parts
    TimeCode(Programme, "ec:hasDuration", Other_Get(MI, As11_UkDpp_Pos, "TotalProgrammeDuration"));
    if (As11_Segmentation_Pos!=(size_t)-1)
    {
        Number(Programme, "ec:partTotalNumber", MI.Retrieve(Stream_Other, As11_Segmentation_Pos, "PartTotal").To_UTF8());
        for (size_t Pos=1;; Pos++)
        {
            string Content=MI.Retrieve(Stream_Other, As11_Segmentation_Pos, Ztring::ToZtring(Pos).To_UTF8()).To_UTF8();
            if (Content.empty())
                break;
            jnode* Child=Programme->ArrayItem("ec:hasPart", "ec:EditorialSegment");
            Child->Literal("ec:segmentNumber", to_string(Pos));
            TimeCode(Child, "ec:hasStart", Text_SubString(Content, string(), " + "));
            TimeCode(Child, "ec:hasDuration", Text_SubString(Content, " + ", " = "));
        }
    }

    //Rights and loudness
    Transform_Rights(Programme, MI);
    if (Transform_Loudness(Programme, MI))
        Types.push_back("ec:AudioProgramme");

    if (Programme->Members.empty())
    {
        delete Programme;
        return;
    }
    if (Types.empty())
        Types.push_back("ec:EditorialObject");
    jnode* Type;
    if (Types.size()==1)
        Type=new jnode(jnode::Kind_String, Types[0]);
    else
    {
        Type=new jnode(jnode::Kind_Array);
        for (size_t i=0; i<Types.size(); i++)
            Type->Items.push_back(new jnode(jnode::Kind_String, Types[i]));
    }
    Programme->Members.insert(Programme->Members.begin(), make_pair(string("@type"), Type));
    Resource->Set("ec:instantiates", Programme);
}

//---------------------------------------------------------------------------
jnode* Transform_File(MediaInfo_Internal& MI)
{
    const bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    const bool HideFileName=HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_CompleteName);
    const size_t As11_Core_Pos=Other_Find(MI, "AS-11 Core");
    const size_t As11_Segmentation_Pos=Other_Find(MI, "AS-11 Segmentation");
    const size_t As11_UkDpp_Pos=Other_Find(MI, "AS-11 UKDPP");

    jnode* Resource=new jnode(jnode::Kind_Object);
    Resource->String("@type", string("ec:MediaResource"));

    //File
    if (!HideFileName)
    {
        string FileName=MI.Retrieve(Stream_General, 0, General_FileName).To_UTF8();
        if (!FileName.empty() && !MI.Retrieve(Stream_General, 0, General_FileExtension).empty())
            FileName+='.'+MI.Retrieve(Stream_General, 0, General_FileExtension).To_UTF8();
        Resource->String("ec:fileName", FileName);
        const string CompleteName=MI.Retrieve(Stream_General, 0, General_CompleteName).To_UTF8();
        if (!CompleteName.empty())
            Resource->Object("ec:hasLocator", "ec:Locator")->String("ec:locatorTargetInformation", CompleteName);
    }
    Number_IfNotEmpty(Resource, MI, Stream_General, 0, General_FileSize, "ec:fileSize");
    const string Duration=IsoDuration(MI.Retrieve(Stream_General, 0, General_Duration).To_UTF8());
    if (!Duration.empty())
        Resource->Object("ec:hasDuration", "ec:NormalPlayTime")->String("ec:isoDuration", Duration);
    Number_IfNotEmpty(Resource, MI, Stream_General, 0, General_OverallBitRate, "ec:bitRateOverall");
    Number_IfNotEmpty(Resource, MI, Stream_General, 0, General_VideoCount, "ec:totalNumberOfVideoTracks");
    Number_IfNotEmpty(Resource, MI, Stream_General, 0, General_AudioCount, "ec:totalNumberOfAudioTracks");

    //Container
    Identifier(Resource, "ec:hasIdentifier", MI.Retrieve(Stream_General, 0, MI.Get(Stream_General, 0, General_UniqueID).empty()?General_ID:General_UniqueID).To_UTF8());
    Format(Resource, "ec:hasFormat", "ec:ContainerFormat", MI, Stream_General, 0);
    String_IfNotEmpty(Resource, MI, Stream_General, 0, General_Format_Profile, "ec:encodingProfile");
    Codec(Resource, "ec:hasContainerCodec", "ec:ContainerCodec", MI, Stream_General, 0);
    MimeType(Resource, MI, Stream_General, 0);
    Hashes(Resource, MI, Stream_General, 0);
    String_IfNotEmpty(Resource, MI, Stream_General, 0, General_Format_Settings, "mi:FormatSettings");
    String_IfNotEmpty(Resource, MI, Stream_General, 0, "Encoded_Application", "mi:WritingApplication");
    String_IfNotEmpty(Resource, MI, Stream_General, 0, "Encoded_Library/String", "mi:WritingLibrary");
    String_IfNotEmpty(Resource, MI, Stream_General, 0, "ErrorDetectionType", "mi:ErrorDetectionType");
    String_IfNotEmpty(Resource, MI, Stream_General, 0, "Attachments", "mi:Attachments");
    String_IfNotEmpty(Resource, MI, Stream_Other, As11_Core_Pos, "ShimName", "mi:AS11ShimName");
    String_IfNotEmpty(Resource, MI, Stream_Other, As11_Core_Pos, "ShimVersion", "mi:AS11ShimVersion");
    Instant(Resource, "ec:hasDateCreated", MI.Retrieve(Stream_General, 0, General_Encoded_Date).To_UTF8());
    Instant(Resource, "ec:hasDateModified", MI.Retrieve(Stream_General, 0, General_Tagged_Date).To_UTF8());
    const string Hardware=MI.Retrieve(Stream_General, 0, "Encoded_Hardware/String").To_UTF8();
    if (!Hardware.empty())
        Resource->Object("ec:hasProductionDevice", "ec:ProductionDevice")->String("ec:name", Hardware);

    //Tracks
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Video); Pos++)
        Transform_Video(Resource, MI, Pos, As11_UkDpp_Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Audio); Pos++)
        Transform_Audio(Resource, MI, Pos, As11_Core_Pos, As11_UkDpp_Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Text); Pos++)
        Transform_Text(Resource, MI, Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
    {
        const string Type=MI.Retrieve(Stream_Other, Pos, Other_Type).To_UTF8();
        if (Type!="Time code" && Type!="Metadata" && MI.Retrieve(Stream_Other, Pos, Other_MuxingMode).To_UTF8().find("Ancillary data")!=string::npos)
            Transform_AncillaryData(Resource, MI, Pos);
    }
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Image); Pos++)
        Transform_Image(Resource, MI, Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
        if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Time code")
            Transform_TimeCode(Resource, MI, Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
        if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Metadata")
            Transform_Metadata(Resource, MI, Pos);
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Menu); Pos++)
        Transform_Chapters(Resource, MI, Pos);

    //AS-11 technical metadata
    TimeCode(Resource, "mi:LineUpStart", Other_Get(MI, As11_UkDpp_Pos, "LineUpStart"));
    TimeCode(Resource, "mi:IdentClockStart", Other_Get(MI, As11_UkDpp_Pos, "IdentClockStart"));
    Boolean_IfNotEmpty(Resource, MI, Stream_Other, As11_Core_Pos, "ClosedCaptionsPresent", "mi:ClosedCaptionsPresent");
    Boolean_IfNotEmpty(Resource, MI, Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent", "mi:OpenCaptionsPresent");
    Boolean_IfNotEmpty(Resource, MI, Stream_Other, As11_UkDpp_Pos, "SigningPresent", "mi:SigningPresent");
    Boolean_IfNotEmpty(Resource, MI, Stream_Other, As11_Core_Pos, "ProgrammeHasText", "mi:ProgrammeHasText");
    Boolean_IfNotEmpty(Resource, MI, Stream_Other, As11_Core_Pos, "AudioDescriptionPresent", "mi:AudioDescriptionPresent");
    String_IfNotEmpty(Resource, MI, Stream_Other, As11_UkDpp_Pos, "AudioDescriptionType", "mi:AudioDescriptionType");
    String_IfNotEmpty(Resource, MI, Stream_Other, As11_UkDpp_Pos, "AudioLoudnessStandard", "ec:loudnessMethod");

    //Editorial object: AS-11 descriptive metadata, rights, loudness
    Transform_Work(Resource, MI, As11_Core_Pos, As11_Segmentation_Pos, As11_UkDpp_Pos);

    return Resource;
}

//---------------------------------------------------------------------------
void Context(jnode* Root)
{
    jnode* Context=Root->Object("@context");
    Context->String("ec", string("http://www.ebu.ch/metadata/ontologies/ebucoreplus#"));
    Context->String("mi", string("https://mediaarea.net/mediainfo/ebucoreplus#"));
    Context->String("rdfs", string("http://www.w3.org/2000/01/rdf-schema#"));
    Context->String("skos", string("http://www.w3.org/2004/02/skos/core#"));
    Context->String("time", string("http://www.w3.org/2006/time#"));
    Context->String("xsd", string("http://www.w3.org/2001/XMLSchema#"));
}

//---------------------------------------------------------------------------
// Provenance of the description
void Provenance(jnode* Parent)
{
    const bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    jnode* Child=Parent->Object("ec:hasProvenance", "ec:Provenance");
    string Name="MediaInfoLib";
    if (!HideEnvironment)
        Name+=' '+MediaInfoLib::Config.Info_Version_Get().SubString(__T(" - v"), Ztring()).To_UTF8();
    Child->Object("ec:isAttributedTo", "ec:Agent")->String("ec:name", Name);
    if (!HideEnvironment)
    {
        const string DateTime=Ztring().Date_From_Seconds_1970((int32u)time(NULL)).To_UTF8();
        Instant(Child, "ec:hasDateCreated", DateTime);
    }
}

} //Namespace

//***************************************************************************
// Output name
//***************************************************************************

//---------------------------------------------------------------------------
bool Export_EbuCorePlus_IsRequested()
{
    return MediaInfoLib::Config.Inform_Get()==__T("EBUCore+");
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
Export_EbuCorePlus::Export_EbuCorePlus ()
{
}

//---------------------------------------------------------------------------
Export_EbuCorePlus::~Export_EbuCorePlus ()
{
}

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
Ztring Export_EbuCorePlus::Transform(MediaInfo_Internal &MI)
{
    vector<MediaInfo_Internal*> MIs;
    MIs.push_back(&MI);
    return Transform(MIs);
}

//---------------------------------------------------------------------------
Ztring Export_EbuCorePlus::Transform(vector<MediaInfo_Internal*> &MIs)
{
    jnode Root;
    Context(&Root);
    if (MIs.size()==1)
    {
        //Description of the file at the top level
        jnode* Resource=Transform_File(*MIs[0]);
        Root.Members.insert(Root.Members.end(), Resource->Members.begin(), Resource->Members.end());
        Resource->Members.clear();
        delete Resource;
        Provenance(&Root);
    }
    else
    {
        //One description per file
        jnode* Graph=Root.Set("@graph", new jnode(jnode::Kind_Array));
        for (size_t i=0; i<MIs.size(); i++)
        {
            jnode* Resource=Transform_File(*MIs[i]);
            Provenance(Resource);
            Graph->Items.push_back(Resource);
        }
    }

    string Result;
    ToJson(Result, Root, 0);
    Result+='\n';
    string ToReturn;
    ToReturn=Result;

    return Export_ToZtring(ToReturn);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
