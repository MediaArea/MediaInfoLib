/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef Export_EbuCorePlusH
#define Export_EbuCorePlusH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Internal.h"
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
/// @brief Export_EbuCorePlus: EBUCore+ (EBUCorePlus ontology) in JSON-LD
//***************************************************************************

class Export_EbuCorePlus
{
public :
    //Constructeur/Destructeur
    Export_EbuCorePlus ();
    ~Export_EbuCorePlus ();

    //Input
    ZenLib::Ztring Transform(MediaInfo_Internal &MI);
    ZenLib::Ztring Transform(std::vector<MediaInfo_Internal*> &MIs);
};

/// @brief True if the current output (Inform option) is EBUCore+
bool Export_EbuCorePlus_IsRequested();

} //NameSpace
#endif
