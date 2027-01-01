#!/bin/sh

##  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 #
 #  Use of this source code is governed by a BSD-style license that can
 #  be found in the License.html file in the root of the source tree.
 ##

PATH_SCRIPT=$(dirname "$0")
. "$PATH_SCRIPT/utils.sh"

if ! enabled company ; then
    exit 77 # Skip test
fi

# names of companies, models and software of small photos created in memory, with the expected fields in company.csv; if a change
# is wanted, company.csv is replaced by the table kept in the directory of the outputs

output=$("$PATH_SCRIPT/mil_company" "$PATH_SCRIPT/company.csv" "$TEMP_PATH/company.csv" 2>&1) || fail "fields different from company.csv" "$output"
