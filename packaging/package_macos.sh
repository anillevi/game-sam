#!/usr/bin/env bash
set -euo pipefail

export PATH="/opt/homebrew/bin:$PATH"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

VERSION="1.0.0"
ARCH="$(uname -m)"
APP_NAME="SAW.app"
DIST="$ROOT/dist"
APP="$DIST/$APP_NAME"

echo "==> 1. Validating all 49 levels..."
python3 tools/validate_levels.py

echo "==> 2. Generating app icons..."
python3 packaging/generate_icon.py
ICONSET="$ROOT/packaging/SAW.iconset"
rm -rf "$ICONSET"
mkdir -p "$ICONSET"
for sz in 16 32 128 256; do
    sips -z $sz $sz packaging/icon_512.png --out "$ICONSET/icon_${sz}x${sz}.png" >/dev/null
    sz2=$((sz * 2))
    sips -z $sz2 $sz2 packaging/icon_512.png --out "$ICONSET/icon_${sz}x${sz}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o packaging/SAW.icns
rm -rf "$ICONSET"

echo "==> 3. Building Release binary..."
cmake -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release -j

echo "==> 4. Assembling standalone $APP_NAME..."
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$APP/Contents/Frameworks"
cp build-release/SAW "$APP/Contents/MacOS/SAW"
cp packaging/Info.plist "$APP/Contents/Info.plist"
cp packaging/SAW.icns "$APP/Contents/Resources/SAW.icns"
cp -R data "$APP/Contents/Resources/data"

# Bundle Homebrew libraylib so SAW.app runs on Macs without Homebrew installed
RAYLIB_DEP="$(otool -L "$APP/Contents/MacOS/SAW" | awk '/libraylib/{print $1}' | head -n 1 || true)"
if [[ -n "$RAYLIB_DEP" && -f "$RAYLIB_DEP" ]]; then
    REAL_DYLIB="$(readlink -f "$RAYLIB_DEP" 2>/dev/null || echo "$RAYLIB_DEP")"
    DYLIB_BASE="$(basename "$RAYLIB_DEP")"
    cp "$REAL_DYLIB" "$APP/Contents/Frameworks/$DYLIB_BASE"
    chmod 755 "$APP/Contents/Frameworks/$DYLIB_BASE"
    install_name_tool -id "@executable_path/../Frameworks/$DYLIB_BASE" "$APP/Contents/Frameworks/$DYLIB_BASE"
    install_name_tool -change "$RAYLIB_DEP" "@executable_path/../Frameworks/$DYLIB_BASE" "$APP/Contents/MacOS/SAW"
fi

echo "==> 5. Ad-hoc signing $APP_NAME..."
codesign --force --deep --sign - "$APP"

echo "==> 6. Creating drag-to-Applications DMG..."
DMG_STAGE="$DIST/dmg_stage"
rm -rf "$DMG_STAGE"
mkdir -p "$DMG_STAGE"
cp -R "$APP" "$DMG_STAGE/"
cp HOW_TO_PLAY.txt "$DMG_STAGE/"
ln -s /Applications "$DMG_STAGE/Applications"

DMG_OUT="$DIST/SAW-${VERSION}-macOS-${ARCH}.dmg"
rm -f "$DMG_OUT"
hdiutil create -volname "SAW - Sunila Agent Woman!" -srcfolder "$DMG_STAGE" -ov -format UDZO "$DMG_OUT" >/dev/null
rm -rf "$DMG_STAGE"

echo ""
echo "Done!"
ls -lh "$DMG_OUT"
