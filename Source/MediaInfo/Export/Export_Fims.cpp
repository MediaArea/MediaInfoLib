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
#if defined(MEDIAINFO_FIMS_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_Fims.h"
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
string Fims_XML_Encode (const string& Data)
{
    string Result;
    wstring::size_type Pos;
    for (Pos=0; Pos<Data.size(); Pos++)
    {
        switch (Data[Pos])
        {
            case '"': Result+="&quot;"; break;
            case '&': Result+="&amp;"; break;
            case '\'': Result+="&apos;"; break;
            case '<': Result+="&lt;"; break;
            case '>': Result+="&gt;"; break;
            default: Result+=Data[Pos];
        }
    }
     return Result;
}

//---------------------------------------------------------------------------
string Fims_XML_Comment_Encode (const string& Data)
{
    //"--" is not permitted inside a comment and a comment can not end with "-"
    string Result=Fims_XML_Encode(Data);
    for (size_t Pos=0; Pos<Result.size(); Pos++)
        if (Result[Pos]=='-' && (Pos+1==Result.size() || Result[Pos+1]=='-'))
            Result.insert(++Pos, 1, ' ');
    return Result;
}

//---------------------------------------------------------------------------
int32u Fims_VideoCompressionCodeCS_termID(MediaInfo_Internal &MI, size_t StreamPos)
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
int32u Fims_AudioCompressionCodeCS_termID(MediaInfo_Internal &MI, size_t StreamPos)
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

string Fims_AudioCompressionCodeCS_Name(int32u termID, MediaInfo_Internal &MI, size_t StreamPos) //xxyyzz: xx=main number, yy=sub-number, zz=sub-sub-number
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
Export_Fims::Export_Fims ()
{
}

