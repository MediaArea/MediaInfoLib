/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Give information about a lot of media files
// Dispatch the file to be tested by all containers
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_InternalH
#define MediaInfo_InternalH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// For developer: you can disable or enable traces
//#define MEDIAINFO_DEBUG_CONFIG
//#define MEDIAINFO_DEBUG_BUFFER
//#define MEDIAINFO_DEBUG_OUTPUT
//#define MEDIAINFO_DEBUG_WARNING_GET
// For developer: customization of traces
#ifdef MEDIAINFO_DEBUG_BUFFER
    #include <cstddef>
    const size_t MEDIAINFO_DEBUG_BUFFER_SAVE_FileSize=128*1024*1024;
#endif //MEDIAINFO_DEBUG_BUFFER
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Config.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "MediaInfo/Variant.h"
#include "ZenLib/Thread.h"
#if defined (MEDIAINFO_DEBUG_CONFIG) || defined (MEDIAINFO_DEBUG_BUFFER) || defined (MEDIAINFO_DEBUG_OUTPUT)
    #include <ZenLib/File.h>
    #include <map>
#endif //MEDIAINFO_DEBUG
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

class File__Analyze;
class Internet__Base;
class Reader__Base;

//***************************************************************************
/// @brief MediaInfo_Internal
/// @version 0.7
//***************************************************************************

class MediaInfo_Internal : public ZenLib::Thread
{
public :
    //Constructor/Destructor
    MediaInfo_Internal ();
    ~MediaInfo_Internal ();

    //File
    size_t Open (const String &File_Name);
    size_t Open (const std::vector<Ztring> &File_Names); //Names in the internal form, e.g. the names of the files referenced by a file
    size_t Open (const ZenLib::int8u* Begin, size_t Begin_Size, const ZenLib::int8u* End=NULL, size_t End_Size=0, ZenLib::int64u File_Size=0);
    size_t Open_Buffer_Init (ZenLib::int64u File_Size=(ZenLib::int64u)-1, const String &File_Name=String());
    size_t Open_Buffer_Init (ZenLib::int64u File_Size, ZenLib::int64u File_Offset);
    #if MEDIAINFO_ADVANCED2
    size_t Open_Buffer_SegmentChange ();
    #endif //MEDIAINFO_ADVANCED2
    std::bitset<32> Open_Buffer_Continue (const ZenLib::int8u* Buffer, size_t Buffer_Size);
    std::bitset<32> Open_Buffer_Continue_Data (const ZenLib::int8u* Buffer, size_t Buffer_Size); //Without any jump
    std::bitset<32> Open_Buffer_Continue_WithJumps (const ZenLib::int8u* Buffer, size_t Buffer_Size, ZenLib::int64u File_Offset); //Jumps inside this data, being at File_Offset, are done with it
    std::bitset<32> Open_Buffer_Continue_FromUser (const ZenLib::int8u* Buffer, size_t Buffer_Size); //Buffer API
    ZenLib::int64u Open_Buffer_Continue_GoTo_Get (bool IsInternal=false); //No jump for the caller if not seekable
    bool   Open_Buffer_Position_Set(int64u File_Offset);
    void Open_Buffer_CheckFileModifications();
    #if MEDIAINFO_SEEK
    size_t Open_Buffer_Seek        (size_t Method, int64u Value, int64u ID);
    #endif //MEDIAINFO_SEEK
    void    Open_Buffer_Unsynch     ();
    size_t Open_Buffer_Finalize ();
    std::bitset<32> Open_NextPacket ();
    void Close ();

    //General information
    std::string Inform (); //UTF-8
#if defined(MEDIAINFO_TEXT_YES) || defined(MEDIAINFO_HTML_YES) || defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES) || defined(MEDIAINFO_CSV_YES) || defined(MEDIAINFO_CUSTOM_YES)
    std::string Inform (stream_t StreamKind, size_t StreamPos, bool IsDirect); //All about only a specific stream, UTF-8
#endif

    //Get
    String Get (stream_t StreamKind, size_t StreamNumber, size_t Parameter, info_t InfoKind=Info_Text);
    String Get (stream_t StreamKind, size_t StreamNumber, const String &Parameter, info_t InfoKind=Info_Text, info_t SearchKind=Info_Name);

    //Get, internal: the value (its text is in UTF-8, a number keeps its numerator and denominator), sharing nothing with the stored one
    Variant Retrieve (stream_t StreamKind, size_t StreamPos, size_t Parameter, info_t KindOfInfo=Info_Text);
    Variant Retrieve (stream_t StreamKind, size_t StreamPos, const char* Parameter, info_t KindOfInfo=Info_Text, info_t KindOfSearch=Info_Name);
    Variant Retrieve (stream_t StreamKind, size_t StreamPos, const std::string& Parameter, info_t KindOfInfo=Info_Text, info_t KindOfSearch=Info_Name) {return Retrieve(StreamKind, StreamPos, Parameter.c_str(), KindOfInfo, KindOfSearch);}

    //Set
    size_t Set (const String &ToSet, stream_t StreamKind, size_t StreamNumber, size_t Parameter, const String &OldValue=__T(""));
    size_t Set (const String &ToSet, stream_t StreamKind, size_t StreamNumber, const String &Parameter, const String &OldValue=__T(""));

    //Output_Buffered
    size_t Output_Buffer_Get (const String &Value);
    size_t Output_Buffer_Get (size_t Pos);

