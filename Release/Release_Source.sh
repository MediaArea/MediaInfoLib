#!/bin/bash

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

set -e # fail on any error

#-----------------------------------------------------------------------
# Setup
release_directory="$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")"
version="$(<"${release_directory}/../Project/version.txt")"

temp_directory="$(mktemp -d)"
trap 'rm -rf -- "${temp_directory}"' EXIT

#-----------------------------------------------------------------------
# Source archives
pushd "${temp_directory}"
    mkdir MediaInfoLib
    cp -r "${release_directory}/.." MediaInfoLib

    # Remove what is not wanted
    rm -rf MediaInfoLib/.git*

    # Make source archives
    GZIP=-9 tar -cz --owner=root --group=root -f "libmediainfo_${version}.tar.gz" MediaInfoLib
    BZIP=-9 tar -cj --owner=root --group=root -f "libmediainfo_${version}.tar.bz2" MediaInfoLib
    XZ_OPT=-9e tar -cJ --owner=root --group=root -f "libmediainfo_${version}.tar.xz" MediaInfoLib
popd

#-----------------------------------------------------------------------
# Dependencies for the AllInclusive/FromSource archives
pushd "${temp_directory}"
    git clone --depth 1 https://github.com/MediaArea/brotli brotli

    # Brotli: C sources, project files and man pages only
    find brotli -mindepth 1 -maxdepth 1 ! -name c ! -name Project ! -name CMakeLists.txt ! -name LICENSE ! -name README.md ! -name docs ! -name scripts ! -name tests -exec rm -rf {} +
    rm -rf brotli/tests/testdata

    git clone --depth 1 https://github.com/MediaArea/zlib zlib
popd

#-----------------------------------------------------------------------
# Unix sources archive
pushd "${temp_directory}"
    mkdir MediaInfo_DLL_GNU_FromSource
    pushd MediaInfo_DLL_GNU_FromSource
        mkdir MediaInfoLib
        cp -r "${release_directory}/.." MediaInfoLib
        cp -r "${release_directory}/../../ZenLib" ZenLib
        cp -r "${temp_directory}/brotli" brotli

        # Script preparation
        mv MediaInfoLib/Project/GNU/Library/AddThisToRoot_DLL_compile.sh SO_Compile.sh
        chmod +x SO_Compile.sh
        chmod +x ZenLib/Project/GNU/Library/autogen.sh
        chmod +x MediaInfoLib/Project/GNU/Library/autogen.sh

        # Remove what is not wanted
        rm -rf MediaInfoLib/.git*
        rm -rf MediaInfoLib/debian
        rm -rf MediaInfoLib/Project/OBS
        rm -rf MediaInfoLib/Project/Solaris
        rm -rf MediaInfoLib/Project/MSCS2008 MediaInfoLib/Project/MSCS2010 MediaInfoLib/Project/MSJS MediaInfoLib/Project/MSVB MediaInfoLib/Project/MSVB2010
        rm -rf MediaInfoLib/Project/MSVC2022 MediaInfoLib/Project/MSVC2026
        rm -rf MediaInfoLib/Project/BCB MediaInfoLib/Project/Coverity MediaInfoLib/Project/Delphi MediaInfoLib/Project/Java MediaInfoLib/Project/NetBeans MediaInfoLib/Project/PureBasic
        mkdir -p Shared/Project/zlib
        mv MediaInfoLib/Project/zlib/Compile.sh Shared/Project/zlib
        rm -rf MediaInfoLib/Project/zlib

        rm -rf ZenLib/.git*
        rm -rf ZenLib/debian
        rm -rf ZenLib/Project/OBS
        rm -rf ZenLib/Project/BCB ZenLib/Project/Coverity
        rm -rf ZenLib/Project/MSVC2022 ZenLib/Project/MSVC2026
        rm -rf ZenLib/Source/Doc ZenLib/Source/Example

        # Autotools
        pushd ZenLib/Project/GNU/Library
            ./autogen.sh
        popd
        pushd MediaInfoLib/Project/GNU/Library
            ./autogen.sh
        popd

        # Doxygen
        pushd MediaInfoLib/Source/Doc
            doxygen
        popd
    popd

    # Make source archives
    GZIP=-9 tar -cz --owner=root --group=root -f "MediaInfo_DLL_${version}_GNU_FromSource.tar.gz" MediaInfo_DLL_GNU_FromSource
    BZIP=-9 tar -cj --owner=root --group=root -f "MediaInfo_DLL_${version}_GNU_FromSource.tar.bz2" MediaInfo_DLL_GNU_FromSource
    XZ_OPT=-9e tar -cJ --owner=root --group=root -f "MediaInfo_DLL_${version}_GNU_FromSource.tar.xz" MediaInfo_DLL_GNU_FromSource
popd

#-----------------------------------------------------------------------
# All inclusive archive (Windows)
pushd "${temp_directory}"
    mkdir libmediainfo_AllInclusive
    pushd libmediainfo_AllInclusive
        mkdir MediaInfoLib
        cp -r "${release_directory}/.." MediaInfoLib
        cp -r "${release_directory}/../../ZenLib" ZenLib
        cp -r "${temp_directory}/zlib" zlib
        cp -r "${temp_directory}/brotli" brotli

        # zlib project files from MediaInfoLib
        mv MediaInfoLib/Project/zlib/projects zlib
        rm -rf zlib/.git zlib/examples zlib/doc

        # Remove what is not wanted
        rm -rf MediaInfoLib/.git*
        rm -rf MediaInfoLib/debian
        rm -rf MediaInfoLib/Project/OBS
        rm -rf MediaInfoLib/Project/Solaris
        rm -rf MediaInfoLib/Project/zlib
        rm -rf ZenLib/.git*
        rm -rf ZenLib/debian
        rm -rf ZenLib/Project/OBS
        rm -rf ZenLib/Project/Solaris
    popd

    7za a -t7z -mx=9 -bd "libmediainfo_${version}_AllInclusive.7z" libmediainfo_AllInclusive
popd

#-----------------------------------------------------------------------
# Copy the source packages to the source directory
mkdir "${release_directory}/source"
cp "${temp_directory}/libmediainfo_${version}.tar.gz" "${release_directory}/source"
cp "${temp_directory}/libmediainfo_${version}.tar.bz2" "${release_directory}/source"
cp "${temp_directory}/libmediainfo_${version}.tar.xz" "${release_directory}/source"
cp "${temp_directory}/libmediainfo_${version}_AllInclusive.7z" "${release_directory}/source"
cp "${temp_directory}/MediaInfo_DLL_${version}_GNU_FromSource.tar.gz" "${release_directory}/source"
cp "${temp_directory}/MediaInfo_DLL_${version}_GNU_FromSource.tar.bz2" "${release_directory}/source"
cp "${temp_directory}/MediaInfo_DLL_${version}_GNU_FromSource.tar.xz" "${release_directory}/source"
