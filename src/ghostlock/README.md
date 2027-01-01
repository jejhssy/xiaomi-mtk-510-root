# exploit 源码（ghostlock 移植）

`ports/<内核版本>/` 是对应 `src/blobs/t<版本>.bin` 的完整源码，
直接来自对 **Urey0219/ghostlock**（GPL-3.0）的移植，改动：
每个内核版本的 `offsets.h` / `profile.cpp` / `kprobe_leak.cpp`（符号地址、结构偏移、
perf 返回点）+ `cred_patch.cpp`（SELinux 修复写法）+ `root*.cpp`（
drain、in-process root daemon、ns_install 挂 `/product/bin/su`）。

| 版本 | 目录 | 入口 | 产物 |
|---|---|---|---|
| 5.10.66 | `ports/066/` | `root066.cpp` | `t066.bin` |
| 5.10.101 | `ports/101/` | `root101.cpp` | `t101.bin` |
| 5.10.136 | `ports/136/` | `root198v22.cpp` | `t136.bin` |
| 5.10.168 | `ports/168/` | `root198v22.cpp` | `t168.bin` |
| 5.10.198 | `ports/198/` | `root198v22.cpp` | `t198.bin` |
| 5.10.209 | `ports/209/` | `root209m.cpp`（pearl 209 + K50 Pro 通用） | `t209.bin` |
| 5.10.226 | `ports/226/` | `root226.cpp` | `t226.bin` |
| 5.10.236 | `ports/236/` | `root236.cpp` | `t236.bin` |

（136/168/198 的入口文件名沿用移植时的 `root198v22.cpp`，内容各自带对应版本的 profile。）

## 构建

```bash
NDK=/data/android-ndk-r29 ./ports/build.sh 198            # 只编译
NDK=/data/android-ndk-r29 ./ports/build.sh 198 --install  # 编译并写回 src/blobs/t198.bin
```

用的就是 `build-aarch64.sh` 那套编译参数（aarch64 PIE，动态链接 libc++_shared，strip）。
重新编译的二进制和仓库里附带的 blob 不会逐字节相同（工具链/时间戳），功能一致。

## 支持工具

- `ns_install.c` → `src/blobs/ns.bin`：setns 进 adbd 的 mount ns，读 adbd 的 PATH，
  自动挑一个安全存在且为空的 PATH 目录（优先 `/product/bin`，跳过 `/system/bin`、`/apex/*`、
  含 `sh`/`toybox` 的目录）挂 tmpfs 并放入 `su`（无 `/product/bin` 的 MIUI13 也能用）
- `rsh.c` → `src/blobs/rsh.bin`：连 `/data/local/tmp/.root.sock` 的 root 客户端
- `src/su.sh` → `src/blobs/su.bin`：su 包装（走 rsh）
- `ksud` / `ksu.apk`：tiann/KernelSU v3.3.1 (32680) 官方发布件，原样打包
