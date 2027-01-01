#!/usr/bin/env bash
# 构建某个内核版本的 exploit（对应 src/blobs/t<ver>.bin）
# 用法: ./build.sh 198            # 只编 ports/198 -> ../../blobs/t198.bin 等价产物
#       ./build.sh 198 --install  # 顺便写回 src/blobs/t198.bin
set -euo pipefail
VER="${1:?usage: $0 <66|101|136|168|198|209|209k|226|236> [--install]}"
HERE="$(cd "$(dirname "$0")" && pwd)"
NDK="${NDK:-/data/android-ndk-r29}"
API="${API:-30}"
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
CXX="$BIN/aarch64-linux-android${API}-clang++"
STRIP="$BIN/llvm-strip"

case "$VER" in
  66)          ENTRY=root066.cpp ;;
  101)         ENTRY=root101.cpp ;;
  136|168|198) ENTRY=root198v22.cpp ;;
  209)         ENTRY=root209.cpp ;;
  209k)        ENTRY=root209k.cpp ;;
  226)         ENTRY=root226.cpp ;;
  236)         ENTRY=root236.cpp ;;
  *) echo "unknown kernel version: $VER" >&2; exit 1 ;;
esac

P="$HERE/$VER"
OUT="$P/root$VER"
cd "$P"
"$CXX" -std=c++17 -O2 -fno-exceptions -fno-rtti -pthread \
    "$ENTRY" gl_util.cpp fdset.cpp sync.cpp kprobe_leak.cpp \
    cred_patch.cpp profile.cpp runner.cpp -o "$OUT"
[ -x "$STRIP" ] && "$STRIP" "$OUT"
echo "[+] $OUT"
if [ "${2:-}" = "--install" ]; then
    cp "$OUT" "$HERE/../../blobs/t$VER.bin"
    echo "[+] installed -> src/blobs/t$VER.bin"
fi
