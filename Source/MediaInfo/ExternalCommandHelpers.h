/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef MediaInfo_External_Program_Helpers
#define MediaInfo_External_Program_Helpers
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/InfoTable.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{
    // Names and arguments are in UTF-8, see Variant::From_String() for the names of files; the outputs are the bytes written by the command
    std::string External_Command_Exists(const text_list& PossibleNames); // Empty if there is none
    int External_Command_Run(const std::string& Command, const text_list& Arguments, std::string* StdOut, std::string* StdErr);

    extern const text_list ffmpeg_PossibleNames;
} //NameSpace

#endif
