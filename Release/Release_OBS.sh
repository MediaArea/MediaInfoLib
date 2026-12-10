#!/bin/bash

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

# Fill Release/obs/ with the files to upload to the OBS repository
# (debtransform .dsc + RPM spec + PKGBUILD + debian files + source archive).
#
# Usage: Release_OBS.sh
# Run Release_Source.sh first (it creates Release/source/).

set -e # fail on any error

#-----------------------------------------------------------------------
# Setup
release_directory="$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")"
version="$(<"${release_directory}/../Project/version.txt")"

#-----------------------------------------------------------------------
# Create obs repository
mkdir "${release_directory}/obs"

cp "${release_directory}/../Project/OBS/libmediainfo.spec" "${release_directory}/obs/"
cp "${release_directory}/../Project/OBS/libmediainfo.changes" "${release_directory}/obs/"
cp "${release_directory}/../Project/OBS/libmediainfo.dsc" "${release_directory}/obs/"
cp "${release_directory}/../Project/OBS/PKGBUILD" "${release_directory}/obs/"

cp "${release_directory}/../debian/libmediainfo0v5.install" "${release_directory}/obs/debian.libmediainfo0v5.install"
cp "${release_directory}/../debian/libmediainfo0v5.symbols" "${release_directory}/obs/debian.libmediainfo0v5.symbols"
cp "${release_directory}/../debian/libmediainfo-dev.install" "${release_directory}/obs/debian.libmediainfo-dev.install"
cp "${release_directory}/../debian/libmediainfo-doc.docs" "${release_directory}/obs/debian.libmediainfo-doc.docs"
cp "${release_directory}/../debian/libmediainfo-doc.examples" "${release_directory}/obs/debian.libmediainfo-doc.examples"
cp "${release_directory}/../debian/python-mediainfodll.install" "${release_directory}/obs/debian.python-mediainfodll.install"
cp "${release_directory}/../debian/python3-mediainfodll.install" "${release_directory}/obs/debian.python3-mediainfodll.install"
cp "${release_directory}/../debian/autoreconf" "${release_directory}/obs/debian.autoreconf"
cp "${release_directory}/../debian/changelog" "${release_directory}/obs/debian.changelog"
cp "${release_directory}/../debian/compat" "${release_directory}/obs/debian.compat"
cp "${release_directory}/../debian/control" "${release_directory}/obs/debian.control"
cp "${release_directory}/../debian/copyright" "${release_directory}/obs/debian.copyright"
cp "${release_directory}/../debian/gbp.conf" "${release_directory}/obs/debian.gbp.conf"
cp "${release_directory}/../debian/rules" "${release_directory}/obs/debian.rules"
cp "${release_directory}/../debian/watch" "${release_directory}/obs/debian.watch"

cp "${release_directory}/source/libmediainfo_${version}.tar.xz" "${release_directory}/obs/"
