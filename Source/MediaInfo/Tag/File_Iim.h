/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about IPTC-NAA Information Interchange Model
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_IimH
#define MediaInfo_File_IimH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Sami
//***************************************************************************

class File_Iim : public File__Analyze
{
private :
    //Streams management
    void Streams_Finish();

    //Buffer - File header
    bool FileHeader_Begin();

    //Buffer - Per element
    void Header_Parse();
    void Data_Parse();

    //Elements
    void CodedCharacterSet();
    void RecordVersion();
    void ObjectName();
    void Urgency();
    void Keywords();
    void DateCreated();
    void TimeCreated();
    void Byline();
    void City();
    void Sublocation();
    void ProvinceState();
    void CountryName();
    void Headline();
    void CopyrightNotice();
    void Contact();
    void CaptionAbstract();
    void PhotoMechanicPrefs();

    //Helpers
    void SkipString();
    void GetString(std::string& Value);
    void FillString(size_t Parameter);
    void FillString(const char* Parameter);

    //Temp
    int8u CodedCharSet = 0;
    std::string Date;
    std::string Time;
    std::string Date_Digital;
    std::string Time_Digital;
    std::string Date_Release;
    std::string Time_Release;
    std::string Date_Expiration;
    std::string Time_Expiration;
    std::string Program;
    std::string ProgramVersion;
    bool IsPicasa = false;
};

} //NameSpace

#endif
