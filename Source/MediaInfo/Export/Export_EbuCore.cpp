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
#include "MediaInfo/Export/Export_EbuCore.h"
#include "MediaInfo/File__Analyse_Automatic.h"
#include "MediaInfo/OutputHelpers.h"
#include <ctime>
#include <cmath>
#include "ThirdParty/tfsxml/tfsxml_tinyxml2.h"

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
void Add_TechnicalAttributeString(Node* _Node, const string& _Value, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    _Node->Add_Child(string("ebucore:")+(Version>=Export_EbuCore::Version_1_6?"technicalAttributeString":"comment"), _Value, "typeLabel", _TypeLabel, true);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeString_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, size_t FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeString(_Node, Value, _TypeLabel, Version);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeString_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, const char* FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeString(_Node, Value, _TypeLabel, Version);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeBoolean(Node* _Node, const string& _Value, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    _Node->Add_Child(string("ebucore:")+(Version>=Export_EbuCore::Version_1_6?"technicalAttributeBoolean":"comment"), string(_Value=="Yes"?"true":"false"), "typeLabel", _TypeLabel, true);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeBoolean_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, size_t FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeBoolean(_Node, Value, _TypeLabel, Version);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeBoolean_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, const char* FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeBoolean(_Node, Value, _TypeLabel, Version);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeInteger(Node* _Node, const string& _Value, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max, const char* Unit=NULL)
{
    _Node->Add_Child("ebucore:"+string(Version>=Export_EbuCore::Version_1_6?"technicalAttributeInteger":"comment"), _Value, "typeLabel", _TypeLabel, true);
    if (Unit && Version>=Export_EbuCore::Version_1_6)
        _Node->Childs.back()->Add_Attribute("unit", Unit);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeInteger_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, size_t FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max, const char* Unit=NULL)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeInteger(_Node, Value, _TypeLabel, Version, Unit);
};

//---------------------------------------------------------------------------
void Add_TechnicalAttributeInteger_IfNotEmpty(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, const char* FieldName, Node* _Node, const string& _TypeLabel, Export_EbuCore::version Version=Export_EbuCore::Version_Max, const char* Unit=NULL)
{
    if (StreamKind==Stream_Max || StreamPos==(size_t)-1)
        return;
    const string Value=MI.Retrieve(StreamKind, StreamPos, FieldName).To_UTF8();
    if (!Value.empty())
        Add_TechnicalAttributeInteger(_Node, Value, _TypeLabel, Version, Unit);
};

//---------------------------------------------------------------------------
int32u EbuCore_VideoCompressionCodeCS_termID(MediaInfo_Internal &MI, size_t StreamPos)
{
    const string Format=MI.Retrieve(Stream_Video, StreamPos, Video_Format).To_UTF8();
    const string Version=MI.Retrieve(Stream_Video, StreamPos, Video_Format_Version).To_UTF8();
    const string Profile=MI.Retrieve(Stream_Video, StreamPos, Video_Format_Profile).To_UTF8();

    if (Format=="MPEG Video")
    {
        if (Version.find('1')!=string::npos)
            return 10000;
        if (Version.find('2')!=string::npos)
        {
            if (Profile.find("Simple@")!=string::npos)
            {
                if (Profile.find("Main")!=string::npos)
                    return 20101;
                return 20100;
            }
            if (Profile.find("Main@")!=string::npos)
            {
                if (Profile.find("Low")!=string::npos)
                    return 20201;
                if (Profile.find("@Main")!=string::npos)
                    return 20202;
                if (Profile.find("High 1440")!=string::npos)
                    return 20203;
                if (Profile.find("High")!=string::npos)
                    return 20204;
                return 20200;
            }
            if (Profile.find("SNR Scalable@")!=string::npos)
            {
                if (Profile.find("Low")!=string::npos)
                    return 20301;
                if (Profile.find("Main")!=string::npos)
                    return 20302;
                return 20300;
            }
            if (Profile.find("Spatial Sclable@")!=string::npos)
            {
                if (Profile.find("Main")!=string::npos)
                    return 20401;
                if (Profile.find("High 1440")!=string::npos)
                    return 20402;
                if (Profile.find("High")!=string::npos)
                    return 20403;
                return 20400;
            }
            if (Profile.find("High@")!=string::npos)
            {
                if (Profile.find("Main")!=string::npos)
                    return 20501;
                if (Profile.find("High 1440")!=string::npos)
                    return 20502;
                if (Profile.find("High")!=string::npos)
                    return 20503;
                return 20500;
            }
            if (Profile.find("Multi-view@")!=string::npos)
            {
                if (Profile.find("Main")!=string::npos)
                    return 20601;
                return 20600;
            }
            if (Profile.find("4:2:2@")!=string::npos)
            {
                if (Profile.find("Main")!=string::npos)
                    return 20701;
                return 20700;
            }
            return 20000;
        }
    }
    if (Format=="MPEG-4 Visual")
    {
        if (Profile.find("Simple@")==0)
        {
            if (Profile.find("L0")!=string::npos)
                return 30101;
            if (Profile.find("L1")!=string::npos)
                return 30102;
            if (Profile.find("L2")!=string::npos)
                return 30103;
            if (Profile.find("L3")!=string::npos)
                return 30104;
            if (Profile.find("L4")!=string::npos)
                return 30105;
            if (Profile.find("L5")!=string::npos)
                return 30106;
            return 30100;
        }
        if (Profile.find("Simple Scalable@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 30201;
            if (Profile.find("L2")!=string::npos)
                return 30202;
            if (Profile.find("L3")!=string::npos)
                return 30203;
            return 30200;
        }
        if (Profile.find("Advanced Simple@")==0)
        {
            if (Profile.find("L0")!=string::npos)
                return 30301;
            if (Profile.find("L1")!=string::npos)
                return 30302;
            if (Profile.find("L2")!=string::npos)
                return 30303;
            if (Profile.find("L3")!=string::npos)
                return 30304;
            if (Profile.find("L4")!=string::npos)
                return 30305;
            if (Profile.find("L5")!=string::npos)
                return 30306;
            return 30100;
        }
        if (Profile.find("Core@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 30401;
            if (Profile.find("L2")!=string::npos)
                return 30402;
            return 30400;
        }
        if (Profile.find("Core Scalable@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 30501;
            if (Profile.find("L2")!=string::npos)
                return 30502;
            if (Profile.find("L3")!=string::npos)
                return 30503;
            return 30500;
        }
        if (Profile.find("Advanced Core@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 30601;
            if (Profile.find("L2")!=string::npos)
                return 30602;
            return 30600;
        }
        if (Profile.find("Main@")==0)
        {
            if (Profile.find("L2")!=string::npos)
                return 30701;
            if (Profile.find("L3")!=string::npos)
                return 30702;
            if (Profile.find("L4")!=string::npos)
                return 30703;
            return 30700;
        }
        if (Profile.find("N-bit@")==0)
        {
            if (Profile.find("L2")!=string::npos)
                return 30801;
            return 30800;
        }
        if (Profile.find("Advanced Real Time Simple@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 30901;
            if (Profile.find("L2")!=string::npos)
                return 30902;
            if (Profile.find("L3")!=string::npos)
                return 30903;
            if (Profile.find("L4")!=string::npos)
                return 30904;
            return 30900;
        }
        if (Profile.find("Advanced Coding Efficiency@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31001;
            if (Profile.find("L2")!=string::npos)
                return 31002;
            if (Profile.find("L3")!=string::npos)
                return 31003;
            if (Profile.find("L4")!=string::npos)
                return 31004;
            return 31000;
        }
        if (Profile.find("Simple Studio@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31101;
            if (Profile.find("L2")!=string::npos)
                return 31102;
            if (Profile.find("L3")!=string::npos)
                return 31103;
            if (Profile.find("L4")!=string::npos)
                return 31104;
            return 31100;
        }
        if (Profile.find("Core Studio@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31201;
            if (Profile.find("L2")!=string::npos)
                return 31202;
            if (Profile.find("L3")!=string::npos)
                return 31203;
            if (Profile.find("L4")!=string::npos)
                return 31204;
            return 31200;
        }
        if (Profile.find("Fine Granularity Scalable@")==0)
        {
            if (Profile.find("L0")!=string::npos)
                return 31301;
            if (Profile.find("L1")!=string::npos)
                return 31302;
            if (Profile.find("L2")!=string::npos)
                return 31303;
            if (Profile.find("L3")!=string::npos)
                return 31304;
            if (Profile.find("L4")!=string::npos)
                return 31305;
            if (Profile.find("L5")!=string::npos)
                return 31306;
            return 31300;
        }
        if (Profile.find("Simple Face Animation@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31401;
            if (Profile.find("L2")!=string::npos)
                return 31402;
            return 31400;
        }
        if (Profile.find("Simple FBA@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31501;
            if (Profile.find("L2")!=string::npos)
                return 31502;
            return 31500;
        }
        if (Profile.find("Basic Animated Texture@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31601;
            if (Profile.find("L2")!=string::npos)
                return 31602;
            return 31600;
        }
        if (Profile.find("Scalable Texture@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31701;
            return 31700;
        }
        if (Profile.find("Advanced Scalable Texture@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31801;
            if (Profile.find("L2")!=string::npos)
                return 31802;
            if (Profile.find("L3")!=string::npos)
                return 31803;
            return 31800;
        }
        if (Profile.find("Hybrid@")==0)
        {
            if (Profile.find("L1")!=string::npos)
                return 31901;
            if (Profile.find("L2")!=string::npos)
                return 31902;
            return 31900;
        }
        return 30000;
    }
    if (Format=="JPEG")
        return 50000;
    if (Format=="JPEG 2000")
    {
        const string CodecID=MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).To_UTF8();
        if (CodecID=="mjp2")
            return 60100;
        if (CodecID=="mjs2")
            return 60200;
        return 60000;
    }
    if (Format=="H.261")
        return 70000;
    if (Format=="H.263")
        return 80000;

    return 0;
}

//---------------------------------------------------------------------------
int32u EbuCore_AudioCompressionCodeCS_termID(MediaInfo_Internal &MI, size_t StreamPos)
{
    const string Format=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8();
    const string Version=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Version).To_UTF8();
    const string Profile=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Profile).To_UTF8();

    if (Format=="AC-3")
        return 40200;
    if (Format=="E-AC-3")
        return 40300;
    if (Format=="Dolby E")
        return 40600;
    if (Format=="DTS")
        return 50000;
    if (Format=="MPEG Audio")
    {
        if (Version.find('1')!=string::npos)
        {
            if (Profile.find('1')!=string::npos)
                return 70100;
            if (Profile.find('2')!=string::npos)
                return 70200;
            if (Profile.find('3')!=string::npos)
                return 70300;
            return 70000;
        }
        if (Version.find('2')!=string::npos)
        {
            if (Profile.find('1')!=string::npos)
                return 90100;
            if (Profile.find('2')!=string::npos)
                return 90200;
            if (Profile.find('3')!=string::npos)
                return 90300;
            return 90000;
        }
        return 0;
    }
    if (Format=="PCM")
        return 110000;

    return 0;
}

string EbuCore_AudioCompressionCodeCS_Name(int32u termID, MediaInfo_Internal &MI, size_t StreamPos) //xxyyzz: xx=main number, yy=sub-number, zz=sub-sub-number
{
    switch (termID/10000)
    {
        case 4 :    switch ((termID%10000)/100)
                    {
                        case 2 : return "AC3";
                        case 3 : return "E-AC3";
                        case 6 : return "Dolby E";
                        default: return "Dolby";
                    }
        case 5 : return "DTS";
        case 7 :    switch ((termID%10000)/100)
                    {
                        case 1 : return "MPEG-1 Audio Layer I";
                        case 2 : return "MPEG-1 Audio Layer II";
                        case 3 : return "MPEG-1 Audio Layer III";
                        default: return "MPEG-1 Audio";
                    }
        case 9 :    switch ((termID%10000)/100)
                    {
                        case 1 : return "MPEG-2 Audio Layer I";
                        case 2 : return "MPEG-2 Audio Layer II";
                        case 3 : return "MPEG-2 Audio Layer III";
                        default: return "MPEG-2 Audio";
                    }
        default: return MI.Retrieve(Stream_Audio, StreamPos, Video_Format).To_UTF8();
    }
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
Export_EbuCore::Export_EbuCore ()
{
}

//---------------------------------------------------------------------------
Export_EbuCore::~Export_EbuCore ()
{
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void EbuCore_WithFactor(Node* Parent, const string& Name, const string& Rational, const string& Num, const string& Den)
{
    string nominal, factorNumerator, factorDenominator;
    int64u num=0, den=0;
    if (!Num.empty() && !Den.empty())
    {
        size_t Dot=Num.rfind('.'); //Num can be a float (e.g. in DisplayAspectRatio)
        if (Dot==string::npos)
        {
            num=Variant::From_Text(Num).To_int64u();
            den=Variant::From_Text(Den).To_int64u();
        }
        else
        {
            den=(int64u)float64_int64s(pow((float64)10, (int)(Num.size()-(Dot+1))));
            num=(int64u)float64_int64s(Variant::From_Text(Num).To_float64()*den*Variant::From_Text(Den).To_int64u());
        }
    }
    else
    {
        size_t Dot=Rational.rfind('.');
        if (Dot==string::npos)
        {
            //This is already an integer
            if (Name.empty())
                nominal=Rational;
            else
            {
                factorNumerator=Rational;
                factorDenominator=Ztring::ToZtring(1).To_UTF8();
            }
        }
        else
        {
            //this is a float, converting it to num/den
            den=(int64u)float64_int64s(pow((float64)10, (int)(Rational.size()-(Dot+1))));
            num=(int64u)float64_int64s(Variant::From_Text(Rational).To_float64()*den);
        }
    }
    if (num && den)
    {
        //We need to find the nearest integer and adapt factors
        float64 nom=((float64)num)/den;
        int64u nom_rounded=(int64u)float64_int64s(nom);
        int64u num2=float64_int64s(((float64)num)/(nom_rounded));
        int64u den2=float64_int64s(num/nom);
        if (!Name.empty() && num2==den2)
        {
            //This is an integer, no need of factor numbers
            nominal=Ztring::ToZtring(nom_rounded).To_UTF8();
        }
        else if (!Name.empty() && ((float64)num2)/den2*nom_rounded==nom) //If we find an exact match
        {
            //We found it, we can have good integer and factor numbers
            factorNumerator=Ztring::ToZtring(num2).To_UTF8();
            factorDenominator=Ztring::ToZtring(den2).To_UTF8();
            nominal=Ztring::ToZtring(nom_rounded).To_UTF8();
        }
        else
        {
            //Not found exact, we use integer of 1 and num/den directly
            factorNumerator=Ztring::ToZtring(num).To_UTF8();
            factorDenominator=Ztring::ToZtring(den).To_UTF8();
            nominal=Ztring::ToZtring(1).To_UTF8();
        }
    }

    if(Name.empty())
    {
        Parent->Add_Child("ebucore:factorNumerator", factorNumerator, true);
        Parent->Add_Child("ebucore:factorDenominator", factorDenominator, true);
    }
    else
    {
        Node* Child=Parent->Add_Child(Name, (nominal.empty()?Ztring::ToZtring(Variant::From_Text(Rational).To_float64(), 0).To_UTF8():nominal), true);
        if (!factorNumerator.empty())
            Child->Add_Attribute("factorNumerator", factorNumerator);
        if (!factorDenominator.empty())
            Child->Add_Attribute("factorDenominator", factorDenominator);
    }
}

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
void EbuCore_Transform_Video(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos, Export_EbuCore::version Version)
{
    size_t As11_UkDpp_Pos=(size_t)-1;
    for (size_t StreamPos_Temp=0; StreamPos_Temp<MI.Count_Get(Stream_Other); StreamPos_Temp++)
    {
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 UKDPP")
            As11_UkDpp_Pos=StreamPos_Temp;
    }

    Node* Child=Parent->Add_Child("ebucore:videoFormat", true);

    //if (!MI.Retrieve(Stream_Video, StreamPos, Video_ID).empty())
    //    ToReturn+=" videoFormatId=\""+MI.Retrieve(Stream_Video, StreamPos, Video_ID).To_UTF8()+"\"";
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Format, "videoFormatName");
    string Format_Version=MI.Retrieve(Stream_Video, StreamPos, Video_Format_Version).To_UTF8();
    if (!Format_Version.empty())
    {
        Text_Replace(Format_Version, "Version ", string());
        Child->Add_Attribute("videoFormatVersionId", Format_Version);
    }

    //width
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Width).empty())
    {
        string Width;
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Width_Original).empty())
            Width=MI.Retrieve(Stream_Video, StreamPos, Video_Width_Original).To_UTF8();
        else
            Width=MI.Retrieve(Stream_Video, StreamPos, Video_Width).To_UTF8();
        Child->Add_Child("ebucore:width", Width, "unit", "pixel", true);
    }

    //height
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Height).empty())
    {
        string Height;
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).empty())
            Height=MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).To_UTF8();
        else
            Height=MI.Retrieve(Stream_Video, StreamPos, Video_Height).To_UTF8();
        Child->Add_Child("ebucore:height", Height, "unit", "pixel", true);
    }

    //lines
    Child->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Height_Original, "ebucore:lines", true);

    //frameRate
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).empty())
        EbuCore_WithFactor(Child, "ebucore:frameRate", MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).To_UTF8(), MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Num).To_UTF8(), MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate_Den).To_UTF8());

    //aspectRatio
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_DisplayAspectRatio).empty())
    {
        string AspectRatioString=MI.Retrieve(Stream_Video, StreamPos, Video_DisplayAspectRatio_String).To_UTF8();
        size_t AspectRatioString_Pos=AspectRatioString.find(':');
        string factorNumerator, factorDenominator;
        if (AspectRatioString_Pos!=(size_t)-1)
        {
            factorNumerator=AspectRatioString.substr(0, AspectRatioString_Pos);
            factorDenominator=AspectRatioString.substr(AspectRatioString_Pos+1);
        }

        Node* Child2=Child->Add_Child("ebucore:aspectRatio", string(), "typeLabel", "display", true);
        EbuCore_WithFactor(Child2, string(), MI.Retrieve(Stream_Video, StreamPos, Video_DisplayAspectRatio).To_UTF8(), factorNumerator, factorDenominator);
    }

    //videoEncoding
    //if (!MI.Retrieve(Stream_Video, StreamPos, Video_Format_Profile).empty())
    {
        int32u TermID=EbuCore_VideoCompressionCodeCS_termID(MI, StreamPos);
        string typeLabel;
        string TermID_String;
        if (TermID)
        {
            typeLabel=VideoCompressionCodeCS_Name(TermID, MI, StreamPos);
            TermID_String=Ztring::ToZtring(TermID/10000).To_UTF8();
            if (TermID%10000)
            {
                TermID_String+='.';
                TermID_String+=Ztring::ToZtring((TermID%10000)/100).To_UTF8();
                if (TermID%100)
                {
                    TermID_String+='.';
                    TermID_String+=Ztring::ToZtring(TermID%100).To_UTF8();
                }
            }
        }
        else
            typeLabel=MI.Retrieve(Stream_Video, StreamPos, Video_Format_Profile).To_UTF8();
        if (!typeLabel.empty() || !TermID_String.empty())
        {
            Node* Child2=Child->Add_Child("ebucore:videoEncoding", string(), true);
            if (!typeLabel.empty())
                Child2->Add_Attribute("typeLabel", typeLabel);
            if (!TermID_String.empty())
                Child2->Add_Attribute("typeLink", "http://www.ebu.ch/metadata/cs/ebu_VideoCompressionCodeCS.xml#"+TermID_String);
        }
    }

    //codec
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).empty() || !MI.Retrieve(Stream_Video, StreamPos, Video_Format_Commercial_IfAny).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:codec", true);
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).empty())
            Child2->Add_Child("ebucore:codecIdentifier", true)->Add_Child("dc:identifier", MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).To_UTF8(), true);
        Child2->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Format_Commercial_IfAny, "ebucore:name", true);
    }

    //bitRate
    Child->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_BitRate, "ebucore:bitRate", true);

    //bitRateMax
    Child->Add_Child_IfNotEmpty(MI, Stream_Video, StreamPos, Video_BitRate_Maximum, "ebucore:bitRateMax", true);

    //bitRateMode
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Mode).empty())
    {
        string bitRateMode=MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Mode).To_UTF8();
        if (bitRateMode=="CBR")
            bitRateMode="constant";
        if (bitRateMode=="VBR")
            bitRateMode="variable";
        Child->Add_Child("ebucore:bitRateMode", bitRateMode, true);
    }

    //scanningFormat
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).empty())
    {
        string ScanType=MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).To_UTF8();
        if (ScanType=="MBAFF")
            ScanType="Interlaced";
        ScanType=Text_LowerCase(ScanType);
        Child->Add_Child("ebucore:scanningFormat", ScanType, true);
     }

    //scanningOrder
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ScanOrder).empty())
    {
        string ScanOrder=MI.Retrieve(Stream_Video, StreamPos, Video_ScanOrder).To_UTF8();
        if (ScanOrder=="TFF")
            ScanOrder="top";
        if (ScanOrder=="BFF")
            ScanOrder="bottom";
        if (ScanOrder.find("Pulldown")!=string::npos)
            ScanOrder="pulldown";
        Child->Add_Child("ebucore:scanningOrder", ScanOrder, true);
    }

    //videoTrack
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ID).empty() || !MI.Retrieve(Stream_Video, StreamPos, Video_Title).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:videoTrack", true);
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Video, StreamPos, Video_ID, "trackId");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Title, "trackName");
    }

    //flag_3D
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_MultiView_Count).empty())
        Child->Add_Child("ebucore:flag_3D", std::string("true"), true);

    //technicalAttributeString - ActiveFormatDescription
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_ActiveFormatDescription, Child, "ActiveFormatDescription");

    //technicalAttributeString - Standard
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Standard, Child, "Standard");

    //technicalAttributeString - ColorSpace
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_ColorSpace, Child, "ColorSpace");

    //technicalAttributeString - ChromaSubsampling
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_ChromaSubsampling, Child, "ChromaSubsampling");

    //technicalAttributeString - colour_primaries
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "colour_primaries", Child, "colour_primaries");

    //technicalAttributeString - transfer_characteristics
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "transfer_characteristics", Child, "transfer_characteristics");

    //technicalAttributeString - matrix_coefficients
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "matrix_coefficients", Child, "matrix_coefficients");

    //technicalAttributeString - colour_range
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "colour_range", Child, "colour_range");

    //technicalAttributeString
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "FpaManufacturer", Child, "FPAManufacturer");

    //technicalAttributeString
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "FpaVersion", Child, "FPAVersion");

    //technicalAttributeString - Format_Settings_GOP
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Format_Settings_GOP, Child, "GOP");

    //technicalAttributeString - Encoded_Library
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "Encoded_Library/String", Child, "WritingLibrary");

    //technicalAttributeString - Default
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "Default", Child, "Default");

    //technicalAttributeString - Forced
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "Forced", Child, "Forced");

    //technicalAttributeString - coder_type
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "coder_type", Child, "coder_type");

    //technicalAttributeString - ErrorDetectionType
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "ErrorDetectionType", Child, "ErrorDetectionType");

    //technicalAttributeString - MaxSlicesCount
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, "MaxSlicesCount", Child, "MaxSlicesCount");

    //technicalAttributeString - Compression_Mode
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Compression_Mode, Child, "Compression_Mode");

    //technicalAttributeInteger - BitDepth
    Add_TechnicalAttributeInteger_IfNotEmpty(MI, Stream_Video, StreamPos, Video_BitDepth, Child, "BitDepth", Export_EbuCore::Version_Max, Version>=Export_EbuCore::Version_1_6?"bit":NULL);

    //technicalAttributeInteger - StreamSize
    Add_TechnicalAttributeInteger_IfNotEmpty(MI, Stream_Video, StreamPos, Video_StreamSize, Child, "StreamSize", Export_EbuCore::Version_Max, Version>=Export_EbuCore::Version_1_6?"byte":NULL);

    //technicalAttributeBoolean - Format_Settings_CABAC
    if (MI.Retrieve(Stream_Video, StreamPos, Video_Format)=="AVC")
        Add_TechnicalAttributeBoolean_IfNotEmpty(MI, Stream_Video, StreamPos, Video_Format_Settings_CABAC, Child, "CABAC");

    //technicalAttributeBoolean - Format_Settings_MBAFF
    if (MI.Retrieve(Stream_Video, StreamPos, Video_Format)=="AVC" && !MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).empty())
        Child->Add_Child("ebucore:technicalAttributeBoolean", MI.Retrieve(Stream_Video, StreamPos, Video_ScanType)=="MBAFF"?"true":"false", "typeLabel", "MBAFF", true);

    //technicalAttributeBoolean - FpaPass
    Add_TechnicalAttributeBoolean_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "FpaPass", Child, "MBAFF");

    //comment - VideoComments
    Child->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "VideoComments", "ebucore:comment", "typeLabel", std::string("VideoComments"), true);
}

