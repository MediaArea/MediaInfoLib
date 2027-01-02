#!/bin/sh

PATH_SCRIPT=$(dirname "$0")
. "$PATH_SCRIPT/utils.sh"

if ! enabled inform_quotes ; then
    exit 77 # Skip test
fi

# PCM 8-bit mono 8000 Hz, 1 byte of data
media="$TEMP_PATH/inform_quotes.wav"
output="$TEMP_PATH/output.txt"
{
    printf 'RIFF\045\000\000\000WAVE'
    printf 'fmt \020\000\000\000\001\000\001\000\100\037\000\000\100\037\000\000\001\000\010\000'
    printf 'data\001\000\000\000\200'
} > "$media" || exit 99
analyze -e ReadByHuman:0 -f 'General;{"Section":"General"}' "$media" "$output"
result=$(cat "$output")
[ "$result" = '{"Section":"General"}' ] || fail "Inform output is $result"
