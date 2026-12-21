#!/bin/bash
# Copies the repo (without build outputs) to the Windows PC (C:\gmx\gmtranslate\GMTranslate).
# Usage: tools/sync_win.sh [script under tools/windows to run there, e.g. tl_build.ps1 or tl_task.ps1]
set -e
cd "$(dirname "$0")/../.."
TAR="$(cygpath -u "${TMP:-/tmp}")/gmtranslate_sync.tar"
tar cf "$TAR" --exclude=out --exclude=_dl --exclude='*.zip' --exclude='*.dylib' --exclude='*.so' --exclude=extra --exclude='*.dll' --exclude=iOSSourceFromMac GMTranslate
ssh windowspc 'if not exist C:\gmx\gmtranslate mkdir C:\gmx\gmtranslate' >/dev/null 2>&1
scp -q "$TAR" windowspc:C:/gmx/gmtranslate/gmtranslate.tar
ssh windowspc 'cd C:\gmx\gmtranslate && tar xf gmtranslate.tar' 2>/dev/null
[ -n "${1:-}" ] && ssh windowspc "powershell -NoProfile -ExecutionPolicy Bypass -File C:\gmx\gmtranslate\GMTranslate\tools\windows\\$1" 2>/dev/null \
  | grep -v '^\*\*\*\*\|^Windows PowerShell\|^Start time\|^Username\|^RunAs\|^Configuration\|^Machine\|^Host Application\|^Process ID\|^PS\|^BuildVersion\|^CLRVersion\|^WSManStack\|^SerializationVersion\|^Transcript\|^End time'
exit 0