//---------------------------------------------------------------------------
void EbuCore_Transform_Audio(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos, Export_EbuCore::version Version)
{

    size_t As11_Core_Pos=(size_t)-1;
    size_t As11_UkDpp_Pos=(size_t)-1;
    for (size_t StreamPos_Temp=0; StreamPos_Temp<MI.Count_Get(Stream_Other); StreamPos_Temp++)
    {
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 Core")
            As11_Core_Pos=StreamPos_Temp;
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 UKDPP")
            As11_UkDpp_Pos=StreamPos_Temp;
    }

    Node* Child=Parent->Add_Child("ebucore:audioFormat", true);
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Format, "audioFormatName");
    string Format_Version=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Version).To_UTF8();
    if (!Format_Version.empty())
    {
        Text_Replace(Format_Version, "Version ", string());
        Child->Add_Attribute("audioFormatVersionId", Format_Version);
    }

    //audioEncoding
    //if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Profile).empty())
    {
        int32u TermID=EbuCore_AudioCompressionCodeCS_termID(MI, StreamPos);
        string typeLabel;
        string TermID_String;
        if (TermID)
        {
            typeLabel=EbuCore_AudioCompressionCodeCS_Name(TermID, MI, StreamPos);
            TermID_String=Ztring::ToZtring(TermID/10000).To_UTF8();
            if (TermID%10000)
            {
                TermID_String+='.';
                TermID_String+=Ztring::ToZtring((TermID%10000)/100).To_UTF8();
                if (TermID%100)
                {
                    TermID_String+='.';
                    TermID_String+=Ztring::ToZtring(TermID%100).To_UTF8();
                }
            }
        }
        else
            typeLabel=MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Profile).To_UTF8();

        Node* Child2=Child->Add_Child("ebucore:audioEncoding", string(), "typeLabel", typeLabel, true);
        if (!TermID_String.empty())
            Child2->Add_Attribute("typeLink", "http://www.ebu.ch/metadata/cs/ebu_AudioCompressionCodeCS.xml#"+TermID_String);
    }

    //codec
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_CodecID).empty() || !MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Commercial_IfAny).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:codec", true);
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_CodecID).empty())
            Child2->Add_Child("ebucore:codecIdentifier", true)->Add_Child("dc:identifier", MI.Retrieve(Stream_Audio, StreamPos, Audio_CodecID).To_UTF8(), true);
        Child2->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Format_Commercial_IfAny, "ebucore:name", true);
    }

    //audioTrackConfiguration
    if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "AudioTrackLayout").empty())
        Child->Add_Child("ebucore:audioTrackConfiguration", string(), "typeLabel", MI.Retrieve(Stream_Other, As11_Core_Pos, "AudioTrackLayout").To_UTF8(), true);

    //samplingRate
    Child->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_SamplingRate, "ebucore:samplingRate", true);

    //sampleSize
    Child->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_BitDepth, "ebucore:sampleSize", true);

    //bitRate
    Child->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_BitRate, "ebucore:bitRate", true);

    //bitRateMax
    Child->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_BitRate_Maximum, "ebucore:bitRateMax", true);

    //bitRateMode
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Mode).empty())
    {
        string bitRateMode=MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Mode).To_UTF8();
        if (bitRateMode=="CBR")
            bitRateMode="constant";
        if (bitRateMode=="VBR")
            bitRateMode="variable";
        Child->Add_Child("ebucore:bitRateMode", bitRateMode, true);
    }

    //audioTrack
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).empty() || !MI.Retrieve(Stream_Audio, StreamPos, Audio_Title).empty() || !MI.Retrieve(Stream_Audio, StreamPos, Audio_Language).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:audioTrack", true);
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).empty())
        {
            string ID=MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).To_UTF8();
            Text_Replace(ID, " / ", "_");
            Child2->Add_Attribute("trackId", ID);
        }
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Title, "trackName");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Language, "trackLanguage");
   }

    //channels
    Child->Add_Child_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Channel_s_, "ebucore:channels", true);

    //format - technicalAttributeString - ChannelPositions
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_ChannelPositions, Child, "ChannelPositions");

    //format - technicalAttributeString - ChannelLayout
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_ChannelLayout, Child, "ChannelLayout");

    //technicalAttributeString - Format_Settings_Endianness
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Format_Settings_Endianness, Child, "Endianness");

    //technicalAttributeString - Format_Settings_Wrapping
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_Format_Settings_Wrapping, Child, "Wrapping");

    //technicalAttributeString - StreamSize
    Add_TechnicalAttributeInteger_IfNotEmpty(MI, Stream_Audio, StreamPos, Audio_StreamSize, Child, "StreamSize", Export_EbuCore::Version_Max, Version>=Export_EbuCore::Version_1_6?"byte":NULL);

    //technicalAttributeString
    Child->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "AudioComments", "ebucore:comment", "typeLabel", std::string("AudioComments"), true);
}

