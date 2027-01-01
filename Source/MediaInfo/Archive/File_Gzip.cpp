/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
// Pre-compilation
#include "MediaInfo/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Setup.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_GZIP_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Archive/File_Gzip.h"
#include <cstring>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Static stuff
//***************************************************************************

//---------------------------------------------------------------------------
// The size of the header depends on the optional fields
static bool Gzip_Header_IsComplete(const int8u* Buffer, size_t Size)
{
    if (Size<10)
        return false;
    const int8u FLG=Buffer[3];
    size_t Pos=10;
    if (FLG&0x04) //FEXTRA
    {
        if (Size<Pos+2)
            return false;
        Pos+=2+LittleEndian2int16u(Buffer+Pos);
    }
    for (int8u Flag=0x08; Flag<=0x10; Flag<<=1) //FNAME, FCOMMENT
        if (FLG&Flag)
        {
            const auto End=(const int8u*)(Pos<Size?memchr(Buffer+Pos, 0, Size-Pos):nullptr);
            if (!End)
                return false;
            Pos=End-Buffer+1;
        }
    return Pos<=Size;
}

//---------------------------------------------------------------------------
bool File_Gzip::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<2)
        return false; //Must wait for more data

    if (Buffer[0]!=0x1F
     || Buffer[1]!=0x8B)
    {
        Reject("Gzip");
        return false;
    }

    if (File_Offset+Buffer_Size<File_Size && Buffer_Size<0x10000 && !Gzip_Header_IsComplete(Buffer, Buffer_Size))
        return false; //Must wait for more data

    //All should be OK...
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Gzip::Read_Buffer_Continue()
{
    //Parsing
    string Comment;
    int32u MTIME;
    int8u CM, FLG;
    bool FHCRC, FEXTRA, FNAME, FCOMMENT;
    Skip_B2(                                                    "IDentification");
    Get_B1 (CM,                                                 "Compression Method");
    Get_B1 (FLG,                                                "FLaGs");
        Skip_Flags(FLG, 0,                                      "FTEXT");
        Get_Flags (FLG, 1, FHCRC,                               "FHCRC");
        Get_Flags (FLG, 2, FEXTRA,                              "FEXTRA");
        Get_Flags (FLG, 3, FNAME,                               "FNAME");
        Get_Flags (FLG, 4, FCOMMENT,                            "FCOMMENT");
    Get_L4 (MTIME,                                              "Modified TIME"); if (MTIME) Param_Info1(To_Text_Date(MTIME));
    Skip_B1(                                                    "eXtra FLags");
    Skip_B1(                                                    "Operating System");
    if (FEXTRA)
    {
        int16u XLEN;
        Get_L2 (XLEN,                                           "eXtra LENgth");
        Skip_XX(XLEN,                                           "extra field");
    }
    auto Get_ZeroTerminated=[&](string& Value, const char* Name)
    {
        const auto Begin=Buffer+Buffer_Offset+(size_t)Element_Offset;
        const auto End=(const int8u*)(Element_Offset<Element_Size?memchr(Begin, 0, (size_t)(Element_Size-Element_Offset)):nullptr);
        if (!End)
            return false; //Not in the buffer
        Get_ISO_8859_1(End-Begin, Value,                        Name);
        Skip_B1(                                                "zero");
        return true;
    };
    string FileName;
    bool IsOk=true;
    if (FNAME)
        IsOk=Get_ZeroTerminated(FileName,                       "original file name");
    if (FCOMMENT && IsOk)
        IsOk=Get_ZeroTerminated(Comment,                        "file comment");
    if (FHCRC && IsOk)
        Skip_L2(                                                "CRC16");
    if (File_Size>Element_Offset)
        Skip_XX(File_Size-Element_Offset,                       "Data");

    FILLING_BEGIN();
        //Filling
        Accept("Gzip");

        Fill(Stream_General, 0, General_Format, "GZip");
        Fill(Stream_General, 0, General_Format_Profile, "deflate");
        Fill(Stream_General, 0, General_Comment, Comment);

        Finish("Gzip");
    FILLING_END();
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_GZIP_YES
