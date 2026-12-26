#!/bin/sh
set -eu
: "${CHARLS_ROOT:?Set CHARLS_ROOT to the local CHARLS data folder}"
export CHARLS_ROOT
clang++ -DSMOKE -std=c++17 -O2 -fobjc-arc -Wno-deprecated-declarations -framework Cocoa -lsqlite3 -lz Main.mm -o /tmp/datapeek-smoke
if [ "${FOLDER_TEST:-}" = 1 ]; then exec /usr/bin/time -l /tmp/datapeek-smoke; fi
/usr/bin/time -l /tmp/datapeek-smoke "$CHARLS_ROOT/2011/data/extracted/main/demographic_background.dta"
