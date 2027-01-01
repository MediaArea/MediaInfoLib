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

macosx_version_min="10.9"

artifact="MediaInfo_DLL_${version}_Mac_x86_64+arm64"

#-----------------------------------------------------------------------
# Clean
rm -fr "${release_directory}/MediaInfoLib"
rm -f "${release_directory}/${artifact}.tar.bz2"
rm -f "${release_directory}/${artifact}.tar.xz"

#-----------------------------------------------------------------------
# Build
pushd "${release_directory}/../.."
    ./SO_Compile.sh --enable-arch-x86_64 --enable-arch-arm64 --with-macosx-version-min="${macosx_version_min}"
popd

dylib="${release_directory}/../Project/GNU/Library/.libs/libmediainfo.0.dylib"
architectures="$(lipo -archs "${dylib}")"
case " ${architectures} " in
    *" x86_64 "*) ;;
    *)
        echo "error: ${dylib} has no x86_64 architecture" >&2
        exit 1
        ;;
esac
case " ${architectures} " in
    *" arm64 "*) ;;
    *)
        echo "error: ${dylib} has no arm64 architecture" >&2
        exit 1
        ;;
esac

#-----------------------------------------------------------------------
# Package
pushd "${release_directory}"
    mkdir MediaInfoLib
    pushd MediaInfoLib
        cp "${dylib}" libmediainfo.0.dylib
        ln -s libmediainfo.0.dylib libmediainfo.dylib
        if [ -n "${MACOS_CODESIGN_IDENTITY}" ] ; then
            codesign --force --options runtime --timestamp --sign "Developer ID Application: ${MACOS_CODESIGN_IDENTITY}" libmediainfo.dylib
        fi
    popd
    cp "${release_directory}/../License.html" MediaInfoLib
    cp "${release_directory}/../History_DLL.txt" MediaInfoLib/History.txt
    cp "${release_directory}/../Changes.txt" MediaInfoLib
    cp "${release_directory}/ReadMe_DLL_Mac.txt" MediaInfoLib/ReadMe.txt
    mkdir MediaInfoLib/Developpers
    cp "${release_directory}/../Source/Doc/Documentation.html" MediaInfoLib/Developpers
    cp -r "${release_directory}/../Doc" MediaInfoLib/Developpers
    mkdir MediaInfoLib/Developpers/Source
    cp -r "${release_directory}/../Source/Example" MediaInfoLib/Developpers/Source
    mkdir -p MediaInfoLib/Developpers/Include/MediaInfo
    cp "${release_directory}/../Source/MediaInfo/MediaInfo.h" MediaInfoLib/Developpers/Include/MediaInfo
    cp "${release_directory}/../Source/MediaInfo/MediaInfo_Const.h" MediaInfoLib/Developpers/Include/MediaInfo
    cp "${release_directory}/../Source/MediaInfo/MediaInfo_Events.h" MediaInfoLib/Developpers/Include/MediaInfo
    cp "${release_directory}/../Source/MediaInfo/MediaInfoList.h" MediaInfoLib/Developpers/Include/MediaInfo
    mkdir -p MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.h" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL_Static.h" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.cs" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.JNA.java" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.JNI.java" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.JNative.java" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.py" MediaInfoLib/Developpers/Include/MediaInfoDLL
    cp "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL3.py" MediaInfoLib/Developpers/Include/MediaInfoDLL

    BZIP=-9 tar -cjf "${artifact}.tar.bz2" MediaInfoLib
    XZ_OPT=-9e tar -cJf "${artifact}.tar.xz" MediaInfoLib
popd