//---------------------------------------------------------------------------
Export_Fims::~Export_Fims ()
{
}

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
string Fims_Transform_Video(string &ToReturn, MediaInfo_Internal &MI, size_t StreamPos, Export_Fims::version Version)
{
    size_t As11_UkDpp_Pos=(size_t)-1;
    for (size_t StreamPos_Temp=0; StreamPos_Temp<MI.Count_Get(Stream_Other); StreamPos_Temp++)
    {
        if (MI.Retrieve(Stream_Other, StreamPos_Temp, Other_Format)=="AS-11 UKDPP")
            As11_UkDpp_Pos=StreamPos_Temp;
    }

    ToReturn+="\t\t\t\t<bms:videoFormat";
    //if (!MI.Retrieve(Stream_Video, StreamPos, Video_ID).empty())
    //    ToReturn+=" videoFormatId=\""+MI.Retrieve(Stream_Video, StreamPos, Video_ID).To_UTF8()+"\"";
    ToReturn+=">";
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Format_Version).empty())
        ToReturn+=" <!-- videoFormatVersionId=\""+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Format_Version).To_UTF8())+"\" -->";
    ToReturn+="\n";

    ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";

    //flag_3D
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_MultiView_Count).empty())
        ToReturn+="\t\t\t\t\t<bms:flag_3D>true</bms:flag_3D>\n";

    //technicalAttributeString - ActiveFormatDescription
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ActiveFormatDescription).empty())
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"ActiveFormatDescription\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_ActiveFormatDescription).To_UTF8())+"</bms:technicalAttribute>\n";

    //technicalAttributeString - Standard
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Standard).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"Standard\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Standard).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - ColorSpace
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ColorSpace).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"ColorSpace\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_ColorSpace).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - ChromaSubsampling
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ChromaSubsampling).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"ChromaSubsampling\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_ChromaSubsampling).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - colour_primaries
    if (!MI.Retrieve(Stream_Video, StreamPos, "colour_primaries").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"colour_primaries\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, "colour_primaries").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - transfer_characteristics
    if (!MI.Retrieve(Stream_Video, StreamPos, "transfer_characteristics").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"transfer_characteristics\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, "transfer_characteristics").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - matrix_coefficients
    if (!MI.Retrieve(Stream_Video, StreamPos, "matrix_coefficients").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"matrix_coefficients\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, "matrix_coefficients").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - colour_range
    if (!MI.Retrieve(Stream_Video, StreamPos, "colour_range").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"colour_range\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, "colour_range").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - StreamSize
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_StreamSize).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"integer\" typeLabel=\"StreamSize\""+(Version>=Export_Fims::Version_1_2?string(" unit=\"byte\""):string())+">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_StreamSize).To_UTF8())+"</bms:technicalAttribute>"+(Version<Export_Fims::Version_1_2?string(" <!-- unit=\"byte\" -->"):string())+"\n";
    }

    //technicalAttributeString - BitDepth
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_BitDepth).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"integer\" typeLabel=\"BitDepth\""+(Version>=Export_Fims::Version_1_2?string(" unit=\"bit\""):string())+">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_BitDepth).To_UTF8())+"</bms:technicalAttribute>"+(Version<Export_Fims::Version_1_2?string(" <!-- unit=\"bit\" -->"):string())+"\n";
    }

    //technicalAttributeString
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaManufacturer").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"FPAManufacturer\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaManufacturer").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaVersion").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"FPAVersion\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaVersion").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeBoolean - Format_Settings_CABAC
    if (MI.Retrieve(Stream_Video, StreamPos, Video_Format)=="AVC" && !MI.Retrieve(Stream_Video, StreamPos, Video_Format_Settings_CABAC).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"boolean\" typeLabel=\"CABAC\">"+string(MI.Retrieve(Stream_Video, StreamPos, Video_Format_Settings_CABAC)=="Yes"?"true":"false")+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeBoolean - Format_Settings_MBAFF
    if (MI.Retrieve(Stream_Video, StreamPos, Video_Format)=="AVC" && !MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"boolean\" typeLabel=\"MBAFF\">"+string(MI.Retrieve(Stream_Video, StreamPos, Video_ScanType)=="MBAFF"?"true":"false")+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeBoolean - FpaPass
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaPass").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"boolean\" typeLabel=\"MBAFF\">"+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "FpaPass")=="Yes"?"true":"false")+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - VideoComments
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "VideoComments").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"VideoComments\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "VideoComments").To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //width
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Width).empty())
    {
        string Width;
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Width_Original).empty())
            Width=MI.Retrieve(Stream_Video, StreamPos, Video_Width_Original).To_UTF8();
        else
            Width=MI.Retrieve(Stream_Video, StreamPos, Video_Width).To_UTF8();
        ToReturn+="\t\t\t\t\t<bms:displayWidth unit=\"pixel\">"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Width).To_UTF8())+"</bms:displayWidth>\n";
    }

    //height
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Height).empty())
    {
        string Height;
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).empty())
            Height=MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).To_UTF8();
        else
            Height=MI.Retrieve(Stream_Video, StreamPos, Video_Height).To_UTF8();
        ToReturn+="\t\t\t\t\t<bms:displayHeight unit=\"pixel\">"+Fims_XML_Encode(Height)+"</bms:displayHeight>\n";
    }

    //frameRate
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).empty())
    {
        string FrameRateString=MI.Retrieve(Stream_Video, StreamPos, Video_FrameRate).To_UTF8();
        string factorNumerator, factorDenominator;
        if (FrameRateString=="23.976")
        {
            factorNumerator="24000";
            factorDenominator="1001";
        }
        if (FrameRateString=="29.970")
        {
            factorNumerator="30000";
            factorDenominator="1001";
        }
        if (FrameRateString=="59.940")
        {
            factorNumerator="60000";
            factorDenominator="1001";
        }
        if (factorNumerator.empty())
        {
            factorNumerator=Ztring::ToZtring(Variant::From_Text(FrameRateString).To_float64()*1000, 0).To_UTF8();
            factorDenominator="1000";
        }
        ToReturn+="\t\t\t\t\t<bms:frameRate";
        ToReturn+=" numerator=\""+Fims_XML_Encode(factorNumerator)+"\"";
        ToReturn+=" denominator=\""+Fims_XML_Encode(factorDenominator)+"\"";
        ToReturn+=">"+Ztring::ToZtring(Variant::From_Text(FrameRateString).To_float64(), 0).To_UTF8();
        ToReturn+="</bms:frameRate>\n";
    }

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
        if (factorNumerator.empty())
        {
            factorNumerator=Ztring::ToZtring(Variant::From_Text(AspectRatioString).To_float64()*1000, 0).To_UTF8();
            factorDenominator="1000";
        }
        ToReturn+="\t\t\t\t\t<bms:aspectRatio";
        ToReturn+=" numerator=\""+Fims_XML_Encode(factorNumerator)+"\"";
        ToReturn+=" denominator=\""+Fims_XML_Encode(factorDenominator)+"\"";
        ToReturn+=">"+Ztring::ToZtring(MI.Retrieve(Stream_Video, StreamPos, Video_DisplayAspectRatio).To_float64(), 0).To_UTF8();
        ToReturn+="</bms:aspectRatio>\n";
    }

    //videoEncoding
    //if (!MI.Retrieve(Stream_Video, StreamPos, Video_Format_Profile).empty())
    {
        int32u TermID=Fims_VideoCompressionCodeCS_termID(MI, StreamPos);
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
        ToReturn+="\t\t\t\t\t<bms:videoEncoding typeLabel=\""+Fims_XML_Encode(typeLabel)+"\"";
        ToReturn+=">\n";
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Format).empty())
            ToReturn+="\t\t\t\t\t\t<bms:family>"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Format).To_UTF8())+"</bms:family>\n";
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).empty())
        {
            ToReturn+="\t\t\t\t\t\t<!-- <bms:identifier>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_CodecID).To_UTF8())+"</dc:identifier> -->\n";
        }
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Format_Commercial_IfAny).empty())
            ToReturn+="\t\t\t\t\t\t<!-- <ebucore:name>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Format_Commercial_IfAny).To_UTF8())+"</ebucore:name> -->\n";
        ToReturn+="\t\t\t\t\t</bms:videoEncoding>\n";
    }

    //videoTrack
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ID).empty() || !MI.Retrieve(Stream_Video, StreamPos, Video_Title).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:videoTrack";
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_Title).empty())
            ToReturn+=" trackName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Title).To_UTF8())+"\"";
        ToReturn+="/>";
        if (!MI.Retrieve(Stream_Video, StreamPos, Video_ID).empty())
            ToReturn+=" <!-- trackId=\""+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_ID).To_UTF8())+"\" -->";
        ToReturn+="\n";
    }

    //bitRate
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_BitRate).empty())
        ToReturn+="\t\t\t\t\t<bms:bitRate>"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_BitRate).To_UTF8())+"</bms:bitRate>\n";

    //bitRateMax
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Maximum).empty())
        ToReturn+="\t\t\t\t\t <!-- <bms:bitRateMax>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Maximum).To_UTF8())+"</bms:bitRateMax> -->\n";

    //bitRateMode
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Mode).empty())
    {
        string bitRateMode=MI.Retrieve(Stream_Video, StreamPos, Video_BitRate_Mode).To_UTF8();
        if (bitRateMode=="CBR")
            bitRateMode="constant";
        if (bitRateMode=="VBR")
            bitRateMode="variable";
        ToReturn+="\t\t\t\t\t<bms:bitRateMode>"+Fims_XML_Encode(bitRateMode)+"</bms:bitRateMode>\n";
    }

    //lines
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).empty())
        ToReturn+="\t\t\t\t<bms:lines>"+Fims_XML_Encode(MI.Retrieve(Stream_Video, StreamPos, Video_Height_Original).To_UTF8())+"</bms:lines>\n";

    //scanningFormat
    if (!MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).empty())
    {
        string ScanType=MI.Retrieve(Stream_Video, StreamPos, Video_ScanType).To_UTF8();
        if (ScanType=="MBAFF")
            ScanType="Interlaced";
        ScanType=Text_LowerCase(ScanType);
        ToReturn+="\t\t\t\t\t<bms:scanningFormat>"+Fims_XML_Encode(ScanType)+"</bms:scanningFormat>\n";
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
        ToReturn+="\t\t\t\t\t<bms:scanningOrder>"+Fims_XML_Encode(ScanOrder)+"</bms:scanningOrder>\n";
    }

    ToReturn+="\t\t\t\t</bms:videoFormat>\n";

    return ToReturn;
}

