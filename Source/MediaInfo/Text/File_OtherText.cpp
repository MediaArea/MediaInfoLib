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
#if defined(MEDIAINFO_OTHERTEXT_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Text/File_OtherText.h"
#include <algorithm>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Functions
//***************************************************************************

void File_OtherText::Read_Buffer_Continue()
{
    if (Buffer_Size<0x200 || (!IsSub && Buffer_Size<0x2002 && File_Offset+Buffer_Size<File_Size)) //0x1000 UTF-16 characters after a BOM
    {
        Element_WaitForMoreData();
        return;
    }

    Element_Offset=File_Size-(File_Offset+Buffer_Offset);

    string Format, FormatMore, Codec;
    string File;
    vector<string> Lines;

    //Feed File and Lines
    File=Text_FromUTF8((const char*)Buffer, Buffer_Size>65536?65536:Buffer_Size);
    if (File.empty())
        #ifdef WINDOWS
        File=Text_FromLocal((const char*)Buffer, Buffer_Size>65536?65536:Buffer_Size);
        #else //WINDOWS
        File=Text_FromISO_8859_1((const char*)Buffer, Buffer_Size>65536?65536:Buffer_Size);
        #endif //WINDOWS
    if (Text_Length(File)<0x100)
    {
        File=Text_FromUTF16((const char*)Buffer, Buffer_Size>16384?16384:Buffer_Size); //Unicode with BOM
        //TODO: Order of bytes (big or Little endian)
        if (Text_Length(File)<0x100)
        {
            Reject("Other text");
            return;
        }
    }
    Text_Resize(File, 0x1000); //Do not work on too big
    Text_Replace_All(File, "\r\n", "\n");
    Text_Replace_All(File, "\r", "\n");
    Lines=Text_Split(File, '\n');
    Lines.resize(0x20);
    const auto HasLine=[&](const char* Line)
    {
        return Text_Find_NoCase(Lines, Line)!=(size_t)-1;
    };
	const bool Is_Script_Info = Lines[0] == "[Script Info]";
         if (Is_Script_Info
          && (HasLine("ScriptType: v4.00") || HasLine("Script Type: V4.00"))
          && HasLine("[V4 Styles]")
          )
    {
       Format="SSA";
       FormatMore="SubStation Alpha";
       Codec=Format;
    }
    else if (Is_Script_Info
          && (HasLine("ScriptType: v4.00+") || HasLine("Script Type: V4.00+"))
          && HasLine("[V4+ Styles]")
          )
    {
       Format="ASS";
       FormatMore="Advanced SubStation Alpha";
       Codec="ASS";
    }
    else if (Lines[0].size()>24
          && Lines[0][ 0]=='0' && Lines[0][ 1]=='0'
          && Lines[0][ 2]==':' && Lines[0][ 5]==':' && Lines[0][ 8]==':'
          && Lines[0][11]==' '
          && Lines[0][12]=='0' && Lines[0][13]=='0'
          && Lines[0][14]==':' && Lines[0][17]==':' && Lines[0][20]==':'
          && Lines[0][23]==' '
          )
    {
       Format="Adobe encore DVD";
       Codec="Adobe";
    }
    else if (Lines[0].size()==11
          && Lines[0][0]=='-' && Lines[0][1]=='-' && Lines[0][2]=='>' && Lines[0][3]=='>' && Lines[0][4]==' '
          && Lines[0][5]=='0'
          && Lines[1].empty()!=true
          )
    {
       Format="AQTitle";
       Codec=Format;
    }
    else if (Lines[0].size()>28
          && Lines[0][ 0]=='0' && Lines[0][ 1]=='0'
          && Lines[0][ 2]==':' && Lines[0][ 5]==':' && Lines[0][ 8]==':'
          && Lines[0][11]==' ' && Lines[0][12]==',' && Lines[0][13]==' '
          && Lines[0][14]=='0' && Lines[0][15]=='0'
          && Lines[0][16]==':' && Lines[0][19]==':' && Lines[0][22]==':'
          && Lines[0][25]==' ' && Lines[0][16]==',' && Lines[0][27]==' '
          )
    {
       Format="Captions 32";
       Codec="Caption 32";
    }
    else if (Lines[0].size()==23
          && Lines[0]=="*Timecode type: PAL/EBU"
          && Lines[1].empty()
          && Lines[2].size()==23
          && Lines[2][ 0]=='0' && Lines[2][ 1]=='0'
          && Lines[2][ 2]==':' && Lines[2][ 5]==':' && Lines[2][ 8]==':'
          && Lines[2][11]==' '
          && Lines[2][12]=='0' && Lines[2][13]=='0'
          && Lines[2][14]==':' && Lines[2][17]==':' && Lines[2][20]==':'
          && Lines[2].size()>0
          )
    {
       Format="Captions Inc";
       Codec=Format;
    }
    else if (Lines[0].size()>1
          && Lines[0][0]=='*'
          && HasLine("** Caption Number 1")
    )
    {
       Format="Cheeta";
    }
    else if (Lines[0].size()>10
          && Lines[0][0]=='~' && Lines[0][1]=='C' && Lines[0][2]=='P' && Lines[0][3]=='C' && Lines[0][9]=='~'
          && Lines.size()>1 && Lines[1].size()>8
          && Lines[1][ 0]=='0' && Lines[1][ 1]=='0'
          && Lines[1][ 2]==':' && Lines[1][ 5]==':' && Lines[1][ 8]==':'
    )
    {
       Format="CPC Captioning";
       Codec=Format;
    }
    else if (Lines[0].find("<SAMI>")==0)
    {
       Format="SAMI";
    }
    else
        return;

    if (Format.empty())
        return;

    Accept("Other text");

    if (!IsSub)
    {
        Fill(Stream_General, 0, General_Format, Format);
        Fill(Stream_General, 0, General_Format_Info, FormatMore, true);
    }

    Stream_Prepare(Stream_Text);
    Fill(Stream_Text, 0, Text_Format, Format);
    Fill(Stream_Text, 0, Text_Codec, Codec);

    //No more need data
    Element_Begin1(Format);
    Element_End0();
    Finish("Other text");
}

} //NameSpace

#endif
