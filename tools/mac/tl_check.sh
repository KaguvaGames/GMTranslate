#!/bin/bash
# Compiles the native library on the Mac, only to see the errors:  bash tools/mac/tl_check.sh
export PATH="$HOME/tools/bin:$PATH"
cd "$(dirname "$0")/../../source/GMTranslate_gml/extensions/GMTranslate/source"
touch src/*/*.cpp
cmake --preset macos-release > /tmp/tl_cmake.log 2>&1 && cmake --build --preset macos-release >> /tmp/tl_cmake.log 2>&1
grep -E "error|warning" -A4 /tmp/tl_cmake.log | head -${1:-60}
tail -3 /tmp/tl_cmake.log; ls -la ../libGMTranslate.dylib
