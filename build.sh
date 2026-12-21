#!/usr/bin/env bash
# 构建单文件产物：mi_pearl_root
# 依赖 Android NDK（默认 /data/android-ndk-r29，可用 NDK=... 覆盖）
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
NDK="${NDK:-/data/android-ndk-r29}"
API="${API:-30}"
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
CC="$BIN/aarch64-linux-android${API}-clang"
STRIP="$BIN/llvm-strip"

if [ ! -x "$CC" ]; then
    echo "找不到编译器: $CC" >&2
    echo "设置 NDK=/path/to/android-ndk（含 toolchains/llvm/prebuilt/linux-x86_64）" >&2
    exit 1
fi

cd "$HERE/src"
"$CC" -O2 \
    -o "$HERE/mi_pearl_root" \
    mi_pearl_root.c blobs.S
[ -x "$STRIP" ] && "$STRIP" "$HERE/mi_pearl_root"

echo "[+] $HERE/mi_pearl_root"
ls -l "$HERE/mi_pearl_root"

# 可选小工具：root 下模拟点击/按键（轮询 /data/local/tmp/.tapcmd）
if [ "${WITH_TAPD:-0}" = "1" ]; then
    "$CC" -O2 -o "$HERE/tapd" tapd.c
    [ -x "$STRIP" ] && "$STRIP" "$HERE/tapd"
    echo "[+] $HERE/tapd"
fi