//---------------------------------------------------------------------------
string Fims_Transform_Audio(string &ToReturn, MediaInfo_Internal &MI, size_t StreamPos, Export_Fims::version Version)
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

    ToReturn+="\t\t\t\t<bms:audioFormat";
    //if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).empty())
    //    ToReturn+=" audioFormatId=\""+MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).To_UTF8()+"\"";
    ToReturn+=">";
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Version).empty())
        ToReturn+=" <!-- audioFormatVersionId=\""+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Version).To_UTF8())+"\" -->";
    ToReturn+="\n";

    ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";

    //format - technicalAttributeString - ChannelPositions
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelPositions).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"ChannelPositions\">"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelPositions).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //format - technicalAttributeString - ChannelLayout
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"ChannelLayout\">"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_ChannelLayout).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - Format_Settings_Endianness
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Settings_Endianness).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"Endianness\">"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Settings_Endianness).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - Format_Settings_Wrapping
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Settings_Wrapping).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"Wrapping\">"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Settings_Wrapping).To_UTF8())+"</bms:technicalAttribute>\n";
    }

    //technicalAttributeString - StreamSize
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_StreamSize).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"integer\" typeLabel=\"StreamSize\""+(Version>=Export_Fims::Version_1_2?string(" unit=\"byte\""):string())+">"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_StreamSize).To_UTF8())+"</bms:technicalAttribute>"+(Version<Export_Fims::Version_1_2?string(" <!-- unit=\"byte\" -->"):string())+"\n";
    }

    //technicalAttributeString
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioComments").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:comment typeLabel=\"AudioComments\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioComments").To_UTF8())+"</bms:comment>\n";
    }

    //samplingRate
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_SamplingRate).empty())
        ToReturn+="\t\t\t\t\t<bms:samplingRate>"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_SamplingRate).To_UTF8())+"</bms:samplingRate>\n";

    //audioEncoding
    //if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Profile).empty())
    {
        int32u TermID=Fims_AudioCompressionCodeCS_termID(MI, StreamPos);
        string typeLabel;
        string TermID_String;
        if (TermID)
        {
            typeLabel=Fims_AudioCompressionCodeCS_Name(TermID, MI, StreamPos);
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
        ToReturn+="\t\t\t\t\t<bms:audioEncoding typeLabel=\""+Fims_XML_Encode(typeLabel)+"\">\n";
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).empty())
            ToReturn+="\t\t\t\t\t\t<bms:family>"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8())+"</bms:family>\n";
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_CodecID).empty())
        {
            ToReturn+="\t\t\t\t\t\t<!-- <dc:identifier>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_CodecID).To_UTF8())+"</dc:identifier> -->\n";
        }
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Commercial_IfAny).empty())
            ToReturn+="\t\t\t\t\t\t<!-- <ebucore:name>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Format_Commercial_IfAny).To_UTF8())+"</ebucore:name> -->\n";
        ToReturn+="\t\t\t\t\t</bms:audioEncoding>\n";
    }

    //audioTrackConfiguration
    if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "AudioTrackLayout").empty())
    {
        ToReturn+="\t\t\t\t\t<bms:trackConfiguration typeLabel=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "AudioTrackLayout").To_UTF8())+"\"/>\n";
    }

    //audioTrack
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).empty() || !MI.Retrieve(Stream_Audio, StreamPos, Audio_Title).empty() || !MI.Retrieve(Stream_Audio, StreamPos, Audio_Language).empty())
    {
        ToReturn+="\t\t\t\t\t<bms:audioTrack";
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Language).empty())
            ToReturn+=" trackLanguage=\""+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Language).To_UTF8())+"\"";
        ToReturn+="/>";
        if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).empty())
        {
            string ID=MI.Retrieve(Stream_Audio, StreamPos, Audio_ID).To_UTF8();
            Text_Replace(ID, " / ", "_");
            ToReturn+=" <!-- trackId=\""+Fims_XML_Comment_Encode(ID)+"\" -->";
        }
        ToReturn+="\n";
   }

    //channels
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_).empty())
        ToReturn+="\t\t\t\t\t<bms:channels>"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_Channel_s_).To_UTF8())+"</bms:channels>\n";

    //bitRate
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate).empty())
        ToReturn+="\t\t\t\t\t<bms:bitRate>"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate).To_UTF8())+"</bms:bitRate>\n";

    //bitRateMax
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Maximum).empty())
        ToReturn+="\t\t\t\t\t<!-- <bms:bitRateMax>"+Fims_XML_Comment_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Maximum).To_UTF8())+"</bms:bitRateMax> -->\n";

    //bitRateMode
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Mode).empty())
    {
        string bitRateMode=MI.Retrieve(Stream_Audio, StreamPos, Audio_BitRate_Mode).To_UTF8();
        if (bitRateMode=="CBR")
            bitRateMode="constant";
        if (bitRateMode=="VBR")
            bitRateMode="variable";
        ToReturn+="\t\t\t\t\t<bms:bitRateMode>"+Fims_XML_Encode(bitRateMode)+"</bms:bitRateMode>\n";
    }

    //sampleSize
    if (!MI.Retrieve(Stream_Audio, StreamPos, Audio_BitDepth).empty())
        ToReturn+="\t\t\t\t\t<bms:sampleSize>"+Fims_XML_Encode(MI.Retrieve(Stream_Audio, StreamPos, Audio_BitDepth).To_UTF8())+"</bms:sampleSize>\n";

    ToReturn+="\t\t\t\t</bms:audioFormat>\n";

    return ToReturn;
}