//---------------------------------------------------------------------------
void EbuCore_Transform_Text(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos)
{
    Node* Child=Parent->Add_Child("ebucore:dataFormat", true);

    //if (!MI.Retrieve(Stream_Text, StreamPos, Text_ID).empty())
    //    ToReturn+=" dataFormatId=\""+MI.Retrieve(Stream_Text, StreamPos, Text_ID).To_UTF8()+"\"";
    string Format_Version=MI.Retrieve(Stream_Text, StreamPos, Text_Format_Version).To_UTF8();
    if (!Format_Version.empty())
    {
        Text_Replace(Format_Version, "Version ", string());
        Child->Add_Attribute("dataFormatVersionId", Format_Version);
    }
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_Format, "dataFormatName");
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_ID, "dataTrackId");

    //subtitlingTrack
    {
        Node* Child2=Child->Add_Child("ebucore:captioningFormat", true);
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_Format, "captioningFormatName");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_ID, "trackId");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_Title, "typeLabel");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Text, StreamPos, Text_Language, "language");

        if (!MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).empty() || !MI.Retrieve(Stream_Text, StreamPos, Text_Format_Commercial_IfAny).empty())
        {
            Node* Child3=Child->Add_Child("ebucore:codec", true);
            if (!MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).empty())
                Child3->Add_Child("ebucore:codecIdentifier", true)->Add_Child("dc:identifier", MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).To_UTF8(), true);
            Child3->Add_Child_IfNotEmpty(MI, Stream_Text, StreamPos, Text_Format_Commercial_IfAny, "ebucore:name", true);
        }
    }
}

