# Xiaomi MTK 5.10 内核提权

小米联发科平台、**5.10 内核**设备的一次性 root 工具。单文件、无需刷机、无需解锁。

适用于所有小米 MTK 5.10 内核（已在多款机型和固件上验证），不针对某一机型。

| 项目 | 说明 |
|---|---|
| 支持内核 | 5.10.101（Redmi K50 rubens）/ 136 / 168 / 198 / 209（pearl A14/A15 + Redmi K50 Pro matisse）/ 226 / 236 |
| 识别方式 | 默认按 `uname -r` 自动判断，也可用 `--v` 手动指定 |
| root 类型 | 临时 root，**重启失效**（BL 锁 + AVB，无法持久化） |
| 附件 | 内嵌 su / rsh / ns_install / KernelSU（可选启用） |

## 仓库结构

```
src/mi_pearl_root.c     主程序：选内核 → 释放对应 exploit → 跑 → 起 su / 可选 late-load KSU
src/blobs.S             把 blobs/ 里的二进制 .incbin 进单文件
src/blobs/              各内核的 exploit 与支持工具（编译产物）
src/su.sh               su 包装
src/tapd.c              可选小工具：root 下模拟点击/按键
src/ghostlock/          exploit 源码（各内核版本 profile，GPL-3.0）
build.sh                构建脚本（NDK）
mi_pearl_root      构建好的单文件
run.sh             一键 push + 执行
```

`src/blobs/` 内的 `ksu.apk` 与 `ksud.bin` 是 KernelSU 官方发布件，原样打包未改动。

exploit 源码在 `src/ghostlock/ports/<版本>/`，构建方法见 `src/ghostlock/README.md`。

## 从源码构建

```bash
NDK=/data/android-ndk-r29 ./build.sh
```

输出 `mi_pearl_root`（动态链接 PIE，已 strip）。`WITH_TAPD=1` 会顺带编 `tapd`。

## 用法

```bash
adb push mi_pearl_root /data/local/tmp/
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root
```

或者用附带脚本一步到位（自动 push + 执行）：

```bash
./run.sh          # 自动识别内核
./run.sh --v 226  # 手动指定
```

提权成功会输出：

```
[*] target=226
[*] starting exploit
[+] root ready: uid=0(root) ... Permissive
```

之后即可：

```bash
adb shell su -c id
```

## 参数

```
mi_pearl_root [--v 101|136|168|198|209|209k|226|236] [ksu]
```

- `--v`：指定内核版本；省略则自动识别（也接受 `--target` / `-t`，或直接写版本号如 `226`）
- `101`：Redmi K50（rubens）MIUI 13 / Android 12，内核 `5.10.101-android12-9-00001-gf4c0e37dbcde-ab8596533`
  （也接受 `--v rubens`）
- `209` 按机型代号自动选择同内核构建对应的 exploit：`ro.product.device=matisse`（Redmi K50 Pro）
  用 K50 Pro 专用 blob（硬件 perf KASLR slide + 镜像映射），其余 209 机型用 pearl blob；
  也可 `--v 209k` 强制 K50 Pro 版本
- `ksu`：提权后顺带 late-load KernelSU（不带就是纯 root）

## KernelSU

```bash
adb shell /data/local/tmp/mi_pearl_root --v 226 ksu
```

- 自动安装 KernelSU APK（已装则跳过）、推 `ksud`、提权后 `ksud late-load`
- 之后授权只能在手机上点：打开 KernelSU → 设置里打开 **SuCompat** → `adb shell /system/bin/su -c id` 弹窗点允许
- late-load 会把 SELinux 切回 Enforcing
- 每次开机都要重新跑一次

## 注意事项

- **仅用于自己的设备。**
- 非持久化：重启后 root 消失，重新跑一遍即可。
- UAF 偶发内核 panic 导致重启，重跑即可，不会留下脏状态。
- 提权后若黑屏，可能只是灭屏（默认 60 秒），按电源键；或用 root 亮屏：
  ```bash
  su -c 'sendevent /dev/input/event0 1 116 1; sendevent /dev/input/event0 0 0 0; \
         sendevent /dev/input/event0 1 116 0; sendevent /dev/input/event0 0 0 0'
  ```
- `su` 找不到时：确认提权输出 `uid=0`；late-load KSU 后 ghostlock 的 su 失效，改用 `/system/bin/su`（需 SuCompat + 授权）；PATH 里 `/product/bin/su` 可能挡住，用完整路径。

## 校验

```
b2e348c706f9db6e3c3b04ec4707909b  mi_pearl_root
```

## 原理

通过 futex PI（priority inheritance）的 use-after-free，在免解锁前提下拿到 uid 0 与完整 capabilities，
再用内核态写入完成 SELinux 状态修正与 cred 提权。

## 许可与致谢

本项目以 **GNU General Public License v3.0** 发布，见 `LICENSE`。

- exploit 骨架来自 **Urey0219/ghostlock**（GPL-3.0）。`src/ghostlock/` 下的源码是它的移植：
  保留其 futex PI UAF 触发与利用框架，按各内核版本改符号地址/结构偏移/perf 返回点，
  并加入 drain、in-process root daemon、ns_install 挂 `/product/bin/su` 等改动。
- 漏洞：**CVE-2026-43499**（Linux futex PI `remove_waiter()` use-after-free）。
  修复提交 3bfdc63（Keenan Dong，Thomas Gleixner 合并）；报告者 Yuan Tan / Yifan Wu / Juefei Pu / Xin Liu。
- 思路参考：
  - `x-spy/CVE-2026-43499-popsicle`（kernelsnitch 泄漏 `mm_struct` 的方向、su setns 进 adbd mount ns）
  - 民间工具 `mi_mt6895_43499`（198 profile 常量交叉核对、su daemon + socket 形态、`--target` 参数形式）
  - `dnlid/CVE-2026-43499`（`remove_waiter` 反汇编对照法）
- 内嵌 `ksud` / `ksu.apk` 为 **tiann/KernelSU** v3.3.1 (32680) 官方发布件（GPL-3.0）。
