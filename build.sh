#!/bin/sh
set -eu
cd "$(dirname "$0")"
app="Data Peek.app"
mkdir -p "$app/Contents/MacOS"
mkdir -p "$app/Contents/Resources"
if [ ! -f Peek.icns ] || [ Icon.m -nt Peek.icns ]; then sh icon.sh; fi
cp Peek.icns "$app/Contents/Resources/"
cp Info.plist "$app/Contents/"
set --
if [ "${UNIVERSAL:-0}" = 1 ]; then
  set -- -arch arm64 -arch x86_64
fi
clang++ "$@" -std=c++17 -O2 -fobjc-arc -Wno-deprecated-declarations -framework Cocoa -lsqlite3 -lz Main.mm -o "$app/Contents/MacOS/DataPeek"
codesign --force --sign - "$app"
