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
// option, "EBUQC" and "EBUQCRelated" columns), so tools listing the messages
// report them in the same items as the library.
// No include guard, the file is included with different definitions of
// EBUQC_PLACE, EBUQC_MESSAGE, EBUQC_RELATED_FORMAT, EBUQC_RELATED and
// EBUQC_RELATED_ARG.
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
// has the item, or "Argument=Value:Item" entries separated by spaces (the
// value between double quotes if it has a space, a value has no double
// quote), or nothing for the item of the place.
// A message is listed here only when the catalogue has an item for exactly
// what it checks, with the Inputs and Outputs of this item filled by the EBU
// QC output: the identifiers are listed one by one (no prefix rule), a new
// message gets the item of its place until it is added here.
//
// EBUQC_RELATED(Identifier, Item): item having the same subject as a message
// but which is not the item the message is reported in, several lines for
// several items. Most of these items compare a value to a value expected by
// the user, which the message does not do, so they have no result from it:
// the EBU QC output only lists them in the details of the message, the item
// the message is reported in is not changed. In the catalog of the messages,
// the "EBUQCRelated" column has the items separated by spaces.
//
// EBUQC_RELATED_ARG(Identifier, Item, Argument, Value): same as
// EBUQC_RELATED, only when the argument Argument of the message has the
// value Value (not empty), for the messages whose subject is the value of an
// argument (e.g. Mxf_Property_Missing, whose "name" is the MXF property). In
// the catalog of the messages, the "EBUQCRelated" column has an
// "Argument=Value:Item" entry for it, as the "EBUQC" column.
//
// EBUQC_RELATED_FORMAT(Format, Item): same as EBUQC_RELATED for all the
// messages of a format, Format is the start of their identifiers (before the
// first "_"). It is the item of the place of most of these messages, but a
// message about the file may be in an audio or video stream (e.g. MXF
// descriptors). A format whose messages are mostly in another place has no
// such line, its related items are listed by message with EBUQC_RELATED
// (e.g. MPEG-4, whose messages are in the stream of their track).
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

//---------------------------------------------------------------------------
// Related items: item of the format of a message
EBUQC_RELATED_FORMAT("Mxf",                                                 "0020W") // Wrapper Format Structure
EBUQC_RELATED_FORMAT("DcpAm",                                               "0402W") // Asset Map Validation
EBUQC_RELATED_FORMAT("DcpPkl",                                              "0404W") // Packing List Validation
EBUQC_RELATED_FORMAT("DcpCpl",                                              "0405W") // CPL Validation
EBUQC_RELATED_FORMAT("Usac",                                                "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("Aac",                                                 "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("Ac3",                                                 "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("Mpega",                                               "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("DtsUhd",                                              "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("SmpteSt0337",                                         "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("Pcm",                                                 "0006F") // Audio Coding Syntax
EBUQC_RELATED_FORMAT("Ffv1",                                                "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("Avc",                                                 "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("Hevc",                                                "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("Av2",                                                 "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("Dirac",                                               "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("Jpeg",                                                "0036F") // Video Coding Syntax
EBUQC_RELATED_FORMAT("DolbyVision",                                         "0036F") // Video Coding Syntax, metadata of the video stream
EBUQC_RELATED_FORMAT("T35",                                                 "0036F") // Video Coding Syntax, metadata of the video stream
EBUQC_RELATED_FORMAT("Mk",                                                  "0020W") // Wrapper Format Structure
EBUQC_RELATED_FORMAT("Riff",                                                "0020W") // Wrapper Format Structure
EBUQC_RELATED_FORMAT("Gxf",                                                 "0020W") // Wrapper Format Structure
EBUQC_RELATED_FORMAT("Nsv",                                                 "0020W") // Wrapper Format Structure

//---------------------------------------------------------------------------
// Related items: items of the subject of a message, other than the item of its format

// Active Format Description
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0001W", "name", "Active Format Descriptor")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0001W", "name", "Active Format Descriptor")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0001W", "name", "ActiveFormatDescriptor")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0001W", "name", "ActiveFormatDescriptor")

// Audio Bit Depth
EBUQC_RELATED(Mxf_IABBitDepth_Wrong,                                        "0003F")

// Audio Bit Depth
EBUQC_RELATED(DcpCpl_IabQuantizationBits_Wrong,                             "0003W")
EBUQC_RELATED(DcpCpl_MgaQuantizationBits_Wrong,                             "0003W")
EBUQC_RELATED(Mxf_QuantizationBits_Wrong,                                   "0003W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantAudio,            "0003W", "name", "QuantizationBits")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantIab,              "0003W", "name", "QuantizationBits")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0003W", "name", "Quantization Bits")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0003W", "name", "Quantization Bits")

// Audio Channel Count
EBUQC_RELATED(Adm_TrackCount_NotRecommendedMoreThanMaximum,                 "0004F")

// Audio Channel Count
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_Mismatch,             "0004W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0004W", "name", "Channel Count")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0004W", "name", "Channel Count")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0004W", "name", "Channel Count")

// Audio Coding Syntax
EBUQC_RELATED(Mxf_IABCharacteristics_NotConstant,                           "0006F")
EBUQC_RELATED(Mxf_IABAudioDataDLC_Present,                                  "0006F")
EBUQC_RELATED(Mxf_IABBedRemap_Present,                                      "0006F")
EBUQC_RELATED(Mxf_IABSubElements_Present,                                   "0006F")
EBUQC_RELATED(Mxf_IABConditionalElement_NotPermittedUseCase,                "0006F")
EBUQC_RELATED(Mxf_IABMetaID_Duplicate,                                      "0006F")
EBUQC_RELATED(Mxf_IABBedDefinitions_NotConstant,                            "0006F")
EBUQC_RELATED(Mxf_IABBedAudioDescriptions_NotConstant,                      "0006F")
EBUQC_RELATED(Mxf_IABObjectDefinitions_NotConstant,                         "0006F")
EBUQC_RELATED(Mxf_MGAFrameSADMPayloadFormat_Wrong,                          "0006F")
EBUQC_RELATED(Mxf_MGAFrameAudioMetadataSectionIdentifier_Wrong,             "0006F")
EBUQC_RELATED(Mxf_MGAFrameSectionCount_LessThan2,                           "0006F")
EBUQC_RELATED(Mxf_MGAFrameSADMPayloadVersion_Wrong,                         "0006F")
EBUQC_RELATED(Mxf_MGAFrameAudioMetadataSectionCount_NotConstant,            "0006F")
EBUQC_RELATED(Mxf_MGAFrameFillSection_WrongBytes,                           "0006F")
EBUQC_RELATED(Mxf_MGAFrameFillSection_Wrong,                                "0006F")
EBUQC_RELATED(Mxf_MGAFrameFirstSection_Wrong,                               "0006F")
EBUQC_RELATED(Mxf_MGAFrameAudioMetadataSectionIndex_Wrong,                  "0006F")
EBUQC_RELATED(Mxf_MGAFrameAudioMetadataSection_Missing,                     "0006F")
EBUQC_RELATED(Mxf_MGAFrameCount_MoreThan1PerElement,                        "0006F")

// Audio Duration
EBUQC_RELATED(Mxf_AudioContainerDuration_MismatchVideo,                     "0009W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0009W", "name", "Audio Container Duration")

// Audio Duration
EBUQC_RELATED(General_Duration_LessThanExpected,                            "0009X")

// KLV structure validity
EBUQC_RELATED(Mxf_BERLength_NotPermittedUnspecified,                        "0011W")
EBUQC_RELATED(Mxf_BERLength_MoreThan9Bytes,                                 "0011W")
EBUQC_RELATED(Mxf_OPAtomRunIn_Present,                                      "0011W")
EBUQC_RELATED(Mxf_HeaderPartition_WrongPosition,                            "0011W")

// Audio Sample Rate
EBUQC_RELATED(DcpCpl_ResourceEditRate_MismatchAudioSampleRate,              "0013W")
EBUQC_RELATED(DcpCpl_AdmAudioSampleRate_Wrong,                              "0013W")
EBUQC_RELATED(DcpCpl_IabAudioSampleRate_Missing,                            "0013W")
EBUQC_RELATED(DcpCpl_MgaAudioSampleRate_Wrong,                              "0013W")
EBUQC_RELATED(Mxf_AudioSamplingRate_Wrong,                                  "0013W")
EBUQC_RELATED(Mxf_AudioSamplingRate_MismatchIAB,                            "0013W")
EBUQC_RELATED(Mxf_SampleRate_MismatchAudioSamplingRate,                     "0013W")
EBUQC_RELATED(Mxf_EssenceTrackEditRate_MismatchEither,                      "0013W")
EBUQC_RELATED(Mxf_MGAAudioEssence_MismatchEditUnit,                         "0013W")
EBUQC_RELATED(Aac_AudioSampleEntrySamplerate_MismatchSamplingFrequency,     "0013W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantAdm,              "0013W", "name", "AudioSampleRate")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantAudio,            "0013W", "name", "AudioSampleRate")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantIab,              "0013W", "name", "AudioSampleRate")
EBUQC_RELATED_ARG(Mxf_EssenceTrackEditRate_Mismatch,                        "0013W", "essence_rate_name", "Audio Sampling Rate")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0013W", "name", "Audio Sampling Rate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0013W", "name", "Audio Sampling Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0013W", "name", "Audio Sampling Rate")

// Audio Sample Rate
EBUQC_RELATED(Aac_AudioSampleEntrySamplerate_MismatchSamplingFrequency,     "0013X")
EBUQC_RELATED(Mxf_AudioSamplingRate_MismatchIAB,                            "0013X")

// Identification Set
EBUQC_RELATED(Mxf_GenerationUID_Mismatch,                                   "0017W")
EBUQC_RELATED(Mxf_Identification_Missing,                                   "0017W")
EBUQC_RELATED(Mxf_IdentificationItem_Missing,                               "0017W")
EBUQC_RELATED(Mxf_ToolkitVersion_WrongSize,                                 "0017W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "CompanyName")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "CompanyName")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "Identifications")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "Identifications")
EBUQC_RELATED_ARG(Mxf_StrongReference_MissingSet,                           "0017W", "name", "Identifications of the Preface")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "ModificationDate")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "ModificationDate")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "ProductName")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "ProductName")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "ProductUID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "ProductUID")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "ThisGenerationUID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "ThisGenerationUID")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0017W", "name", "VersionString")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0017W", "name", "VersionString")

