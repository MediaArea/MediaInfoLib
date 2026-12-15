/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef Export_EbuQcH
#define Export_EbuQcH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Internal.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
/// @brief Export_EbuQc
/// Conformance messages as an EBU QC Report (https://github.com/ebu/qc, data model 2026-04)
//***************************************************************************

class Export_EbuQc
{
public :
    //Constructeur/Destructeur
    Export_EbuQc ();
    ~Export_EbuQc ();

    ZenLib::Ztring Transform(MediaInfo_Internal &MI);

    //Cards of the EBU QC items in the HTML output (Conformance_EbuQcCards option)
    static const char* Html_Style();
    static ZenLib::Ztring Html_Cards(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, size_t Pos);
};

} //NameSpace
#endif