//---------------------------------------------------------------------------
string EbuCore_Duration(int64s MS)
{
    string DurationString3;
    int64s HH, MM, Sec;

    //Hours
    HH=MS/1000/60/60; //h
    if (HH>0)
    {
        if (HH<10)
            DurationString3+=string("0")+Ztring::ToZtring(HH).To_UTF8()+":";
        else
            DurationString3+=Ztring::ToZtring(HH).To_UTF8()+":";
        MS-=HH*60*60*1000;
    }
    else
    {
        DurationString3+="00:";
    }

    //Minutes
    MM=MS/1000/60; //mn
    if (MM>0 || HH>0)
    {
        if (MM<10)
            DurationString3+=string("0")+Ztring::ToZtring(MM).To_UTF8()+":";
        else
            DurationString3+=Ztring::ToZtring(MM).To_UTF8()+":";
        MS-=MM*60*1000;
    }
    else
    {
        DurationString3+="00:";
    }

    //Seconds
    Sec=MS/1000; //s
    if (Sec>0 || MM>0 || HH>0)
    {
        if (Sec<10)
            DurationString3+=string("0")+Ztring::ToZtring(Sec).To_UTF8()+".";
        else
            DurationString3+=Ztring::ToZtring(Sec).To_UTF8()+".";
        MS-=Sec*1000;
    }
    else
    {
        DurationString3+="00.";
    }

    //Milliseconds
    if (MS>0 || Sec>0 || MM>0 || HH>0)
    {
        if (MS<10)
            DurationString3+=string("00")+Ztring::ToZtring(MS).To_UTF8();
        else if (MS<100)
            DurationString3+=string("0")+Ztring::ToZtring(MS).To_UTF8();
        else
            DurationString3+=Ztring::ToZtring(MS).To_UTF8();
    }
    else
    {
        DurationString3+="000";
    }

    return DurationString3;
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_Unit(Node* Unit, const string &Name)
{
    if (Name == "FocusPosition_ImagePlane"
        || Name == "FocusPosition_FrontLensVertex"
        || Name == "LensZoom_35mmStillCameraEquivalent"
        || Name == "LensZoom_ActualFocalLength")
        Unit->Add_Attribute("unit", "meter");
    if (Name == "OpticalExtenderMagnification"
        || Name == "ElectricalExtenderMagnification"
        || Name == "CameraMasterBlackLevel"
        || Name == "CameraKneePoint"
        || Name == "CameraLuminanceDynamicRange")
        Unit->Add_Attribute("unit", "percentage");
    if (Name == "ShutterSpeed_Angle"
        || Name == "HorizontalFieldOfView")
        Unit->Add_Attribute("unit", "degree");
    if (Name == "ShutterSpeed_Time")
        Unit->Add_Attribute("unit", "second");
    if (Name == "WhiteBalance")
        Unit->Add_Attribute("unit", "kelvin");
    if (Name == "EffectiveFocaleLength"
        || Name == "ImagerDimension_EffectiveWidth"
        || Name == "ImagerDimension_EffectiveHeight")
        Unit->Add_Attribute("unit", "millimeter");
    if (Name == "CameraMasterGainAdjustment")
        Unit->Add_Attribute("unit", "dB");
    if (Name == "CaptureFrameRate")
        Unit->Add_Attribute("unit", "fps");
    if (Name == "FocusDistance"
        || Name == "HyperfocalDistance"
        || Name == "NearFocusDistance"
        || Name == "FarFocusDistance"
        || Name == "EntrancePupilPosition")
    {
        /*
        string CookeProtocol_CalibrationType = MI.Retrieve(Stream_Other, StreamPos, "CookeProtocol_CalibrationType_Values").To_UTF8();
        if (CookeProtocol_CalibrationType.find(" / ") == string::npos)
        {
            if (CookeProtocol_CalibrationType == "mm")
                CookeProtocol_CalibrationType = "millimeter";
            if (CookeProtocol_CalibrationType == "in")
                CookeProtocol_CalibrationType = "inch";
            Unit += " unit=\"";
            Unit += CookeProtocol_CalibrationType;
            Unit += "\"";
        }
        */
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_Unit(Node* Unit, const string &Name, const string &Value)
{
    if (Value != "Infinite")
    {
        EbuCore_Transform_AcquisitionMetadata_Unit(Unit, Name);
        return;
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_Unit(Node* Unit, const string &Name, const ZtringList &Values)
{
    for (size_t Pos = 0; Pos < Values.size(); Pos++)
        if (Values[Pos] != __T("Infinite"))
        {
            EbuCore_Transform_AcquisitionMetadata_Unit(Unit, Name);
            return;
        }
}

//---------------------------------------------------------------------------
struct line
{
    string Name;
    ZtringList Values;
    vector<int64u> FrameCounts;

    line()
    {
        Values.Separator_Set(0, " / ");
    }
};

//---------------------------------------------------------------------------
Node* EbuCore_Transform_AcquisitionMetadata_Segment_Begin(Node* Parent, line& Line, size_t Values_Begin, size_t Values_End, int64u& Frame_Pos, float64 FrameRate, bool DoIncrement=true)
{
    Node* Child=Parent->Add_Child("ebucore:segment", true);
    Child->Add_Attribute("startTime", EbuCore_Duration(float64_int64s(Frame_Pos / FrameRate * 1000)));
    if (DoIncrement)
        Frame_Pos += (Values_End - Values_Begin) * Line.FrameCounts[Values_Begin];
    Child->Add_Attribute("endTime", EbuCore_Duration(float64_int64s((Frame_Pos+(DoIncrement?0:1)) / FrameRate * 1000)));
    return Child;
}

//---------------------------------------------------------------------------
Node* EbuCore_Transform_AcquisitionMetadata_Parameter_Begin(Node* Parent, line& Line)
{
    Node* Child=Parent->Add_Child("ebucore:parameter", true);
    Child->Add_Attribute("name", Line.Name);
    EbuCore_Transform_AcquisitionMetadata_Unit(Child, Line.Name, Line.Values[0]);
    return Child;
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_Common(Node* Cur_Node, line& Line, size_t& Values_Begin, size_t Values_End, float64 /*FrameRate*/)
{
    //if (Values_End - Values_Begin>1)
    //{
    //    ToReturn += " interval=\"";
    //    ToReturn += Ztring::ToZtring(Line.FrameCounts[Values_Begin] / FrameRate, 3).To_UTF8();
    //    ToReturn += "\"";
    //}
    if (Values_Begin < Values_End)
    {
        for (; Values_Begin < Values_End; Values_Begin++)
        {
            string Value = Line.Values[Values_Begin].To_UTF8();
            Text_Replace_All(Value, " ", string());
            Cur_Node->Value += Value;
            Cur_Node->Value += ' ';
        }
        Cur_Node->Value.resize(Cur_Node->Value.size() - 1);
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_SegmentThenParameter_PerParameter(Node* Parent, line& Line, size_t& Values_Begin, size_t Values_End, float64 FrameRate)
{
    Node* Child=EbuCore_Transform_AcquisitionMetadata_Parameter_Begin(Parent, Line);
    EbuCore_Transform_AcquisitionMetadata_Common(Child, Line, Values_Begin, Values_End, FrameRate);
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_ParameterThenSegment_PerParameter(Node* Parent, line& Line, size_t& Values_Begin, size_t Values_End, int64u& Frame_Pos, float64 FrameRate)
{
    Node* Child=EbuCore_Transform_AcquisitionMetadata_Segment_Begin(Parent, Line, Values_Begin, Values_End, Frame_Pos, FrameRate);
    EbuCore_Transform_AcquisitionMetadata_Common(Child, Line, Values_Begin, Values_End, FrameRate);
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_Run(Node* Parent, line& Line, float64 FrameRate, bool SegmentFirst, bool WithSegment)
{
    int64u Frame_Pos = 0; 
    
    for (size_t Values_Begin = 0; Values_Begin < Line.Values.size();)
    {
        //Looking for intervals
        size_t Values_End = Values_Begin + 1;
        for (; Values_End < Line.Values.size(); Values_End++)
            if (Line.FrameCounts[Values_End] != Line.FrameCounts[Values_Begin])
                break;

        //segment
        Node* Child=NULL;
        if (WithSegment)
            Child=EbuCore_Transform_AcquisitionMetadata_Segment_Begin(Parent, Line, Values_Begin, Values_End, Frame_Pos, FrameRate);

        //acquisitionParameter
        if (SegmentFirst)
            EbuCore_Transform_AcquisitionMetadata_SegmentThenParameter_PerParameter(WithSegment?Child:Parent, Line, Values_Begin, Values_End, FrameRate);
        else
            EbuCore_Transform_AcquisitionMetadata_ParameterThenSegment_PerParameter(WithSegment?Child:Parent, Line, Values_Begin, Values_End, Frame_Pos, FrameRate);
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_PerFrame_Multiple(Node* Parent, vector<line>& Lines, vector<size_t> Lines_Multiple, float64 FrameRate, int64u FrameCount)
{
    vector<size_t> Values_Pos;
    Values_Pos.resize(Lines_Multiple.size());
    vector<size_t> Values_Pos_Remain;
    Values_Pos_Remain.resize(Lines_Multiple.size());
    for (int64u Frame_Pos = 0; Frame_Pos < FrameCount; Frame_Pos++)
    {
        //Run
        Node* Child=EbuCore_Transform_AcquisitionMetadata_Segment_Begin(Parent, Lines[Lines_Multiple[0]], 0, 1, Frame_Pos, FrameRate, false);
        for (size_t i = 0; i < Lines_Multiple.size(); ++i)
        {
            if (!Values_Pos_Remain[i])
            {
                Values_Pos_Remain[i] = Lines[Lines_Multiple[i]].FrameCounts[Values_Pos[i]];
                Values_Pos[i]++;
            }
            Values_Pos_Remain[i]--;

            Node* Child2=EbuCore_Transform_AcquisitionMetadata_Parameter_Begin(Child, Lines[Lines_Multiple[i]]);

            Child2->Value += Lines[Lines_Multiple[i]].Values[Values_Pos[i] - 1].To_UTF8();
        }
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_parameterSegment(Node* Parent, vector<line> &Lines, vector<size_t> &Lines_All, float64 FrameRate)
{
    Node* Child=Parent->Add_Child("ebucore:parameterSegmentDataOutput", true);

    for (size_t i = 0; i < Lines_All.size(); ++i)
    {
        //Init
        line &Line = Lines[Lines_All[i]];

        //Run
        Node* Child2=EbuCore_Transform_AcquisitionMetadata_Parameter_Begin(Child, Line);
        EbuCore_Transform_AcquisitionMetadata_Run(Child2, Line, FrameRate, false, false);
    }

}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata_segmentParameter(Node* Parent, vector<line> &Lines, vector<size_t> &Lines_Unique, vector<size_t> &Lines_Multiple, float64 FrameRate)
{
    Node* Child=Parent->Add_Child("ebucore:segmentParameterDataOutput", true);

    //Single value
    if (!Lines_Unique.empty())
    {
        //Init
        int64u Frame_Pos = 0;

        //Run
        Node* Child2=EbuCore_Transform_AcquisitionMetadata_Segment_Begin(Child, Lines[Lines_Unique[0]], 0, 1, Frame_Pos, FrameRate);
        for (size_t i = 0; i < Lines_Unique.size(); ++i)
            EbuCore_Transform_AcquisitionMetadata_Run(Child2, Lines[Lines_Unique[i]], FrameRate, true, false);
    }

    //Multiple values
    for (size_t i = 0; i < Lines_Multiple.size(); ++i)
    {
        //Run
        EbuCore_Transform_AcquisitionMetadata_Run(Child, Lines[Lines_Multiple[i]], FrameRate, true, true);
    }
}

//---------------------------------------------------------------------------
void EbuCore_Transform_AcquisitionMetadata(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos, Export_EbuCore::version Version, Export_EbuCore::acquisitiondataoutputmode AcquisitionDataOutputMode)
{
    Node* Child=Parent->Add_Child("ebucore:acquisitionData", true);
    string StreamDuration=MI.Retrieve(Stream_Other, StreamPos, Other_Duration_String3).To_UTF8();
    if (!StreamDuration.empty())
        Child->Add_Child("ebucore:extractionDuration", StreamDuration, true);
    const string FrameRate_String=MI.Retrieve(Stream_Other, StreamPos, Other_FrameRate).To_UTF8();
    const string FrameRate_Num_String=MI.Retrieve(Stream_Other, StreamPos, Other_FrameRate_Num).To_UTF8();
    const string FrameRate_Den_String=MI.Retrieve(Stream_Other, StreamPos, Other_FrameRate_Den).To_UTF8();
    float64 FrameRate=Variant::From_Text(FrameRate_Num_String).To_float64();
    if (FrameRate)
        FrameRate/=Variant::From_Text(FrameRate_Den_String).To_float64();
    else
        FrameRate=Variant::From_Text(FrameRate_String).To_float64();
    if (FrameRate)
       EbuCore_WithFactor(Child, "ebucore:acquisitionFrameRate", FrameRate_String, FrameRate_Num_String, FrameRate_Den_String);

    vector<size_t> Lines_Unique;
    vector<size_t> Lines_Multiple;
    vector<size_t> Lines_All;
    vector<line> Lines;
    size_t Count= MI.Count_Get(Stream_Other, StreamPos);
    for (size_t i = MediaInfoLib::Config.Info_Get(Stream_Other).size(); i < Count; ++i)
    {
        string Name = MI.Retrieve(Stream_Other, StreamPos, i, Info_Name).To_UTF8();
        if (Name.size() > 7 && Name.find("_Values", 7) == Name.size() - 7)
        {
            size_t Pos = Lines.size();
            Lines.resize(Pos + 1);
            Lines[Pos].Name=Name.substr(0, Name.size() - 7);
            Lines[Pos].Values.Write(MI.Retrieve(Stream_Other, StreamPos, i).To_Ztring());
            ZtringList FrameCounts;
            FrameCounts.Separator_Set(0, " / ");
            FrameCounts.Write(MI.Retrieve(Stream_Other, StreamPos, i + 1).To_Ztring());
            if (Lines[Pos].Values.empty() || Lines[Pos].Values.size() != FrameCounts.size())
            {
                Lines.resize(Pos); //Invalid, remove it
                continue;
            }
            for (size_t j = 0; j < FrameCounts.size(); j++)
                Lines[Pos].FrameCounts.push_back(FrameCounts[j].To_int64u()); // _FrameCounts is afters _Values

            if (FrameCounts.size() == 1)
                Lines_Unique.push_back(Pos);
            else
                Lines_Multiple.push_back(Pos);
            Lines_All.push_back(Pos);
        }
    }

    switch (AcquisitionDataOutputMode)
    {
        case Export_EbuCore::AcquisitionDataOutputMode_Default :
        case Export_EbuCore::AcquisitionDataOutputMode_parameterSegment :
                                                                    EbuCore_Transform_AcquisitionMetadata_parameterSegment(Child, Lines, Lines_All, FrameRate);
                                                                    break;
        case Export_EbuCore::AcquisitionDataOutputMode_segmentParameter :
                                                                    EbuCore_Transform_AcquisitionMetadata_segmentParameter(Child, Lines, Lines_Unique, Lines_Multiple, FrameRate);
                                                                    break;
        default:;
    }

    if (Version<Export_EbuCore::Version_1_8)
        Child->XmlCommentOut="(In EBUCore v1.8+ only)";
}

//---------------------------------------------------------------------------
void EbuCore_Transform_TimeCode(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos, bool Is1_5)
{
    Node* Child=Parent->Add_Child("ebucore:timecodeFormat", true);
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Other, StreamPos, Other_Format, "timecodeFormatName");

    //start, optional, an empty time code is not permitted
    const string TimeCode_FirstFrame=MI.Retrieve(Stream_Other, StreamPos, Other_TimeCode_FirstFrame).To_UTF8();
    if (!TimeCode_FirstFrame.empty())
    {
        Child->Add_Child("ebucore:timecodeStart", true)->Add_Child("ebucore:timecode", TimeCode_FirstFrame, true);
    }

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty() || !MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:timecodeTrack", true);

        if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty())
        {
            string ID=MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8();
            if (MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8().find("-Material")!=string::npos)
            {
                Text_Replace(ID, "-Material", string());
                Child2->Add_Attribute("trackId", ID);
                Child2->Add_Attribute("typeLabel", "Material");
            }
            else if (MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8().find("-Source")!=string::npos)
            {
                Text_Replace(ID, "-Source", string());
                Child2->Add_Attribute("trackId", ID);
                Child2->Add_Attribute("typeLabel", "Source");
            }
            else
                Child2->Add_Attribute("trackId", ID);
        }
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Other, StreamPos, Other_Title, "trackName");
    }

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty())
        Add_TechnicalAttributeBoolean(Child, MI.Retrieve(Stream_Other, StreamPos, "TimeCode_Stripped").To_UTF8(), "Stripped");

    if (Is1_5)
        Child->XmlCommentOut="(timecodeFormat not in XSD)";
}

//---------------------------------------------------------------------------
void EbuCore_Transform_Metadata(Node* Parent, MediaInfo_Internal &MI, size_t StreamPos, bool Is1_5)
{
    Node* Child=Parent->Add_Child("ebucore:metadataFormat", true);
    Child->Add_Attribute_IfNotEmpty(MI, Stream_Other, StreamPos, Other_Format, "metadataFormatName");

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty() || !MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
    {
        Node* Child2=Child->Add_Child("ebucore:metadataTrack", true);
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Other, StreamPos, Other_ID, "trackId");
        Child2->Add_Attribute_IfNotEmpty(MI, Stream_Other, StreamPos, Other_Title, "trackName");
    }

    if (Is1_5)
        Child->XmlCommentOut="(metadataFormat not in XSD)";
}

//---------------------------------------------------------------------------
Ztring Export_EbuCore::Transform(MediaInfo_Internal &MI, version Version, acquisitiondataoutputmode AcquisitionDataOutputMode, format Format, const Ztring& ExternalMetadataValues, const Ztring& ExternalMetaDataConfig)
{
    bool UseExternalMetaData=(!ExternalMetaDataConfig.empty() && !ExternalMetadataValues.empty());
    bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();
    bool HideFileName=HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_CompleteName);

    //Current date/time is ISO format
    time_t Seconds=time(NULL);
    string DateTime=Ztring().Date_From_Seconds_1970((int32u)Seconds).To_UTF8();
    if (!DateTime.empty())
    {
        Text_Replace(DateTime, "UTC ", "");
        Text_Replace(DateTime, " ", "T");
    }

    size_t As11_Core_Pos=(size_t)-1;
    size_t As11_Segmentation_Pos=(size_t)-1;
    size_t As11_UkDpp_Pos=(size_t)-1;
    for (size_t StreamPos_Temp=0; StreamPos_Temp<MI.Count_Get(Stream_Other); StreamPos_Temp++)
    {
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 Core")
            As11_Core_Pos=StreamPos_Temp;
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 Segmentation")
            As11_Segmentation_Pos=StreamPos_Temp;
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 UKDPP")
            As11_UkDpp_Pos=StreamPos_Temp;
    }

    //ebuCoreMain
    Node* Node_CoreMain = new Node("ebucore:ebuCoreMain");
    Node_CoreMain->Add_Attribute("xmlns:dc", "http://purl.org/dc/elements/1.1/");
    if (Version==Version_1_5)
    {
        Node_CoreMain->Add_Attribute("xmlns:ebucore", "urn:ebu:metadata-schema:ebuCore_2014");
        Node_CoreMain->Add_Attribute("xmlns:xalan", "http://xml.apache.org/xalan");
        Node_CoreMain->Add_Attribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
        Node_CoreMain->Add_Attribute("xsi:schemaLocation", "urn:ebu:metadata-schema:ebuCore_2014 http://www.ebu.ch/metadata/schemas/EBUCore/20140318/EBU_CORE_20140318.xsd");
        Node_CoreMain->Add_Attribute("version", "1.5");
    }
    else if (Version==Version_1_6)
    {
        Node_CoreMain->Add_Attribute("xmlns:ebucore", "urn:ebu:metadata-schema:ebuCore_2015");
        Node_CoreMain->Add_Attribute("xmlns:xalan", "http://xml.apache.org/xalan");
        Node_CoreMain->Add_Attribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
        Node_CoreMain->Add_Attribute("xsi:schemaLocation", string("urn:ebu:metadata-schema:ebuCore_2015 http")+string(MediaInfoLib::Config.Https_Get()?"s":"")+"://www.ebu.ch/metadata/schemas/EBUCore/20150522/ebucore_20150522.xsd");
        Node_CoreMain->Add_Attribute("version", "1.6");
    }
    else if (Version==Version_1_8)
    {
        Node_CoreMain->Add_Attribute("xmlns:ebucore", "urn:ebu:metadata-schema:ebucore");
        Node_CoreMain->Add_Attribute("xmlns:xalan", "http://xml.apache.org/xalan");
        Node_CoreMain->Add_Attribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
        Node_CoreMain->Add_Attribute("xsi:schemaLocation", string("urn:ebu:metadata-schema:ebucore http")+string(MediaInfoLib::Config.Https_Get()?"s":"")+"://www.ebu.ch/metadata/schemas/EBUCore/20171009/ebucore.xsd");
        Node_CoreMain->Add_Attribute("version", "1.8");
        Node_CoreMain->Add_Attribute("writingLibraryName", "MediaInfoLib");
        if (!HideEnvironment)
            Node_CoreMain->Add_Attribute("writingLibraryVersion", MediaInfoLib::Config.Info_Version_Get().SubString(__T(" - v"), Ztring()).To_UTF8());
    }
    if (!HideEnvironment)
    {
        string Date=DateTime.substr(0, 10);
        Node_CoreMain->Add_Attribute("dateLastModified", Date);
        string Time=DateTime.substr(11);
        Node_CoreMain->Add_Attribute("timeLastModified", Time);
    }

    //coreMetadata
    Node* Node_CoreMetadata=Node_CoreMain->Add_Child("ebucore:coreMetadata", true);

    //format
    Node* Node_Format=new Node("ebucore:format", true);

    //Use external metadata
    if (UseExternalMetaData)
    {
        string FileName;
        if (!MI.Retrieve(Stream_General, 0, General_FileName).empty())
            FileName=MI.Retrieve(Stream_General, 0, General_FileName).To_UTF8();
        if (!MI.Retrieve(Stream_General, 0, General_FileExtension).empty())
            FileName+='.'+MI.Retrieve(Stream_General, 0, General_FileExtension).To_UTF8();
        if (FileName.empty())
        {
            MediaInfoLib::Config.Log_Send(0xC0, 0xFF, 0, "File name not found in external metadata file");
            delete Node_CoreMain;
            delete Node_Format;
            return Ztring();
        }

        if (!ExternalMetadata(Variant(FileName).To_Ztring(), ExternalMetadataValues, ExternalMetaDataConfig, ZtringList(__T("ebucore:ebuCoreMain;ebucore:coreMetadata")), __T("ebucore:format"), Node_CoreMetadata, Node_Format))
        {
            delete Node_CoreMain;
            delete Node_Format;
            return Ztring();
        }
    }

    if (!UseExternalMetaData)
    {
        //title
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:title", string(), "typeLabel", "PROGRAMME TITLE", true);
            Child->Add_Child("dc:title", MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").To_UTF8(), true);
        }
        else if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:title", string(), "typeLabel", "EPISODE TITLE NUMBER", true);
            Child->Add_Child("dc:title", MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").To_UTF8(), true);
        }

        //alternativeTitle
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "SeriesTitle").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:alternativeTitle", string(), "typeLabel", "SERIES TITLE", true);
            Child->Add_Child("dc:title", MI.Retrieve(Stream_Other, As11_Core_Pos, "SeriesTitle").To_UTF8(), true);
        }
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").empty() && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:alternativeTitle", string(), "typeLabel", "EPISODE TITLE NUMBER", true);
            Child->Add_Child("dc:title", MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").To_UTF8(), true);
        }

        //description
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "Synopsis", "ebucore:description", "typeLabel", "SYNOPSIS", "dc:description", true, true);

        //ProductPlacement
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductPlacement").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:description", string(), "typeLabel", "PRODUCT PLACEMENT", true);
            Child->Add_Child("dc:description", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductPlacement")=="yes"?std::string("true"):std::string("false"), true);
        }

        //ContactEmail / ContactTelephoneNumber
        if (As11_UkDpp_Pos!=(size_t)-1 && (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").empty() || !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").empty()))
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:contributor", true);
            Node* Child2=Child->Add_Child("ebucore:contactDetails", true);
            Node* Child3=Child2->Add_Child("ebucore:details", true);
            if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").empty())
                Child3->Add_Child("ebucore:emailAddress", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").To_UTF8(), true);
            if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").empty())
                Child3->Add_Child("ebucore:telephoneNumber", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").To_UTF8(), true);
            Child->Add_Child("ebucore:role", string(), "typeLabel", "contact", true);
        }

        //Originator
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Originator").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:contributor", true);
            Node* Child2=Child->Add_Child("ebucore:organisationDetails", true);
            Child2->Add_Child("ebucore:organisationName", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Originator").To_UTF8(), true);
            Child->Add_Child("ebucore:role", string(), "typeLabel", "originator", true);
        }

        //Distributor
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Distributor").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:contributor", true);
            Node* Child2=Child->Add_Child("ebucore:organisationDetails", true);
            Child2->Add_Child("ebucore:organisationName", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Distributor").To_UTF8(), true);
            Child->Add_Child("ebucore:role", string(), "typeLabel", "distributor", true);
        }

        //date
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "CopyrightYear").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:date", true);
            Child->Add_Child("ebucore:copyrighted", string(), "startYear", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "CopyrightYear").To_UTF8(), true);
        }

        //type
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Genre").empty())
        {
            Node* Child=Node_CoreMetadata->Add_Child("ebucore:type", true);
            Child->Add_Child("ebucore:genre", string(), "typeDefinition", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Genre").To_UTF8(), true);
        }
    }

    //format - videoFormat
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Video); Pos++)
        EbuCore_Transform_Video(Node_Format, MI, Pos, Version);

    //format - audioFormat
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Audio); Pos++)
        EbuCore_Transform_Audio(Node_Format, MI, Pos, Version);

    //format - containerFormat
    Node* Node_Format_ContainerFormat=Node_Format->Add_Child("ebucore:containerFormat", true);
    Node_Format_ContainerFormat->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, General_Format, Version>=Version_1_6?"containerFormatName":"formatLabel");
    if (Version >= Version_1_6)
    {
        string Version=MI.Retrieve(Stream_General, 0, General_Format_Version).To_UTF8();
        if (!Version.empty())
        {
            Text_Replace(Version, "Version ", string());
            Node_Format_ContainerFormat->Add_Attribute("containerFormatVersionId", Version);
        }
        Node_Format_ContainerFormat->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, MI.Retrieve(Stream_General, 0, General_UniqueID).empty()?General_ID:General_UniqueID, "containerFormatId");
        Node* Node_Format_ContainerFormat_ContainerEncoding=Node_Format_ContainerFormat->Add_Child("ebucore:containerEncoding", true);
        Node_Format_ContainerFormat_ContainerEncoding->Add_Attribute_IfNotEmpty(MI, Stream_General, 0, General_Format, "formatLabel");
        //if (Version>=Version_1_6 && !MI.Retrieve(Stream_General, 0, General_Format_Profile).empty())
        //    ToReturn+=" containeFormatProfile=\""+MI.Retrieve(Stream_General, 0, General_Format_Profile).To_UTF8()+"\"";
    }
    if (!MI.Retrieve(Stream_General, 0, General_CodecID).empty() || (!MI.Retrieve(Stream_General, 0, General_Format_Commercial_IfAny).empty()))
    {
        Node* Child=Node_Format_ContainerFormat->Add_Child("ebucore:codec", true);
        if (!MI.Retrieve(Stream_General, 0, General_CodecID).empty())
        {   
            Node* Child2=Child->Add_Child("ebucore:codecIdentifier", true);
            Child2->Add_Child("dc:identifier", MI.Retrieve(Stream_General, 0, General_CodecID).To_UTF8(), true);
        }
        if (!MI.Retrieve(Stream_General, 0, General_Format_Commercial_IfAny).empty())
            Child->Add_Child("ebucore:name", MI.Retrieve(Stream_General, 0, General_Format_Commercial_IfAny).To_UTF8(), true);
    }
    //format - containerFormat - technicalAttributeString - AS11ShimName
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_Core_Pos, "ShimName", Node_Format_ContainerFormat, "AS11ShimName", Version);

    //format - containerFormat - technicalAttributeString - AS11ShimVersion
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_Core_Pos, "ShimVersion", Node_Format_ContainerFormat, "AS11ShimVersion", Version);

    //format - containerFormat - technicalAttributeString - Format_Profile
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "Format_Profile", Node_Format_ContainerFormat, "FormatProfile", Version);

    //format - containerFormat - technicalAttributeString - Format_Settings
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "Format_Settings", Node_Format_ContainerFormat, "FormatSettings", Version);

    //format - containerFormat - technicalAttributeString - Encoded_Application
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "Encoded_Application", Node_Format_ContainerFormat, "WritingApplication", Version);

    //format - containerFormat - technicalAttributeString - Encoded_Library
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "Encoded_Library/String", Node_Format_ContainerFormat, "WritingLibrary", Version);

    //format - containerFormat - technicalAttributeString - ErrorDetectionType
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "ErrorDetectionType", Node_Format_ContainerFormat, "ErrorDetectionType", Version);

    //format - containerFormat - technicalAttributeString - Attachments
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_General, 0, "Attachments", Node_Format_ContainerFormat, "Attachments", Version);

    //format - SigningPresent
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SigningPresent").empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:signingFormat", "", "signingPresenceFlag", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SigningPresent")=="Yes"?"true":"false", true);
        if (Version==Version_1_5)
            Child->XmlCommentOut="(signingPresenceFlag not in XSD)";
    }

    //format - dataFormat
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Text); Pos++)
        EbuCore_Transform_Text(Node_Format, MI, Pos);

    //format - ClosedCaptionsPresent
    string ClosedCaptionsPresent;
    if (As11_Core_Pos!=(size_t)-1)
        ClosedCaptionsPresent=MI.Retrieve(Stream_Other, As11_Core_Pos, "ClosedCaptionsPresent").To_UTF8();
    if (!ClosedCaptionsPresent.empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:dataFormat", true);
        Node* Child2=Child->Add_Child("ebucore:captioningFormat", "", "captioningPresenceFlag", ClosedCaptionsPresent=="Yes"?"true":"false", true);
        Child2->Add_Attribute("closed", "true");
    }

    //format - OpenCaptionsPresent
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent").empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:dataFormat", true);
        Node* Child2=Child->Add_Child("ebucore:captioningFormat", "", "captioningPresenceFlag", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent")=="Yes"?"true":"false", true);
        Child2->Add_Attribute("closed", "false");
    }

    //format - time codes
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
        if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Time code")
            EbuCore_Transform_TimeCode(Node_Format, MI, Pos, Version==Version_1_5);

    //format - Metadata
    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
        if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Metadata")
            EbuCore_Transform_Metadata(Node_Format, MI, Pos, Version==Version_1_5);

    for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
        if (MI.Retrieve(Stream_Other, Pos, Other_Format)=="Acquisition Metadata")
            EbuCore_Transform_AcquisitionMetadata(Node_Format, MI, Pos, Version, AcquisitionDataOutputMode);

    //format - technicalAttributeString - LineUpStart
    bool startDone=false;
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "LineUpStart").empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:start", string(), "typeLabel", "LineUpStart", true);
        Child->Add_Child("ebucore:timecode", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "LineUpStart").To_UTF8(), true);
        startDone=true;
    }

    //format - technicalAttributeString - IdentClockStart
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "IdentClockStart").empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:start", string(), "typeLabel", "IdentClockStart", true);
        if (Version==Version_1_5 && startDone)
            Child->XmlCommentOut="Not valid in XSD";
        Child->Add_Child("ebucore:timecode", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "IdentClockStart").To_UTF8(), true);
    }

    //format - duration
    bool durationDone=false;
    float64 DurationS=MI.Retrieve(Stream_General, 0, General_Duration).To_float64()/1000;
    if (!MI.Retrieve(Stream_General, 0, General_Duration).empty() && DurationS>=0 && DurationS<18446744073709551616.0) //Seconds as int64u
    {
        int64u Seconds=(int64u)DurationS;
        int64u DurationH=Seconds/(60*60);
        int64u DurationM=Seconds/60%60;
        DurationS-=Seconds; //Fractional part, exact
        DurationS+=Seconds%60;
        string Duration;
        if (DurationH)
            Duration+=Ztring::ToZtring(DurationH).To_UTF8()+'H';
        if (DurationM)
            Duration+=Ztring::ToZtring(DurationM).To_UTF8()+'M';
        Duration+=Ztring::ToZtring(DurationS, 3).To_UTF8()+'S';

        Node* Child=Node_Format->Add_Child("ebucore:duration", true);
        Child->Add_Child("ebucore:normalPlayTime", "PT"+Duration, true);
        durationDone=true;
    }

    //format - duration
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TotalProgrammeDuration").empty())
    {
        Node* Child=Node_Format->Add_Child("ebucore:duration", string(), "typeLabel", "TotalProgrammeDuration", true);
        if (Version==Version_1_5 && durationDone)
            Child->XmlCommentOut="Not valid in XSD";
        Child->Add_Child("ebucore:timecode", MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TotalProgrammeDuration").To_UTF8(), true);
    }

    //format - fileSize
    Node_Format->Add_Child_IfNotEmpty(MI, Stream_General, 0, General_FileSize, "ebucore:fileSize", true);

    //format - fileName
    if (!HideFileName && !MI.Retrieve(Stream_General, 0, General_FileName).empty())
    {
        string Name=MI.Retrieve(Stream_General, 0, General_FileName).To_UTF8();
        if (!MI.Retrieve(Stream_General, 0, General_FileExtension).empty())
        {
            Name+='.';
            Name+=MI.Retrieve(Stream_General, 0, General_FileExtension).To_UTF8();
        }
        Node_Format->Add_Child("ebucore:fileName", Name, true);
    }

    //format - locator
    if (!HideFileName)
        Node_Format->Add_Child_IfNotEmpty(MI, Stream_General, 0, General_CompleteName, "ebucore:locator", true);

    //format - technicalAttributeString - AudioLoudnessStandard
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "AudioLoudnessStandard", Node_Format, "AudioLoudnessStandard");

    //format - technicalAttributeString - AudioDescriptionType
    Add_TechnicalAttributeString_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "AudioDescriptionType", Node_Format, "AudioDescriptionType");

    //format - technicalAttributeString - overallBitRate
    Add_TechnicalAttributeInteger_IfNotEmpty(MI, Stream_General, 0, General_OverallBitRate, Node_Format, "OverallBitRate", Version_Max, Version>=Version_1_6?"bps":NULL);

    //format - technicalAttributeString - ProgrammeHasText
    Add_TechnicalAttributeBoolean_IfNotEmpty(MI, Stream_Other, As11_Core_Pos, "ProgrammeHasText", Node_Format, "ProgrammeHasText");

    //format - technicalAttributeString - AudioDescriptionPresent
    Add_TechnicalAttributeBoolean_IfNotEmpty(MI, Stream_Other, As11_Core_Pos, "AudioDescriptionPresent", Node_Format, "AudioDescriptionPresent");

    //format - dateCreated
    if (!MI.Retrieve(Stream_General, 0, General_Encoded_Date).empty())
    {
        string DateTime=MI.Retrieve(Stream_General, 0, General_Encoded_Date).To_UTF8();
        if (DateTime.size()>=4 && DateTime.find(" UTC", DateTime.size()-4)!=string::npos)
            DateTime.erase(DateTime.size()-4);
        Node* Child=Node_Format->Add_Child("ebucore:dateCreated", true);
        string Date=DateTime.substr(0, 10);
        Child->Add_Attribute("startDate", Date);
        if (DateTime.size()>11)
        {
            string Time=DateTime.substr(11);
            Child->Add_Attribute("startTime", Time);
        }
    }

    //format - dateModified
    if (!MI.Retrieve(Stream_General, 0, General_Tagged_Date).empty())
    {
        string DateTime=MI.Retrieve(Stream_General, 0, General_Tagged_Date).To_UTF8();
        if (DateTime.size()>=4 && DateTime.find(" UTC", DateTime.size()-4)!=string::npos)
            DateTime.erase(DateTime.size()-4);
        Node* Child=Node_Format->Add_Child("ebucore:dateModified", true);
        string Date=DateTime.substr(0, 10);
        Child->Add_Attribute("startDate", Date);
        if (DateTime.size()>11)
        {
            string Time=DateTime.substr(11);
            Child->Add_Attribute("startTime", Time);
        }
    }

    if (!UseExternalMetaData)
    {
        Node_CoreMetadata->Childs.push_back(Node_Format);

        //identifier
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "ProductionNumber", "ebucore:identifier", "typeLabel", "PRODUCTION NUMBER", "dc:identifier", true, true);
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "OtherIdentifier", "ebucore:identifier", "typeLabel", "INTERNAL IDENTIFIER", "dc:identifier", true, true);
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "OtherIdentifierType", "ebucore:identifier", "typeLabel", "INTERNAL IDENTIFIER TYPE", "dc:identifier", true, true);

        //format - PrimaryAudioLanguage
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_Core_Pos, "PrimaryAudioLanguage", "ebucore:language", "typeLabel", "PrimaryAudioLanguage", "dc:language", true, true);

        //format - SecondaryAudioLanguage
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "SecondaryAudioLanguage", "ebucore:language", "typeLabel", "SecondaryAudioLanguage", "dc:language", true, true);

        //format - TertiaryAudioLanguage
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "TertiaryAudioLanguage", "ebucore:language", "typeLabel", "TertiaryAudioLanguage", "dc:language", true, true);

        //language
        Node_CoreMetadata->Add_Child_IfNotEmpty(MI, Stream_Other, As11_UkDpp_Pos, "ProgrammeTextLanguage", "ebucore:language", "typeLabel", "ProgrammeTextLanguage", "dc:language", true, true);

        //part
        if (As11_Segmentation_Pos!=(size_t)-1)
        {
            size_t Pos=1;
            for (;;)
            {
                string Content=MI.Retrieve(Stream_Other, As11_Segmentation_Pos, Ztring::ToZtring(Pos).To_UTF8()).To_UTF8();
                if (Content.empty())
                    break;

                string Begin=Text_SubString(Content, string(), " + ");
                string Duration=Text_SubString(Content, " + ", " = ");

                Node* Child=Node_CoreMetadata->Add_Child("ebucore:part", true);
                Child->Add_Attribute("partNumber", Ztring::ToZtring(Pos).To_UTF8());
                Child->Add_Attribute("partTotalNumber", MI.Retrieve(Stream_Other, As11_Segmentation_Pos, "PartTotal").To_UTF8());
                Child->Add_Child("ebucore:partStartTime", true)->Add_Child("ebucore:timecode", Begin, true);
                Child->Add_Child("ebucore:partDuration", true)->Add_Child("ebucore:timecode", Duration, true);
                Pos++;
            }
        }
    }

    string ToReturn;
    if(Format==Format_JSON)
        ToReturn=To_JSON(*Node_CoreMain, 0, true, true);
    else
        ToReturn=To_XML(*Node_CoreMain, 0, true, true);
    delete Node_CoreMain;

    return Export_ToZtring(ToReturn);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