// Essence Mapping
EBUQC_RELATED(DcpCpl_IabEssenceDescriptor_Wrong,                            "0019W")
EBUQC_RELATED(DcpCpl_IabContainerFormat_Wrong,                              "0019W")
EBUQC_RELATED(DcpCpl_IsxdEssenceDescriptor_Wrong,                           "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotWaveClipWrapped,                 "0019W")
EBUQC_RELATED(Mxf_PCMFileDescriptor_Wrong,                                  "0019W")
EBUQC_RELATED(Mxf_VBIFileDescriptor_Wrong,                                  "0019W")
EBUQC_RELATED(Mxf_ANCFileDescriptor_Wrong,                                  "0019W")
EBUQC_RELATED(Mxf_PictureEssenceWrapping_Wrong,                             "0019W")
EBUQC_RELATED(Mxf_AudioEssenceWrapping_Wrong,                               "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotTimedText,                       "0019W")
EBUQC_RELATED(Mxf_AncillaryDataTrackFileDescriptor_Wrong,                   "0019W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotCDCIOrRGBA,                        "0019W")
EBUQC_RELATED(Mxf_Essence_WrongNotACES,                                     "0019W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotRGBA,                              "0019W")
EBUQC_RELATED(Mxf_ACESEssenceWrapping_Wrong,                                "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotJPEG2000,                        "0019W")
EBUQC_RELATED(Mxf_Essence_WrongNotJPEG2000,                                 "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotACES,                            "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotIABClipWrapped,                  "0019W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotIAB,                               "0019W")
EBUQC_RELATED(Mxf_Essence_WrongNotIAB,                                      "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotISXD,                            "0019W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotISXD,                              "0019W")
EBUQC_RELATED(Mxf_Essence_WrongNotISXD,                                     "0019W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotMGA,                             "0019W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotMGA,                               "0019W")
EBUQC_RELATED(Mxf_MGAEssenceWrapping_Wrong,                                 "0019W")
EBUQC_RELATED(Mxf_Essence_WrongNotMGA,                                      "0019W")

// Wrapper Format Structure
EBUQC_RELATED(Mpeg4_track_ID_Duplicate,                                     "0020W")
EBUQC_RELATED(Mpeg4_bits_per_channel_MismatchBitDepth,                      "0020W")
EBUQC_RELATED(Mpeg4_PresentationTime_Duplicate,                             "0020W")

// Generic Container
EBUQC_RELATED(DcpCpl_IabContainerFormat_Wrong,                              "0022W")
EBUQC_RELATED(Mxf_OPQualifiersExternalEssence_Mismatch,                     "0022W")
EBUQC_RELATED(Mxf_OPAtomEssenceContainer_MoreThan1Partition,                "0022W")
EBUQC_RELATED(Mxf_PartitionPackBodySID_WrongInFooter,                       "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotWaveClipWrapped,                 "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotGenericContainer,                "0022W")
EBUQC_RELATED(Mxf_PictureEssenceWrapping_Wrong,                             "0022W")
EBUQC_RELATED(Mxf_AudioEssenceWrapping_Wrong,                               "0022W")
EBUQC_RELATED(Mxf_EssenceContainerElementKindCount_Wrong,                   "0022W")
EBUQC_RELATED(Mxf_ClipWrappedEssencePartitionCount_Wrong,                   "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotTimedText,                       "0022W")
EBUQC_RELATED(Mxf_EssenceIndexTable_MissingInHeaderPartition,               "0022W")
EBUQC_RELATED(Mxf_HeaderPartitionContent_WrongNotIndexTableOnly,            "0022W")
EBUQC_RELATED(Mxf_EssenceLocation_WrongNotOneBodyPartition,                 "0022W")
EBUQC_RELATED(Mxf_EssenceIndexTable_PresentInHeaderPartition,               "0022W")
EBUQC_RELATED(Mxf_FirstBodyPartitionContent_WrongNotEssenceOnly,            "0022W")
EBUQC_RELATED(Mxf_SystemMetadataPack_MissingOrNotFirst,                     "0022W")
EBUQC_RELATED(Mxf_EssenceElementOrder_MismatchSourcePackageTracks,          "0022W")
EBUQC_RELATED(Mxf_EssenceElementOrder_NotConstant,                          "0022W")
EBUQC_RELATED(Mxf_ACESEssenceWrapping_Wrong,                                "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotJPEG2000,                        "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotACES,                            "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotIABClipWrapped,                  "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotISXD,                            "0022W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotMGA,                             "0022W")
EBUQC_RELATED(Mxf_MGAEssenceWrapping_Wrong,                                 "0022W")

// Modification Date
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0024W", "name", "LastModifiedDate")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0024W", "name", "LastModifiedDate")

// Operational Pattern
EBUQC_RELATED(Mxf_OPItemComplexity_LessThanNeeded,                          "0025W")
EBUQC_RELATED(Mxf_OPItemComplexity_MoreThanNeeded,                          "0025W")
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededFilePackages,           "0025W")
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededMaterialPackages,       "0025W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededMaterialPackages,       "0025W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededFilePackages,           "0025W")
EBUQC_RELATED(Mxf_OPQualifiersMarkerBit_Wrong,                              "0025W")
EBUQC_RELATED(Mxf_OPQualifiersExternalEssence_Mismatch,                     "0025W")
EBUQC_RELATED(Mxf_OPQualifiersMultiTrack_Mismatch,                          "0025W")
EBUQC_RELATED(Mxf_OPQualifiersUniTrack_Mismatch,                            "0025W")
EBUQC_RELATED(Mxf_OP1aEssenceContainer_Duplicate,                           "0025W")
EBUQC_RELATED(Mxf_OPTrackDuration_Mismatch,                                 "0025W")
EBUQC_RELATED(Mxf_FileDescriptorEssenceContainer_MissingInPreface,          "0025W")
EBUQC_RELATED(Mxf_OPAtomTopLevelFilePackageCount_Wrong,                     "0025W")
EBUQC_RELATED(Mxf_OPAtomEssenceTrackCount_MoreThan1,                        "0025W")
EBUQC_RELATED(Mxf_OPAtomEssenceContainerCount_Wrong,                        "0025W")
EBUQC_RELATED(Mxf_OPAtomMaterialPackage_Duplicate,                          "0025W")
EBUQC_RELATED(Mxf_OPAtomPrimaryPackage_Missing,                             "0025W")
EBUQC_RELATED(Mxf_OPAtomPrimaryPackage_Mismatch,                            "0025W")
EBUQC_RELATED(Mxf_OPAtomRunIn_Present,                                      "0025W")
EBUQC_RELATED(Mxf_OPAtomHeaderPartitionStatus_Wrong,                        "0025W")
EBUQC_RELATED(Mxf_OPAtomIndexTable_WrongLocation,                           "0025W")
EBUQC_RELATED(Mxf_OPAtomHeaderMetadata_WrongLocation,                       "0025W")
EBUQC_RELATED(Mxf_OPAtomPartition_MoreThan1DataStream,                      "0025W")
EBUQC_RELATED(Mxf_OPAtomEssenceContainer_MoreThan1Partition,                "0025W")
EBUQC_RELATED(Mxf_OPAtomPrefaceEssenceContainers_WrongCount,                "0025W")
EBUQC_RELATED(Mxf_OPAtomDescriptor_NotPermittedMultipleDescriptor,          "0025W")
EBUQC_RELATED(Mxf_OPAtomSeveralSourceClips_Mismatch,                        "0025W")
EBUQC_RELATED(Mxf_OPAtomOneSourceClip_Mismatch,                             "0025W")
EBUQC_RELATED(Mxf_OPAtomSeveralEssenceTracks_Mismatch,                      "0025W")
EBUQC_RELATED(Mxf_OPAtomOneEssenceTrack_Mismatch,                           "0025W")
EBUQC_RELATED(Mxf_OperationalPattern_Wrong,                                 "0025W")
EBUQC_RELATED(Mxf_OperationalPatternQualifiers_Wrong,                       "0025W")
EBUQC_RELATED(Mxf_PartitionPackOperationalPattern_Mismatch,                 "0025W")
EBUQC_RELATED(Mxf_PartitionOperationalPattern_Wrong,                        "0025W")
EBUQC_RELATED(Mxf_PrefaceOperationalPattern_Wrong,                          "0025W")
EBUQC_RELATED(Mxf_PrefaceOperationalPattern_Missing,                        "0025W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0025W", "name", "OperationalPattern")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0025W", "name", "OperationalPattern")

// Timecode
EBUQC_RELATED(Mxf_HeaderTimecode_MismatchFooter,                            "0026W")
EBUQC_RELATED(Mxf_TimecodeComponentCount_Wrong,                             "0026W")
EBUQC_RELATED(Mxf_SystemItemTimecode_Missing,                               "0026W")
EBUQC_RELATED(Mxf_SourcePackageStartTimecode_MismatchSystemItem,            "0026W")
EBUQC_RELATED(Mxf_SystemItemTimecode_MissingInSomeItems,                    "0026W")
EBUQC_RELATED(Mxf_SystemItemTimecode_WrongNotContinuous,                    "0026W")
EBUQC_RELATED(Gxf_TimeAddress_Wrong,                                        "0026W")
EBUQC_RELATED(Gxf_TimeAddressFrames_MoreThanFrameRate,                      "0026W")
EBUQC_RELATED(Gxf_DropFrameFlag_NotExpected,                                "0026W")
EBUQC_RELATED(Gxf_BlockAdditional_WrongSize,                                "0026W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0026W", "name", "DropFrame")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0026W", "name", "DropFrame")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0026W", "name", "RoundedTimecodeBase")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0026W", "name", "RoundedTimecodeBase")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0026W", "name", "StartTimecode")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0026W", "name", "StartTimecode")

// Material Package Tracks
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededMaterialPackages,       "0029W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededMaterialPackages,       "0029W")
EBUQC_RELATED(Mxf_OPAtomMaterialPackage_Duplicate,                          "0029W")
EBUQC_RELATED(Mxf_OPAtomSeveralEssenceTracks_Mismatch,                      "0029W")
EBUQC_RELATED(Mxf_OPAtomOneEssenceTrack_Mismatch,                           "0029W")
EBUQC_RELATED(Mxf_MaterialPackageCount_Wrong,                               "0029W")
EBUQC_RELATED(Mxf_MaterialPackageCount_MoreThan1,                           "0029W")
EBUQC_RELATED(Mxf_MaterialPackageTracks_MismatchSourcePackage,              "0029W")
EBUQC_RELATED(Mxf_MaterialPackageTrackOrder_MismatchSourcePackage,          "0029W")
EBUQC_RELATED_ARG(Mxf_PackageEssenceTrackCount_Wrong,                       "0029W", "package_name", "Material Package")

// Source Package Tracks
EBUQC_RELATED(Mxf_SourcePackageID_Mismatch,                                 "0030W")
EBUQC_RELATED(Mxf_SourceClipSourceTrackID_Mismatch,                         "0030W")
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededFilePackages,           "0030W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededFilePackages,           "0030W")
EBUQC_RELATED(Mxf_OPQualifiersMultiTrack_Mismatch,                          "0030W")
EBUQC_RELATED(Mxf_OPQualifiersUniTrack_Mismatch,                            "0030W")
EBUQC_RELATED(Mxf_OPAtomTopLevelFilePackageCount_Wrong,                     "0030W")
EBUQC_RELATED(Mxf_OPAtomEssenceTrackCount_MoreThan1,                        "0030W")
EBUQC_RELATED(Mxf_Essence_WrongNotSingleSoundTrack,                         "0030W")
EBUQC_RELATED(Mxf_TopLevelFilePackageCount_Wrong,                           "0030W")
EBUQC_RELATED(Mxf_FileSourcePackageCount_MoreThan1,                         "0030W")
EBUQC_RELATED(Mxf_MaterialOrFileSourcePackage_Missing,                      "0030W")
EBUQC_RELATED(Mxf_SourcePackageTracks_Wrong,                                "0030W")
EBUQC_RELATED(Mxf_SourcePackageTracks_WrongWithOptionalANC,                 "0030W")
EBUQC_RELATED(Mxf_MaterialPackageTracks_MismatchSourcePackage,              "0030W")
EBUQC_RELATED(Mxf_MaterialPackageTrackOrder_MismatchSourcePackage,          "0030W")
EBUQC_RELATED(Mxf_EssenceElementOrder_MismatchSourcePackageTracks,          "0030W")
EBUQC_RELATED(Mxf_EssenceTrack_WrongNotSound,                               "0030W")
EBUQC_RELATED(Mxf_EssenceTrack_WrongNotData,                                "0030W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0030W", "name", "SourcePackageID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0030W", "name", "SourcePackageID")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0030W", "name", "SourceTrackID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0030W", "name", "SourceTrackID")
EBUQC_RELATED_ARG(Mxf_PackageEssenceTrackCount_Wrong,                       "0030W", "package_name", "Top-Level File Package")

// Video Bit Depth
EBUQC_RELATED(Mxf_Jp2kComponentBitDepth_Wrong,                              "0032F")
EBUQC_RELATED(Mxf_Jp2kComponentBitDepth_NotConstant,                        "0032F")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0032F", "name", "BitDepth")

// Video Bit Depth
EBUQC_RELATED(Mpeg4_bits_per_channel_MismatchBitDepth,                      "0032W")
EBUQC_RELATED(Mxf_ComponentDepth_MismatchJPEG2000,                          "0032W")
EBUQC_RELATED(Mxf_BitDepth_NotSupportedBroadcastContribution,               "0032W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0032W", "name", "ComponentDepth")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0032W", "characteristics", "bit depth")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0032W", "name", "Component Depth")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0032W", "name", "Component Depth")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0032W", "name", "Component Depth")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0032W", "name", "ComponentDepth")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0032W", "name", "ComponentDepth")

// Video Bit Depth
EBUQC_RELATED(Mpeg4_bits_per_channel_MismatchBitDepth,                      "0032X")

// Video Chroma Sub-Sampling
EBUQC_RELATED(Mxf_Jp2kComponentSubsampling_Wrong,                           "0034F")
EBUQC_RELATED(Mxf_ACESChannelSampling_Wrong,                                "0034F")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0034F", "name", "chroma_loc_info_present_flag")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0034F", "name", "ChromaSubsampling")

