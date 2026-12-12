/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about JPEG XL files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_JpegXLH
#define MediaInfo_File_JpegXLH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_JpegXL
//***************************************************************************

class File_JpegXL : public File__Analyze
{
public :
    //Constructor/Destructor
    File_JpegXL();

    //File Header
    void FileHeader_Parse() override;

private :
    //Helpers
    struct U32Dist {
        int8u bits;
        int32u offset;
    };
    inline U32Dist V(int32u v) { return { 0, v }; }
    inline U32Dist B(int8u bits, int32u offset = 0) { return { bits, offset }; }
    int8u Get_Jxl_(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info);
    #if MEDIAINFO_TRACE
        void Get_Jxl(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info, const char* Name);
        #define Info_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) int32u _INFO; Get_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME)
    #else //MEDIAINFO_TRACE
        #define Get_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) Get_Jxl_(_D0, _D1, _D2, _D3, _INFO)
        #define Info_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) {int32u _INFO; Get_Jxl_(_D0, _D1, _D2, _D3, _INFO);}
    #endif //MEDIAINFO_TRACE
    #define Get_JxlEnum(_INFO, _NAME) Get_Jxl(V(0), V(1), B(4, 2), B(6, 18), _INFO, _NAME)
};

} //NameSpace

#endif
