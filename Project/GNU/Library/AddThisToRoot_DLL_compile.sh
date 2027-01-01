#! /bin/sh

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

##################################################################

Parallel_Make () {
    local numprocs=1
    case $OS in
    'linux')
        numprocs=`grep -c ^processor /proc/cpuinfo 2>/dev/null`
        ;;
    'mac')
        if type sysctl &> /dev/null; then
            numprocs=`sysctl -n hw.ncpu`
        fi
        ;;
    #"solaris')
    #    on Solaris you need to use psrinfo -p instead
    #    ;;
    #'freebsd')
    #    ;;
    *) ;;
    esac
    if [ "$numprocs" = "" ] || [ "$numprocs" = "0" ]; then
        numprocs=1
    fi
   $Make -s -j$numprocs
}

##################################################################
# Init

Home=`pwd`
Make="make"
ZenLib_Options=""
Brotli_Options=""
Brotli_Libs=""

OS=$(uname -s)
# expr isn’t available on mac
if [ "$OS" = "Darwin" ]; then
    OS="mac"
# if the 5 first caracters of $OS equal "Linux"
elif [ "$(expr substr $OS 1 5)" = "Linux" ]; then
    OS="linux"
#elif [ "$(expr substr $OS 1 5)" = "SunOS" ]; then
#    OS="solaris"
#elif [ "$(expr substr $OS 1 7)" = "FreeBSD" ]; then
#    OS="freebsd"
fi

if [ "$1" = "--emscripten-lib" ]; then
    shift
    OS="emscripten"
    Make="emmake make"
    CFLAGS="$CFLAGS -Oz -s EMBIND_STD_STRING_IS_UTF8=1 -s DYNAMIC_EXECUTION=0"
    CXXFLAGS_JavaScript="$CXXFLAGS -s EMBIND_STD_STRING_IS_UTF8=1 -s DYNAMIC_EXECUTION=0 -fno-exceptions"
    CXXFLAGS="$CXXFLAGS_JavaScript -Oz"
    MediaInfoLib_CXXFLAGS="-I ../../../Source -I ../../../../ZenLib/Source -s USE_ZLIB=1 \
                           -DMEDIAINFO_ADVANCED_NO \
                           -DMEDIAINFO_MINIMAL_YES \
                           -DMEDIAINFO_EXPORT_YES \
                           -DMEDIAINFO_SEEK_YES \
                           -DMEDIAINFO_CONFORMANCE_YES \
                           -DMEDIAINFO_READER_NO \
                           -DMEDIAINFO_REFERENCES_NO"
    Brotli_Options="--without-brotli"
fi

##################################################################
# Brotli (Brotli-compressed boxes), from the brotli directory next to MediaInfoLib

if test -d "$Home/brotli"; then
    rm -rf "$Home/brotli/build"

    Brotli_CMake="cmake"
    Brotli_CMake_Options=""
    if [ "$OS" = "mac" ]; then
        Brotli_Architectures=""
        for arg in "$@" ; do
            case "$arg" in
            --enable-arch-*)
                Brotli_Architectures="${Brotli_Architectures:+${Brotli_Architectures};}${arg#--enable-arch-}"
                ;;
            --with-macosx-version-min=*)
                Brotli_CMake_Options="${Brotli_CMake_Options} -DCMAKE_OSX_DEPLOYMENT_TARGET=${arg#--with-macosx-version-min=}"
                ;;
            esac
        done
        if [ -n "$Brotli_Architectures" ]; then
            Brotli_CMake_Options="-DCMAKE_OSX_ARCHITECTURES=${Brotli_Architectures}${Brotli_CMake_Options}"
        fi
    fi
    if [ "$OS" = "emscripten" ]; then
        Brotli_CMake="emcmake cmake"
    fi

    $Brotli_CMake -S "$Home/brotli" -B "$Home/brotli/build" -DCMAKE_BUILD_TYPE=MinSizeRel -DBUILD_SHARED_LIBS=OFF -DBROTLI_BUILD_TOOLS=OFF -DBROTLI_DISABLE_TESTS=ON $Brotli_CMake_Options \
          -DCMAKE_INSTALL_PREFIX="$Home/brotli/build/output" -DCMAKE_INSTALL_LIBDIR=lib
    cmake --build "$Home/brotli/build" --target install
    if test -e "$Home/brotli/build/output/lib/libbrotlidec.a"; then
        Brotli_Options="--with-brotli"
        if [ "$OS" = "emscripten" ]; then
            # emconfigure replaces PKG_CONFIG_PATH with EM_PKG_CONFIG_PATH
            EM_PKG_CONFIG_PATH="$Home/brotli/build/output/lib/pkgconfig"
            export EM_PKG_CONFIG_PATH
            Brotli_Libs="$Home/brotli/build/output/lib/libbrotlidec.a $Home/brotli/build/output/lib/libbrotlicommon.a"
        else
            PKG_CONFIG_PATH="$Home/brotli/build/output/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
            export PKG_CONFIG_PATH
        fi
    else
        echo Problem while compiling Brotli
        exit 1
    fi
