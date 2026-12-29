#!/bin/sh

PATH_SCRIPT=$(dirname "$0")
. "$PATH_SCRIPT/utils.sh"

if ! enabled wav_fact ; then
    exit 77 # Skip test
fi

# mu-law stereo 8000 Hz, 1600 bytes of data (800 samples), fact chunk reports 1600 samples
media="$TEMP_PATH/wav_fact.wav"
output="$TEMP_PATH/output.txt"
{
    printf 'RIFF\162\006\000\000WAVE' # RIFF size 1650
    printf 'fmt \022\000\000\000\007\000\002\000\100\037\000\000\200\076\000\000\002\000\010\000\000\000' # mu-law, 2 channels, 8000 Hz, 128 kb/s
    printf 'fact\004\000\000\000\100\006\000\000' # 1600 samples instead of 800
    printf 'data\100\006\000\000' # 1600 bytes
    dd if=/dev/zero bs=1600 count=1 2>/dev/null
} > "$media" || exit 99
analyze -f "Audio;%Duration%|%BitRate%|%SamplingCount%" "$media" "$output"
result=$(cat "$output")
[ "$result" = "100|128000|800" ] || fail "Audio is $result"