//---------------------------------------------------------------------------
string Fims_Transform_Text(string &ToReturn, MediaInfo_Internal &MI, size_t StreamPos)
{
    ToReturn+="\t\t\t\t<!-- (Not implemented)\n";

    ToReturn+="\t\t\t\t<ebucore:dataFormat";
    //if (!MI.Retrieve(Stream_Text, StreamPos, Text_ID).empty())
    //    ToReturn+=" dataFormatId=\""+MI.Retrieve(Stream_Text, StreamPos, Text_ID).To_UTF8()+"\"";
    if (!MI.Retrieve(Stream_Text, StreamPos, Text_Format_Version).empty())
        ToReturn+=" dataFormatVersionId=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Format_Version).To_UTF8())+"\"";
    if (!MI.Retrieve(Stream_Text, StreamPos, Text_Format).empty())
        ToReturn+=" dataFormatName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Format).To_UTF8())+"\"";
    if (!MI.Retrieve(Stream_Text, StreamPos, Text_ID).empty())
        ToReturn+=" dataTrackId=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_ID).To_UTF8())+"\"";
    ToReturn+=">\n";

    //subtitlingTrack
    {
        ToReturn+="\t\t\t\t\t<ebucore:captioningFormat";
        if (!MI.Retrieve(Stream_Text, StreamPos, Text_Format).empty())
            ToReturn+=" captioningFormatName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Format).To_UTF8())+"\"";
        if (!MI.Retrieve(Stream_Text, StreamPos, Text_ID).empty())
            ToReturn+=" trackId=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_ID).To_UTF8())+"\"";
        if (!MI.Retrieve(Stream_Text, StreamPos, Text_Title).empty())
            ToReturn+=" typeLabel=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Title).To_UTF8())+"\"";
        if (!MI.Retrieve(Stream_Text, StreamPos, Text_Language).empty())
            ToReturn+=" language=\""+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Language).To_UTF8())+"\"";
        ToReturn+="/>\n";
        if (!MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).empty() || !MI.Retrieve(Stream_Text, StreamPos, Text_Format_Commercial_IfAny).empty())
        {
            ToReturn+="\t\t\t\t\t<ebucore:codec>\n";
            if (!MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).empty())
            {
                ToReturn+="\t\t\t\t\t\t<ebucore:codecIdentifier>\n";
                ToReturn+="\t\t\t\t\t\t\t<dc:identifier>"+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_CodecID).To_UTF8())+"</dc:identifier>\n";
                ToReturn+="\t\t\t\t\t\t</ebucore:codecIdentifier>\n";
            }
            if (!MI.Retrieve(Stream_Text, StreamPos, Text_Format_Commercial_IfAny).empty())
                ToReturn+="\t\t\t\t\t\t<ebucore:name>"+Fims_XML_Encode(MI.Retrieve(Stream_Text, StreamPos, Text_Format_Commercial_IfAny).To_UTF8())+"</ebucore:name>\n";
            ToReturn+="\t\t\t\t\t</ebucore:codec>\n";
        }
    }

    ToReturn+="\t\t\t\t</ebucore:dataFormat>\n";

    ToReturn+="\t\t\t\t-->\n";

    return ToReturn;
}

//---------------------------------------------------------------------------
string Fims_Transform_TimeCode(string &ToReturn, MediaInfo_Internal &MI, size_t StreamPos, bool Is1_2)
{
    if (Is1_2)
        ToReturn+="\t\t\t\t<!-- (timecodeFormat not in XSD)\n";

    ToReturn+="\t\t\t\t<ebucore:timecodeFormat";
    if (!MI.Retrieve(Stream_Other, StreamPos, Other_Format).empty())
        ToReturn+=" timecodeFormatName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_Format).To_UTF8())+"\"";
    ToReturn+=">\n";

    //start, optional, an empty time code is not permitted
    if (!MI.Retrieve(Stream_Other, StreamPos, Other_TimeCode_FirstFrame).empty())
    {
        ToReturn+="\t\t\t\t\t<ebucore:timecodeStart>\n";
        ToReturn+="\t\t\t\t\t\t<ebucore:timecode>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_TimeCode_FirstFrame).To_UTF8())+"</ebucore:timecode>\n";
        ToReturn+="\t\t\t\t\t</ebucore:timecodeStart>\n";
    }

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty() || !MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
    {
        ToReturn+="\t\t\t\t\t<ebucore:timecodeTrack";
        if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty())
        {
            string ID=MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8();
            if (MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8().find("-Material")!=string::npos)
            {
                Text_Replace(ID, "-Material", string());
                ToReturn+=" trackId=\""+Fims_XML_Encode(ID)+"\""+" typeLabel=\"Material\"";
            }
            else if (MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8().find("-Source")!=string::npos)
            {
                Text_Replace(ID, "-Source", string());
                ToReturn+=" trackId=\""+Fims_XML_Encode(ID)+"\""+" typeLabel=\"Source\"";
            }
            else
                ToReturn+=" trackId=\""+Fims_XML_Encode(ID)+"\"";
        }
        if (!MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
            ToReturn+=" trackName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_Title).To_UTF8())+"\"";
        ToReturn+="/>\n";
    }

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty())
        ToReturn+="\t\t\t\t\t<ebucore:technicalAttributeBoolean typeLabel=\"Stripped\">"+string(MI.Retrieve(Stream_Other, StreamPos, "TimeCode_Stripped")=="Yes"?"true":"false")+"</ebucore:technicalAttributeBoolean>\n";

    ToReturn+="\t\t\t\t</ebucore:timecodeFormat>\n";

    if (Is1_2)
        ToReturn+="\t\t\t\t-->\n";

    return ToReturn;
}

//---------------------------------------------------------------------------
string Fims_Transform_Metadata(string &ToReturn, MediaInfo_Internal &MI, size_t StreamPos, bool Is1_2)
{
    if (Is1_2)
        ToReturn+="\t\t\t\t<!-- (metadataFormat not in XSD)\n";

    ToReturn+="\t\t\t\t<ebucore:metadataFormat";
    if (!MI.Retrieve(Stream_Other, StreamPos, Other_Format).empty())
        ToReturn+=" metadataFormatName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_Format).To_UTF8())+"\"";
    ToReturn+=">\n";

    if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty() || !MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
    {
        ToReturn+="\t\t\t\t\t<ebucore:metadataTrack";
        if (!MI.Retrieve(Stream_Other, StreamPos, Other_ID).empty())
            ToReturn+=" trackId=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_ID).To_UTF8())+"\"";
        if (!MI.Retrieve(Stream_Other, StreamPos, Other_Title).empty())
            ToReturn+=" trackName=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, StreamPos, Other_Title).To_UTF8())+"\"";
        ToReturn+="/>\n";
    }

    ToReturn+="\t\t\t\t</ebucore:metadataFormat>\n";

    if (Is1_2)
        ToReturn+="\t\t\t\t-->\n";

    return ToReturn;
}

