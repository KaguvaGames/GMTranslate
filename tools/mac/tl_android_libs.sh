#!/bin/bash
# Builds libGMTranslate.so for every Android ABI on a Mac, into AndroidSource/libs/<abi>/ (on Windows: tools/windows/tl_android_libs.ps1).
#     ANDROID_NDK_HOME=<NDK folder, r27 or newer> bash tools/mac/tl_android_libs.sh [ABIs]
cd "$(dirname "$0")/../../source/GMTranslate_gml/extensions/GMTranslate/source" || exit 1
export PATH="$HOME/tools/bin:$PATH"
[ -d "${ANDROID_NDK_HOME:-}" ] || { echo "ANDROID_NDK_HOME is not a folder"; exit 1; }
READELF=$(ls "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin/llvm-readelf | head -1)
for a in ${@:-arm64-v8a x86_64 armeabi-v7a}; do
    { cmake --preset "android-$a-release" && cmake --build --preset "android-$a-release" -j 6; } > "/tmp/gmtranslate_android_$a.log" 2>&1 \
        || { echo "BUILD FAILED ($a)"; grep -E "error|FAILED" "/tmp/gmtranslate_android_$a.log" | head -20; continue; }
    L=../AndroidSource/libs/$a/libGMTranslate.so
    echo "$a: $(stat -f %z "$L") bytes, pages $("$READELF" -lW "$L" | awk '/^ *LOAD/{print $NF}' | sort -u | tr '\n' ' '), private paths: $(strings - "$L" | grep -c '/Users/')"
    grep "warning: " "/tmp/gmtranslate_android_$a.log" | sort -u | head -5
    rm -rf "out/build/android-$a-release"
done
