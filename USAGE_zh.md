# 小米 MTK 5.10 内核提权 mi_pearl_root 使用教程

版本：v1.2.1（CVE-2026-43499）
单文件工具 md5：`786736b8b802a7388ad7b72460a39ccf`

> **2026-12-21 更新**：修复 Redmi K50 Pro（matisse）5.10.209 无法提权的问题。
> 旧版 209k exploit 的硬件 perf 采样在 K50 Pro 上恒为 0（`samples=0`），卡在 KASLR slide 泄漏；
> 新版改用 `task/task_rename` tracepoint 泄漏 KASLR（失败再回退线性别名 + 硬件 perf），已实测提权成功。

## 支持范围

| 内核版本 | 设备/说明 |
|---|---|
| 5.10.101 | 按 `uname -r` 自动识别（同 136/226/236） |
| 5.10.136 / 168 / 198 | 小米 MTK 机型 |
| 5.10.209 | pearl（Redmi Note 12T Pro）A14/A15；**Redmi K50 Pro（代号 matisse）自动用专用 exploit**（2026-12-21 修复提权） |
| 5.10.226 / 236 | 小米 MTK 机型 |

> 工具默认自动识别：`uname -r` 判断内核版本；如果是 `5.10.209` 且
> `ro.product.device = matisse`，自动使用 K50 Pro 专用 209 exploit。
> Redmi K60（高通 5.10.236）不在这个包里，用单独的 `mi_k60_root`。

## 一、Windows（最简单）

1. 手机用 USB 连电脑，打开「开发者选项 → USB 调试」，手机上点允许调试。
2. 确认电脑有 adb（命令行能执行 `adb devices` 看到 device）。
3. 解压本文件夹，双击 `run.bat`。
4. 等 10~60 秒，看到类似下面就是成功：

```
[*] MTK root: target=209 (Redmi K50 Pro / matisse blob)
[*] starting exploit
[+] root ready:
uid=0(root) gid=0(root) groups=0(root) context=u:r:kernel:s0
Permissive
[+] done: adb shell su -c "cmd" works (this boot only)
```

之后在命令行里用：

```bat
adb shell su -c "id"
adb shell su -c "ls /data"
```

## 二、Linux / macOS / 手动 adb

```bash
adb push mi_pearl_root /data/local/tmp/
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root
```

或者用脚本一键（自动 push + 运行）：

```bash
./run.sh
```

## 三、参数

```
mi_pearl_root [--v 101|136|168|198|209|209k|226|236] [ksu]
```

- `101`：5.10.101（自动识别同上）
- `209`：pearl / K50 Pro（matisse 自动用 K50 Pro 专用 blob）

- 不带参数：自动识别内核 + 机型代号
- `--v 226`：手动指定内核版本（也支持 `--target` / `-t` / 直接写数字）
- `--v 209`：按代号自动在 pearl 209 / K50 Pro 209 之间选择
- `--v 209k`（或 `k50` / `k50pro` / `matisse`）：强制用 K50 Pro 209 exploit
- `ksu`：提权后再 late-load KernelSU，例如 `--v 209 ksu`

## 四、KernelSU（可选）

```bash
adb shell /data/local/tmp/mi_pearl_root ksu
```

- 会自动安装 KernelSU APK（已装则跳过）、推 `ksud`、提权后 `ksud late-load`
- 之后在手机 KernelSU 里：设置 → 打开 **SuCompat**，再用
  `adb shell /system/bin/su -c id`，弹窗点允许
- late-load 后 SELinux 会从 Permissive 回到 Enforcing，ghostlock 的 su 失效，
  改用 KernelSU 的 `/system/bin/su`

## 五、常见问题

- **一次没成功**：这个漏洞的 UAF 是一次性的，偶发内核 panic 重启。重启手机后再运行一次即可。
- **重启后 root 没了**：正常，临时 root 不持久化；重新运行一遍。
- **提权后黑屏**：可能只是自动灭屏（默认 60 秒），按电源键；或 root 下用 sendevent 亮屏。
- **adb 看不到设备**：检查 USB 调试授权、换数据线/接口、`adb kill-server` 后重试。
- **报 cannot detect kernel target**：内核不在支持列表，或手动 `--v` 指定。
- 日志：`/data/local/tmp/.pearl_root.log`（外壳）以及各 exploit 自己的日志（如 K50 Pro 是 `/data/local/tmp/r209k.log`）。

## 许可

GPL-3.0，exploit 骨架来自 Urey0219/ghostlock；KernelSU 组件来自 tiann/KernelSU。
详见 `README.md` 和 `LICENSE`。
