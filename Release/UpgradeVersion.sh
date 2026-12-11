#!/bin/bash

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

set -e # fail on any error

#-----------------------------------------------------------------------
# Usage
usage () {
    echo "Usage: ${0} [--zl-version version] version"
    exit 1
}

if [ "${#}" -lt 1 ]; then
    usage
fi

zl_version=""
version_new=""
while [ "${#}" -gt 0 ]; do
    case "${1}" in
        --zl-version)
            if [ "${#}" -lt 2 ]; then
                echo "Error: --zl-version requires a version"
                exit 1
            fi
            zl_version="${2}"
            shift 2
            ;;
        *)
            if [ -n "${version_new}" ]; then
                echo "Error: too many arguments"
                usage
            fi
            version_new="${1}"
            shift
            ;;
    esac
done

if [ -z "${version_new}" ]; then
    usage
fi

if ! [[ "${version_new}" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?(\.[0-9]+)?$ ]] ; then
    echo "Error: version must be in the format Major.Minor[.Build[.Patch]]"
    exit 1
fi

if [ -n "${zl_version}" ] && ! [[ "${zl_version}" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?(\.[0-9]+)?$ ]] ; then
    echo "Error: ZenLib version must be in the format Major.Minor[.Build[.Patch]]"
    exit 1
fi

#-----------------------------------------------------------------------
# Setup
release_directory="$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")"
version_new_major="$(echo "${version_new}" | cut -d. -f1)"
version_new_minor="$(echo "${version_new}" | cut -d. -f2)"
version_new_build="$(echo "${version_new}" | cut -d. -f3)"
version_new_patch="$(echo "${version_new}" | cut -d. -f4)"
version_old="$(<"${release_directory}/../Project/version.txt")"
version_old_major="$(echo "${version_old}" | cut -d. -f1)"
version_old_minor="$(echo "${version_old}" | cut -d. -f2)"
version_old_build="$(echo "${version_old}" | cut -d. -f3)"
version_old_patch="$(echo "${version_old}" | cut -d. -f4)"

#-----------------------------------------------------------------------
# Processing versions with dots
files_dot=(
    "${release_directory}/../Project/version.txt"
    "${release_directory}/../Source/MediaInfo/MediaInfo_Config.cpp"
    "${release_directory}/../Project/GNU/Library/configure.ac"
    "${release_directory}/../Project/Solaris/mkpkg"
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_i386.nsi"
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_x64.nsi"
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_ARM64.nsi"
)

for file in "${files_dot[@]}" ; do
   sed -i "s/${version_old//./\\.}/${version_new}/g" "${file}"
done

#-----------------------------------------------------------------------
# Processing rc version4
files_rc=(
    "${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL.rc"
    "${release_directory}/../Project/MSVC2022/Example/HowToUse.rc"
    "${release_directory}/../Project/MSVC2022/ShellExtension/MediaInfoShellExt.rc"
    "${release_directory}/../Project/MSVC2026/Example/HowToUse.rc"
    "${release_directory}/../Project/MSVC2026/ShellExtension/MediaInfoShellExt.rc"
)

for file in "${files_rc[@]}" ; do
    sed -i "s/${version_old_major}\.${version_old_minor}\.${version_old_build:-0}\.${version_old_patch:-0}/${version_new_major}.${version_new_minor}.${version_new_build:-0}.${version_new_patch:-0}/g" "${file}"
done

for file in "${files_rc[@]}" ; do
    sed -i "s/${version_old_major},${version_old_minor},${version_old_build:-0},${version_old_patch:-0}/${version_new_major},${version_new_minor},${version_new_build:-0},${version_new_patch:-0}/g" "${file}"
done