// Video Chroma Sub-Sampling
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0034W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0034W", "name", "VerticalSubsampling")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0034W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0034W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0034W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0034W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0034W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0034W", "characteristics", "sampling")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0034W", "name", "Vertical Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0034W", "name", "Vertical Subsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0034W", "name", "VerticalSubsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0034W", "name", "VerticalSubsampling")

// Video Codec Profile & Level
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0035F", "name", "Format_Profile")

// Video Codec Profile & Level
EBUQC_RELATED(Mxf_PictureEssenceCoding_MismatchRsiz,                        "0035W")
EBUQC_RELATED(Mxf_IMFProfileMainlevel_NotPermitted,                         "0035W")
EBUQC_RELATED(Mxf_IMFProfileSublevel_WrongNot0,                             "0035W")
EBUQC_RELATED(Mxf_IMFProfileSublevel_Wrong0,                                "0035W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0035W", "name", "Rsiz")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0035W", "name", "AVC Level")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0035W", "name", "AVC Level")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0035W", "name", "AVC Profile")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0035W", "name", "AVC Profile")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0035W", "name", "AVC Profile Constraint")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0035W", "name", "AVC Profile Constraint")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0035W", "name", "MPEG Profile And Level")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0035W", "name", "MPEG Profile And Level")
EBUQC_RELATED_ARG(Mxf_JPEG2000PictureSubDescriptorItem_MismatchCodestream,  "0035W", "name", "Rsiz")
EBUQC_RELATED_ARG(Mxf_JPEG2000PictureSubDescriptorItem_Missing,             "0035W", "name", "Rsiz")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0035W", "name", "Rsiz")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0035W", "name", "Rsiz")

// Video Codec Profile & Level
EBUQC_RELATED_ARG(Mxf_JPEG2000PictureSubDescriptorItem_MismatchCodestream,  "0035X", "name", "Rsiz")

// Video Coding Syntax
EBUQC_RELATED(Mxf_VideoBitstreamField_Wrong,                                "0036F")
EBUQC_RELATED(Mxf_VideoBitstreamColourDescription_Wrong,                    "0036F")
EBUQC_RELATED(Mxf_VideoStream_WrongFirstPicture,                            "0036F")
EBUQC_RELATED(Mxf_VideoSPSPPS_MissingInPicture,                             "0036F")
EBUQC_RELATED(Mxf_VideoFrameSize_NotConstant,                               "0036F")
EBUQC_RELATED(Mxf_VideoFrameSize_Wrong,                                     "0036F")
EBUQC_RELATED(Mxf_VideoAccessUnitDelimiter_Missing,                         "0036F")
EBUQC_RELATED(Mxf_VideoSlices_WrongPosition,                                "0036F")
EBUQC_RELATED(Mxf_VideoSPSPPS_NotConstant,                                  "0036F")
EBUQC_RELATED(Mxf_VideoSliceCount_Wrong,                                    "0036F")
EBUQC_RELATED(Mxf_VideoPictureType_WrongNotIDR,                             "0036F")
EBUQC_RELATED(Mxf_VideoSPSPPS_MissingInIPicture,                            "0036F")
EBUQC_RELATED(Mxf_VideoBufferingPeriodSEI_Missing,                          "0036F")
EBUQC_RELATED(Mxf_VideoRecoveryPointSEI_Missing,                            "0036F")
EBUQC_RELATED(Mxf_VideoPicTimingSEI_Missing,                                "0036F")
EBUQC_RELATED(Mxf_VideoUserDataUnregisteredSEIKLV_Present,                  "0036F")
EBUQC_RELATED(Mxf_Jp2kOrigin_Wrong,                                         "0036F")
EBUQC_RELATED(Mxf_Jp2kTileCount_Wrong,                                      "0036F")
EBUQC_RELATED(Mxf_Jp2kTileLayout_Wrong,                                     "0036F")
EBUQC_RELATED(Mxf_Jp2kTileSize_NotPermitted,                                "0036F")
EBUQC_RELATED(Mxf_Jp2kComponentCount_MoreThan,                              "0036F")
EBUQC_RELATED(Mxf_Jp2kComponentBitDepth_Wrong,                              "0036F")
EBUQC_RELATED(Mxf_Jp2kComponentBitDepth_NotConstant,                        "0036F")
EBUQC_RELATED(Mxf_Jp2kComponentSubsampling_Wrong,                           "0036F")
EBUQC_RELATED(Mxf_Jp2kRsiz_NotPermittedCapabilities,                        "0036F")
EBUQC_RELATED(Mxf_Jp2kCAP_Missing,                                          "0036F")
EBUQC_RELATED(Mxf_Jp2kPcap_Wrong,                                           "0036F")
EBUQC_RELATED(Mxf_Jp2kCcap15_WrongNotHTONLY,                                "0036F")
EBUQC_RELATED(Mxf_Jp2kCcap15_WrongNotSINGLEHT,                              "0036F")
EBUQC_RELATED(Mxf_Jp2kCcap15_WrongNotRGNFREE,                               "0036F")
EBUQC_RELATED(Mxf_Jp2kCcap15_WrongNotHOMOGENEOUS,                           "0036F")
EBUQC_RELATED(Mxf_Jp2kCcap15ReservedBits_Wrong,                             "0036F")
EBUQC_RELATED(Mxf_Jp2kCOD_Missing,                                          "0036F")
EBUQC_RELATED(Mxf_Jp2kProgressionOrder_NotPermitted,                        "0036F")
EBUQC_RELATED(Mxf_Jp2kProgressionOrder_WrongNotCPRL,                        "0036F")
EBUQC_RELATED(Mxf_Jp2kProgressionOrder_NotRecommendedNotRPCL,               "0036F")
EBUQC_RELATED(Mxf_Jp2kLayers_Wrong,                                         "0036F")
EBUQC_RELATED(Mxf_Jp2kDecompositionLevels_NotPermitted,                     "0036F")
EBUQC_RELATED(Mxf_Jp2kDecompositionLevels_Wrong,                            "0036F")
EBUQC_RELATED(Mxf_Jp2kCodeBlockSize_NotPermitted,                           "0036F")
EBUQC_RELATED(Mxf_Jp2kCodeBlockStyle_NotPermitted,                          "0036F")
EBUQC_RELATED(Mxf_Jp2kTransformation_WrongNotReversible,                    "0036F")
EBUQC_RELATED(Mxf_Jp2kTransformation_WrongNotIrreversible,                  "0036F")
EBUQC_RELATED(Mxf_Jp2kCODSize_Mismatch,                                     "0036F")
EBUQC_RELATED(Mxf_Jp2kPrecinctSizes_Wrong,                                  "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCSize_LessThanMinimum,                              "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCDecompositionLevels_Mismatch,                      "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCCodeBlockSize_Mismatch,                            "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCCodeBlockStyle_NotPermitted,                       "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCTransformation_WrongNotReversible,                 "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCTransformation_WrongNotIrreversible,               "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCSize_Mismatch,                                     "0036F")
EBUQC_RELATED(Mxf_Jp2kCOCPrecinctSizes_Wrong,                               "0036F")
EBUQC_RELATED(Mxf_Jp2kMAGBP_MoreThanREV,                                    "0036F")
EBUQC_RELATED(Mxf_Jp2kMAGBP_MoreThanIRV,                                    "0036F")
EBUQC_RELATED(Mxf_Jp2kMAGBP_MoreThanRecommendedIRV,                         "0036F")
EBUQC_RELATED(Mxf_Jp2kQuantization_Empty,                                   "0036F")
EBUQC_RELATED(Mxf_Jp2kQuantizationStyle_NotPermitted,                       "0036F")
EBUQC_RELATED(Mxf_Jp2kQuantizationStyle_MismatchReversible,                 "0036F")
EBUQC_RELATED(Mxf_Jp2kQuantizationStyle_MismatchIrreversible,               "0036F")
EBUQC_RELATED(Mxf_Jp2kQuantizationSize_Mismatch,                            "0036F")
EBUQC_RELATED(Mxf_Jp2kQCCSize_LessThanMinimum,                              "0036F")
EBUQC_RELATED(Mxf_Jp2kQCCComponent_Wrong,                                   "0036F")
EBUQC_RELATED(Mxf_Jp2kQCC_Duplicate,                                        "0036F")
EBUQC_RELATED(Mxf_Jp2kMarkerSegment_Present,                                "0036F")
EBUQC_RELATED(Mxf_Jp2kTLM_Missing,                                          "0036F")
EBUQC_RELATED(Mxf_Jp2kMarkerSegment_PresentInTilePartHeader,                "0036F")
EBUQC_RELATED(Mxf_Jp2kTilePartCount_MismatchTileComponents,                 "0036F")
EBUQC_RELATED(Mxf_Jp2kTilePartCount_MismatchResolutions,                    "0036F")
EBUQC_RELATED(Mxf_Jp2kTilePartCount_MismatchComponents,                     "0036F")
EBUQC_RELATED(Mxf_Jp2kCodestream_Missing,                                   "0036F")
EBUQC_RELATED(Mxf_Jp2kCodestreamCount_MoreThan1PerElement,                  "0036F")
EBUQC_RELATED(Mxf_Jp2kMarkerSegment_NotConstant,                            "0036F")
EBUQC_RELATED(Mxf_Jp2kTLM_MissingInSomeCodestreams,                         "0036F")
EBUQC_RELATED(Mxf_Jp2kMarkerSegment_PresentInSomeCodestreams,               "0036F")
EBUQC_RELATED(Mxf_ACESMagicNumber_Wrong,                                    "0036F")
EBUQC_RELATED(Mxf_ACESAttributeName_MoreThanMaximum,                        "0036F")
EBUQC_RELATED(Mxf_ACESAttributeTypeName_MoreThanMaximum,                    "0036F")
EBUQC_RELATED(Mxf_ACESVersion_Wrong,                                        "0036F")
EBUQC_RELATED(Mxf_ACESAttribute_Duplicate,                                  "0036F")
EBUQC_RELATED(Mxf_ACESHeaderSize_MoreThanMaximum,                           "0036F")
EBUQC_RELATED(Mxf_ACESAttribute_Missing,                                    "0036F")
EBUQC_RELATED(Mxf_ACESAttributeType_Wrong,                                  "0036F")
EBUQC_RELATED(Mxf_ACESAttributeSize_Wrong,                                  "0036F")
EBUQC_RELATED(Mxf_ACESAttributeValue_Wrong,                                 "0036F")
EBUQC_RELATED(Mxf_ACESAttributeValue_WrongNotPositive,                      "0036F")
EBUQC_RELATED(Mxf_ACESChromaticities_Wrong,                                 "0036F")
EBUQC_RELATED(Mxf_ACESChannels_Malformed,                                   "0036F")
EBUQC_RELATED(Mxf_ACESChannelPixelType_Wrong,                               "0036F")
EBUQC_RELATED(Mxf_ACESChannelPLinear_Wrong,                                 "0036F")
EBUQC_RELATED(Mxf_ACESChannelSampling_Wrong,                                "0036F")
EBUQC_RELATED(Mxf_ACESChannels_Wrong,                                       "0036F")
EBUQC_RELATED(Mxf_ACESMultiView_PresentWithMonoscopic,                      "0036F")
EBUQC_RELATED(Mxf_ACESMultiView_MissingWithStereoscopic,                    "0036F")

// Video Duration
EBUQC_RELATED(Mxf_AudioContainerDuration_MismatchVideo,                     "0040W")
EBUQC_RELATED(Mxf_IndexDuration_WrongVersusContainerDuration,               "0040W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0040W", "name", "Video Container Duration")

// Video Field Order
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0041F", "name", "ScanOrder")

// Video Field Order
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0041W", "name", "Field Dominance")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0041W", "name", "Field Dominance")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0041W", "name", "Field Dominance")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0041W", "name", "FieldDominance")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0041W", "name", "FieldDominance")

// Video Frame Rate
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0042F", "name", "FrameRate")

// Video Frame Rate
EBUQC_RELATED(DcpCpl_ResourceEditRate_MismatchSampleRate,                   "0042W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0042W", "name", "SampleRate")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0042W", "characteristics", "frame rate")
EBUQC_RELATED_ARG(Mxf_EssenceTrackEditRate_Mismatch,                        "0042W", "essence_rate_name", "frame rate from the Sample Rate of the File Descriptor")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0042W", "name", "SampleRate")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0042W", "name", "SampleRate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0042W", "name", "Video Sample Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0042W", "name", "Video Sample Rate")

