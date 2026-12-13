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
#if defined(MEDIAINFO_JPEGXL_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_JpegXL.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include <algorithm>
#include <cmath>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
const char* Mpegv_colour_primaries(int8u colour_primaries);
const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
static const char* JpegXL_ColourSpace(int32u colour_space)
{
    switch (colour_space) {
    case 0: return "RGB";
    case 1: return "Y";
    case 2: return "XYB";
    default: return "";
    }
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
static const char* JpegXL_ExtraChannelType(int32u type)
{
    switch (type) {
    case  0: return "Alpha";
    case  1: return "Depth";
    case  2: return "Spot color";
    case  3: return "Selection mask";
    case  4: return "Black";
    case  5: return "CFA";
    case  6: return "Thermal";
    case 15: return "Unknown";
    case 16: return "Optional";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_WhitePoint(int32u white_point)
{
    switch (white_point) {
    case  1: return "D65";
    case  2: return "Custom";
    case 10: return "E";
    case 11: return "DCI";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_Primaries(int32u primaries)
{
    switch (primaries) {
    case  1: return "sRGB";
    case  2: return "Custom";
    case  9: return "BT.2100";
    case 11: return "P3";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_RenderingIntent(int32u rendering_intent)
{
    switch (rendering_intent) {
    case 0: return "Perceptual";
    case 1: return "Relative";
    case 2: return "Saturation";
    case 3: return "Absolute";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_FrameType(int32u frame_type)
{
    switch (frame_type) {
    case 0: return "Regular";
    case 1: return "LF";
    case 2: return "Reference only";
    case 3: return "Skip progressive";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_BlendMode(int32u mode)
{
    switch (mode) {
    case 0: return "Replace";
    case 1: return "Add";
    case 2: return "Blend";
    case 3: return "Alpha weighted add";
    case 4: return "Multiply";
    default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
// Code points of ISO/IEC 23091-2 (same values for the transfer functions), 0 if no equivalent
static int8u JpegXL_colour_primaries(int32u primaries, int32u white_point)
{
    switch (primaries) {
    case  1: return white_point == 1 ? 1 : 0;
    case  9: return white_point == 1 ? 9 : 0;
    case 11: return white_point == 1 ? 12 : (white_point == 11 ? 11 : 0);
    default: return 0;
    }
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
static float32 JpegXL_F16(int16u Value)
{
    const auto Mantissa = Value & 0x3FF;
    const auto Exponent = (Value >> 10) & 0x1F;
    float32 ToReturn;
    if (!Exponent)
        ToReturn = std::ldexp((float32)Mantissa, -24);
    else
        ToReturn = std::ldexp((float32)(Mantissa | 0x400), Exponent - 25);
    return (Value & 0x8000) ? -ToReturn : ToReturn;
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_JpegXL::File_JpegXL()
{
    //Configuration
    DataMustAlwaysBeComplete = false;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_JpegXL::Streams_Finish()
{
    if (!Have_Animation || !IsLast || !Count_Get(Stream_Video))
        return;
    Fill(Stream_Video, 0, Video_FrameCount, Frame_Count_Displayed);
    if (!IsSub && File_Size != (int64u)-1)
        Fill(Stream_Video, 0, Video_StreamSize, File_Size);
    if (Tps_Numerator && Tps_Denominator) {
        Fill(Stream_Video, 0, Video_Duration, ((float64)Duration_Ticks) * 1000 * Tps_Denominator / Tps_Numerator, 3);
        if (Duration_Min == Duration_Max && Duration_Min) {
            Fill(Stream_Video, 0, Video_FrameRate_Mode, "CFR");
            Fill(Stream_Video, 0, Video_FrameRate, ((float64)Tps_Numerator) / Tps_Denominator / Duration_Min, 3);
        }
        else if (Duration_Min < Duration_Max)
            Fill(Stream_Video, 0, Video_FrameRate_Mode, "VFR");
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_JpegXL::FileHeader_Begin()
{
    if (Buffer_Size < 2)
        return false; //Must wait for more data
    if (Buffer[0] != 0xFF || Buffer[1] != 0x0A) {
        Reject();
        return false;
    }

    //The image header must be in the buffer
    if (Buffer_Size < 0x10000 && MoreData())
        return false; //Must wait for more data
    return true;
}

//---------------------------------------------------------------------------
void File_JpegXL::FileHeader_Parse()
{
    Skip_B2(                                                        "signature");
    BS_Begin_LE();
    Element_Begin1("size");
    SizeHeader(Width, Height);
    Element_End0();
    Element_Begin1("metadata");
    bool all_default, extra_fields{}, have_preview{}, float_sample{};
    bool colour_all_default{ true }, want_icc{}, have_gamma{};
    int8u orientation{ 1 };
    int32u bits_per_sample{ 8 }, alpha_count{};
    int32u colour_space{ 0 }, white_point{ 1 }, primaries{ 1 }, transfer_function{ 13 };
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        Get_TB(extra_fields,                                        "extra_fields");
        if (extra_fields) {
            Get_T1(3, orientation,                                  "orientation");
            orientation += 1;
            Param_Info1(orientation);
            bool have_intr_size;
            Get_TB(have_intr_size,                                  "have_intr_size");
            if (have_intr_size) {
                Element_Begin1("intrinsic_size");
                int32u intrinsic_width, intrinsic_height;
                SizeHeader(intrinsic_width, intrinsic_height);
                Element_End0();
            }
            Get_TB(have_preview,                                    "have_preview");
            if (have_preview) {
                Element_Begin1("preview");
                PreviewHeader(Preview_Width, Preview_Height);
                Element_End0();
            }
            Get_TB(Have_Animation,                                  "have_animation");
            if (Have_Animation) {
                Element_Begin1("animation");
                Get_Jxl(V(100), V(1000), B(10, 1), B(30, 1), Tps_Numerator, "tps_numerator");
                Get_Jxl(V(1), V(1001), B(8, 1), B(10, 1), Tps_Denominator, "tps_denominator");
                Info_Jxl(V(0), B(3), B(16), B(32), num_loops,       "num_loops");
                Get_TB(Have_Timecodes,                              "have_timecodes");
                Element_End0();
            }
        }
        BitDepth(float_sample, bits_per_sample);
        Skip_TB(                                                    "modular_16bit_buffers");
        int32u num_extra;
        Get_Jxl(V(0), V(1), B(4, 2), B(12, 1), num_extra,           "num_extra");
        for (int32u i = 0; i < num_extra && Element_IsOK(); ++i) {
            Element_Begin1("ex_info");
            bool d_alpha;
            int32u dim_shift = 0;
            Get_TB(d_alpha,                                         "d_alpha");
            if (d_alpha) {
                Element_Info1("Alpha");
                alpha_count++;
            }
            else {
                int32u type, name_len;
                bool float_sample_i;
                int32u bits_per_sample_i;
                Get_JxlEnum(type,                                   "type"); Param_Info1(JpegXL_ExtraChannelType(type));
                Element_Info1(JpegXL_ExtraChannelType(type));
                BitDepth(float_sample_i, bits_per_sample_i);
                Get_Jxl(V(0), V(3), V(4), B(3, 1), dim_shift,       "dim_shift");
                Get_Jxl(V(0), B(4), B(5, 16), B(10, 48), name_len,  "name_len");
                Skip_BT(static_cast<size_t>(name_len) * 8,          "name");
                switch (type) {
                case 0:
                    Skip_TB(                                        "alpha_associated");
                    alpha_count++;
                    break;
                case 2:
                    Skip_JxlF16(                                    "red");
                    Skip_JxlF16(                                    "green");
                    Skip_JxlF16(                                    "blue");
                    Skip_JxlF16(                                    "solidity");
                    break;
                case 5:
                    Info_Jxl(V(1), B(2), B(4, 3), B(8, 19), cfa_channel, "cfa_channel");
                    break;
                }
            }
            ExtraChannels_DimShift.push_back(dim_shift);
            Element_End0();
        }
        Get_TB(Xyb_Encoded,                                         "xyb_encoded");
        Element_Begin1("colour_encoding");
        Get_TB(colour_all_default,                                  "all_default");
        if (!colour_all_default) {
            Get_TB(want_icc,                                        "want_icc");
            Get_JxlEnum(colour_space,                               "colour_space"); Param_Info1(JpegXL_ColourSpace(colour_space));
            if (!want_icc) {
                if (colour_space != 2) {
                    Get_JxlEnum(white_point,                        "white_point"); Param_Info1(JpegXL_WhitePoint(white_point));
                    if (white_point == 2)
                        CustomXY(                                   "white");
                }
                if (colour_space != 1 && colour_space != 2) {
                    Get_JxlEnum(primaries,                          "primaries"); Param_Info1(JpegXL_Primaries(primaries));
                    if (primaries == 2) {
                        CustomXY(                                   "red");
                        CustomXY(                                   "green");
                        CustomXY(                                   "blue");
                    }
                }
                if (colour_space != 2) {
                    Get_TB(have_gamma,                              "have_gamma");
                    if (have_gamma) {
                        int32u gamma;
                        Get_T4(24, gamma,                           "gamma"); Param_Info1((float32)gamma / 10000000);
                    }
                    else {
                        Get_JxlEnum(transfer_function,              "transfer_function"); Param_Info1(Mpegv_transfer_characteristics((int8u)transfer_function));
                    }
                }
                Info_JxlEnum(rendering_intent,                      "rendering_intent"); Param_Info1(JpegXL_RenderingIntent(rendering_intent));
            }
        }
        Element_End0();
        if (extra_fields) {
            Element_Begin1("tone_mapping");
            bool tone_mapping_all_default;
            Get_TB(tone_mapping_all_default,                        "all_default");
            if (!tone_mapping_all_default) {
                int16u intensity_target;
                Get_T2(16, intensity_target,                        "intensity_target"); Param_Info2(JpegXL_F16(intensity_target), " cd/m2");
                Skip_JxlF16(                                        "min_nits");
                Skip_TB(                                            "relative_to_max_display");
                Skip_JxlF16(                                        "linear_below");
            }
            Element_End0();
        }
        Extensions();
    }
    Element_End0();
    Element_Begin1("transform_data");
    bool transform_all_default;
    Get_TB(transform_all_default,                                   "all_default");
    if (!transform_all_default) {
        if (Xyb_Encoded) {
            Element_Begin1("opsin_inverse_matrix");
            bool opsin_all_default;
            Get_TB(opsin_all_default,                               "all_default");
            if (!opsin_all_default)
                Skip_BT(16 * 16,                                    "values");
            Element_End0();
        }
        int8u custom_weights_mask;
        Get_T1(3, custom_weights_mask,                              "custom_weights_mask");
        if (custom_weights_mask & 1)
            Skip_BT(16 * 15,                                        "upsampling2_weights");
        if (custom_weights_mask & 2)
            Skip_BT(16 * 55,                                        "upsampling4_weights");
        if (custom_weights_mask & 4)
            Skip_BT(16 * 210,                                       "upsampling8_weights");
    }
    Element_End0();
    BS_End_LE();
    if (want_icc)
        Have_Animation_Frames = false; //ICC profile is entropy coded, its size and then the position of the frames are unknown

    FILLING_BEGIN();
    Accept();
    const auto StreamKind = Have_Animation ? Stream_Video : Stream_Image;
    Stream_Prepare(StreamKind);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Format), "JPEG XL");
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Width), Width);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Height), Height);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_BitDepth), bits_per_sample);
    std::string ColorSpace = Xyb_Encoded ? "XYB" : JpegXL_ColourSpace(colour_space);
    if (!ColorSpace.empty() && alpha_count)
        ColorSpace += 'A';
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_ColorSpace), ColorSpace);
    if (!want_icc && !have_gamma && colour_space != 2) {
        const auto colour_primaries = colour_space == 1 ? 0 : JpegXL_colour_primaries(primaries, white_point);
        const auto transfer_characteristics = Mpegv_transfer_characteristics((int8u)transfer_function);
        if (colour_primaries || *transfer_characteristics) {
            Fill(StreamKind, 0, "colour_description_present", "Yes");
            if (colour_primaries)
                Fill(StreamKind, 0, "colour_primaries", Mpegv_colour_primaries(colour_primaries));
            if (*transfer_characteristics)
                Fill(StreamKind, 0, "transfer_characteristics", transfer_characteristics);
        }
    }
    if (orientation != 1)
        Fill_Orientation(StreamKind, 0, orientation);
    if (have_preview) {
        Stream_Prepare(Stream_Image);
        Fill(Stream_Image, StreamPos_Last, Image_Type, "Thumbnail");
        Fill(Stream_Image, StreamPos_Last, Image_Format, "JPEG XL");
        Fill(Stream_Image, StreamPos_Last, Image_Width, Preview_Width);
        Fill(Stream_Image, StreamPos_Last, Image_Height, Preview_Height);
    }

    //Frames are parsed only for the count and the duration of animations
    if (!Have_Animation || !Have_Animation_Frames)
        Finish();
    Preview_IsPending = have_preview;
    FILLING_END();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
bool File_JpegXL::Header_Begin()
{
    //Frame data
    if (Skip_Bytes) {
        const size_t Available = Buffer_Size - Buffer_Offset;
        if (Skip_Bytes <= Available) {
            Buffer_Offset += (size_t)Skip_Bytes;
            Skip_Bytes = 0;
        }
        else if (IsSub) {
            Skip_Bytes -= Available;
            Buffer_Offset = Buffer_Size;
            return false;
        }
        else {
            GoTo(File_Offset + Buffer_Offset + Skip_Bytes);
            Skip_Bytes = 0;
            return false;
        }
    }
    if (IsLast) {
        Finish();
        return false;
    }
    if (Buffer_Offset >= Buffer_Size)
        return false;

    //The frame header and the TOC must be in the buffer
    if (Buffer_Size - Buffer_Offset < 0x10000 && MoreData())
        return false; //Must wait for more data
    return true;
}

//---------------------------------------------------------------------------
void File_JpegXL::Header_Parse()
{
    const bool is_preview = Preview_IsPending;
    const auto Default_Width = is_preview ? Preview_Width : Width;
    const auto Default_Height = is_preview ? Preview_Height : Height;
    int64u flags = 0;
    int32u frame_type = 0, upsampling = 1, group_size_shift = 1, num_passes = 1, lf_level = 0, duration = 0, blend_mode = 0, save_as_reference = 0;
    int32u frame_width = Default_Width, frame_height = Default_Height;
    int8u hshift = 0, vshift = 0;
    bool all_default, is_modular = false, do_YCbCr = false, is_last = true, is_partial = false;
    BS_Begin_LE();
    Element_Begin1("frame_header");
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        Get_T4(2, frame_type,                                       "frame_type"); Param_Info1(JpegXL_FrameType(frame_type));
        Get_TB(is_modular,                                          "encoding"); Param_Info1(is_modular ? "Modular" : "VarDCT");
        flags = Get_JxlU64(                                         "flags");
        if (!Xyb_Encoded)
            Get_TB(do_YCbCr,                                        "do_YCbCr");
        if (do_YCbCr && !(flags & 32)) {
            for (int i = 0; i < 3; i++) {
                int8u jpeg_upsampling;
                Get_T1(2, jpeg_upsampling,                          "jpeg_upsampling");
                if (jpeg_upsampling == 1 || jpeg_upsampling == 2)
                    hshift = 1;
                if (jpeg_upsampling == 1 || jpeg_upsampling == 3)
                    vshift = 1;
            }
        }
        if (!(flags & 32)) {
            Get_Jxl(V(1), V(2), V(4), V(8), upsampling,             "upsampling");
            for (size_t i = 0; i < ExtraChannels_DimShift.size(); i++) {
                Info_Jxl(V(1), V(2), V(4), V(8), ec_upsampling,     "ec_upsampling");
            }
        }
        if (is_modular)
            Get_T4(2, group_size_shift,                             "group_size_shift");
        if (!is_modular && Xyb_Encoded) {
            Skip_T1(3,                                              "x_qm_scale");
            Skip_T1(3,                                              "b_qm_scale");
        }
        if (frame_type != 2) {
            Element_Begin1("passes");
            Get_Jxl(V(1), V(2), V(3), B(3, 4), num_passes,          "num_passes");
            if (num_passes != 1) {
                int32u num_ds;
                Get_Jxl(V(0), V(1), V(2), B(1, 3), num_ds,          "num_ds");
                for (int32u i = 0; i + 1 < num_passes && Element_IsOK(); i++)
                    Skip_T1(2,                                      "shift");
                for (int32u i = 0; i < num_ds && Element_IsOK(); i++) {
                    Info_Jxl(V(1), V(2), V(4), V(8), downsample,    "downsample");
                }
                for (int32u i = 0; i < num_ds && Element_IsOK(); i++) {
                    Info_Jxl(V(0), V(1), V(2), B(3), last_pass,     "last_pass");
                }
            }
            Element_End0();
        }
        if (frame_type == 1)
            Get_Jxl(V(1), V(2), V(3), V(4), lf_level,               "lf_level");
        if (frame_type != 1) {
            bool custom_size_or_origin;
            Get_TB(custom_size_or_origin,                           "custom_size_or_origin");
            if (custom_size_or_origin) {
                int32s x0 = 0, y0 = 0;
                if (frame_type == 0 || frame_type == 3) {
                    int32u ux0, uy0;
                    Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), ux0, "x0");
                    Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), uy0, "y0");
                    x0 = (ux0 & 1) ? -(int32s)((ux0 + 1) >> 1) : (int32s)(ux0 >> 1);
                    y0 = (uy0 & 1) ? -(int32s)((uy0 + 1) >> 1) : (int32s)(uy0 >> 1);
                }
                Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), frame_width, "width");
                Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), frame_height, "height");
                is_partial = x0 > 0 || y0 > 0 || (int64s)x0 + frame_width < Default_Width || (int64s)y0 + frame_height < Default_Height;
            }
        }
        if (frame_type == 0 || frame_type == 3) {
            blend_mode = BlendingInfo(is_partial);
            for (size_t i = 0; i < ExtraChannels_DimShift.size() && Element_IsOK(); i++)
                BlendingInfo(is_partial);
            if (Have_Animation) {
                Get_Jxl(V(0), V(1), B(8), B(32), duration,          "duration");
                if (Have_Timecodes)
                    Skip_T4(32,                                     "timecode");
            }
            Get_TB(is_last,                                         "is_last");
        }
        else
            is_last = false;
        if (frame_type != 1 && !is_last)
            Get_T4(2, save_as_reference,                            "save_as_reference");
        if (frame_type != 1) {
            const bool can_be_referenced = !is_last && (!duration || save_as_reference);
            if ((can_be_referenced && !blend_mode && !is_partial && (frame_type == 0 || frame_type == 3)) || frame_type == 2)
                Skip_TB(                                            "save_before_ct");
        }
        int32u name_len;
        Get_Jxl(V(0), B(4), B(5, 16), B(10, 48), name_len,          "name_len");
        Skip_BT(static_cast<size_t>(name_len) * 8,                  "name");
        RestorationFilter(is_modular);
        Extensions();
    }
    Element_End0();

    //TOC
    int64u Data_Size = 0;
    if (Element_IsOK()) {
        Element_Begin1("toc");
        if (lf_level) {
            frame_width = (int32u)(((int64u)frame_width + ((int64u)1 << (3 * lf_level)) - 1) >> (3 * lf_level));
            frame_height = (int32u)(((int64u)frame_height + ((int64u)1 << (3 * lf_level)) - 1) >> (3 * lf_level));
        }
        const int64u Group_Dim = 128 << group_size_shift;
        const int64u xsize = ((int64u)frame_width + upsampling - 1) / upsampling;
        const int64u ysize = ((int64u)frame_height + upsampling - 1) / upsampling;
        const int64u xsize_blocks = ((xsize + (8 << hshift) - 1) / (8 << hshift)) << hshift;
        const int64u ysize_blocks = ((ysize + (8 << vshift) - 1) / (8 << vshift)) << vshift;
        const int64u num_groups = ((xsize + Group_Dim - 1) / Group_Dim) * ((ysize + Group_Dim - 1) / Group_Dim);
        const int64u num_dc_groups = ((xsize_blocks + Group_Dim - 1) / Group_Dim) * ((ysize_blocks + Group_Dim - 1) / Group_Dim);
        const int64u Entries = (num_groups == 1 && num_passes == 1) ? 1 : (2 + num_dc_groups + num_groups * num_passes);
        if (Entries > 65536)
            Trusted_IsNot("Too many TOC entries");
        else {
            bool permuted;
            Get_TB(permuted,                                        "permuted");
            if (permuted)
                Is_Permuted = true; //Entropy coded, the size of the TOC is unknown
            else if (BT->BitOffset_Get())
                Skip_BT(8 - BT->BitOffset_Get(),                    "padding");
            for (int64u i = 0; i < Entries && Element_IsOK() && !Is_Permuted; i++) {
                int32u Entry;
                Get_Jxl_(B(10), B(14, 1024), B(22, 17408), B(30, 4211712), Entry);
                Data_Size += Entry;
            }
            Param_Info2(Entries, " entries");
            Element_Info2(Data_Size, " bytes");
        }
        Element_End0();
    }
    BS_End_LE();

    Header_Fill_Code(0, is_preview ? "Preview frame" : "Frame");
    Header_Fill_Size(Element_Offset);
    if (Is_Permuted) {
        Finish(); //Next frames are not reachable
        return;
    }

    FILLING_BEGIN();
    Skip_Bytes = Data_Size;
    if (is_preview)
        Preview_IsPending = false;
    else {
        if ((frame_type == 0 || frame_type == 3) && (duration || is_last)) {
            Frame_Count_Displayed++;
            Duration_Ticks += duration;
            if (duration) {
                Duration_Min = std::min(Duration_Min, duration);
                Duration_Max = std::max(Duration_Max, duration);
            }
        }
        if (is_last)
            IsLast = true;
    }
    FILLING_ELSE();
    Finish();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_JpegXL::Data_Parse()
{
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
int8u File_JpegXL::Get_Jxl_(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info)
{
    Info = 0;
    U32Dist dist[]{ d0, d1, d2, d3 };
    if (2 > BT->Remain())
    {
        Trusted_IsNot("Size is wrong");
        return 0;
    }
    int8u distribution = BT->Get(2);
    if (dist[distribution].bits > BT->Remain())
    {
        Trusted_IsNot("Size is wrong");
        return 0;
    }
    Info = BT->Get4(dist[distribution].bits);
    Info += dist[distribution].offset;
    return dist[distribution].bits + 2;
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
void File_JpegXL::Get_Jxl(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info, const char* Name)
{
    auto Bits = Get_Jxl_(d0, d1, d2, d3, Info);
    if (Bits && Trace_Activated)
    {
        Param(Name, Info, Bits);
        Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
int64u File_JpegXL::Get_JxlU64(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Element_Begin1(Name);
    int64u Value = 0;
    int8u selector, value8;
    Get_T1(2, selector,                                             "selector");
    switch (selector) {
    case 1: Get_T1(4, value8,                                       "value"); Value = 1 + value8; break;
    case 2: Get_T1(8, value8,                                       "value"); Value = 17 + value8; break;
    case 3: {
        int16u value12;
        Get_T2(12, value12,                                         "value");
        Value = value12;
        for (int shift = 12; shift < 64 && Element_IsOK(); shift += 8) {
            bool more;
            Get_TB(more,                                            "more");
            if (!more)
                break;
            if (shift == 60) {
                Get_T1(4, value8,                                   "value");
                Value |= (int64u)value8 << shift;
                break;
            }
            Get_T1(8, value8,                                       "value");
            Value |= (int64u)value8 << shift;
        }
        break;
    }
    }
    Element_Info1(Value);
    Element_End0();
    return Value;
}

//---------------------------------------------------------------------------
void File_JpegXL::Skip_JxlF16(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    int16u Value;
    Get_T2(16, Value,                                               Name); Param_Info1(JpegXL_F16(Value));
}

//---------------------------------------------------------------------------
void File_JpegXL::SizeHeader(int32u& width, int32u& height)
{
    width = 0;
    height = 0;
    bool div8;
    Get_TB(div8,                                                    "div8");
    if (div8) {
        int8u h_div8;
        Get_T1(5, h_div8,                                           "h_div8");
        height = (h_div8 + 1) * 8;
    }
    else {
        Get_Jxl(B(9, 1), B(13, 1), B(18, 1), B(30, 1), height,      "height");
    }
    int8u ratio;
    Get_T1(3, ratio,                                                "ratio");
    switch (ratio) {
    case 0:
        if (div8) {
            int8u w_div8;
            Get_T1(5, w_div8,                                       "w_div8");
            width = (w_div8 + 1) * 8;
        }
        else {
            Get_Jxl(B(9, 1), B(13, 1), B(18, 1), B(30, 1), width,   "width");
        }
        break;
    case 1: width = height; break;
    case 2: width = (int32u)((int64u)height * 12 / 10); break;
    case 3: width = (int32u)((int64u)height * 4 / 3); break;
    case 4: width = (int32u)((int64u)height * 3 / 2); break;
    case 5: width = (int32u)((int64u)height * 16 / 9); break;
    case 6: width = (int32u)((int64u)height * 5 / 4); break;
    case 7: width = (int32u)((int64u)height * 2); break;
    }
    Element_Info1(Ztring::ToZtring(width) + __T('x') + Ztring::ToZtring(height));
}

//---------------------------------------------------------------------------
void File_JpegXL::PreviewHeader(int32u& width, int32u& height)
{
    width = 0;
    height = 0;
    bool div8;
    Get_TB(div8,                                                    "div8");
    if (div8) {
        int32u h_div8;
        Get_Jxl(V(16), V(32), B(5, 1), B(9, 33), h_div8,            "h_div8");
        height = h_div8 * 8;
    }
    else {
        Get_Jxl(B(6, 1), B(8, 65), B(10, 321), B(12, 1345), height, "height");
    }
    int8u ratio;
    Get_T1(3, ratio,                                                "ratio");
    switch (ratio) {
    case 0:
        if (div8) {
            int32u w_div8;
            Get_Jxl(V(16), V(32), B(5, 1), B(9, 33), w_div8,        "w_div8");
            width = w_div8 * 8;
        }
        else {
            Get_Jxl(B(6, 1), B(8, 65), B(10, 321), B(12, 1345), width, "width");
        }
        break;
    case 1: width = height; break;
    case 2: width = (int32u)((int64u)height * 12 / 10); break;
    case 3: width = (int32u)((int64u)height * 4 / 3); break;
    case 4: width = (int32u)((int64u)height * 3 / 2); break;
    case 5: width = (int32u)((int64u)height * 16 / 9); break;
    case 6: width = (int32u)((int64u)height * 5 / 4); break;
    case 7: width = (int32u)((int64u)height * 2); break;
    }
    Element_Info1(Ztring::ToZtring(width) + __T('x') + Ztring::ToZtring(height));
}

//---------------------------------------------------------------------------
void File_JpegXL::BitDepth(bool& float_sample, int32u& bits_per_sample)
{
    Element_Begin1("bit_depth");
    Get_TB(float_sample,                                            "float_sample");
    if (!float_sample) {
        Get_Jxl(V(8), V(10), V(12), B(6, 1), bits_per_sample,       "bits_per_sample");
    }
    else {
        Get_Jxl(V(32), V(16), V(24), B(6, 1), bits_per_sample,      "bits_per_sample");
        Skip_T1(4,                                                  "exp_bits");
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_JpegXL::CustomXY(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Element_Begin1(Name);
    Info_Jxl(B(19), B(19, 524288), B(20, 1048576), B(21, 2097152), x, "x");
    Param_Info1(((x & 1) ? -(int32s)((x + 1) >> 1) : (int32s)(x >> 1)) / 1000000.0);
    Info_Jxl(B(19), B(19, 524288), B(20, 1048576), B(21, 2097152), y, "y");
    Param_Info1(((y & 1) ? -(int32s)((y + 1) >> 1) : (int32s)(y >> 1)) / 1000000.0);
    Element_End0();
}

//---------------------------------------------------------------------------
void File_JpegXL::Extensions()
{
    const auto extensions = Get_JxlU64(                             "extensions");
    if (!extensions)
        return;
    int64u Size = 0;
    for (int i = 0; i < 64 && Element_IsOK(); i++)
        if ((extensions >> i) & 1)
            Size += Get_JxlU64(                                     "extension_bits");
    if (Size > BT->Remain()) {
        Trusted_IsNot("Size is wrong");
        return;
    }
    Skip_BT((size_t)Size,                                           "extension_data");
}

//---------------------------------------------------------------------------
int32u File_JpegXL::BlendingInfo(bool is_partial)
{
    Element_Begin1("blending_info");
    int32u mode;
    Get_Jxl(V(0), V(1), V(2), B(2, 3), mode,                        "mode"); Param_Info1(JpegXL_BlendMode(mode));
    const bool uses_alpha = !ExtraChannels_DimShift.empty() && (mode == 2 || mode == 3);
    if (uses_alpha) {
        Info_Jxl(V(0), V(1), V(2), B(3, 3), alpha_channel,          "alpha_channel");
    }
    if (uses_alpha || mode == 4)
        Skip_TB(                                                    "clamp");
    if (mode || is_partial) {
        Info_Jxl(V(0), V(1), V(2), V(3), source,                    "source");
    }
    Element_End0();
    return mode;
}

//---------------------------------------------------------------------------
void File_JpegXL::RestorationFilter(bool is_modular)
{
    Element_Begin1("restoration_filter");
    bool all_default;
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        bool gab, epf_sharp_custom = false, epf_weight_custom, epf_sigma_custom;
        int8u epf_iters;
        Get_TB(gab,                                                 "gab");
        if (gab) {
            bool gab_custom;
            Get_TB(gab_custom,                                      "gab_custom");
            if (gab_custom)
                Skip_BT(16 * 6,                                     "gab_weights");
        }
        Get_T1(2, epf_iters,                                        "epf_iters");
        if (epf_iters) {
            if (!is_modular) {
                Get_TB(epf_sharp_custom,                            "epf_sharp_custom");
                if (epf_sharp_custom)
                    Skip_BT(16 * 8,                                 "epf_sharp_lut");
            }
            Get_TB(epf_weight_custom,                               "epf_weight_custom");
            if (epf_weight_custom)
                Skip_BT(16 * 3 + 32,                                "epf_channel_scale");
            Get_TB(epf_sigma_custom,                                "epf_sigma_custom");
            if (epf_sigma_custom) {
                if (!is_modular)
                    Skip_T2(16,                                     "epf_quant_mul");
                Skip_BT(16 * 3,                                     "epf_sigma_scales");
            }
            if (is_modular)
                Skip_T2(16,                                         "epf_sigma_for_modular");
        }
        Extensions();
    }
    Element_End0();
}

//---------------------------------------------------------------------------
bool File_JpegXL::MoreData()
{
    if (IsSub)
        return Codestream_IsPartial;
    return File_Offset + Buffer_Size < File_Size;
}

} //NameSpace

#endif
