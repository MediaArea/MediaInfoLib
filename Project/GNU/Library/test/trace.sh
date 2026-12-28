#!/bin/sh

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

PATH_SCRIPT=$(dirname "$0")
PATH_FILES=$PATH_SCRIPT/Files
. "$PATH_SCRIPT/utils.sh"

if ! enabled trace ; then
    exit 77 # Skip test
fi

unset args
while IFS= read -r i; do
    mkdir -p "$TEMP_PATH/$(dirname "$i")"
    OUTPUT_XML_NAME="$TEMP_PATH/$i.xml"
    analyze -d -h -f XML "$PATH_FILES/$i" "$OUTPUT_XML_NAME"
    xml_is_correct "$OUTPUT_XML_NAME"
    output_xml_is_a_valid_mt "$OUTPUT_XML_NAME"
    OUTPUT_MICRO_XML_NAME="$TEMP_PATH/$i.micro.xml"
    analyze -d -h -f MICRO_XML "$PATH_FILES/$i" "$OUTPUT_MICRO_XML_NAME"
    xml_is_correct "$OUTPUT_MICRO_XML_NAME"
    output_xml_is_a_valid_mmt "$OUTPUT_MICRO_XML_NAME"
done < "$PATH_FILES/files.txt"
