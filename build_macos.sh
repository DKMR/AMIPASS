#!/usr/bin/env bash
# Build the native macOS GUI and wrap it in a minimal .app bundle.
# Requires the Xcode command-line tools (clang + the macOS SDK):  xcode-select --install
set -euo pipefail

APP="AMIPASS.app"
BIN="amipass"

echo "Compiling ${BIN} ..."
clang -fobjc-arc -O2 -Wall \
    decoder.c fwscan_common.c fwscan_posix.c main_macos.m \
    -framework Cocoa \
    -o "${BIN}"

echo "Assembling ${APP} ..."
rm -rf "${APP}"
mkdir -p "${APP}/Contents/MacOS"
cp "${BIN}" "${APP}/Contents/MacOS/${BIN}"

cat > "${APP}/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN"
 "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key>            <string>AMIPASS</string>
    <key>CFBundleDisplayName</key>     <string>AMIPASS</string>
    <key>CFBundleIdentifier</key>      <string>local.amipass</string>
    <key>CFBundleVersion</key>         <string>1.0</string>
    <key>CFBundleShortVersionString</key><string>1.0</string>
    <key>CFBundlePackageType</key>     <string>APPL</string>
    <key>CFBundleExecutable</key>      <string>${BIN}</string>
    <key>NSHighResolutionCapable</key> <true/>
    <key>LSMinimumSystemVersion</key>  <string>10.13</string>
</dict>
</plist>
PLIST

echo "Done."
echo "  Put the UEFIExtract binary in: ${APP}/Contents/MacOS/   (next to ${BIN})"
echo "  Run with:  open ${APP}    (or ./${APP}/Contents/MacOS/${BIN} from a terminal)"
