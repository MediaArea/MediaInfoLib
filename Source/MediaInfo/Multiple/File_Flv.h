/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about Flash files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_FlvH
#define MediaInfo_File_FlvH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Tag/File__Tags.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Flv
//***************************************************************************

class File_Flv : public File__Analyze, public File__Tags_Helper
{
public :
    File_Flv();

private :
    //Streams management
    void Streams_Fill();
    void Streams_Finish();

    //Buffer - File header
    bool FileHeader_Begin();
    void FileHeader_Parse();

    //Buffer - Synchro
    bool Synchronize();
    bool Synched_Test();

    //Buffer - Global
    void Read_Buffer_Unsynched();

    //Buffer - Per element
    void Header_Parse();
    void Data_Parse();
    void Data_Parse_Fill(int64u Offset);
    void Packet_Parse_End();

    //Elements
    void header();
    bool ExHeader_Peek(const int8u* Data, size_t Data_Size, bool IsVideo, bool& IsConfig);
    void ExHeader(bool IsVideo, bool IsCommand);
    void ExTracks(stream_t StreamKind);
    struct stream;
    void Track_Parse(stream_t StreamKind, stream& Track, bool IsEnd=false);
    void ExData(stream_t StreamKind);
    void video();
    void video_Data(int8u Codec, bool IsEx=false);
    void video_Parser(bool UntilFilled=false);
    void video_Parser_End();
    void video_H263();
    void video_ScreenVideo(int8u Version);
    void video_VP6(bool WithAlpha);
    void video_AVC(int8u PacketType_plus1);
    void video_HEVC(int8u PacketType_plus1);
    void video_VVC(int8u PacketType);
    void audio();
    void audio_Data(int8u Codec, bool IsEx=false);
    void audio_MPEG();
    void audio_AAC(int8u PacketType_plus1);
    void audio_MultichannelConfig();
    void meta();
    void meta_SCRIPTDATAOBJECT();
    void meta_SCRIPTDATAVARIABLE();
    void meta_SCRIPTDATAVALUE(const std::string &StringData);
    void meta_SCRIPTDATAVALUE_Content(const std::string &StringData);
    void Rm();

    //Streams
    struct stream
    {
        File__Analyze*          Parser;
        size_t                  PacketCount;
        int32u                  Delay;
        int32u                  TimeStamp;
        std::vector<int32u>     Durations;
        std::vector<int32u>     FrameTimes; //Time stamps of the first frames, for the frame rate of the video tracks
        size_t                  StreamPos;
        int32u                  FourCc;     //With extended header
        int16u                  TrackId;    //With several tracks
        bool                    IsParsed;

        stream()
        {
            Parser=NULL;
            PacketCount=0;
            Delay=(int32u)-1;
            TimeStamp=(int32u)-1;
            StreamPos=(size_t)-1;
            FourCc=0;
            TrackId=(int16u)-1;
            IsParsed=false;
        }

        ~stream()
        {
            delete Parser; //Parser=NULL;
        }
    };
    std::vector<stream> Stream; //Null, Video, Audio (the first track of each kind)
    std::map<std::pair<stream_t, int8u>, stream> Tracks; //The other tracks
    stream* Tag_VideoTrack_Get();
    bool Tracks_AreParsed();
    bool Tracks_HaveTimeStamp();
    void TimeStamp_Update(stream& Item);
    void Synched_Force();
    void FrameTime_Add(stream& Item);
    void FrameRate_Fill(size_t StreamPos, const std::vector<int32u>& FrameTimes);
    void FrameRate_Adapt(size_t StreamPos, const stream& Item);
    void Streams_Finish_PerStream(stream_t StreamKind, size_t StreamPos, stream& Item);
    void FourCc_Fill(stream_t StreamKind, size_t StreamPos, int32u FourCc);

    //Tag
    int32u Tag_FourCc;
    int8u  Tag_PacketType;
    int8u  Tag_MultitrackType;
    int8u  Tag_TrackId;
    bool   Tag_IsMultitrack;

    //Count
    bool   video_stream_Count;
    bool   audio_stream_Count;

    //Temp
    bool   video_stream_FrameRate_Detected;
    bool   video_Parser_UntilFilled; //Else the parser is no more needed when it has a stream
    bool   video_Parser_IsInParts; //The frame of the tag is given in parts to the parser
    int32u Time;
    int8u  meta_Level;
    int8u  meta_Depth;
    std::map<int8u, bool> meta_LevelFinished;
    bool Searching_Duration;
    bool MetaData_NotTrustable;
    bool Header_NoStream;
    int32u PreviousTagSize;
    int32u PreviousTagSize_Add11;
    bool   Synched_IsForced; //The next tag is not yet checked
    int64u Tag_Begin;
    int64u Tag_End;
    int64u meta_filesize;
    int64u meta_datarate; //Of the video or of the whole file
    float64 meta_duration;
};

} //NameSpace

#endif
