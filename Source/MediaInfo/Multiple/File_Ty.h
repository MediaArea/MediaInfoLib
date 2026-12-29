/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about TiVo (TY) files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_TyH
#define MediaInfo_File_TyH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Ty
//***************************************************************************

class File_Ty : public File__Analyze
{
public :
    File_Ty();
    ~File_Ty();

    //In
    int64u      Stream_Size=(int64u)-1; //Size of the TY stream, if it is a member of a TiVo Media Format file
    std::string Showing;                //Content of the showing.xml member of a TiVo Media Format file

private :
    //Streams management
    void Streams_Accept();
    void Streams_Finish();

    //Buffer - File header
    bool FileHeader_Begin();
    void FileHeader_Parse();

    //Buffer - Per element
    void Header_Parse();
    void Data_Parse();

    //Elements
    void Showing_Parse();
    void Master();
    void Chunk();
    void Record_Pes(size_t Stream_Pos, int8u stream_id, int64u Size);

    //Streams
    enum stream_pos
    {
        Stream_Pos_Video,
        Stream_Pos_Audio,
        Stream_Pos_Caption1,
        Stream_Pos_Caption2,
        Stream_Pos_Max
    };
    struct stream
    {
        File__Analyze*  Parser=nullptr;
        int64u          PTS_Begin=(int64u)-1;
        int64u          PTS_End=(int64u)-1;
    };
    stream Streams[Stream_Pos_Max];

    //Temp
    int64u Stream_Begin=0;      //Offset of the TY stream in the file (after the TAR header in a TiVo Media Format file)
    int64u Stream_End=0;        //End of the TY stream in the file
    int64u Chunk_Count=0;
    int64u Master_TimeStamp_Last=(int64u)-1; //Time stamp of the last entry of the seek table of the master chunk
    int64u Master_TimeStamp_Step=0;         //Mean time between 2 entries
    int64u Jump_Begin=0;            //End of the parsing of the beginning
    int64u Jump_Target=0;           //Start of the parsing of the end
    int64u Jump_End=0;              //End of the parsing of the end
    int8u  Jump_Count=0;
    bool   Jumped=false;
    bool   Jump_IsValid=false;      //A chunk of the recording was found after the jump
};

} //NameSpace

#endif
