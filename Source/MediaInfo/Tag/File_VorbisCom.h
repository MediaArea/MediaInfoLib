/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about Vorbis comments
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_VorbisComH
#define MediaInfo_File_VorbisComH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "ZenLib/ZtringList.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_VorbisCom
//***************************************************************************

class File_VorbisCom : public File__Analyze
{
public :
    //In
    stream_t StreamKind_Specific; //Always in this stream kind whatever is the configuration
    stream_t StreamKind_Multiple; //Specific stream kind depend if there is multiple streams or not
    stream_t StreamKind_Common;   //Stream kind for common values
    int32u   SamplingRate;        //For converting the BWF time reference to a delay, 0 if unknown

    //Constructor/Destructor
    File_VorbisCom();

private :
    //Streams management
    void Streams_Fill();

    //Buffer - File header
    void FileHeader_Parse();

    //Buffer - Per element
    void Header_Parse();
    void Data_Parse();

    //Temp
    int32u user_comment_list_length;
    struct chapter
    {
        std::string Time;
        std::string Name;
    };
    std::map<std::string, chapter> Chapters; //Key is the chapter number
    std::vector<std::string> Performers;
    std::vector<std::string> Artists;
    std::vector<std::string> Accompaniments;
    std::vector<std::string> AlbumArtists;
    std::string Encoded_Date;
    std::string Encoded_Time;
    std::string TimeReference_High;
    std::string TimeReference_Low;
    struct cover
    {
        std::string Mime;
        std::string Type;
        std::string Link;
        string Data;
    };
    std::map<std::string, cover> Covers;

    //Utils
    void PICTURE();
};

} //NameSpace

#endif
