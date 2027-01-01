/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about GIF files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_GifH
#define MediaInfo_File_GifH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Gif
//***************************************************************************

class File_Gif : public File__Analyze
{
protected :
    //Streams management
    void Streams_Finish();

    //Buffer - File header
    bool FileHeader_Begin();

    //Buffer - Global
    void Read_Buffer_Continue ();

    //Blocks
    bool Block_IsComplete();
    void Header();
    void GlobalColorTable();
    void Data();
    void Image_Data();

    //Temp
    enum state : int8u
    {
        State_Header,
        State_GlobalColorTable,
        State_Block,
        State_ImageData,
        State_Unknown, //Up to the end of the file
    };
    state   State=State_Header;
    string  Version;
    string  Comment;
    int64u  DelayTime_Total=0;
    int32u  RepeatCount=(int32u)-1;
    int16u  GlobalColorTable_Entries=0;
    int16u  Width=0;
    int16u  Height=0;
    int8u   PixelAspectRatio=0;
    bool    HasTransparency=false;
};

} //NameSpace

#endif
