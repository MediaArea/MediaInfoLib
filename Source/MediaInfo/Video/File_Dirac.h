/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about Dirac files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_DiracH
#define MediaInfo_File_DiracH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Dirac
//***************************************************************************

class File_Dirac : public File__Analyze
{
public :
    //In
    int64u Frame_Count_Valid;
    bool   Ignore_End_of_Sequence;

    //Constructor/Destructor
    File_Dirac();

private :
    //Streams management
    void Streams_Fill();
    void Streams_Finish();

    //Buffer - File header
    bool FileHeader_Begin() {return FileHeader_Begin_0x000001();}

    //Buffer - Synchro
    bool Synchronize();
    bool Synched_Test();
    void Synched_Init();

    //Buffer - Global
    void Read_Buffer_Unsynched();

    //Buffer - Per element
    void Header_Parse();
    void Header_Parse_Part(int64u Size);
    bool Header_Parser_QuickSearch();
    bool Header_Parser_Fill_Size();
    void Data_Parse();

    //Elements
    void Sequence_header();
    void End_of_Sequence();
    void Auxiliary_data();
    void Padding_data();
    void Intra_Reference_Picture();
    void Intra_Non_Reference_Picture();
    void Intra_Reference_Picture_No();
    void Intra_Non_Reference_Picture_No();
    void Inter_Reference_Picture_1();
    void Inter_Reference_Picture_2();
    void Inter_Non_Reference_Picture_1();
    void Inter_Non_Reference_Picture_2();
    void Reference_Picture_Low();
    void Low_Delay_Picture_Fragment();
    void Intra_Non_Reference_Picture_Low();
    void High_Quality_Picture();
    void High_Quality_Picture_Fragment();
    void Reserved();
    void picture(bool IsFragment=false);
    void picture_fragment();

    //Quantisation indexes of the current picture, read in the order of its data so the data already read is not needed
    bool picture_HasQuantIndexes(int8u Parse_Code);
    struct quant_indexes
    {
        enum syntax : int8u
        {
            Subbands,                   //Length then quantisation index, interleaved exp-Golomb codes, aligned
            Slices_LowDelay,            //Quantisation index of 7 bits at the start of slices of known size
            Slices_HighQuality,         //Prefix bytes, quantisation index, then for each component a length and the data
        };
        syntax Syntax=Subbands;
        int8u  Mode=0;                  //From the quantisation indexes already read
        int8u  Step=0;                  //Next value in the subband or slice
        bool   Code_IsValue=false;      //Next bit of the exp-Golomb code is a bit of its value
        int32u Code_Value=1;            //Exp-Golomb code in progress, its first bit is 1
        int32u Subband_Size=0;
        int32u quant_matrix_min=0;
        int32u slice_prefix_bytes=0;
        int32u slice_size_scaler=0;
        int32u slice_bytes_numerator=0;
        int32u slice_bytes_denominator=0;
        int64u Count=0;                 //Subbands or slices not yet read
        int64u Pos=0;                   //Slices already read
        int64u Skip=0;                  //Count of bytes before the next value
    };
    bool quant_indexes_Init();
    void quant_indexes_Read(const int8u* Data, int64u Size);
    int8u Compression_Mode_Get(bool IsCut);

    std::vector<stream_payload> Streams;

    //Temp
    quant_indexes Quant_Indexes;
    int64u picture_RemainingSize; //Data of the picture not yet parsed, when the picture is parsed in parts
    int8u  picture_Parse_Code;
    int32u Next_Parse_Offset;
    int32u version_major;
    bool   IsVc2;
    bool   HasDiracOnlyPicture;
    int8u  Compression_Mode;
    int32u frame_width;
    int32u frame_height;
    int32u chroma_format;
    int32u source_sampling;
    int32u clean_width;
    int32u clean_height;
    int32u clean_left_offset;
    int32u clean_top_offset;
    float32 frame_rate;
    float32 pixel_aspect_ratio;
    int32u luma_offset;
    int32u luma_excursion;
    int8u  colour_primaries;
    int8u  transfer_characteristics;
    int8u  matrix_coefficients;
};

} //NameSpace

#endif
