/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about ProRes files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_ProResH
#define MediaInfo_File_ProResH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Lagarith
//***************************************************************************

class File_ProRes : public File__Analyze
{
public :
    //Constructor/Destructor
    File_ProRes();

private :
    //Streams management
    void Streams_Fill();

    //Buffer - Global
    void Read_Buffer_OutOfBand();
    void Read_Buffer_Continue ();

    //Temp - Frame header
    int32u  Name;
    int32u  creatorID;
    int16u  version;
    int16u  frameWidth;
    int16u  frameHeight;
    int8u   chrominance_factor;
    int8u   frame_type;
    int8u   primaries;
    int8u   transf_func;
    int8u   colorMatrix;
    int8u   alpha_info;
    bool    IsOk;
    int8u   PictureNumber; //Next picture to parse in the frame, 0 if the frame header is not yet parsed
};

} //NameSpace

#endif