#-----------------------------------------------------------------------
# OBS packaging files (.spec, .dsc, PKGBUILD)
libmediainfo_spec="${release_directory}/../Project/OBS/libmediainfo.spec"
sed -i "s/%global libmediainfo_version\(\s\+\)[0-9.-]\+/%global libmediainfo_version\1${version_new}/" "${libmediainfo_spec}"
sed -i "s/%global libmediainfo_version_major\(\s\+\)[0-9]\+/%global libmediainfo_version_major\1${version_new_major}/" "${libmediainfo_spec}"
sed -i "s/%global libmediainfo_version_minor\(\s\+\)[0-9]\+/%global libmediainfo_version_minor\1${version_new_minor}/" "${libmediainfo_spec}"

libmediainfo_dsc="${release_directory}/../Project/OBS/libmediainfo.dsc"
sed -i "s/^Version: [0-9.-]\+/Version: ${version_new}-1/" "${libmediainfo_dsc}"
sed -i "s/^DEBTRANSFORM-TAR: libmediainfo_[0-9.-]\+\.tar\.xz/DEBTRANSFORM-TAR: libmediainfo_${version_new}.tar.xz/" "${libmediainfo_dsc}"

libmediainfo_pkgbuild="${release_directory}/../Project/OBS/PKGBUILD"
sed -i "s/^pkgver=[0-9.-]\+/pkgver=${version_new}/" "${libmediainfo_pkgbuild}"

#-----------------------------------------------------------------------
# CMake version components
cmake_lists="${release_directory}/../Project/CMake/CMakeLists.txt"
sed -i "s/set(MediaInfoLib_MAJOR_VERSION ${version_old_major})/set(MediaInfoLib_MAJOR_VERSION ${version_new_major})/" "${cmake_lists}"
sed -i "s/set(MediaInfoLib_MINOR_VERSION ${version_old_minor})/set(MediaInfoLib_MINOR_VERSION ${version_new_minor})/" "${cmake_lists}"
sed -i "s/set(MediaInfoLib_PATCH_VERSION ${version_old_build:-0})/set(MediaInfoLib_PATCH_VERSION ${version_new_build:-0})/" "${cmake_lists}"

#-----------------------------------------------------------------------
# Processing nsi VERSION4
files_nsi=(
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_i386.nsi"
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_x64.nsi"
    "${release_directory}/../Source/Install/MediaInfo_DLL_Windows_ARM64.nsi"
)

if [ -n "${version_new_patch}" ] ; then
    sed -i 's/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}[0-9.]*"/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}"/g' \
    "${files_nsi[@]}"
elif [ -n "${version_new_build}" ] ; then
    sed -i 's/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}[0-9.]*"/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}.0"/g' \
    "${files_nsi[@]}"
else
    sed -i 's/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}[0-9.]*"/!define PRODUCT_VERSION4 "${PRODUCT_VERSION}.0.0"/g' \
    "${files_nsi[@]}"
fi

#-----------------------------------------------------------------------
# Update Project/JavaScript/package.json (npm version must not have leading zeros)
js_major="$((10#${version_new_major}))"
js_minor="$((10#${version_new_minor}))"
js_build="$((10#${version_new_build:-0}))"
js_patch="$((10#${version_new_patch:-0}))"
if [ -n "${version_new_patch}" ] ; then
    js_version="${js_major}.${js_minor}.${js_build}-${js_patch}"
elif [ -n "${version_new_build}" ] ; then
    js_version="${js_major}.${js_minor}.${js_build}"
else
    js_version="${js_major}.${js_minor}"
fi
sed -i "s/\"version\": \"[0-9.-]\+\"/\"version\": \"${js_version}\"/" "${release_directory}/../Project/JavaScript/package.json"

#-----------------------------------------------------------------------
# Update Source/MediaInfoDLL/MediaInfoDLL-rs/Cargo.* (semver version, without
# leading zeros; a 2-component version gets a ".0" patch and a 4-component one
# uses the last component as pre-release identifier)
cargo_major="$((10#${version_new_major}))"
cargo_minor="$((10#${version_new_minor}))"
cargo_build="$((10#${version_new_build:-0}))"
cargo_patch="$((10#${version_new_patch:-0}))"
if [ -n "${version_new_patch}" ] ; then
    cargo_version="${cargo_major}.${cargo_minor}.${cargo_build}-${cargo_patch}"
