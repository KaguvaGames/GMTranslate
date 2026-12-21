#!/bin/bash
# Compiles the extension to WebAssembly on the Mac (emsdk 4.0.15) and makes GMTranslate.js. From the laptop, Git Bash.
#     bash tools/web/build_wasm.sh
set -e
cd "$(dirname "$0")/../.."
bash tools/sync_mac.sh
cat > _dl/wasm_mac.sh <<'R'
source ~/tools/emsdk/emsdk_env.sh >/dev/null 2>&1
S=~/Github/GMTranslate/source/GMTranslate_gml/extensions/GMTranslate/source; O=~/gmtranslate_wasm; mkdir -p $O; cd $O; rm -f *.o *.wasm
INC="-I$S -I$S/src -I$S/src/native -I$S/src/core -I$S/code_gen"
F="-DNDEBUG -msimd128 -fno-exceptions -fno-rtti -fvisibility=hidden -ffunction-sections -fdata-sections"
ls $S/src/core/*.cpp $S/src/native/GMTranslate_native.cpp $S/src/web/tl_web.cpp $S/code_gen/native/*.cpp $S/code_gen/core/*.cpp > list
cat > cc.sh <<X
case "\$1" in *tl_kernels*|*tl_model*) O=-O3;; *) O=-Os;; esac
em++ -std=c++17 \$O $F -Wall -Wextra $INC -c "\$1" -o "\$(basename "\$1").o"
X
xargs -P 4 -n 1 bash cc.sh < list || exit 1
EXPORTS=$(grep -o '__EXT_NATIVE__[A-Za-z0-9_]*' $S/code_gen/native/GMTranslateInternal_exports.h | sort -u | sed 's/^/,_/' | tr -d '\n')
em++ -O2 $F *.o -o raw.wasm -sSTANDALONE_WASM --no-entry -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=4MB -sMAXIMUM_MEMORY=2GB -sSTACK_SIZE=1MB \
  -sEXPORTED_FUNCTIONS=_malloc,_free,_gtl_page_event,_gtl_page_broken,_gtl_worker_file,_gtl_worker_add,_gtl_worker_step$EXPORTS -sERROR_ON_UNDEFINED_SYMBOLS=0 -sFILESYSTEM=0 -Wl,--gc-sections || exit 1
$(find ~/tools/emsdk -name wasm-opt -type f | head -1) raw.wasm -o page.wasm --all-features -O2
ls -la page.wasm
R
scp -q _dl/wasm_mac.sh macmini:/tmp/gmtranslate_wasm_mac.sh
ssh macmini "~/tools/heavy.sh bash /tmp/gmtranslate_wasm_mac.sh </dev/null; echo EXIT \$?" 2>&1 | grep -v "^\*\*" | tee _dl/wasm.log | grep -E "error|warning|undefined|EXIT|page.wasm" | head -40
tail -1 _dl/wasm.log | grep -q "EXIT 0" || exit 1
scp -q macmini:gmtranslate_wasm/page.wasm _dl/ 2>/dev/null
python tools/web/make_web.py _dl/page.wasm
