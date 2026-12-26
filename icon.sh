#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
mkdir "$dir/Peek.iconset"
clang -O2 -fobjc-arc -framework Cocoa Icon.m -o "$dir/draw"
"$dir/draw" "$dir/Peek.iconset"
iconutil -c icns "$dir/Peek.iconset" -o Peek.icns
cp "$dir/Peek.iconset/icon_256x256.png" Peek.png
