/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about CineForm video streams
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_CineFormH
#define MediaInfo_CineFormH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_CineForm
//***************************************************************************

class File_CineForm : public File__Analyze
{
public :
    //constructor/Destructor
    File_CineForm();

private :
    //Streams management
    void Streams_Fill();

    //Buffer - Global
    void Read_Buffer_Continue();

    //Temp - Values of the tags of the packet
    int16u Format;
    int16u ChannelCount;
    int16u BitsPerComponent;
    int16u ImageWidth;
    int16u ImageHeight;
    int32u SampleFlags;
    int16u EncodedFormat;
    int16u PatternWidth;
    int16u PatternHeight;
    int16u InterlacedFlags;
    int16u PixtureAspectRatioX;
    int16u PixtureAspectRatioY;
};

} //NameSpace

#endif
