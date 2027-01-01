# Xiaomi MTK 5.10 root (mi_pearl_root) — Usage Guide

CVE-2026-43499
Single-file tool md5: `bbe13d551017d718ff61d3b24431eaf1`

## Supported kernels

| Kernel | Device / notes |
|---|---|
| 5.10.66 / 101 | Auto-detected from `uname -r` (same as 136/226/236) |
| 5.10.136 / 168 / 198 | Xiaomi MTK devices |
| 5.10.209 | **Generic 209 for all 209 devices except K50 Pro** (pearl etc., A14/A15); Redmi K50 Pro (codename `matisse`) automatically switches to the dedicated 209k exploit |
| 5.10.226 / 236 | Xiaomi MTK devices |

> The tool auto-detects: kernel version comes from `uname -r`; if it is `5.10.209` and
> `ro.product.device = matisse`, the K50 Pro 209 exploit is used automatically.
> Redmi K60 (Qualcomm 5.10.236) is not in this package — use `mi_k60_root` from the separate repo.

## 1. Windows (easiest)

1. Connect the phone via USB, enable "Developer options -> USB debugging", and tap Allow on the phone.
2. Make sure adb works on the PC (`adb devices` shows a device).
3. Extract this folder and double-click `run.bat`.
4. Wait 10–60 seconds. Success looks like:

```
[*] MTK root: target=209 (Redmi K50 Pro / matisse blob)
[*] starting exploit
[+] root ready:
uid=0(root) gid=0(root) groups=0(root) context=u:r:kernel:s0
Permissive
[+] done: adb shell su -c "cmd" works (this boot only)
```

Then use it from a command prompt:

```bat
adb shell su -c "id"
adb shell su -c "ls /data"
```

## 2. Linux / macOS / manual adb

```bash
adb push mi_pearl_root /data/local/tmp/
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root
```

Or one-shot with the script (push + run):

```bash
./run.sh
```

## 3. Arguments

```
mi_pearl_root [--v 66|101|136|168|198|209|209k|226|236] [ksu]
```

- `66` / `101`: 5.10.66 / 5.10.101 (auto-detected as above)
- `209`: generic 5.10.209 (used by all 209 devices except K50 Pro; matisse auto-switches to 209k)
- No arguments: auto-detect kernel + device codename
- `--v 226`: force kernel version (also supports `--target` / `-t` / a bare number)
- `--v 209`: choose automatically between generic 209 / K50 Pro 209k by codename
- `--v 209k` (or `k50` / `k50pro` / `matisse`): force the K50 Pro 209 exploit
- `ksu`: also late-load KernelSU after escalation, e.g. `--v 209 ksu`

## 4. KernelSU (optional)

```bash
adb shell /data/local/tmp/mi_pearl_root ksu
```

- Installs the KernelSU APK automatically (skipped if installed), pushes `ksud`, and runs `ksud late-load` after escalation
- Afterwards, on the phone in KernelSU: Settings -> enable **SuCompat**, then run
  `adb shell /system/bin/su -c id` and tap Allow in the prompt
- After late-load SELinux returns from Permissive to Enforcing and the ghostlock `su` stops working;
  use KernelSU's `/system/bin/su` instead

## 5. FAQ

- **Didn't work the first time**: this UAF is one-shot; the kernel sometimes panics and reboots. Reboot and run again.
- **Root is gone after reboot**: expected — temporary root is not persistent; just run the tool again.
- **Black screen after escalation**: likely just the display timeout (60s default) — press the power button,
  or wake the screen as root with `sendevent`.
- **adb doesn't see the device**: check USB debugging authorization, try another cable/port, run `adb kill-server` and retry.
- **"cannot detect kernel target"**: the kernel isn't in the supported list, or specify it manually with `--v`.
- Logs: `/data/local/tmp/.pearl_root.log` (wrapper) plus each exploit's own log (e.g. `/data/local/tmp/r209k.log` for K50 Pro).

## License

GPL-3.0. Exploit skeleton from Urey0219/ghostlock; KernelSU components from tiann/KernelSU.
See `README.md` / `README_en.md` and `LICENSE`.
