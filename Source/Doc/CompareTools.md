# Comparison with FFmpeg and ExifTool

`compare_tools` analyzes a corpus of files with MediaInfoLib, FFmpeg (`ffprobe`)
and ExifTool, and lists the values which are different. The differences which
are intended are described, with their reasons, in a table, so only the ones to
check are listed.

| File in `Source/Tests` | Content |
| --- | --- |
| `CompareTools.cpp` | Program |
| `CompareTools_Names.csv` | Names of the other tools with the same meaning as the ones of MediaInfo |
| `CompareTools_Expected.csv` | Intended differences |

## Build

The program is built with the tests of the CMake project, the library is in it:

```bash
cmake -DBUILD_ZENLIB=ON -DMEDIAINFO_BUILD_TESTS=ON MediaInfoLib/Project/CMake
```

```bash
cmake --build . --target compare_tools
```

The tables are read in the directory of the sources each time the program runs,
so it is not built again after a change of them.

## Usage

```bash
./compare_tools fate-suite exiftool-images > report.csv
```

A path is a file or a directory. The report is on the standard output, it is a
table with the columns of `CompareTools_Expected.csv`. The count of differences
by field is on the standard error output.

| Option | Meaning |
| --- | --- |
| `--ffprobe=COMMAND`, `--exiftool=COMMAND` | Commands of the other tools, a tool is not used if its command is empty |
| `--mediainfo=COMMAND` | Command line version of MediaInfo, for testing it instead of the library, e.g. another version |
| `--config=FILE` | Other intended differences, in addition to the ones of `CompareTools_Expected.csv` |
| `--cache=DIRECTORY` | Keeps the outputs of FFmpeg and ExifTool, they depend on the version of the tool, on the size and on the date of the file |
| `--jobs=COUNT` | Count of files analyzed at the same time |
| `--expected` | Lists also the intended differences, with their reasons |
| `--unused` | Lists also the lines of the configuration which are not useful for these files |

A recent version of `ffprobe` is needed for the formats with groups of streams
(e.g. tiles of HEIF).

Each file is analyzed by the library in another process, so a crash or an
infinite loop (more than 120 seconds) is only a file without result. There is no
limit for the other tools, but the commands are given to the shell as they are,
so it can be added, e.g. `--ffprobe="timeout 120 ffprobe"`.

The exit code is 0 if there is no unexpected difference, 1 if there is at least
one (or a file without result), 2 if the comparison is not possible.

The configuration is for 3 public corpora:

- The FATE suite of FFmpeg, `make fate-rsync SAMPLES=fate-suite/` in its sources
- The test images of ExifTool, directory `t/images` of its sources
- The sample images of ExifTool, an archive per manufacturer of cameras on
  https://exiftool.org/sample_images.html (metadata of more than 7000 cameras,
  the images are reduced to 8x8 pixels)

## How values are compared

The outputs of FFmpeg and ExifTool are converted to the streams and to the names
of fields of the JSON output of MediaInfo, see the tables `FFmpeg_Tags` and
`ExifTool_Tags` in the program. Then, for each value of the other tool:

- The streams are associated by identifier, then by position in the container,
  then by order. A stream without corresponding one is listed as the field
  `Stream`.
- If the formats of the file are different, only the format is listed.
- Texts are compared without case, spaces and punctuation, languages by their
  code, dates with the precision of the less precise one, channel layouts
  without the order of the channels.
- Numbers have a tolerance by field, see the table `Numbers` in the program. The
  difference of the fields from which a field is computed is added to it, e.g.
  the one of the duration for a bit rate.
- A tag may have several values, or several fields of MediaInfo may have the
  same meaning: one common value is enough.
- The names of the cameras and of the applications may have more words with the
  other tool, e.g. the legal form of the company.
- A value shown only by MediaInfo is not listed, except a stream.
- Each file is analyzed alone, even if its name is a part of a sequence of
  images.

## Tables

They are CSV files with `;` as the separator and the names of the columns in the
first line. A line starting with `#` is a comment. The cells have patterns:

| Pattern | Meaning |
| --- | --- |
| `*` | Any text |
| `?` | Any character |
| `A\|B` | One pattern or the other one |
| `-` | No value |
| Empty cell | Anything |

The first line which corresponds to a value is used.

`CompareTools_Names.csv` has the names of the other tool, whatever is their
case, and the corresponding ones of MediaInfo:

```text
Tool;Field;Name;MediaInfo
FFmpeg;Format;matroska,webm;Matroska|WebM
ExifTool;Encoded_Hardware_CompanyName;Hewlett*Packard*;HP
```

`CompareTools_Expected.csv` has the intended differences:

| Column | Meaning |
| --- | --- |
| `File` | End of the path of the file |
| `Tool` | `FFmpeg` or `ExifTool` |
| `Stream` | `General`, `Video`, `Audio`, `Text`, `Image` or `Menu`, with its position if it is useful (`Audio #2`) |
| `Field` | Name of the field |
| `MediaInfo` | Value of MediaInfo |
| `Other` | Value of the other tool |
| `When` | Other values of MediaInfo, in the same stream, or in the file with the prefix `General.` |
| `Tolerance` | Maximum difference, as a value or as a percentage |
| `Reason` | Why this difference is intended, mandatory |

```text
File;Tool;Stream;Field;MediaInfo;Other;When;Tolerance;Reason
;ExifTool;Image;Width|Height;;;General.Format=EXR;;MediaInfo and FFmpeg show the size of the display window, ExifTool the one of the data window
;FFmpeg;Video;FrameCount;;;General.Format=AVC|HEVC|VVC & ScanType=Interlaced|MBAFF;;MediaInfo counts the frames, FFmpeg counts each field of a raw stream
```

## Handling a new difference

1. Find which tool is right, with the specification of the format and the content
   of the file (`mediainfo --Details=1` shows the meaning of each byte).
2. If MediaInfo is wrong, or if it does not show a value of a format it supports,
   it is not an intended difference: fix it, or keep it in the report.
3. If it is the same value with another name, add it to `CompareTools_Names.csv`.
4. Else copy the line of the report in `CompareTools_Expected.csv`, add the
   reason, and make the line as general as its reason: for a file if the reason
   is the content of this file, for a format if it is valid for this format.
