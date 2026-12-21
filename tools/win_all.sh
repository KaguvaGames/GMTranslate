#!/bin/bash
# Builds GMTranslate.dll on the Windows PC, brings it here, then runs the demo's autotest there and its screenshots back to _dl/.
cd "$(dirname "$0")/.."
bash tools/sync_win.sh tl_build.ps1 | grep -iE "error|warning|FAILED|GMTranslate.dll "
scp -q windowspc:C:/gmx/gmtranslate/GMTranslate/source/GMTranslate_gml/extensions/GMTranslate/GMTranslate.dll source/GMTranslate_gml/extensions/GMTranslate/ 2>/dev/null
bash tools/sync_win.sh tl_task.ps1 > _dl/win.log 2>&1
timeout 60 scp -q 'windowspc:C:/gmx/gmtranslate/work/out/gmtranslate_autotest_*' _dl/ 2>/dev/null
grep -v "^PASS\|^SUM" _dl/win.log
