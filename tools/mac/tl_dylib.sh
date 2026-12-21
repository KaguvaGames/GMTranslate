#!/bin/bash
# Builds libGMTranslate.dylib for both kinds of Mac:  bash tools/mac/tl_dylib.sh [build folder]
set -u
export PATH="$HOME/tools/bin:$PATH"
EXT="$(cd "$(dirname "$0")/../../source/GMTranslate_gml/extensions/GMTranslate" && pwd)"
B="${1:-$HOME/gmtranslate_build/mac}"; mkdir -p "$B"
for A in arm64 x86_64; do
    cmake -G Ninja -S "$EXT/source" -B "$B/$A" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=$A -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 > "$B/$A.log" 2>&1 \
        && cmake --build "$B/$A" -j4 >> "$B/$A.log" 2>&1 || { echo "DYLIB BUILD FAILED ($A)"; grep -E "error" -A3 "$B/$A.log" | head -30; exit 1; }
    grep -E "warning: " "$B/$A.log" | sort -u | head -10
    strip -x -o "$B/$A.dylib" "$EXT/libGMTranslate.dylib" 2>/dev/null || exit 1
    rm "$EXT/libGMTranslate.dylib"; find "$B/$A" -name "libGMTranslate.dylib" -delete   # the next build must link and copy again
done
lipo -create "$B/arm64.dylib" "$B/x86_64.dylib" -output "$EXT/libGMTranslate.dylib" && codesign -f -s - "$EXT/libGMTranslate.dylib" 2>/dev/null
lipo -info "$EXT/libGMTranslate.dylib" | sed 's|.*/||'; ls -la "$EXT/libGMTranslate.dylib" | awk '{print $5}'