// Display Frame Size
EBUQC_RELATED(Mxf_ActiveArea_WrongNotInDisplay,                             "0043W")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0043W", "name", "Display Height")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeaderDefault,             "0043W", "name", "Display Height")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0043W", "name", "Display Height")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0043W", "name", "Display Height")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0043W", "name", "Display Height")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0043W", "name", "Display Width")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeaderDefault,             "0043W", "name", "Display Width")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0043W", "name", "Display Width")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0043W", "name", "Display Width")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0043W", "name", "Display Width")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0043W", "name", "DisplayHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0043W", "name", "DisplayHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0043W", "name", "DisplayWidth")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0043W", "name", "DisplayWidth")

// Closed GOP Status
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0045W", "name", "MPEG Closed GOP Indicator")

// GOP Length - Structure
EBUQC_RELATED(Mxf_VideoPictureType_WrongNotI,                               "0046F")
EBUQC_RELATED(Mxf_VideoGOPSize_Wrong,                                       "0046F")
EBUQC_RELATED(Mxf_VideoConsecutiveBPictureCount_Wrong,                      "0046F")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0046F", "name", "Format_Settings_GOP")

// GOP Length - Structure
EBUQC_RELATED(Mxf_IndexTableGOPSize_Wrong,                                  "0046W")
EBUQC_RELATED(Mxf_IndexTableConsecutiveBPictureCount_Wrong,                 "0046W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0046W", "name", "AVC Maximum B Picture Count")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0046W", "name", "AVC Maximum B Picture Count")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0046W", "name", "AVC Maximum GOP Size")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0046W", "name", "AVC Maximum GOP Size")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0046W", "name", "MPEG Maximum B Picture Count")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0046W", "name", "MPEG Maximum B Picture Count")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0046W", "name", "MPEG Maximum GOP Size")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0046W", "name", "MPEG Maximum GOP Size")

// Scanning Type
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0048F", "name", "ScanType")

// Scanning Type
EBUQC_RELATED(Mxf_FrameLayout_Wrong,                                        "0048W")
EBUQC_RELATED(Mxf_FrameLayout_MismatchWrapping,                             "0048W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0048W", "name", "FrameLayout")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0048W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0048W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0048W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0048W", "name", "Frame Layout")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0048W", "name", "Frame Layout")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0048W", "characteristics", "frame structure")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0048W", "name", "FrameLayout")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0048W", "name", "FrameLayout")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0048W", "name", "MPEG Coded Content Scanning Kind")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0048W", "name", "MPEG Coded Content Scanning Kind")

// Origin Values
EBUQC_RELATED(Mxf_TrackOrigin_NotConstantEssenceTracks,                     "0054W")
EBUQC_RELATED(Mxf_TopLevelFilePackageTrackOrigin_Wrong,                     "0054W")
EBUQC_RELATED(Mxf_TrackOrigin_Wrong,                                        "0054W")
EBUQC_RELATED(Mxf_TrackOrigin_NotConstant,                                  "0054W")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0054W", "name", "Material Package Track Origin")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0054W", "name", "Origin")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0054W", "name", "Origin")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0054W", "name", "Track Origin")

// Pixel Aspect Ratio
EBUQC_RELATED_ARG(Mxf_ACESAttributeSize_Wrong,                              "0055F", "attribute", "pixelAspectRatio")
EBUQC_RELATED_ARG(Mxf_ACESAttributeType_Wrong,                              "0055F", "attribute", "pixelAspectRatio")
EBUQC_RELATED_ARG(Mxf_ACESAttributeValue_WrongNotPositive,                  "0055F", "attribute", "pixelAspectRatio")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Duplicate,                              "0055F", "attribute", "pixelAspectRatio")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Missing,                                "0055F", "attribute", "pixelAspectRatio")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0055F", "name", "PixelAspectRatio")

// Pixel Aspect Ratio
EBUQC_RELATED(Nsv_Aspect_Wrong,                                             "0055W")

// UMID Validity
EBUQC_RELATED(Mxf_TopLevelFilePackageUID_Wrong,                             "0058W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0058W", "name", "PackageUID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0058W", "name", "PackageUID")

// Partition Status
EBUQC_RELATED(Mxf_PartitionKind_Wrong,                                      "0063W")
EBUQC_RELATED(Mxf_FooterPartitionStatus_NotPermittedOpen,                   "0063W")
EBUQC_RELATED(Mxf_OPAtomHeaderPartitionStatus_Wrong,                        "0063W")
EBUQC_RELATED(Mxf_HeaderFooterPartitionStatus_Wrong,                        "0063W")
EBUQC_RELATED(Mxf_FooterPartitionStatus_WrongWithHeaderMetadata,            "0063W")
EBUQC_RELATED(Mxf_HeaderPartitionStatus_Wrong,                              "0063W")
EBUQC_RELATED(Mxf_BodyPartitionStatus_Wrong,                                "0063W")
EBUQC_RELATED(Mxf_FooterPartitionStatus_Wrong,                              "0063W")

// Index Table Location
EBUQC_RELATED(Mxf_OPAtomIndexTable_WrongLocation,                           "0064W")
EBUQC_RELATED(Mxf_OPAtomPartition_MoreThan1DataStream,                      "0064W")
EBUQC_RELATED(Mxf_PartitionPackIndexSID_WrongWithoutIndex,                  "0064W")
EBUQC_RELATED(Mxf_PartitionPackIndexSID_WrongWithIndex,                     "0064W")
EBUQC_RELATED(Mxf_IndexTableSegmentIndexSID_Mismatch,                       "0064W")
EBUQC_RELATED(Mxf_RIFFChunkGenericStream_NotPermittedIndexed,               "0064W")
EBUQC_RELATED(Mxf_IndexTable_Missing,                                       "0064W")
EBUQC_RELATED(Mxf_IndexTableSegment_WrongPosition,                          "0064W")
EBUQC_RELATED(Mxf_EssenceIndexTable_MissingInHeaderPartition,               "0064W")
EBUQC_RELATED(Mxf_HeaderPartitionContent_WrongNotIndexTableOnly,            "0064W")
EBUQC_RELATED(Mxf_EssenceLocation_WrongNotOneBodyPartition,                 "0064W")
EBUQC_RELATED(Mxf_IndexTable_MissingInFooterPartition,                      "0064W")
EBUQC_RELATED(Mxf_EssenceIndexTable_PresentInHeaderPartition,               "0064W")
EBUQC_RELATED(Mxf_FirstBodyPartitionContent_WrongNotEssenceOnly,            "0064W")
EBUQC_RELATED(Mxf_IndexTable_MissingInBodyPartition,                        "0064W")
EBUQC_RELATED(Mxf_IndexTable_MissingInHeaderPartition,                      "0064W")
EBUQC_RELATED(Mxf_IndexTable_PresentInHeaderWithEssenceInBody,              "0064W")
EBUQC_RELATED(Mxf_LastIndexTableSegment_WrongLocation,                      "0064W")
EBUQC_RELATED(Mxf_IndexTableSegmentCount_Mismatch,                          "0064W")
EBUQC_RELATED(Mxf_IndexTableSegmentStart_Mismatch,                          "0064W")

// Body Partition Count
EBUQC_RELATED(Mxf_BodyPartition_Present,                                    "0065W")
EBUQC_RELATED(Mxf_EssenceLocation_WrongNotOneBodyPartition,                 "0065W")
EBUQC_RELATED(Mxf_BodyPartition_Missing,                                    "0065W")
EBUQC_RELATED(Mxf_BodyPartition_PresentWithEssenceInHeader,                 "0065W")

// Display Aspect Ratio
EBUQC_RELATED(Mxf_AspectRatio_Wrong,                                        "0069W")
EBUQC_RELATED(Mxf_AspectRatio_MismatchACESHeader,                           "0069W")
EBUQC_RELATED(Mxf_ImageAspectRatio_Missing,                                 "0069W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0069W", "name", "Aspect Ratio")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0069W", "name", "Aspect Ratio")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0069W", "name", "Aspect Ratio")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0069W", "name", "ImageAspectRatio")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0069W", "name", "ImageAspectRatio")

// Display Aspect Ratio
EBUQC_RELATED(Mxf_AspectRatio_MismatchACESHeader,                           "0069X")

// Stored Frame Size
EBUQC_RELATED_ARG(Mxf_ACESAttributeSize_Wrong,                              "0070F", "attribute", "dataWindow")
EBUQC_RELATED_ARG(Mxf_ACESAttributeType_Wrong,                              "0070F", "attribute", "dataWindow")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Duplicate,                              "0070F", "attribute", "dataWindow")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Missing,                                "0070F", "attribute", "dataWindow")

// Stored Frame Size
EBUQC_RELATED(Mxf_StoredSize_MismatchJPEG2000,                              "0070W")
EBUQC_RELATED(Mxf_ImageFrame_WrongForHTJ2K,                                 "0070W")
EBUQC_RELATED(Mxf_ImageFrame_MoreThanBroadcastContribution,                 "0070W")
EBUQC_RELATED(Mxf_ImageFrame_WrongForIMFProfile,                            "0070W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0070W", "name", "StoredHeight")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0070W", "name", "StoredWidth")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0070W", "characteristics", "frame size")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0070W", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0070W", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0070W", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0070W", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0070W", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0070W", "name", "Stored size")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0070W", "name", "Stored Width")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0070W", "name", "Stored Width")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0070W", "name", "Stored Width")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0070W", "name", "Stored Width")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0070W", "name", "Stored Width")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0070W", "name", "StoredHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0070W", "name", "StoredHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0070W", "name", "StoredWidth")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0070W", "name", "StoredWidth")

// Stored Frame Size
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0070X", "name", "Stored Height")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0070X", "name", "Stored Width")

// Audio Silence
EBUQC_RELATED(Pcm_Silence_Present,                                          "0078B")

// Audio / Video Duration Match
EBUQC_RELATED(Mxf_AudioContainerDuration_MismatchVideo,                     "0082W")

// Colourimetry Characteristics
EBUQC_RELATED(Mxf_VideoBitstreamColourDescription_Wrong,                    "0083F")
EBUQC_RELATED(Mxf_TransferCharacteristic_MismatchVideoBitstream,            "0083F")
EBUQC_RELATED(Mxf_ACESChromaticities_Wrong,                                 "0083F")
EBUQC_RELATED_ARG(Mxf_ACESAttributeSize_Wrong,                              "0083F", "attribute", "chromaticities")
EBUQC_RELATED_ARG(Mxf_ACESAttributeType_Wrong,                              "0083F", "attribute", "chromaticities")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Duplicate,                              "0083F", "attribute", "chromaticities")
EBUQC_RELATED_ARG(Mxf_ACESAttribute_Missing,                                "0083F", "attribute", "chromaticities")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0083F", "name", "colour_primaries")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0083F", "name", "matrix_coefficients")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0083F", "name", "transfer_characteristics")

// Colourimetry Characteristics
EBUQC_RELATED(Mxf_ColourDescription_Wrong,                                  "0083W")
EBUQC_RELATED(Mxf_TransferCharacteristic_MismatchVideoBitstream,            "0083W")
EBUQC_RELATED(Mxf_ColorSystem_Wrong,                                        "0083W")
EBUQC_RELATED(Mxf_CodingEquations_MismatchColorSystem,                      "0083W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0083W", "name", "CodingEquations")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0083W", "name", "ColorPrimaries")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0083W", "name", "TransferCharacteristic")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0083W", "name", "Coding Equations")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0083W", "name", "Coding Equations")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0083W", "name", "Coding Equations")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0083W", "name", "CodingEquations")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0083W", "name", "CodingEquations")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0083W", "name", "Color Primaries")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0083W", "name", "Color Primaries")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0083W", "name", "Color Primaries")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0083W", "characteristics", "colorimetry")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0083W", "name", "ColorPrimaries")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0083W", "name", "ColorPrimaries")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0083W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0083W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0083W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0083W", "name", "TransferCharacteristic")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0083W", "name", "TransferCharacteristic")