elif [ -n "${version_new_build}" ] ; then
    cargo_version="${cargo_major}.${cargo_minor}.${cargo_build}"
else
    cargo_version="${cargo_major}.${cargo_minor}.0"
fi

cargo_toml="${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL-rs/Cargo.toml"
sed -i "s/^version = \"[0-9.-]*\"/version = \"${cargo_version}\"/" "${cargo_toml}"

cargo_lock="${release_directory}/../Source/MediaInfoDLL/MediaInfoDLL-rs/Cargo.lock"
sed -i "/^name = \"mediainfo-rs\"\$/{n;s/^version = .*/version = \"${cargo_version}\"/}" "${cargo_lock}"

#-----------------------------------------------------------------------
# Update changelogs
date_rfc2822="$(LC_ALL=C date -u -R)"
debian_changelog="${release_directory}/../debian/changelog"
cat - <<EOF > "${debian_changelog}.new"
libmediainfo (${version_new}-1) stable; urgency=medium

  * Update to version ${version_new}
  * See History_DLL.txt for more info

 -- MediaArea CI <info@mediaarea.net>  ${date_rfc2822}

EOF

sed -i "1e cat ${debian_changelog}.new" "${debian_changelog}"
rm -f "${debian_changelog}.new"

date_rpm="$(LC_ALL=C date -u '+%a %b %e %Y' | sed 's/  / /g')"
rpm_changelog="${release_directory}/../Project/OBS/libmediainfo.changes"
cat - <<EOF > "${rpm_changelog}.new"
* ${date_rpm} MediaArea CI <info@mediaarea.net> - ${version_new}
- Version ${version_new}
- See History_DLL.txt for more info

EOF

sed -i "1e cat ${rpm_changelog}.new" "${rpm_changelog}"
rm -f "${rpm_changelog}.new"

#-----------------------------------------------------------------------
# Update the required ZenLib version
if [ -n "${zl_version}" ] ; then
    zl_version_major="$(echo "${zl_version}" | cut -d. -f1)"
    zl_version_minor="$(echo "${zl_version}" | cut -d. -f2)"
    zl_version_release="$(echo "${zl_version}" | cut -d. -f3)"

    libmediainfo_spec="${release_directory}/../Project/OBS/libmediainfo.spec"
    sed -i "s/%global libzen_version\(\s\+\)[0-9.-]\+/%global libzen_version\1${zl_version}/" "${libmediainfo_spec}"
    sed -i "s/%global libzen_version_major\(\s\+\)[0-9]\+/%global libzen_version_major\1${zl_version_major:-0}/" "${libmediainfo_spec}"
    sed -i "s/%global libzen_version_minor\(\s\+\)[0-9]\+/%global libzen_version_minor\1${zl_version_minor:-0}/" "${libmediainfo_spec}"
    sed -i "s/%global libzen_version_release\(\s\+\)[0-9]\+/%global libzen_version_release\1${zl_version_release:-0}/" "${libmediainfo_spec}"

    sed -i "s/libzen-dev (>= [0-9.-]\+)/libzen-dev (>= ${zl_version})/" \
        "${release_directory}/../Project/OBS/libmediainfo.dsc"

    sed -i "s/libzen>=[0-9.-]\+/libzen>=${zl_version}/" \
        "${release_directory}/../Project/OBS/PKGBUILD"

    sed -i "s/libzen-dev (>= [0-9.-]\+)/libzen-dev (>= ${zl_version})/" \
        "${release_directory}/../debian/control"
    sed -i "s/libzen0v5 (>= [0-9.-]\+)/libzen0v5 (>= ${zl_version})/" \
        "${release_directory}/../debian/control"
fi
