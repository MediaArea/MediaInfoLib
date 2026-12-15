/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// EBU QC items of the conformance messages
//
// Item of the EBU QC Catalogue (https://qc.ebu.io) a conformance message is
// reported in. Used by the EBU QC output and the cards of the HTML output
// (Export_EbuQc.cpp) and by the catalog of the messages ("Info_Conformance"
// option, "EBUQC" column), so tools listing the messages report them in the
// same items as the library.
// No include guard, the file is included with different definitions of
// EBUQC_PLACE and EBUQC_MESSAGE.
//
// EBUQC_PLACE(Stream, Format, Item): item of the place of a message, used
// for a message without EBUQC_MESSAGE line or whose argument value is not
// listed. The place is the stream the message is in, Format is the Format
// field of this stream (empty for any format), the first matching line is
// used. Messages of the Other and Menu streams (e.g. time codes) are in the
// item of the General stream.
//
// EBUQC_MESSAGE(Identifier, Item, Argument, Value): item of a message, for
// all its arguments if Argument is empty, else when its argument Argument
// has the value Value. In the catalog of the messages, the "EBUQC" column
// has the item, or "Argument=Value:Item" entries separated by spaces, or
// nothing for the item of the place.
// A message is listed here only when the catalogue has an item for exactly
// what it checks, with the Inputs and Outputs of this item filled by the EBU
// QC output: the identifiers are listed one by one (no prefix rule), a new
// message gets the item of its place until it is added here.
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
// Item of the place
EBUQC_PLACE(General, "DCP CPL",                                             "0405W") // CPL Validation
EBUQC_PLACE(General, "IMF CPL",                                             "0405W") // CPL Validation
EBUQC_PLACE(General, "IMF OPL",                                             "0405W") // CPL Validation, the catalogue has no item for an Output Profile List, it goes with the CPL it applies to
EBUQC_PLACE(General, "DCP PKL",                                             "0404W") // Packing List Validation
EBUQC_PLACE(General, "IMF PKL",                                             "0404W") // Packing List Validation
EBUQC_PLACE(General, "DCP AM",                                              "0402W") // Asset Map Validation
EBUQC_PLACE(General, "IMF AM",                                              "0402W") // Asset Map Validation
EBUQC_PLACE(General, "",                                                    "0020W") // Wrapper Format Structure
EBUQC_PLACE(Video, "",                                                      "0036F") // Video Coding Syntax
EBUQC_PLACE(Audio, "",                                                      "0006F") // Audio Coding Syntax
EBUQC_PLACE(Text, "",                                                       "0072F") // Subtitles File Format
EBUQC_PLACE(Image, "",                                                      "0036F") // Video Coding Syntax

//---------------------------------------------------------------------------
// ADM Profile & Level: profiles signaled in the ADM metadata
EBUQC_MESSAGE(Adm_profile_Duplicate,                                        "0180F", "", "")
EBUQC_MESSAGE(Adm_profile_MissingInAudioFormatExtended,                     "0180F", "", "")
EBUQC_MESSAGE(Adm_profile_MissingInFrameHeader,                             "0180F", "", "")
EBUQC_MESSAGE(Adm_profile_NotPermitted,                                     "0180F", "", "")
EBUQC_MESSAGE(Adm_profile_NotPermittedExpected,                             "0180F", "", "")
EBUQC_MESSAGE(Adm_profileLevel_MoreThan2,                                   "0180F", "", "")
EBUQC_MESSAGE(Adm_profileLevel_NotPermitted,                                "0180F", "", "")
EBUQC_MESSAGE(Adm_profileList_MissingProfile,                               "0180F", "", "")
EBUQC_MESSAGE(Adm_profileName_NotPermitted,                                 "0180F", "", "")
EBUQC_MESSAGE(Adm_AdvSSEmissionProfile_Missing,                             "0180F", "", "")

//---------------------------------------------------------------------------
// ADM Version: version of the ADM metadata
EBUQC_MESSAGE(Adm_Version_NotPermitted,                                     "0198F", "", "")
EBUQC_MESSAGE(Adm_version_NotPermitted,                                     "0198F", "", "")

//---------------------------------------------------------------------------
// ADM element counts: count of the elements of a type in the whole document (not the count of sub-elements or references
// in an element), the type is the "name" argument
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0181F", "name", "audioProgramme")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0182F", "name", "audioContent")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0183F", "name", "audioObject")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0184F", "name", "audioPackFormat")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0185F", "name", "audioChannelFormat")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0186F", "name", "audioTrackUID")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0187F", "name", "audioStreamFormat")
EBUQC_MESSAGE(Adm_ElementCount_LessThanMinimum,                             "0229F", "name", "audioTrackFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0181F", "name", "audioProgramme")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0182F", "name", "audioContent")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0183F", "name", "audioObject")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0184F", "name", "audioPackFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0185F", "name", "audioChannelFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0186F", "name", "audioTrackUID")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0187F", "name", "audioStreamFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximum,                             "0229F", "name", "audioTrackFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0181F", "name", "audioProgramme")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0182F", "name", "audioContent")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0183F", "name", "audioObject")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0184F", "name", "audioPackFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0185F", "name", "audioChannelFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0186F", "name", "audioTrackUID")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0187F", "name", "audioStreamFormat")
EBUQC_MESSAGE(Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions,     "0229F", "name", "audioTrackFormat")