// Colourimetry Characteristics
EBUQC_RELATED(Mxf_TransferCharacteristic_MismatchVideoBitstream,            "0083X")

// Audio Metadata BWF
EBUQC_RELATED(Riff_BroadcastMetadata_Mismatch,                              "0089F")

// Audio Language ID
EBUQC_RELATED(Mxf_RFC5646SpokenLanguage_Missing,                            "0094W")
EBUQC_RELATED(Mxf_RFC5646SpokenLanguage_MissingSets,                        "0094W")
EBUQC_RELATED(Mxf_RFC5646AdditionalSpokenLanguages_Missing,                 "0094W")
EBUQC_RELATED(Mxf_RFC5646AdditionalSpokenLanguages_MissingSets,             "0094W")

// Descriptive Metadata
EBUQC_RELATED(Mxf_DescriptiveMetadata_Present,                              "0097W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0097W", "name", "DMSchemes")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0097W", "name", "DMSchemes")

// Audio Codec
EBUQC_RELATED(DcpCpl_IabSoundCompression_Wrong,                             "0104W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0104W", "name", "Sound Essence Coding")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0104W", "name", "Sound Essence Coding")

// Video Codec
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0105F", "name", "Format")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0105F", "name", "Format_Commercial_IfAny")
EBUQC_RELATED_ARG(Mxf_VideoBitstreamField_Wrong,                            "0105F", "name", "Format_Version")

// Video Codec
EBUQC_RELATED(DcpCpl_PictureEssenceCoding_NotPermittedHtj2k,                "0105W")
EBUQC_RELATED(Mxf_PictureEssenceCoding_WrongNotJPEG2000Profile,             "0105W")
EBUQC_RELATED(Mxf_PictureEssenceCoding_MismatchRsiz,                        "0105W")
EBUQC_RELATED(Mxf_PictureEssenceCoding_MismatchPixelLayoutAlpha,            "0105W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0105W", "name", "PictureCompression")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0105W", "name", "Picture Essence Coding")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0105W", "name", "Picture Essence Coding")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0105W", "name", "Picture Essence Coding")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0105W", "name", "PictureCompression")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0105W", "name", "PictureCompression")

// Index Table Frame Offset
EBUQC_RELATED(Mxf_IndexTable_MissingEditUnits,                              "0113W")
EBUQC_RELATED(Mxf_IndexEntryArray_MissingEntries,                           "0113W")
EBUQC_RELATED(Mxf_IndexEntryArray_Missing,                                  "0113W")

// Dark Metadata
EBUQC_RELATED(Mxf_PrivateMetadata_Present,                                  "0114W")

// Package Duration
EBUQC_RELATED(Mxf_SequenceDuration_Mismatch,                                "0115W")
EBUQC_RELATED(Mxf_OPTrackDuration_Mismatch,                                 "0115W")
EBUQC_RELATED(Mxf_EssenceTrackDuration_MismatchCompositionPlaylist,         "0115W")

// Essence Location
EBUQC_RELATED(Mxf_OPAtomEssenceContainer_MoreThan1Partition,                "0116W")
EBUQC_RELATED(Mxf_PartitionPackBodySID_WrongInFooter,                       "0116W")
EBUQC_RELATED(Mxf_ClipWrappedEssencePartitionCount_Wrong,                   "0116W")
EBUQC_RELATED(Mxf_EssenceIndexTable_MissingInHeaderPartition,               "0116W")
EBUQC_RELATED(Mxf_HeaderPartitionContent_WrongNotIndexTableOnly,            "0116W")
EBUQC_RELATED(Mxf_EssenceLocation_WrongNotOneBodyPartition,                 "0116W")
EBUQC_RELATED(Mxf_EssenceIndexTable_PresentInHeaderPartition,               "0116W")
EBUQC_RELATED(Mxf_FirstBodyPartitionContent_WrongNotEssenceOnly,            "0116W")

// Random Index Pack
EBUQC_RELATED(Mxf_RandomIndexPackLength_Mismatch,                           "0118W")
EBUQC_RELATED(Mxf_RandomIndexPackByteOffset_WrongOrder,                     "0118W")
EBUQC_RELATED(Mxf_RandomIndexPack_MissingPartition,                         "0118W")
EBUQC_RELATED(Mxf_RandomIndexPackByteOffset_WrongNoKLV,                     "0118W")
EBUQC_RELATED(Mxf_RandomIndexPackBodySID_Mismatch,                          "0118W")
EBUQC_RELATED(Mxf_PartitionPackPreviousPartition_MismatchRandomIndexPack,   "0118W")
EBUQC_RELATED(Mxf_FooterPartition_MissingAtRandomIndexPackOffset,           "0118W")
EBUQC_RELATED(Mxf_RandomIndexPack_Missing,                                  "0118W")
EBUQC_RELATED(Mxf_RandomIndexPackPartitions_Missing,                        "0118W")

// Fixed Channel Status Data
EBUQC_RELATED(Mxf_FixedChannelStatusData_Missing,                           "0146W")
EBUQC_RELATED(Mxf_FixedChannelStatusData_Mismatch,                          "0146W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0146W", "name", "Fixed Channel Status Data")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0146W", "name", "Fixed Channel Status Data")

// Body Partition Duration
EBUQC_RELATED(Mxf_BodyPartitionSpacing_Wrong,                               "0150W")
EBUQC_RELATED(Mxf_BodyPartitionSpacing_NotConstant,                         "0150W")
EBUQC_RELATED(Mxf_BodyPartitionDuration_LessThan1GOP,                       "0150W")

// KAG Size
EBUQC_RELATED(Mxf_PartitionPackKAGSize_NotConstant,                         "0151W")
EBUQC_RELATED(Mxf_PartitionEnd_WrongNotOnKAG,                               "0151W")
EBUQC_RELATED(Mxf_KAGSize_Wrong,                                            "0151W")

// System Item
EBUQC_RELATED(Mxf_SystemItem_Present,                                       "0152W")
EBUQC_RELATED(Mxf_SystemItemTimecode_Missing,                               "0152W")
EBUQC_RELATED(Mxf_SourcePackageStartTimecode_MismatchSystemItem,            "0152W")
EBUQC_RELATED(Mxf_SystemMetadataPack_MissingOrNotFirst,                     "0152W")
EBUQC_RELATED(Mxf_SystemItemContentPackageRate_NotConstant,                 "0152W")
EBUQC_RELATED(Mxf_SystemItemContentPackageRate_Wrong,                       "0152W")
EBUQC_RELATED(Mxf_SystemItemTimecode_MissingInSomeItems,                    "0152W")
EBUQC_RELATED(Mxf_SystemItemTimecode_WrongNotContinuous,                    "0152W")

// Index Table Repetition
EBUQC_RELATED(Mxf_IndexTable_MissingInFooterPartition,                      "0153W")

// Index Segment Location
EBUQC_RELATED(Mxf_OPAtomIndexTable_WrongLocation,                           "0154W")
EBUQC_RELATED(Mxf_IndexTableSegment_WrongPosition,                          "0154W")
EBUQC_RELATED(Mxf_EssenceIndexTable_MissingInHeaderPartition,               "0154W")
EBUQC_RELATED(Mxf_HeaderPartitionContent_WrongNotIndexTableOnly,            "0154W")
EBUQC_RELATED(Mxf_EssenceLocation_WrongNotOneBodyPartition,                 "0154W")
EBUQC_RELATED(Mxf_IndexTable_MissingInFooterPartition,                      "0154W")
EBUQC_RELATED(Mxf_EssenceIndexTable_PresentInHeaderPartition,               "0154W")
EBUQC_RELATED(Mxf_FirstBodyPartitionContent_WrongNotEssenceOnly,            "0154W")
EBUQC_RELATED(Mxf_IndexTable_MissingInBodyPartition,                        "0154W")
EBUQC_RELATED(Mxf_IndexTable_MissingInHeaderPartition,                      "0154W")
EBUQC_RELATED(Mxf_IndexTable_PresentInHeaderWithEssenceInBody,              "0154W")
EBUQC_RELATED(Mxf_LastIndexTableSegment_WrongLocation,                      "0154W")

// Header Metadata Location
EBUQC_RELATED(Mxf_OPAtomHeaderMetadata_WrongLocation,                       "0155W")
EBUQC_RELATED(Mxf_PartitionPackHeaderByteCount_Wrong,                       "0155W")
EBUQC_RELATED(Mxf_HeaderMetadata_PresentInBodyPartition,                    "0155W")
EBUQC_RELATED(Mxf_HeaderMetadata_MissingInFooterPartition,                  "0155W")

