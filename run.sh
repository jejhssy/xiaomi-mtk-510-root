#!/bin/sh
# 一键：push 免密版并直接跑
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
adb push "$HERE/mi_pearl_root" /data/local/tmp/ >/dev/null
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root "$@"