//---------------------------------------------------------------------------
Ztring Export_Fims::Transform(MediaInfo_Internal &MI, version Version)
{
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

    string ToReturn;
    bool HideEnvironment=MediaInfoLib::Config.Inform_HideEnvironment_Get();

    //bmContent
    ToReturn+="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    if (!HideEnvironment)
        ToReturn+="<!-- Generated by "+MediaInfoLib::Config.Info_Version_Get().To_UTF8()+" -->\n";
    ToReturn+="<!-- Based on EBUCore -->\n";
    ToReturn+="<!-- Preliminary version (not for production) -->\n";
    if (!HideEnvironment)
    {
        ToReturn+="<!-- Generated";
        time_t Time=time(NULL);
        string TimeS=Ztring().Date_From_Seconds_1970((int32u)Time).To_UTF8();
        if (!TimeS.empty())
        {
            Text_Replace(TimeS, "UTC ", "");
            Text_Replace(TimeS, " ", "T");
            TimeS+='Z';
            ToReturn+=" at ";
            ToReturn+=Fims_XML_Encode(TimeS);
        }
        ToReturn+=" by ";
        ToReturn+=MediaInfoLib::Config.Info_Version_Get().To_UTF8();
        ToReturn+=" -->\n";
    }
    if (Version==Version_1_1)
        ToReturn+="<bms:bmContent xmlns:desc=\"http://description.fims.tv\" xmlns:tim=\"http://baseTime.fims.tv\"\n    xmlns:bms=\"http://base.fims.tv\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n    xsi:schemaLocation=\"http://base.fims.tv https://mediaarea.net/temp/baseMediaService-V1_1_0.xsd\">\n";
    if (Version==Version_1_2)
        ToReturn+="<bms:bmContent xmlns:desc=\"http://description.fims.tv\" xmlns:tim=\"http://baseTime.fims.tv\"\n    xmlns:bms=\"http://base.fims.tv\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n    xsi:schemaLocation=\"http://base.fims.tv https://mediaarea.net/temp/baseMediaService-V1_2_0.xsd\">\n";
    if (Version==Version_1_3)
        ToReturn+="<bms:bmContent xmlns:desc=\"http://description.fims.tv\" xmlns:tim=\"http://baseTime.fims.tv\"\n    xmlns:bms=\"http://base.fims.tv\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n    xsi:schemaLocation=\"http://base.fims.tv https://mediaarea.net/temp/baseMediaService-V1_3_0.xsd\">\n";
    ToReturn+="\t<bms:resourceID/>\n";

    //bmContentFormats
    ToReturn+="\t<bms:bmContentFormats>\n";
    ToReturn+="\t\t<bms:bmContentFormat>\n";
    ToReturn+="\t\t\t<bms:resourceID/>\n";

    //bmContentFormats - resourceCreationDate
    string Encoded_Date=MI.Retrieve(Stream_General, 0, General_Encoded_Date).To_UTF8();
    if (!Encoded_Date.size())
    {
        Text_Replace(Encoded_Date, " UTC", "Z");
        Text_Replace(Encoded_Date, " ", "T");
        ToReturn+="\t\t\t<bms:resourceCreationDate>"+Fims_XML_Encode(Encoded_Date)+"Z</bms:resourceCreationDate>\n";
    }

    //bmContentFormats - dateModified
    string Tagged_Date=MI.Retrieve(Stream_General, 0, General_Tagged_Date).To_UTF8();
    if (!Tagged_Date.empty())
    {
        Text_Replace(Tagged_Date, " UTC", "Z");
        Text_Replace(Tagged_Date, " ", "T");
        ToReturn+="\t\t\t<bms:resourceModifiedDate>"+Fims_XML_Encode(Tagged_Date)+"Z</bms:resourceModifiedDate>\n";
    }

    //bmContentFormats - bmEssenceLocators
    if (!(HideEnvironment && Field_IsEnvironment(MI, Stream_General, General_CompleteName)) && !MI.Retrieve(Stream_General, 0, General_CompleteName).empty())
    {
        ToReturn+="\t\t\t<bms:bmEssenceLocators>\n";
        ToReturn+="\t\t\t\t<bms:bmEssenceLocator xsi:type=\"bms:EssencePlaceholderLocatorType\">\n";
        ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";
        ToReturn+="\t\t\t\t\t<bms:locatorInfo>"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, General_CompleteName).To_UTF8())+"</bms:locatorInfo>\n";
        ToReturn+="\t\t\t\t</bms:bmEssenceLocator>\n";
        ToReturn+="\t\t\t</bms:bmEssenceLocators>\n";
    }

    //bmContentFormats - per stream
    {
        ToReturn+="\t\t\t<bms:formatCollection>\n";

        //videoFormat
        for (size_t Pos=0; Pos<MI.Count_Get(Stream_Video); Pos++)
        {
            if (Version<Version_1_2 && Pos==1)
            {
                ToReturn+="\t\t\t\t<!-- Not valid in XSD\n";
                ToReturn+="\t\t\t\t"+Ztring::ToZtring(MI.Count_Get(Stream_Video)-1).To_UTF8()+" additional video streams\n";
                ToReturn+="\t\t\t\t-->\n";
                break;
            }
            Fims_Transform_Video(ToReturn, MI, Pos, Version);
        }

        //audioFormat
        for (size_t Pos=0; Pos<MI.Count_Get(Stream_Audio); Pos++)
        {
            if (Version<Version_1_2 && Pos==1)
            {
                ToReturn+="\t\t\t\t<!-- Not valid in XSD\n";
                ToReturn+="\t\t\t\t"+Ztring::ToZtring(MI.Count_Get(Stream_Audio)-1).To_UTF8()+" additional audio streams\n";
                ToReturn+="\t\t\t\t-->\n";
                break;
            }
            Fims_Transform_Audio(ToReturn, MI, Pos, Version);
        }

        //format - SigningPresent
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SigningPresent").empty())
        {
            ToReturn+="\t\t\t\t<bms:dataFormat>\n";
            ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";
            ToReturn+="\t\t\t\t\t<!-- <ebucore:signingFormat signingPresenceFlag=\""+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SigningPresent")=="Yes"?"true":"false")+"\"/>-->\n";
            ToReturn+="\t\t\t\t</bms:dataFormat>\n";
        }

        //format - ClosedCaptionsPresent
        string ClosedCaptionsPresent;
        if (As11_Core_Pos!=(size_t)-1)
            ClosedCaptionsPresent=MI.Retrieve(Stream_Other, As11_Core_Pos, "ClosedCaptionsPresent").To_UTF8();
        if (!ClosedCaptionsPresent.empty())
        {
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t<!-- Not valid in XSD\n";
            ToReturn+="\t\t\t\t<bms:dataFormat>\n";
            ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t\t<bms:captioningFormat captioningPresenceFlag=\""+string(ClosedCaptionsPresent=="Yes"?"true":"false")+"\" closed=\"true\"/>\n";
            else
                ToReturn+="\t\t\t\t\t<bms:captioningFormat/> <!-- captioningPresenceFlag=\""+string(ClosedCaptionsPresent=="Yes"?"true":"false")+"\" closed=\"true\"/> -->\n";
            ToReturn+="\t\t\t\t</bms:dataFormat>\n";
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t-->\n";
        }

        //format - OpenCaptionsPresent
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent").empty())
        {
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t<!-- Not valid in XSD\n";
            ToReturn+="\t\t\t\t<bms:dataFormat>\n";
            ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t\t<bms:captioningFormat captioningPresenceFlag=\""+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent")=="Yes"?"true":"false")+"\" closed=\"false\"/>\n";
            else
                ToReturn+="\t\t\t\t\t<bms:captioningFormat/> <!-- captioningPresenceFlag=\""+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OpenCaptionsPresent")=="Yes"?"true":"false")+"\" closed=\"false\"/> -->\n";
            ToReturn+="\t\t\t\t</bms:dataFormat>\n";
            if (Version<Version_1_2)
                ToReturn+="\t\t\t\t-->\n";
        }

        //dataFormat
        for (size_t Pos=0; Pos<MI.Count_Get(Stream_Text); Pos++)
            Fims_Transform_Text(ToReturn, MI, Pos);

        //time codes
        for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
            if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Time code")
                Fims_Transform_TimeCode(ToReturn, MI, Pos, Version<=Version_1_2);

        //Metadata
        for (size_t Pos=0; Pos<MI.Count_Get(Stream_Other); Pos++)
            if (MI.Retrieve(Stream_Other, Pos, Other_Type)=="Metadata")
                Fims_Transform_Metadata(ToReturn, MI, Pos, Version<=Version_1_2);

        //containerFormat
        ToReturn+="\t\t\t\t<bms:containerFormat";
        ToReturn+=">";
        if (!MI.Retrieve(Stream_General, 0, General_ID).empty())
            ToReturn+=" <!-- containerFormatId=\""+Fims_XML_Comment_Encode(MI.Retrieve(Stream_General, 0, General_ID).To_UTF8())+"\" -->";
        ToReturn+="\n";
        ToReturn+="\t\t\t\t\t<bms:resourceID/>\n";

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - AS11ShimName
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ShimName").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"AS11ShimName\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "ShimName").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - AS11ShimVersion
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ShimVersion").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"AS11ShimVersion\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "ShimVersion").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - Format_Profile
        if (!MI.Retrieve(Stream_General, 0, "Format_Profile").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"FormatProfile\">"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, "Format_Profile").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - Format_Settings
        if (!MI.Retrieve(Stream_General, 0, "Format_Profile").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"FormatSettings\">"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, "Format_Settings").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - Encoded_Application
        if (!MI.Retrieve(Stream_General, 0, "Encoded_Application").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"WritingApplication\">"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, "Encoded_Application").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat - technicalAttribute formatLabel=\"string\" - Encoded_Library
        if (!MI.Retrieve(Stream_General, 0, "Encoded_Library/String").empty())
        {
            ToReturn+="\t\t\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"WritingLibrary\">"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, "Encoded_Library/String").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - containerFormat
        {
            ToReturn+="\t\t\t\t\t<bms:containerFormat";
            if (!MI.Retrieve(Stream_General, 0, General_Format).empty())
                ToReturn+=" formatLabel=\""+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, General_Format).To_UTF8())+"\"";
            //if (Version>=Version_1_1 && !MI.Retrieve(Stream_General, 0, General_Format_Profile).empty())
            //    ToReturn+=" containeFormatProfile=\""+MI.Retrieve(Stream_General, 0, General_Format_Profile).To_UTF8()+"\"";
            ToReturn+="/>\n";
        }

        ToReturn+="\t\t\t\t</bms:containerFormat>\n";

        ToReturn+="\t\t\t</bms:formatCollection>\n";
    }

    //format - technicalAttribute formatLabel=\"string\" - LineUpStart
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "LineUpStart").empty())
    {
        ToReturn+="\t\t\t<!-- Not valid in XSD\n";
        ToReturn+="\t\t\t<ebucore:start typeLabel=\"LineUpStart\">\n";
        ToReturn+="\t\t\t\t<ebucore:timecode>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "LineUpStart").To_UTF8())+"</ebucore:timecode>\n";
        ToReturn+="\t\t\t</ebucore:start>\n";
        ToReturn+="\t\t\t-->\n";
    }

    //format - technicalAttribute formatLabel=\"string\" - IdentClockStart
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "IdentClockStart").empty())
    {
        ToReturn+="\t\t\t<!-- Not valid in XSD\n";
        ToReturn+="\t\t\t<ebucore:start typeLabel=\"IdentClockStart\">\n";
        ToReturn+="\t\t\t\t<ebucore:timecode>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "IdentClockStart").To_UTF8())+"</ebucore:timecode>\n";
        ToReturn+="\t\t\t</ebucore:start>\n";
        ToReturn+="\t\t\t-->\n";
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
        ToReturn+="\t\t\t<bms:duration>\n";
        ToReturn+="\t\t\t\t<tim:normalPlayTime>PT"+Fims_XML_Encode(Duration)+"</tim:normalPlayTime>\n";
        ToReturn+="\t\t\t</bms:duration>\n";
        durationDone=true;
    }

    //duration
    if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TotalProgrammeDuration").empty())
    {
        if (Version<Version_1_2 && durationDone)
            ToReturn+="\t\t\t<!-- Not valid in XSD\n";
        ToReturn+="\t\t\t<bms:duration typeLabel=\"TotalProgrammeDuration\">\n";
        ToReturn+="\t\t\t\t<tim:timecode>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TotalProgrammeDuration").To_UTF8())+"</tim:timecode>\n";
        ToReturn+="\t\t\t</bms:duration>\n";
        if (Version<Version_1_2 && durationDone)
            ToReturn+="\t\t\t-->\n";
    }

    //fileSize
    if (!MI.Retrieve(Stream_General, 0, General_FileSize).empty())
        ToReturn+="\t\t\t<bms:packageSize>"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, General_FileSize).To_UTF8())+"</bms:packageSize>\n";

    if (As11_UkDpp_Pos!=(size_t)-1)
    {
        if (Version<Version_1_2)
            ToReturn+="\t\t\t<!-- Not valid in XSD\n";

        //format - technicalAttribute formatLabel=\"string\" - AudioLoudnessStandard
        if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioLoudnessStandard").empty())
        {
            ToReturn+="\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"AudioLoudnessStandard\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioLoudnessStandard").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - technicalAttribute formatLabel=\"string\" - AudioDescriptionType
        if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioDescriptionType").empty())
        {
            ToReturn+="\t\t\t<bms:technicalAttribute formatLabel=\"string\" typeLabel=\"AudioDescriptionType\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioDescriptionType").To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - technicalAttribute formatLabel=\"string\" - overallBitRate
        if (!MI.Retrieve(Stream_General, 0, General_OverallBitRate).empty())
        {
            ToReturn+="\t\t\t<bms:technicalAttribute formatLabel=\"integer\" typeLabel=\"OverallBitRate\" unit=\"bps\">"+Fims_XML_Encode(MI.Retrieve(Stream_General, 0, General_OverallBitRate).To_UTF8())+"</bms:technicalAttribute>\n";
        }

        //format - technicalAttribute formatLabel=\"string\" - ProgrammeHasText
        if (!MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeHasText").empty())
        {
            ToReturn+="\t\t\t<bms:technicalAttribute formatLabel=\"boolean\" typeLabel=\"ProgrammeHasText\">"+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProgrammeHasText")=="Yes"?"true":"false")+"</bms:technicalAttribute>\n";
        }

        //format - technicalAttribute formatLabel=\"string\" - AudioDescriptionPresent
        if (!MI.Retrieve(Stream_Other, As11_Core_Pos, "AudioDescriptionPresent").empty())
        {
            ToReturn+="\t\t\t<bms:technicalAttribute formatLabel=\"boolean\" typeLabel=\"AudioDescriptionPresent\">"+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "AudioDescriptionPresent")=="Yes"?"true":"false")+"</bms:technicalAttribute>\n";
        }

        if (Version<Version_1_2)
            ToReturn+="\t\t\t-->\n";
    }

    //bmContentFormats
    ToReturn+="\t\t</bms:bmContentFormat>\n";
    ToReturn+="\t</bms:bmContentFormats>\n";

    //descriptions
    if (true)
    {
        ToReturn+="\t<bms:descriptions>\n";
        ToReturn+="\t\t<bms:description>\n";
        ToReturn+="\t\t\t<bms:resourceID/>\n";
        ToReturn+="\t\t\t<desc:bmContentDescription>\n";

        //title
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").empty())
        {
            ToReturn+="\t\t\t\t<desc:title>"+(Version>=Version_1_2?string(" typeLabel=\"PROGRAMME TITLE\""):string())+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").To_UTF8())+"</desc:title>"+(Version<Version_1_2?string(" <!-- typeLabel=\"PROGRAMME TITLE\" -->"):string())+"\n";
        }
        else if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").empty())
        {
            ToReturn+="\t\t\t\t<desc:title>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").To_UTF8())+"</desc:title> <!-- typeLabel=\"EPISODE TITLE NUMBER\" -->\n";
        }

        //alternativeTitle
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "SeriesTitle").empty())
        {
            ToReturn+="\t\t\t\t<desc:alternativeTitle typeLabel=\"SERIES TITLE\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "SeriesTitle").To_UTF8())+"</desc:alternativeTitle>\n";
        }
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").empty() && !MI.Retrieve(Stream_Other, As11_Core_Pos, "ProgrammeTitle").empty())
        {
            ToReturn+="\t\t\t\t<desc:alternativeTitle typeLabel=\"EPISODE TITLE NUMBER\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "EpisodeTitleNumber").To_UTF8())+"</desc:alternativeTitle>\n";
        }

        //description
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Synopsis").empty())
        {
            ToReturn+="\t\t\t\t<desc:description typeLabel=\"SYNOPSIS\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Synopsis").To_UTF8())+"</desc:description>\n";
        }

        //ProductPlacement
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductPlacement").empty())
        {
            ToReturn+="\t\t\t\t<desc:description typeLabel=\"PRODUCT PLACEMENT\">"+string(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductPlacement")=="Yes"?"true":"false")+"</desc:description>\n";
        }

        //ContactEmail / ContactTelephoneNumber
        if (As11_UkDpp_Pos!=(size_t)-1 && (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").empty() || !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").empty()))
        {
            ToReturn+="\t\t\t\t<desc:contributor>\n";
            ToReturn+="\t\t\t\t\t<desc:contactDetails>\n";
            ToReturn+="\t\t\t\t\t\t<desc:details>\n";
            if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").empty())
                ToReturn+="\t\t\t\t\t\t\t<desc:emailAddress>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactEmail").To_UTF8())+"</desc:emailAddress>\n";
            if (!MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").empty())
                ToReturn+="\t\t\t\t\t\t\t<desc:telephoneNumber>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ContactTelephoneNumber").To_UTF8())+"</desc:telephoneNumber>\n";
            ToReturn+="\t\t\t\t\t\t</desc:details>\n";
            ToReturn+="\t\t\t\t\t</desc:contactDetails>\n";
            ToReturn+="\t\t\t\t\t<desc:role typeLabel=\"contact\"/>\n";
            ToReturn+="\t\t\t\t</desc:contributor>\n";
        }

        //Originator
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Originator").empty())
        {
            ToReturn+="\t\t\t\t<desc:contributor>\n";
            ToReturn+="\t\t\t\t\t<desc:organisationDetails>\n";
            ToReturn+="\t\t\t\t\t\t<desc:organisationName>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Originator").To_UTF8())+"</desc:organisationName>\n";
            ToReturn+="\t\t\t\t\t</desc:organisationDetails>\n";
            ToReturn+="\t\t\t\t\t<desc:role typeLabel=\"originator\"/>\n";
            ToReturn+="\t\t\t\t</desc:contributor>\n";
        }

        //Distributor
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Distributor").empty())
        {
            ToReturn+="\t\t\t\t<desc:contributor>\n";
            ToReturn+="\t\t\t\t\t<desc:organisationDetails>\n";
            ToReturn+="\t\t\t\t\t\t<desc:organisationName>"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Distributor").To_UTF8())+"</desc:organisationName>\n";
            ToReturn+="\t\t\t\t\t</desc:organisationDetails>\n";
            ToReturn+="\t\t\t\t\t<desc:role typeLabel=\"distributor\"/>\n";
            ToReturn+="\t\t\t\t</desc:contributor>\n";
        }

        //date
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "CopyrightYear").empty())
        {
            ToReturn+="\t\t\t\t<desc:date>\n";
            ToReturn+="\t\t\t\t\t<desc:alternative typeLabel=\"copyrighted\" startYear=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "CopyrightYear").To_UTF8())+"\"/>\n";
            ToReturn+="\t\t\t\t</desc:date>\n";
        }

        //type
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Genre").empty())
        {
            ToReturn+="\t\t\t\t<desc:type>\n";
            ToReturn+="\t\t\t\t\t<desc:genre typeDefinition=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "Genre").To_UTF8())+"\"/>\n";
            ToReturn+="\t\t\t\t</desc:type>\n";
        }

        //identifier
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductionNumber").empty())
        {
            ToReturn+="\t\t\t\t<desc:identifier typeLabel=\"PRODUCTION NUMBER\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProductionNumber").To_UTF8())+"</desc:identifier>\n";
        }
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OtherIdentifier").empty())
        {
            ToReturn+="\t\t\t\t<desc:identifier typeLabel=\"INTERNAL IDENTIFIER\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OtherIdentifier").To_UTF8())+"</desc:identifier>\n";
        }
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OtherIdentifierType").empty())
        {
            ToReturn+="\t\t\t\t<desc:identifier typeLabel=\"INTERNAL IDENTIFIER TYPE\">"+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "OtherIdentifierType").To_UTF8())+"</desc:identifier>\n";
        }

        //format - PrimaryAudioLanguage
        if (As11_Core_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_Core_Pos, "PrimaryAudioLanguage").empty())
        {
            ToReturn+="\t\t\t\t<desc:language typeLabel=\"PrimaryAudioLanguage\" xml:lang=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Core_Pos, "PrimaryAudioLanguage").To_UTF8())+"\"/>\n";
        }

        //format - SecondaryAudioLanguage
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SecondaryAudioLanguage").empty())
        {
            ToReturn+="\t\t\t\t<desc:language typeLabel=\"SecondaryAudioLanguage\" xml:lang=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "SecondaryAudioLanguage").To_UTF8())+"\"/>\n";
        }

        //format - TertiaryAudioLanguage
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TertiaryAudioLanguage").empty())
        {
            ToReturn+="\t\t\t\t<desc:language typeLabel=\"TertiaryAudioLanguage\" xml:lang=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "TertiaryAudioLanguage").To_UTF8())+"\"/>\n";
        }

        //language
        if (As11_UkDpp_Pos!=(size_t)-1 && !MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProgrammeTextLanguage").empty())
        {
            ToReturn+="\t\t\t\t<desc:language typeLabel=\"ProgrammeTextLanguage\" xml:lang=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_UkDpp_Pos, "ProgrammeTextLanguage").To_UTF8())+"\"/>\n";
        }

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

                ToReturn+="\t\t\t\t<desc:part partNumber=\""+Ztring::ToZtring(Pos).To_UTF8()+"\" partTotalNumber=\""+Fims_XML_Encode(MI.Retrieve(Stream_Other, As11_Segmentation_Pos, "PartTotal").To_UTF8())+"\">\n";
                ToReturn+="\t\t\t\t\t<desc:partStartTime>\n";
                ToReturn+="\t\t\t\t\t\t<tim:timecode>"+Fims_XML_Encode(Begin)+"</tim:timecode>\n";
                ToReturn+="\t\t\t\t\t</desc:partStartTime>\n";
                ToReturn+="\t\t\t\t\t<desc:partDuration>\n";
                ToReturn+="\t\t\t\t\t\t<tim:timecode>"+Fims_XML_Encode(Duration)+"</tim:timecode>\n";
                ToReturn+="\t\t\t\t\t</desc:partDuration>\n";
                ToReturn+="\t\t\t\t</desc:part>\n";

                Pos++;
            }
        }

        ToReturn+="\t\t\t</desc:bmContentDescription>\n";
        ToReturn+="\t\t</bms:description>\n";
        ToReturn+="\t</bms:descriptions>\n";
    }


    //bmContent
    ToReturn+="</bms:bmContent>\n";

    return Export_ToZtring(ToReturn);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
