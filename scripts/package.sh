#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export MACOSX_DEPLOYMENT_TARGET=13.3
export UNIVERSAL=1
sh build.sh
app="Data Peek.app"
bin="$app/Contents/MacOS/DataPeek"
lipo "$bin" -verify_arch arm64 x86_64
codesign --verify --deep --strict "$app"
"$bin" --cli --help
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p dist "$work/image"
ditto "$app" "$work/image/$app"
ln -s /Applications "$work/image/Applications"
dmg=dist/Data-Peek-macOS-universal.dmg
hdiutil create -quiet -ov -format UDZO -fs HFS+ -volname "Data Peek" -srcfolder "$work/image" "$dmg"
hdiutil verify "$dmg"
cd dist
shasum -a 256 "${dmg##*/}" > "${dmg##*/}.sha256"
shasum -a 256 -c "${dmg##*/}.sha256"
