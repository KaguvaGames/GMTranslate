#!/bin/bash
# Builds iOSSourceFromMac/GMTranslate.zip (xcframework: device arm64, simulator arm64 + x86_64) on a Mac:
#     bash tools/mac/tl_ios_lib.sh
# All of it becomes one object per processor whose hidden names are closed ("ld -r" does that), so nothing can clash with another extension.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; N=GMTranslate; EXT="$ROOT/source/${N}_gml/extensions/$N"; LOG="${TMPDIR:-/tmp}/tl_ios_lib.log"
export PATH="$HOME/tools/bin:$PATH" CMAKE_BUILD_PARALLEL_LEVEL=4
cd "$EXT/source" || exit 1
cmake --preset ios-xcframework-native-release > "$LOG" 2>&1 \
    && cmake --build out/build/ios-xcframework-native-release --config Release --target package_ios_xcframework >> "$LOG" 2>&1 \
    || { echo "XCFRAMEWORK FAILED"; grep -E "error" -A3 "$LOG" | head -40; tail -5 "$LOG"; exit 1; }
X="out/ios_xcframework/$N.xcframework"
merge() {   # <build folder> <configuration> <slice> <platform> <sdk>
    local libs arch parts="" v; libs=$(find "out/_xcbuild_ios/$1" -name "*.a" -path "*/$2/*" -not -path "*/build/*" | sort); v=$(xcrun --sdk $5 --show-sdk-version)
    echo "$1: $(echo "$libs" | xargs -n1 basename | tr '\n' ' ')"
    [ "$(echo "$libs" | wc -l)" -ge 1 ] || { echo "parts are missing in $1"; exit 1; }
    for arch in $(lipo -archs "$X/$3/lib$N.a"); do
        local one=""; mkdir -p out/merge; rm -f out/merge/$arch.*
        for l in $libs; do lipo "$l" -thin $arch -output out/merge/$arch.$(basename "$l") 2>/dev/null || cp "$l" out/merge/$arch.$(basename "$l"); one="$one out/merge/$arch.$(basename "$l")"; done
        xcrun --sdk $5 ld -r -arch $arch -platform_version $4 15.0 $v -exported_symbols_list out/merge/open.txt -all_load $one -o out/merge/$arch.o 2>&1 | grep -v "^ld: warning" | head
        [ -f out/merge/$arch.o ] || exit 1
        xcrun strip -S -x out/merge/$arch.o 2>/dev/null
        xcrun libtool -static -o out/merge/$arch.lib out/merge/$arch.o; parts="$parts out/merge/$arch.lib"
        echo "$arch: names that are open and don't belong to the extension: $(nm -gU out/merge/$arch.o | grep -vE "GMTranslate|__EXT_NATIVE__" | wc -l | tr -d ' ')"
    done
    lipo -create $parts -output "$X/$3/lib$N.a"; ls -la "$X/$3/lib$N.a" | awk '{print $5}'
    otool -l "$X/$3/lib$N.a" | grep minos | sort | uniq -c
}
mkdir -p out/merge; printf '%s\n' '_OBJC_CLASS_$_GMTranslate*' '_OBJC_METACLASS_$_GMTranslate*' '___EXT_NATIVE__*' > out/merge/open.txt
merge device Release-iphoneos ios-arm64 ios iphoneos
S=$(ls "$X" | grep simulator); merge sim Release-iphonesimulator "$S" ios-simulator iphonesimulator
mkdir -p "$EXT/iOSSourceFromMac"; rm -f "$EXT/iOSSourceFromMac/$N.zip"
(cd out/ios_xcframework && zip -q -r -y "$EXT/iOSSourceFromMac/$N.zip" "$N.xcframework"); ls -la "$EXT/iOSSourceFromMac"