// Essence Descriptors
EBUQC_RELATED(DcpCpl_AdmEssenceDescriptorLabel_Missing,                     "0157W")
EBUQC_RELATED(DcpCpl_IabEssenceDescriptor_Wrong,                            "0157W")
EBUQC_RELATED(DcpCpl_IabSoundfieldLabel_WrongCount,                         "0157W")
EBUQC_RELATED(DcpCpl_IabOtherLabel_Present,                                 "0157W")
EBUQC_RELATED(DcpCpl_IsxdEssenceDescriptor_Wrong,                           "0157W")
EBUQC_RELATED(DcpCpl_IsxdContainerConstraintsSubDescriptor_Missing,         "0157W")
EBUQC_RELATED(Mxf_OPAtomDescriptor_NotPermittedMultipleDescriptor,          "0157W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_NotReferenced,                      "0157W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_NotReferencedSets,                  "0157W")
EBUQC_RELATED(Mxf_RIFFChunkDefinitionSubDescriptor_NotReferenced,           "0157W")
EBUQC_RELATED(Mxf_RIFFChunkReferencesSubDescriptor_NotReferenced,           "0157W")
EBUQC_RELATED(Mxf_RIFFChunkReferencesSubDescriptor_Duplicate,               "0157W")
EBUQC_RELATED(Mxf_ADM_CHNASubDescriptor_NotReferenced,                      "0157W")
EBUQC_RELATED(Mxf_ADM_CHNASubDescriptor_Duplicate,                          "0157W")
EBUQC_RELATED(Mxf_ADMAudioMetadataSubDescriptor_Duplicate,                  "0157W")
EBUQC_RELATED(Mxf_ADMAudioMetadataSubDescriptor_NotReferenced,              "0157W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_NotReferenced,       "0157W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_Missing,             "0157W")
EBUQC_RELATED(Mxf_ADM_CHNASubDescriptorCount_Wrong,                         "0157W")
EBUQC_RELATED(Mxf_RIFFChunkReferencesSubDescriptorCount_Wrong,              "0157W")
EBUQC_RELATED(Mxf_axmlRIFFChunkADMAudioMetadataSubDescriptor_Missing,       "0157W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_Present,                            "0157W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_MissingAny,          "0157W")
EBUQC_RELATED(Mxf_audioProgramme_NotReferenced,                             "0157W")
EBUQC_RELATED(Mxf_TopLevelFilePackageFileDescriptor_Missing,                "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_NotPermittedMultipleDescriptor,            "0157W")
EBUQC_RELATED(Mxf_PCMFileDescriptor_Wrong,                                  "0157W")
EBUQC_RELATED(Mxf_VBIFileDescriptor_Wrong,                                  "0157W")
EBUQC_RELATED(Mxf_ANCFileDescriptor_Wrong,                                  "0157W")
EBUQC_RELATED(Mxf_AncillaryDataTrackFileDescriptor_Wrong,                   "0157W")
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_Mismatch,             "0157W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabelSubDescriptorCount_Wrong,             "0157W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLabelSubDescriptorCount_MoreThan1, "0157W")
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_WrongForChannel,      "0157W")
EBUQC_RELATED(Mxf_EssenceDescriptor_Missing,                                "0157W")
EBUQC_RELATED(Mxf_AVCSubDescriptor_Missing,                                 "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotCDCIOrRGBA,                        "0157W")
EBUQC_RELATED(Mxf_ContainerConstraintsSubDescriptor_Missing,                "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotRGBA,                              "0157W")
EBUQC_RELATED(Mxf_JPEG2000PictureSubDescriptorCount_Wrong,                  "0157W")
EBUQC_RELATED(Mxf_ACESPictureSubDescriptorInstanceID_Mismatch,              "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotIAB,                               "0157W")
EBUQC_RELATED(Mxf_IABSoundfieldLabelSubDescriptorCount_Wrong,               "0157W")
EBUQC_RELATED(Mxf_IABChannelSubDescriptor_Duplicate,                        "0157W")
EBUQC_RELATED(Mxf_IABChannelSubDescriptors_MissingSome,                     "0157W")
EBUQC_RELATED(Mxf_Essence_WrongNotIAB,                                      "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotISXD,                              "0157W")
EBUQC_RELATED(Mxf_Essence_WrongNotISXD,                                     "0157W")
EBUQC_RELATED(Mxf_FileDescriptor_WrongNotMGA,                               "0157W")
EBUQC_RELATED(Mxf_MGAAudioMetadataSubDescriptor_Missing,                    "0157W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabelSubDescriptor_Present,                "0157W")
EBUQC_RELATED(Mxf_SADMAudioMetadataSubDescriptorCount_Mismatch,             "0157W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelSubDescriptor_MissingAny,          "0157W")
EBUQC_RELATED(Mxf_audioProgramme_NotReferencedMGA,                          "0157W")
EBUQC_RELATED(Mxf_Essence_WrongNotMGA,                                      "0157W")
EBUQC_RELATED_ARG(Mxf_StrongReference_MissingSet,                           "0157W", "name", "Descriptor of a Source Package")
EBUQC_RELATED_ARG(Mxf_StrongReference_MissingSet,                           "0157W", "name", "FileDescriptors of a Multiple Descriptor")
EBUQC_RELATED_ARG(Mxf_StrongReference_MissingSet,                           "0157W", "name", "SubDescriptors of a Descriptor")

// Video Bit Rate
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0158W", "name", "AVC Average Bitrate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0158W", "name", "AVC Average Bitrate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0158W", "name", "AVC Maximum Bitrate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0158W", "name", "AVC Maximum Bitrate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0158W", "name", "MPEG Bit Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0158W", "name", "MPEG Bit Rate")

// Video Line Map
EBUQC_RELATED(Mxf_VideoLineMap_Missing,                                     "0159W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0159W", "name", "Video Line Map")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0159W", "name", "Video Line Map")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0159W", "name", "VideoLineMap")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0159W", "name", "VideoLineMap")

// Channel Assignment
EBUQC_RELATED(DcpCpl_LabelItem_Missing,                                     "0160W")
EBUQC_RELATED(DcpCpl_LabelItem_MissingRecommended,                          "0160W")
EBUQC_RELATED(DcpCpl_LabelItem_Wrong,                                       "0160W")
EBUQC_RELATED(DcpCpl_MCATagSymbol_WrongPrefix,                              "0160W")
EBUQC_RELATED(DcpCpl_MCAChannelID_Present,                                  "0160W")
EBUQC_RELATED(DcpCpl_AdmEssenceDescriptorLabel_Missing,                     "0160W")
EBUQC_RELATED(DcpCpl_AdmSoundfieldLabel_WrongPartial,                       "0160W")
EBUQC_RELATED(DcpCpl_IabMCALabelDictionaryID_Wrong,                         "0160W")
EBUQC_RELATED(DcpCpl_IabMCAContentMCAUseClass_MissingOne,                   "0160W")
EBUQC_RELATED(DcpCpl_IabMCAContent_NotExpected,                             "0160W")
EBUQC_RELATED(DcpCpl_IabMCAUseClass_NotExpected,                            "0160W")
EBUQC_RELATED(DcpCpl_IabMCAUseClass_MismatchMCAContent,                     "0160W")
EBUQC_RELATED(Mxf_MCAItem_WrongSize,                                        "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLinkID_Malformed,                  "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLinkID_MalformedSets,              "0160W")
EBUQC_RELATED(Mxf_MCATagSymbol_Malformed,                                   "0160W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_NotReferenced,                      "0160W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_NotReferencedSets,                  "0160W")
EBUQC_RELATED(Mxf_MCALinkID_Duplicate,                                      "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLinkID_Mismatch,                           "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLinkID_NotPermittedOtherPackage,           "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLinkID_NotPermittedNotReferenced,          "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLinkID_Mismatch,                   "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLinkID_NotPermittedOtherPackage,   "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLinkID_NotPermittedNotReferenced,  "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLinkID_WrongULOfMCATagName,                "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabel_NotReferenced,                       "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabel_NotReferencedSets,                   "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLabel_NotReferenced,               "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLabel_NotReferencedSets,           "0160W")
EBUQC_RELATED(Mxf_MCAContentMCAUseClass_MissingOne,                         "0160W")
EBUQC_RELATED(Mxf_MCAContentMCAUseClass_MissingOneSets,                     "0160W")
EBUQC_RELATED(Mxf_MCAPartitionKindNumber_MissingOne,                        "0160W")
EBUQC_RELATED(Mxf_MCAPartitionKindNumber_MissingOneSets,                    "0160W")
EBUQC_RELATED(Mxf_MCAPartitionKindNumber_MissingOneEdition2012,             "0160W")
EBUQC_RELATED(Mxf_MCAPartitionKindNumber_MissingOneEdition2012Sets,         "0160W")
EBUQC_RELATED(Mxf_RFC5646SpokenLanguage_Missing,                            "0160W")
EBUQC_RELATED(Mxf_RFC5646SpokenLanguage_MissingSets,                        "0160W")
EBUQC_RELATED(Mxf_RFC5646AdditionalSpokenLanguages_Missing,                 "0160W")
EBUQC_RELATED(Mxf_RFC5646AdditionalSpokenLanguages_MissingSets,             "0160W")
EBUQC_RELATED(Mxf_MCAContent_NotExpected,                                   "0160W")
EBUQC_RELATED(Mxf_MCAUseClass_NotExpected,                                  "0160W")
EBUQC_RELATED(Mxf_MCAUseClass_MismatchMCAContent,                           "0160W")
EBUQC_RELATED(Mxf_MCAPartitionNumber_WrongForFL,                            "0160W")
EBUQC_RELATED(Mxf_MCAChannelID_Duplicate,                                   "0160W")
EBUQC_RELATED(Mxf_MCAChannelID_Mismatch,                                    "0160W")
EBUQC_RELATED(Mxf_NumLocalChannels_Missing,                                 "0160W")
EBUQC_RELATED(Mxf_NumADMAudioTrackUIDs_Missing,                             "0160W")
EBUQC_RELATED(Mxf_ADMChannelMappingsArray_Missing,                          "0160W")
EBUQC_RELATED(Mxf_ADMChannelMappingsArray_Empty,                            "0160W")
EBUQC_RELATED(Mxf_ADMChannelMapping_Missing,                                "0160W")
EBUQC_RELATED(Mxf_LocalChannelID_Missing,                                   "0160W")
EBUQC_RELATED(Mxf_LocalChannelID_Mismatch,                                  "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackUID_Missing,                                 "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackUID_Duplicate,                               "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackUID_Malformed,                               "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackChannelFormatID_Missing,                     "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackChannelFormatID_Malformed,                   "0160W")
EBUQC_RELATED(Mxf_ADMAudioPackFormatID_Empty,                               "0160W")
EBUQC_RELATED(Mxf_ADMAudioPackFormatID_Malformed,                           "0160W")
EBUQC_RELATED(Mxf_ADMAudioTrackChannelFormatID_MismatchADMMetadata,         "0160W")
EBUQC_RELATED(Mxf_ADMAudioPackFormatID_MismatchADMMetadata,                 "0160W")
EBUQC_RELATED(Mxf_NumADMAudioTrackUIDs_Mismatch,                            "0160W")
EBUQC_RELATED(Mxf_NumLocalChannels_Mismatch,                                "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupMCALabelDictionaryID_NotExpected,          "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsMCALabelDictionaryID_NotExpected,  "0160W")
EBUQC_RELATED(Mxf_MCATagSymbol_MismatchVocabulary,                          "0160W")
EBUQC_RELATED(Mxf_MCATagName_MismatchVocabulary,                            "0160W")
EBUQC_RELATED(Mxf_RIFFChunkStreamID_link2_Missing,                          "0160W")
EBUQC_RELATED(Mxf_RIFFChunkStreamID_link2_Mismatch,                         "0160W")
EBUQC_RELATED(Mxf_RIFFChunkStreamID_link2_MismatchADMAudioMetadata,         "0160W")
EBUQC_RELATED(Mxf_ChannelAssignment_MismatchADMContentLabel,                "0160W")
EBUQC_RELATED(Mxf_ChannelAssignment_MismatchSt20672Label,                   "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_NotReferenced,       "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelRIFFChunk_NotReferenced,           "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelMCATagSymbol_Wrong,                "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelMCATagName_Wrong,                  "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelItem_MismatchADMMetadata,          "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_Missing,             "0160W")
EBUQC_RELATED(Mxf_RIFFChunkADM_NotReferenced,                               "0160W")
EBUQC_RELATED(Mxf_MCALabelSubDescriptor_Present,                            "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelSubDescriptor_MissingAny,          "0160W")
EBUQC_RELATED(Mxf_MCAChannelID_Present,                                     "0160W")
EBUQC_RELATED(Mxf_ADMAudioProgrammeID_ST2131_Missing,                       "0160W")
EBUQC_RELATED(Mxf_ADMAudioContentID_ST2131_Present,                         "0160W")
EBUQC_RELATED(Mxf_ADMAudioObjectID_ST2131_Present,                          "0160W")
EBUQC_RELATED(Mxf_MCATitle_MismatchAudioProgrammeLabel,                     "0160W")
EBUQC_RELATED(Mxf_MCATitle_MismatchAudioProgrammeName,                      "0160W")
EBUQC_RELATED(Mxf_audioProgramme_NotReferenced,                             "0160W")
EBUQC_RELATED(Mxf_audioTrackUID_MissingChannelMapping,                      "0160W")
EBUQC_RELATED(Mxf_St3774Compliance_Wrong,                                   "0160W")
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_Mismatch,             "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabelSubDescriptorCount_Wrong,             "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabelSubDescriptorMCALinkID_Missing,       "0160W")
EBUQC_RELATED(Mxf_GroupOfSoundfieldGroupsLabelSubDescriptorCount_MoreThan1, "0160W")
EBUQC_RELATED(Mxf_AudioChannelLabelSoundfieldGroupLinkID_Missing,           "0160W")
EBUQC_RELATED(Mxf_AudioChannelLabelSoundfieldGroupLinkID_Mismatch,          "0160W")
EBUQC_RELATED(Mxf_AudioChannelLabelMCATagName_Missing,                      "0160W")
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_WrongForChannel,      "0160W")
EBUQC_RELATED(Mxf_LabelSubDescriptorItem_Missing,                           "0160W")
EBUQC_RELATED(Mxf_IABSoundfieldLabelSubDescriptorCount_Wrong,               "0160W")
EBUQC_RELATED(Mxf_IABSoundfieldLabelItem_Wrong,                             "0160W")
EBUQC_RELATED(Mxf_IABMCAContent_NotExpected,                                "0160W")
EBUQC_RELATED(Mxf_IABMCAUseClass_NotExpected,                               "0160W")
EBUQC_RELATED(Mxf_IABMCAUseClass_MismatchMCAContent,                        "0160W")
EBUQC_RELATED(Mxf_SoundfieldGroupLabelSubDescriptor_Present,                "0160W")
EBUQC_RELATED(Mxf_MGAMetadataSectionLinkID_Mismatch,                        "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelItem_Missing,                      "0160W")
EBUQC_RELATED(Mxf_ADMSoundfieldGroupLabelItem_MissingRecommended,           "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelSubDescriptor_MissingAny,          "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelItem_Missing,                      "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelItem_MissingRecommended,           "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelMCATagSymbol_Wrong,                "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelMCATagSymbol_WrongPrefix,          "0160W")
EBUQC_RELATED(Mxf_MGASoundfieldGroupLabelMCATagName_Wrong,                  "0160W")
EBUQC_RELATED(Mxf_MGAMetadataSectionLinkID_MismatchSADMSection,             "0160W")
EBUQC_RELATED(Mxf_ADMAudioProgrammeID_Missing,                              "0160W")
EBUQC_RELATED(Mxf_ADMAudioContentID_Present,                                "0160W")
EBUQC_RELATED(Mxf_ADMAudioObjectID_Present,                                 "0160W")
EBUQC_RELATED(Mxf_audioProgramme_NotReferencedMGA,                          "0160W")
EBUQC_RELATED(Mxf_ADMAudioProgrammeID_MissingInSADM,                        "0160W")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0160W", "name", "MCAChannelID")
EBUQC_RELATED_ARG(Mxf_Property_MissingRecommended,                          "0160W", "name", "MCAContent")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0160W", "name", "MCALabelDictionaryID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0160W", "name", "MCALabelDictionaryID")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0160W", "name", "MCALabelDictionaryID")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0160W", "name", "MCALabelDictionaryID")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0160W", "name", "MCALinkID")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0160W", "name", "MCALinkID")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0160W", "name", "MCALinkID")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0160W", "name", "MCATagName")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0160W", "name", "MCATagSymbol")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0160W", "name", "MCATagSymbol")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0160W", "name", "MCATagSymbol")
EBUQC_RELATED_ARG(Mxf_Property_MissingRecommended,                          "0160W", "name", "MCATitle")
EBUQC_RELATED_ARG(Mxf_Property_MissingRecommended,                          "0160W", "name", "MCATitleVersion")
EBUQC_RELATED_ARG(Mxf_Property_MissingRecommended,                          "0160W", "name", "MCAUseClass")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0160W", "name", "MGAMetadataSectionLinkID")

// Essence Offset Positions
EBUQC_RELATED(Mxf_DisplayF2Offset_PresentWithProgressive,                   "0161W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0161W", "name", "Display F2 Offset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Display F2 Offset")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0161W", "name", "Display F2 Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Display F2 Offset")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0161W", "name", "Display X Offset")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeaderDefault,             "0161W", "name", "Display X Offset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Display X Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Display X Offset")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0161W", "name", "Display X Offset")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeader,                    "0161W", "name", "Display Y Offset")
EBUQC_RELATED_ARG(Mxf_ACESDescriptorItem_MismatchHeaderDefault,             "0161W", "name", "Display Y Offset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Display Y Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Display Y Offset")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0161W", "name", "Display Y Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "DisplayF2Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "DisplayF2Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "DisplayXOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "DisplayXOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "DisplayYOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "DisplayYOffset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Sampled X Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Sampled X Offset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Sampled Y Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Sampled Y Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "SampledXOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "SampledXOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "SampledYOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "SampledYOffset")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0161W", "name", "Stored F2 Offset")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0161W", "name", "Stored F2 Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0161W", "name", "Stored F2 Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0161W", "name", "StoredF2Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0161W", "name", "StoredF2Offset")

