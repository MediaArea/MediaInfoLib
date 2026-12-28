#!/bin/sh

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

PATH_SCRIPT=$(dirname "$0")
. "$PATH_SCRIPT/utils.sh"

if ! enabled timecode ; then
    exit 77 # Skip test
fi

if ! command -v ffmpeg >/dev/null 2>&1 ; then
    exit 77 # Skip test
fi

i=0
for timecode in "01:00:00;00" "05:00:00;00" "10:00:00;00" "14:30:45;10" "23:59:59;29" ; do
    i=$((i + 1))
    media="$TEMP_PATH/$i.mp4"
    output="$TEMP_PATH/$i.txt"
    ffmpeg -v error -y -f lavfi -i "testsrc2=s=320x180:r=30000/1001" -frames:v 30 -c:v mpeg4 -q:v 5 -timecode "$timecode" "$media" || fail "ffmpeg failed for $timecode"
    analyze -e ReadByHuman:1 -f "Video;%Delay_String4%" "$media" "$output"
    delay=$(cat "$output")
    [ "$delay" = "$timecode" ] || fail "Delay_String4 is $delay for $timecode"
done
