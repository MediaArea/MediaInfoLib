/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about Nut files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_NutH
#define MediaInfo_File_NutH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Nut
//***************************************************************************

class File_Nut : public File__Analyze
{
private :
    //Streams management
    void Streams_Finish();

    //Buffer
    void Header_Parse();
    void FileHeader_Parse();
    void Data_Parse();

    //Elements
    void main();
    void stream();
    void syncpoint();
    void index();
    void info();
    void frame();
    void frame_side_data();

    //Helpers
    void Codec_Fill(stream_t StreamKind, size_t StreamPos, int32u fourcc);
    File__Analyze* Parser_Create(stream_t StreamKind, size_t StreamPos);
    bool Frame_Header_Parse();
    bool Frames_AreNeeded() const;
    static bool Parser_IsNeeded(const File__Analyze* Parser);
    void Index_Search();

    //Temp
    struct stream_item
    {
        stream_t StreamKind;
        size_t StreamPos;
        std::unique_ptr<File__Analyze> Parser;
    };
    struct frame_item
    {
        int64u flags;
        int64u stream_id;
        int64u data_size_mul;
        int64u data_size_lsb;
        int64u reserved_count;
        int64u header_idx;
    };
    std::vector<std::pair<int64u, int64u> > TimeBases; //Numerator and denominator
    std::map<int64u, stream_item> Streams; //Per stream ID
    std::vector<frame_item> FrameCodes; //Default values of the frame headers, per frame code, empty if the main header is not valid
    std::vector<std::string> ElisionHeaders; //Starts of frames which are not repeated in each frame
    frame_item Frame{}; //Current one
    bool Index_IsSearched{};
    bool IndexPtr_IsExpected{};
};

} //NameSpace

#endif

