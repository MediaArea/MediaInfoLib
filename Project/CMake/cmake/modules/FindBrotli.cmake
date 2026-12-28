# Copyright (c) MediaArea.net SARL. All Rights Reserved.
#
# Use of this source code is governed by a BSD-style license that can
# be found in the License.html file in the root of the source tree.

# Brotli decoder: BROTLI_FOUND, and if found BROTLI_INCLUDE_DIRS and BROTLI_LIBRARIES

include(FindPackageHandleStandardArgs)

set(_Brotli_Variables BROTLI_INCLUDE_DIR BROTLIDEC_LIBRARY BROTLICOMMON_LIBRARY)
find_path(BROTLI_INCLUDE_DIR NAMES brotli/decode.h)
find_library(BROTLIDEC_LIBRARY NAMES brotlidec)
find_library(BROTLICOMMON_LIBRARY NAMES brotlicommon)
mark_as_advanced(${_Brotli_Variables})

find_package_handle_standard_args(Brotli REQUIRED_VARS ${_Brotli_Variables})

if(BROTLI_FOUND)
  set(BROTLI_INCLUDE_DIRS "${BROTLI_INCLUDE_DIR}")
  set(BROTLI_LIBRARIES "${BROTLIDEC_LIBRARY}" "${BROTLICOMMON_LIBRARY}") # Order needed by static libraries
  include_directories("${BROTLI_INCLUDE_DIRS}")
endif()