    //Info
    std::string Option (const char* Option, const std::string &Value=std::string()); //In UTF-8
    String Option (const String &Option, const String &Value=String());
    size_t State_Get ();
    size_t Count_Get (stream_t StreamKind, size_t StreamNumber=(size_t)-1);

    //Position in a MediaInfoList class

    //Internal
    static bool LibraryIsModified(); //Is the library has been modified? (#defines...)
    static String Inform (MediaInfo_Internal* Info); // Central place for XML headers
    static String Inform (std::vector<MediaInfo_Internal*> &Info); // Central place for XML headers
    static std::string Inform_UTF8 (std::vector<MediaInfo_Internal*> &Info); // Same, without conversion

private :
    size_t Open_FileNames (); //Parsing of the files of Config.File_Names
    friend class File_Bdmv;  //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Cdxa;  //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Iso9660;  //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Lxf;   //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Mk;  //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Mpeg4; //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_MpegTs;//Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_MpegPs;//Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_Mxf;   //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_DcpAm; //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_DcpCpl;//Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File_DcpPkl;//Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class File__ReferenceFilesHelper; //Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class resource;//Theses classes need access to internal structure for optimization. There is recursivity with theses formats
    friend class Reader_File; //For Info member
    friend class Reader_Directory; //For Reader member
    friend class MediaInfoList_Internal; //For Info member
    friend class File__Analyze; //For the structured data of the conformance fields when merging
    friend class ebuqc_messages_reader; //For the structured data of the conformance fields in the EBU QC output

    //Parsing handles
    File__Analyze*  Info;
    //Internet__Base* Internet;
    #if !defined(MEDIAINFO_READER_NO)
        Reader__Base*   Reader;
    #endif //defined(MEDIAINFO_READER_NO)

    //Helpers
    void CreateDummy (const String& Value); //Create dummy Information
    bool HumanReadable_IsIn(stream_t StreamKind, size_t Parameter); //Is it a field which HumanReadable_Fill() may fill
    void HumanReadable_Fill(); //Computes the fields for humans if not yet done, CS must be locked
    MediaInfo_Internal(const MediaInfo_Internal&); // Copy Constructor
    MediaInfo_Internal &operator =(const MediaInfo_Internal &);

    static void ConvertRetour(std::string& Retour);
    std::vector<size_t> Fields_Get(stream_t StreamKind, size_t StreamPos); //Positions of the fields which may be not empty, in order
    std::string Inform_Stream(stream_t StreamKind, size_t StreamPos); //All about a specific stream, without custom template
    static void ConvertRetourSCX(std::string& Retour);

    //Open Buffer
    bool Info_IsMultipleParsing;
    void Open_Buffer_Select ();
    void Open_Buffer_Interrupted ();

    //Config
    std::vector<std::vector<Variant> > Stream;
    std::vector<std::vector<Variant> > Stream_More;
    string Details;
    #if MEDIAINFO_ADVANCED
        string Inform_Cache;
    #endif //MEDIAINFO_ADVANCED
    std::string ParserName;
    bool Inform_InCustomTemplate; //%Inform% in a custom template is the default report of the stream

public :
    bool SelectFromExtension (const std::string &Parser); //Select File_* from the parser name
    #if defined(MEDIAINFO_FILE_YES)
    void TestContinuousFileNames();
    #endif //defined(MEDIAINFO_FILE_YES)
    #if MEDIAINFO_EVENTS
        void Event_Prepare (struct MediaInfo_Event_Generic* Event, int32u Event_Code, size_t Event_Size);
    #endif // MEDIAINFO_EVENTS
    #if defined(MEDIAINFO_FILE_YES)
        int  ListFormats(const String &File_Name=String());
    #else //!defined(MEDIAINFO_FILE_YES)
        int  ListFormats(const String &/*File_Name*/=String()) {return 0;}
    #endif //!defined(MEDIAINFO_FILE_YES)
    MediaInfo_Config_MediaInfo Config;

    #if defined(MEDIAINFO_XML_YES)
    static std::string Xml_Content_Escape(const std::string &Content);
    #endif //defined(MEDIAINFO_XML_YES)

    #if defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)
    static void Content_Encode_Modifying(std::string &Content, size_t &Modified);
    #endif //defined(MEDIAINFO_XML_YES) || defined(MEDIAINFO_JSON_YES)

private :
    //Threading
    size_t  BlockMethod; //Open() return: 0=immedialtly, 1=after local info, 2=when user interaction is needed
    bool    IsInThread;
    void    Entry();
    ZenLib::CriticalSection CS;

    #ifdef MEDIAINFO_DEBUG_CONFIG
        File Debug_Config;
    #endif //MEDIAINFO_DEBUG_CONFIG
    #ifdef MEDIAINFO_DEBUG_BUFFER
        File    Debug_Buffer_Stream;
        int64u  Debug_Buffer_Stream_Order;
        File    Debug_Buffer_Sizes;
        int64u  Debug_Buffer_Sizes_Count;
    #endif //MEDIAINFO_DEBUG_BUFFER
    #ifdef MEDIAINFO_DEBUG_OUTPUT
        map<void*, File> Debug_Output_Value_Stream; //Key is the memory address
        map<void*, File> Debug_Output_Value_Sizes; //Key is the memory address
        vector<File*> Debug_Output_Pos_Stream; //Key is the pos
        vector<File*> Debug_Output_Pos_Sizes; //Key is the pos
        vector<void*> Debug_Output_Pos_Pointer; //Key is the pos
    #endif //MEDIAINFO_DEBUG_OUTPUT
};

} //NameSpace
#endif