// Signal Standard
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0162W", "name", "Signal Standard")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0162W", "name", "Signal Standard")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0162W", "name", "SignalStandard")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0162W", "name", "SignalStandard")

// Sampled Frame Size
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0163W", "name", "Sampled Height")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0163W", "name", "Sampled Height")
EBUQC_RELATED_ARG(Mxf_Property_WrongSize,                                   "0163W", "name", "Sampled size")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0163W", "name", "Sampled Width")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0163W", "name", "Sampled Width")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0163W", "name", "SampledHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0163W", "name", "SampledHeight")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0163W", "name", "SampledWidth")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0163W", "name", "SampledWidth")

// Audio Channels per Track
EBUQC_RELATED(Mxf_AudioChannelLabelSubDescriptorCount_Mismatch,             "0164W")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0164W", "name", "Channel Count")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0164W", "name", "Channel Count")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0164W", "name", "Channel Count")

// Picture Element Key
EBUQC_RELATED(Mxf_PictureElementKey_Wrong,                                  "0165W")
EBUQC_RELATED(Mxf_TrackNumber_MismatchACESPictureElement,                   "0165W")

// Sound Element Key
EBUQC_RELATED(Mxf_SoundElementKey_Wrong,                                    "0166W")
EBUQC_RELATED(Mxf_SoundElementKey_WrongElementNumber,                       "0166W")
EBUQC_RELATED(Mxf_EssenceElement_WrongNotIABClipWrapped,                    "0166W")
EBUQC_RELATED(Mxf_EssenceElement_WrongNotMGAFrameWrapped,                   "0166W")
EBUQC_RELATED(Mxf_EssenceElement_WrongNotMGAClipWrapped,                    "0166W")
EBUQC_RELATED(Mxf_TrackNumber_MismatchClipWrappedSoundElement,              "0166W")
EBUQC_RELATED(Mxf_TrackNumber_MismatchMGASoundElement,                      "0166W")

// KAG Size Measured
EBUQC_RELATED(Mxf_PartitionEnd_WrongNotOnKAG,                               "0169W")

// ADM Profile & Level
EBUQC_RELATED(Mxf_AdmProfile_MissingInContent,                              "0180F")
EBUQC_RELATED(Mxf_AdmProfile_MissingInContainer,                            "0180F")
EBUQC_RELATED(Mxf_ADMProfileLevelULBatch_MismatchADMContent,                "0180F")

// ADM Profile & Level
EBUQC_RELATED(Mxf_AdmProfile_MissingInContent,                              "0180W")
EBUQC_RELATED(Mxf_AdmProfile_MissingInContainer,                            "0180W")
EBUQC_RELATED(Mxf_ADMProfileLevelULBatch_Missing,                           "0180W")
EBUQC_RELATED(Mxf_ADMProfileLevelULBatch_MismatchADMContent,                "0180W")

// ADM Programme Count
EBUQC_RELATED(Mxf_ADMMetadataAudioProgramme_Missing,                        "0181F")
EBUQC_RELATED(Mxf_SADMMetadataAudioProgramme_Missing,                       "0181F")

// RIP Presence
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0200W", "name", "Is RIP Present")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0200W", "name", "Is RIP Present")

// Index Edit Rate
EBUQC_RELATED(Mxf_IndexEditRate_Mismatch,                                   "0201W")
EBUQC_RELATED(Mxf_IndexEditRate_MismatchEssenceTrack,                       "0201W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0201W", "name", "Index Edit Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0201W", "name", "Index Edit Rate")
EBUQC_RELATED_ARG(Mxf_IndexTableSegmentItem_NotConstant,                    "0201W", "name", "IndexEditRate")

// Index Start Position
EBUQC_RELATED(Mxf_IndexStartPositionOrDuration_Missing,                     "0202W")
EBUQC_RELATED(Mxf_IndexTableSegmentStartPosition_Wrong,                     "0202W")
EBUQC_RELATED(Mxf_IndexTableSegments_WrongNotContiguous,                    "0202W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0202W", "name", "Index Start Position")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0202W", "name", "Index Start Position")

// Edit Rate
EBUQC_RELATED(Mxf_TrackEditRate_NotConstant,                                "0211W")
EBUQC_RELATED(Mxf_IndexEditRate_Mismatch,                                   "0211W")
EBUQC_RELATED(Mxf_EssenceTrackEditRate_Mismatch,                            "0211W")
EBUQC_RELATED(Mxf_EssenceTrackEditRate_MismatchEither,                      "0211W")
EBUQC_RELATED(Mxf_EssenceTrackEditRate_MismatchCompositionPlaylist,         "0211W")
EBUQC_RELATED(Mxf_SampleRate_MismatchEditRate,                              "0211W")
EBUQC_RELATED(Mxf_IndexEditRate_MismatchEssenceTrack,                       "0211W")
EBUQC_RELATED(Mxf_MGAAudioEssence_MismatchEditUnit,                         "0211W")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0211W", "name", "EditRate")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0211W", "name", "EditRate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0211W", "name", "Material Package Track Edit Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0211W", "name", "Material Package Track Edit Rate")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0211W", "name", "Track Edit Rate")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0211W", "name", "Track Edit Rate")

// Essence Container Labels
EBUQC_RELATED(DcpCpl_IabContainerFormat_Wrong,                              "0212W")
EBUQC_RELATED(Mxf_FileDescriptorEssenceContainer_MissingInPreface,          "0212W")
EBUQC_RELATED(Mxf_OPAtomPrefaceEssenceContainers_WrongCount,                "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotWaveClipWrapped,                 "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotGenericContainer,                "0212W")
EBUQC_RELATED(Mxf_PrefaceEssenceContainersCount_Wrong,                      "0212W")
EBUQC_RELATED(Mxf_PrefaceEssenceContainer_MismatchFileDescriptor,           "0212W")
EBUQC_RELATED(Mxf_FileDescriptorEssenceContainer_Missing,                   "0212W")
EBUQC_RELATED(Mxf_PictureEssenceWrapping_Wrong,                             "0212W")
EBUQC_RELATED(Mxf_AudioEssenceWrapping_Wrong,                               "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotTimedText,                       "0212W")
EBUQC_RELATED(Mxf_Essence_WrongNotACES,                                     "0212W")
EBUQC_RELATED(Mxf_ACESEssenceWrapping_Wrong,                                "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotJPEG2000,                        "0212W")
EBUQC_RELATED(Mxf_FrameLayout_MismatchWrapping,                             "0212W")
EBUQC_RELATED(Mxf_Essence_WrongNotJPEG2000,                                 "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotACES,                            "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotIABClipWrapped,                  "0212W")
EBUQC_RELATED(Mxf_Essence_WrongNotIAB,                                      "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotISXD,                            "0212W")
EBUQC_RELATED(Mxf_Essence_WrongNotISXD,                                     "0212W")
EBUQC_RELATED(Mxf_EssenceContainer_WrongNotMGA,                             "0212W")
EBUQC_RELATED(Mxf_MGAEssenceWrapping_Wrong,                                 "0212W")
EBUQC_RELATED(Mxf_Essence_WrongNotMGA,                                      "0212W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0212W", "name", "ANC Data Essence Container")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0212W", "name", "ANC Data Essence Container")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0212W", "name", "Audio Essence Container")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0212W", "name", "Audio Essence Container")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0212W", "name", "ContainerFormat")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0212W", "name", "ContainerFormat")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0212W", "name", "EssenceContainers")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0212W", "name", "EssenceContainers")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0212W", "name", "Video Essence Container")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0212W", "name", "Video Essence Container")

// Frame Layout
EBUQC_RELATED(Mxf_FrameLayout_Wrong,                                        "0214W")
EBUQC_RELATED(Mxf_FrameLayout_MismatchWrapping,                             "0214W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0214W", "name", "FrameLayout")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0214W", "name", "Frame Layout")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0214W", "name", "Frame Layout")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0214W", "characteristics", "frame structure")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0214W", "name", "FrameLayout")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0214W", "name", "FrameLayout")

// Transfer Characteristic
EBUQC_RELATED(Mxf_ColourDescription_Wrong,                                  "0215W")
EBUQC_RELATED(Mxf_TransferCharacteristic_MismatchVideoBitstream,            "0215W")
EBUQC_RELATED(Mxf_ColorSystem_Wrong,                                        "0215W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0215W", "name", "TransferCharacteristic")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0215W", "characteristics", "colorimetry")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0215W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0215W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0215W", "name", "Transfer Characteristic")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0215W", "name", "TransferCharacteristic")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0215W", "name", "TransferCharacteristic")

// Image Start Offset
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0216W", "name", "Image Start Offset")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0216W", "name", "Image Start Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0216W", "name", "Image Start Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0216W", "name", "ImageStartOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0216W", "name", "ImageStartOffset")

// Colour Siting
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0217W", "name", "Color Siting")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0217W", "name", "Color Siting")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0217W", "name", "ColorSiting")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0217W", "name", "ColorSiting")

// Padding Bits
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0218W", "name", "Padding Bits")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0218W", "name", "Padding Bits")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0218W", "name", "Padding Bits")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0218W", "name", "PaddingBits")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0218W", "name", "PaddingBits")

// Black Ref Level
EBUQC_RELATED(Mxf_ComponentMinMaxRef_Wrong,                                 "0219W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0219W", "name", "BlackRefLevel")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0219W", "name", "ComponentMinRef")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0219W", "name", "Black Ref Level")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0219W", "name", "Black Ref Level")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0219W", "name", "Black Ref Level")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0219W", "name", "BlackRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0219W", "name", "BlackRefLevel")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0219W", "name", "Component Min Ref")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0219W", "name", "Component Min Ref")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0219W", "name", "ComponentMinRef")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0219W", "name", "ComponentMinRef")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0219W", "characteristics", "quantization")

