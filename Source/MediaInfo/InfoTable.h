/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Read only access to a CSV table of MediaInfo_Config_Automatic.cpp
//
// The text of the table is static, it is neither copied nor converted: only
// the position of the lines and a hash table of the keys (first field of each
// line) are computed when the table is loaded, and only the fields which are
// requested are converted
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_InfoTableH
#define MediaInfo_InfoTableH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "ZenLib/ZtringListList.h"
#include <map>
#include <string>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Table
//***************************************************************************

class InfoTable
{
public:
    static const size_t Unknown=(size_t)-1;

    //Loading, Text must be static, with lines ending with \n and fields separated by ;, without quotes
    void Load(const char* Text, size_t Text_Size);
    void Sort(); //Lines ordered by key, the order of lines with the same key is kept
    void clear() {Lines.clear(); Index.clear();}

    //Lines
    bool empty() const {return Lines.empty();}
    size_t size() const {return Lines.size();}
    size_t Find(const ZenLib::Ztring& Key) const; //First line with this key, Unknown if there is none
    size_t Find(const std::string& Key) const {return Find(Key.data(), Key.size());} //In UTF-8
    size_t Find(const char* Key, size_t Key_Size) const;
    size_t Find_Next(size_t Line) const; //Next line with the same key
    bool Key_IsBefore(size_t Line1, size_t Line2) const;

    //Fields of a line
    bool Field(size_t Line, size_t Pos, const char*& Begin, const char*& End) const; //False if there is no such field
    ZenLib::Ztring Get(size_t Line, size_t Pos) const;
    std::string Text(size_t Line, size_t Pos) const {const char* Begin; const char* End; return Field(Line, Pos, Begin, End)?std::string(Begin, End):std::string();} //In UTF-8, as it is in the table
    ZenLib::ZtringList Get(size_t Line) const;

    //Field of the first line with this key, and with another field having this value, empty if there is none
    ZenLib::Ztring Get(const ZenLib::Ztring& Key, size_t Pos) const;
    std::string Get(const std::string& Key, size_t Pos) const; //In UTF-8
    std::string Get(const std::string& Key, size_t Pos, const std::string& WithValue, size_t WithValue_Pos) const;

private:
    struct line
    {
        const char* Begin;
        const char* Key_End;
        const char* End;
    };
    static const ZenLib::int16u Index_Empty=(ZenLib::int16u)-1;
    template<typename T> size_t Index_Find(const T* Key, size_t Key_Size) const; //Item of the hash table with this key, or the empty item where it would be
    void Index_Fill();

    std::vector<line> Lines;
    std::vector<ZenLib::int16u> Index; //Hash table of the keys, content is the position in Lines
};

//Used by MediaInfo_Config_Automatic.cpp
void InfoTable_Load(InfoTable& Info, const char* Text, size_t Text_Size);
void InfoTable_Load(ZenLib::ZtringListList& Info, const char* Text, size_t Text_Size); //Fields can be modified
template<typename T, size_t Size> void InfoTable_Write(T& Info, const char (&Text)[Size]) {InfoTable_Load(Info, Text, Size-1);}

//***************************************************************************
// Translation (texts in UTF-8)
//***************************************************************************

class InfoTranslation
{
public:
    InfoTranslation() : Default(NULL) {}

    void Default_Set(const InfoTable* NewDefault) {Default=NewDefault;} //Texts which are not in the custom ones, NULL if there is none. The table is not copied
    void Set(const std::string& Key, const std::string& Value) {Custom[Key]=Value;}
    void clear() {Default=NULL; Custom.clear();}

    bool Get(const std::string& Key, std::string& Value) const; //False and Value unchanged if there is no such text
    bool Get(const ZenLib::Ztring& Key, ZenLib::Ztring& Value) const;
    std::vector<std::string> Keys(const std::string& Prefix) const; //Keys with this prefix

private:
    const InfoTable*    Default;
    std::map<std::string, std::string> Custom;
};

} //NameSpace

#endif