fi

##################################################################
# ZenLib

if test -e ZenLib/Project/GNU/Library/configure; then
    cd ZenLib/Project/GNU/Library/
    test -e Makefile && rm Makefile
    chmod +x configure

    if [ "$OS" = "emscripten" ]; then
        emconfigure ./configure --host=le32-unknown-nacl --disable-unicode --enable-static --disable-shared CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS"
    else
        ./configure --enable-static --disable-shared $ZenLib_Options $*
    fi
    if test -e Makefile; then
        make clean
        Parallel_Make
        if test -e libzen.la; then
            echo ZenLib compiled
        else
            echo Problem while compiling ZenLib
            exit
        fi
    else
        echo Problem while configuring ZenLib
        exit
    fi
else
    echo ZenLib directory is not found
    exit
fi
cd $Home

##################################################################
# MediaInfoLib

if test -e MediaInfoLib/Project/GNU/Library/configure; then
    cd MediaInfoLib/Project/GNU/Library/
    test -e Makefile && rm Makefile
    chmod +x configure
    if [ "$OS" = "emscripten" ]; then
        emconfigure ./configure --host=le32-unknown-nacl --enable-static --disable-shared --disable-dll $Brotli_Options $* CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS $MediaInfoLib_CXXFLAGS"
    else
        ./configure --enable-staticlibs --enable-shared --disable-static --with-libcurl=runtime --with-graphviz=runtime $Brotli_Options $MediaInfoLib_Options $*
    fi
    if test -e Makefile; then
        make clean
        Parallel_Make
        if test -e libmediainfo.la; then
            echo MediaInfoLib compiled
        else
            echo Problem while compiling MediaInfoLib
            exit
        fi
    else
        echo Problem while configuring MediaInfoLib
        exit
    fi
else
    echo MediaInfoLib directory is not found
    exit
fi
cd $Home

##################################################################
# JavaScript Interface
if [ "$OS" = "emscripten" ]; then
    cd MediaInfoLib/Project/GNU/Library/
    em++ $CXXFLAGS $MediaInfoLib_CXXFLAGS --bind -c ../../../Source/MediaInfoDLL/MediaInfoJS.cpp -o MediaInfoJS.o

    # asm.js: -O2, as with -Os or -Oz Emscripten 1.x removes the imports which are not used by the WebAssembly code before converting it to
    # asm.js, which then needs getTempRet0()
    em++ -s WASM=0 $CXXFLAGS_JavaScript -O2 $MediaInfoLib_CXXFLAGS -s TOTAL_MEMORY=134217728 -s NO_FILESYSTEM=1 -s MODULARIZE=1 --closure 0 \
         --bind MediaInfoJS.o .libs/libmediainfo.a ../../../../ZenLib/Project/GNU/Library/.libs/libzen.a $Brotli_Libs \
         --post-js ../../../Source/Resource/JavaScript/Post.js \
         -s EXPORT_NAME="'MediaInfoLib'" \
         -o MediaInfo.js

    em++ -s WASM=1 $CXXFLAGS $MediaInfoLib_CXXFLAGS -s TOTAL_MEMORY=33554432 -s ALLOW_MEMORY_GROWTH=1 -s NO_FILESYSTEM=1 -s MODULARIZE=1 --closure 0 \
         --bind MediaInfoJS.o .libs/libmediainfo.a ../../../../ZenLib/Project/GNU/Library/.libs/libzen.a $Brotli_Libs \
         --post-js ../../../Source/Resource/JavaScript/Post.js \
         -s EXPORT_NAME="'MediaInfoLib'" \
         -o MediaInfoWasm.js

    if test -e MediaInfo.js; then
        echo MediaInfoLib JavaScript interface compiled
    else
        echo Problem while compiling MediaInfoLib JavaScript interface
        exit
    fi

    echo "MediaInfoLib JavaScript interface is in MediaInfoLib/Project/GNU/Library"
    cd $Home
    exit
fi

##################################################################

echo "MediaInfo shared object is in MediaInfoLib/Project/GNU/Library/.libs"
echo "For installing ZenLib, cd ZenLib/Project/GNU/Library && make install"
echo "For installing MediaInfoLib, cd MediaInfoLib/Project/GNU/Library && make install"

unset -v Home ZenLib_Options JsOptions OS Brotli_Options Brotli_Libs