// White Ref Level
EBUQC_RELATED(Mxf_ComponentMinMaxRef_Wrong,                                 "0220W")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0220W", "name", "ComponentMaxRef")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0220W", "name", "WhiteRefLevel")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0220W", "name", "Component Max Ref")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0220W", "name", "Component Max Ref")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0220W", "name", "ComponentMaxRef")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0220W", "name", "ComponentMaxRef")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0220W", "characteristics", "quantization")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0220W", "name", "White Ref Level")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0220W", "name", "White Ref Level")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0220W", "name", "White Ref Level")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0220W", "name", "WhiteRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0220W", "name", "WhiteRefLevel")

// Colour Range
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0221W", "name", "ColorRange")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0221W", "name", "Color Range")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0221W", "name", "Color Range")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0221W", "name", "Color Range")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0221W", "name", "ColorRange")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0221W", "name", "ColorRange")

// Horizontal Subsampling
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0222W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0222W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0222W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0222W", "name", "Horizontal Subsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0222W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0222W", "name", "HorizontalSubsampling")
EBUQC_RELATED_ARG(Mxf_FrameCharacteristics_NotPermitted,                    "0222W", "characteristics", "sampling")

// Vertical Subsampling
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0223W", "name", "VerticalSubsampling")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0223W", "name", "Vertical Subsampling")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0223W", "name", "Vertical Subsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0223W", "name", "VerticalSubsampling")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0223W", "name", "VerticalSubsampling")

// Identical GOP Indicator
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0224W", "name", "AVC Identical GOP Indicator")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0224W", "name", "AVC Identical GOP Indicator")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0224W", "name", "MPEG Identical GOP Indicator")

// Constant B Picture Flag
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0225W", "name", "MPEG Constant B Picture Flag")

// Coded Content Scanning Kind
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0226W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0226W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0226W", "name", "AVC Coded Content Kind")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0226W", "name", "MPEG Coded Content Scanning Kind")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0226W", "name", "MPEG Coded Content Scanning Kind")

// Low Delay Indicator
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0227W", "name", "MPEG Low Delay Indicator")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0227W", "name", "MPEG Low Delay Indicator")

// Sound Essence Coding
EBUQC_RELATED(DcpCpl_IabSoundCompression_Wrong,                             "0230W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0230W", "name", "Sound Essence Coding")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0230W", "name", "Sound Essence Coding")

// Locked/Unlocked
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0231W", "name", "Locked")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0231W", "name", "Locked")

// Block Alignment
EBUQC_RELATED(Mxf_MGASoundEssenceBlockAlign_Mismatch,                       "0234W")
EBUQC_RELATED(Mxf_MGAAudioEssence_WrongNotMultipleOfBlockAlign,             "0234W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0234W", "name", "Block Align")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0234W", "name", "Block Align")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0234W", "name", "MGASoundEssenceBlockAlign")

// Average Bytes per Second
EBUQC_RELATED(Mxf_MGASoundEssenceAverageBytesPerSecond_LessThanMinimum,     "0235W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0235W", "name", "Average Bytes Per Second")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0235W", "name", "Average Bytes Per Second")
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0235W", "name", "MGASoundEssenceAverageBytesPerSecond")

// Channel Status Mode
EBUQC_RELATED(Mxf_ChannelStatusMode_Missing,                                "0236W")
EBUQC_RELATED(Mxf_FixedChannelStatusData_Mismatch,                          "0236W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0236W", "name", "Channel Status Mode")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0236W", "name", "Channel Status Mode")

// Image End Offset
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0237W", "name", "Image End Offset")
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0237W", "name", "Image End Offset")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0237W", "name", "Image End Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0237W", "name", "ImageEndOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0237W", "name", "ImageEndOffset")

// Image Alignment Offset
EBUQC_RELATED_ARG(Mxf_Property_Present,                                     "0242W", "name", "Image Alignment Offset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0242W", "name", "ImageAlignmentOffset")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0242W", "name", "ImageAlignmentOffset")

// Single Sequence
EBUQC_RELATED_ARG(Mxf_Property_Missing,                                     "0243W", "name", "MPEG Single Sequence Flag")

// MXF Version
EBUQC_RELATED(Mxf_PartitionPackVersion_NotSupported,                        "0252W")
EBUQC_RELATED(Mxf_PartitionPackVersion_MismatchHeaderPartition,             "0252W")
EBUQC_RELATED(Mxf_PrefaceVersion_Mismatch,                                  "0252W")
EBUQC_RELATED(Mxf_PartitionVersion_Wrong,                                   "0252W")
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0252W", "name", "Preface Version")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0252W", "name", "Preface Version")
EBUQC_RELATED_ARG(Mxf_Item_Missing,                                         "0252W", "name", "Version")
EBUQC_RELATED_ARG(Mxf_Item_MissingSets,                                     "0252W", "name", "Version")

// Operational Pattern Measured
EBUQC_RELATED(Mxf_OPItemComplexity_LessThanNeeded,                          "0274W")
EBUQC_RELATED(Mxf_OPItemComplexity_MoreThanNeeded,                          "0274W")
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededFilePackages,           "0274W")
EBUQC_RELATED(Mxf_OPPackageComplexity_LessThanNeededMaterialPackages,       "0274W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededMaterialPackages,       "0274W")
EBUQC_RELATED(Mxf_OPPackageComplexity_MoreThanNeededFilePackages,           "0274W")
EBUQC_RELATED(Mxf_OPQualifiersExternalEssence_Mismatch,                     "0274W")
EBUQC_RELATED(Mxf_OPQualifiersMultiTrack_Mismatch,                          "0274W")
EBUQC_RELATED(Mxf_OPQualifiersUniTrack_Mismatch,                            "0274W")
EBUQC_RELATED(Mxf_OP1aEssenceContainer_Duplicate,                           "0274W")
EBUQC_RELATED(Mxf_OPTrackDuration_Mismatch,                                 "0274W")
EBUQC_RELATED(Mxf_OPAtomTopLevelFilePackageCount_Wrong,                     "0274W")
EBUQC_RELATED(Mxf_OPAtomEssenceTrackCount_MoreThan1,                        "0274W")
EBUQC_RELATED(Mxf_OPAtomEssenceContainerCount_Wrong,                        "0274W")
EBUQC_RELATED(Mxf_OPAtomMaterialPackage_Duplicate,                          "0274W")
EBUQC_RELATED(Mxf_OPAtomSeveralSourceClips_Mismatch,                        "0274W")
EBUQC_RELATED(Mxf_OPAtomOneSourceClip_Mismatch,                             "0274W")
EBUQC_RELATED(Mxf_OPAtomSeveralEssenceTracks_Mismatch,                      "0274W")
EBUQC_RELATED(Mxf_OPAtomOneEssenceTrack_Mismatch,                           "0274W")
EBUQC_RELATED(Mxf_MaterialPackageSourceClipCount_Wrong,                     "0274W")

// AVC Decoding Delay
EBUQC_RELATED_ARG(Mxf_Property_MissingExpected,                             "0275W", "name", "AVC Decoding Delay")
EBUQC_RELATED_ARG(Mxf_Property_Wrong,                                       "0275W", "name", "AVC Decoding Delay")

// S-ADM Profile & Level
EBUQC_RELATED_ARG(Mxf_Property_MissingRecommended,                          "0333W", "name", "SADMProfileLevelULBatch")

// Assets Availability
EBUQC_RELATED(DcpAm_AssetFile_Missing,                                      "0403W")
EBUQC_RELATED(DcpPkl_AssetFile_Missing,                                     "0403W")

// IMF Application
EBUQC_RELATED(DcpCpl_ApplicationIdentification_WrongCount,                  "0408W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpectedSmpte,            "0408W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpectedSmpteMisspelled,  "0408W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpected,                 "0408W")
EBUQC_RELATED(DcpCpl_PictureEssenceCoding_NotPermittedHtj2k,                "0408W")

// IMF Essence Descriptors
EBUQC_RELATED(DcpCpl_SourceEncoding_Missing,                                "0409W")
EBUQC_RELATED(DcpCpl_SourceEncoding_Mismatch,                               "0409W")

// PKL Asset Map Alignment Crosscheck
EBUQC_RELATED(DcpPkl_Id_MismatchAssetMap,                                   "0410X")
EBUQC_RELATED(DcpPkl_Asset_MissingInAssetMap,                               "0410X")

// PKL Media Asset Availability Crosscheck
EBUQC_RELATED(DcpPkl_Asset_MissingInAssetMap,                               "0411W")

// PKL Asset Unique IDs
EBUQC_RELATED(DcpPkl_AssetId_Duplicate,                                     "0415W")

// PKL Size
EBUQC_RELATED(DcpPkl_AssetSize_Missing,                                     "0417W")
EBUQC_RELATED(DcpPkl_AssetSize_Malformed,                                   "0417W")
EBUQC_RELATED(DcpPkl_AssetSize_MismatchFile,                                "0417W")

// PKL Hash
EBUQC_RELATED(DcpPkl_AssetHash_Missing,                                     "0418W")
EBUQC_RELATED(DcpPkl_AssetHash_MismatchFile,                                "0418W")

// CPL Edit Rate Crosscheck
EBUQC_RELATED(DcpCpl_ResourceEditRate_MismatchSampleRate,                   "0421X")
EBUQC_RELATED(DcpCpl_ResourceEditRate_MismatchAudioSampleRate,              "0421X")
EBUQC_RELATED(DcpCpl_AdmEditRate_MismatchSampleRate,                        "0421X")
EBUQC_RELATED(Mxf_EssenceTrackEditRate_MismatchCompositionPlaylist,         "0421X")

// CPL Intrinsic Duration Crosscheck
EBUQC_RELATED(Mxf_EssenceTrackDuration_MismatchCompositionPlaylist,         "0422X")

// CPL Entry Point Validation Crosscheck
EBUQC_RELATED(DcpCpl_EntryPoint_MoreThanIntrinsicDuration,                  "0423X")

// CPL Source Duration Validation Crosscheck
EBUQC_RELATED(DcpCpl_SourceDuration_MoreThanAvailable,                      "0424X")

// CPL Content Title Check
EBUQC_RELATED_ARG(DcpCpl_Element_Missing,                                   "0435W", "name", "ContentTitle")

// CPL Number of Segments Check
EBUQC_RELATED_ARG(DcpCpl_Element_Missing,                                   "0441W", "name", "SegmentList")

// CPL Virtual Audio Track Check
EBUQC_RELATED(DcpCpl_AudioVirtualTrack_Missing,                             "0442W")

// CPL Application Identifier Check
EBUQC_RELATED(DcpCpl_ApplicationIdentification_WrongCount,                  "0443W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpectedSmpte,            "0443W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpectedSmpteMisspelled,  "0443W")
EBUQC_RELATED(DcpCpl_ApplicationIdentification_NotExpected,                 "0443W")
EBUQC_RELATED(DcpCpl_PictureEssenceCoding_NotPermittedHtj2k,                "0443W")

// CPL Edit Rate
EBUQC_RELATED(DcpCpl_EditRate_Missing,                                      "0447W")
EBUQC_RELATED(DcpCpl_EditRate_Malformed,                                    "0447W")
EBUQC_RELATED(DcpCpl_EditRate_MismatchMainImage,                            "0447W")
EBUQC_RELATED_ARG(DcpCpl_Element_Missing,                                   "0447W", "name", "EditRate")

// CPL Black Reference Level Crosscheck
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0448X", "name", "BlackRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0448X", "name", "BlackRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0448X", "name", "BlackRefLevel")

// CPL White Reference Level Crosscheck
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,        "0449X", "name", "WhiteRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_Duplicate,                             "0449X", "name", "WhiteRefLevel")
EBUQC_RELATED_ARG(Mxf_RegXmlProperty_NotParsed,                             "0449X", "name", "WhiteRefLevel")

// CPL Homogeneous Audio Essence Crosscheck
EBUQC_RELATED(DcpCpl_EssenceDescriptorItem_NotConstantAudio,                "0452X")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantAdm,              "0452X", "name", "AudioSampleRate")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantIab,              "0452X", "name", "AudioSampleRate")
EBUQC_RELATED_ARG(DcpCpl_EssenceDescriptorItem_NotConstantIab,              "0452X", "name", "QuantizationBits")

// CPL Homogeneous Video Essence Crosscheck
EBUQC_RELATED(DcpCpl_EssenceDescriptorItem_NotConstantMainImage,            "0453X")

// CPL Validate Segment Duration Crosscheck
EBUQC_RELATED(DcpCpl_SequenceDuration_NotConstant,                          "0454X")
