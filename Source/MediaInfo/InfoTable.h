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
#include "MediaInfo/Setup.h"
#include "ZenLib/Conf.h"
#include <map>
#include <string>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Lines of texts (in UTF-8)
//***************************************************************************

typedef std::vector<std::string> text_list;
typedef std::vector<text_list> text_table;

//CSV, an item with a quote, a separator or an end of line is in quotes, empty items at the end of a line and empty lines at the end are not there
text_table Text_Table(const std::string& Text, const std::string& LineSeparator=std::string(), char Separator=';'); //The first kind of end of line of the text if there is no line separator or if it is the one of the platform
std::string Text_Table_Join(const text_table& Table, const char* LineSeparator=nullptr, const char* Separator=";"); //End of line of the platform by default

inline std::string Text_Table_Get(const text_table& Table, size_t Line, size_t Pos) {return Line<Table.size() && Pos<Table[Line].size()?Table[Line][Pos]:std::string();}
inline std::string Text_Table_Find(const text_table& Table, const std::string& Key) //Second item of the first line with this key
{
    for (const auto& Line : Table)
        if (!Line.empty() && Line[0]==Key)
            return Line.size()>1?Line[1]:std::string();
    return std::string();
}
void Text_Table_Set(text_table& Table, const std::string& Key, const std::string& Value); //Second item of the first line with this key, added if there is none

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
    size_t Find(const std::string& Key) const {return Find(Key.data(), Key.size());} //First line with this key, Unknown if there is none
    size_t Find(const char* Key, size_t Key_Size) const;
    size_t Find_Next(size_t Line) const; //Next line with the same key
    bool Key_IsBefore(size_t Line1, size_t Line2) const;

    //Fields of a line
    bool Field(size_t Line, size_t Pos, const char*& Begin, const char*& End) const; //False if there is no such field
    std::string Text(size_t Line, size_t Pos) const {const char* Begin; const char* End; return Field(Line, Pos, Begin, End)?std::string(Begin, End):std::string();}

    //Field of the first line with this key, and with another field having this value, empty if there is none
    std::string Get(const std::string& Key, size_t Pos) const;
    std::string Get(const std::string& Key, size_t Pos, const std::string& WithValue, size_t WithValue_Pos) const;

private:
    struct line
    {
        const char* Begin;
        const char* Key_End;
        const char* End;
    };
    static const ZenLib::int16u Index_Empty=(ZenLib::int16u)-1;
    size_t Index_Find(const char* Key, size_t Key_Size) const; //Item of the hash table with this key, or the empty item where it would be
    void Index_Fill();

    std::vector<line> Lines;
    std::vector<ZenLib::int16u> Index; //Hash table of the keys, content is the position in Lines
};

//Used by MediaInfo_Config_Automatic.cpp
void InfoTable_Load(InfoTable& Info, const char* Text, size_t Text_Size);
void InfoTable_Load(text_table& Info, const char* Text, size_t Text_Size); //Fields can be modified
template<typename T, size_t Size> void InfoTable_Write(T& Info, const char (&Text)[Size]) {InfoTable_Load(Info, Text, Size-1);}

//***************************************************************************
// Translation
//***************************************************************************

class InfoTranslation
{
public:
    InfoTranslation() : Default(NULL) {}

    void Default_Set(const InfoTable* NewDefault) {Default=NewDefault;} //Texts which are not in the custom ones, NULL if there is none. The table is not copied
    void Set(const std::string& Key, const std::string& Value) {Custom[Key]=Value;}
    void clear() {Default=NULL; Custom.clear();}

    bool Get(const std::string& Key, std::string& Value) const; //False and Value unchanged if there is no such text
    std::vector<std::string> Keys(const std::string& Prefix) const; //Keys with this prefix

private:
    const InfoTable*    Default;
    std::map<std::string, std::string> Custom;
};

} //NameSpace

#endif
