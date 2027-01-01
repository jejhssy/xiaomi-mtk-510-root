# Xiaomi MTK 5.10 Kernel Privilege Escalation (Temporary Root)

[简体中文](README.md) | **English**

A one-shot root tool for Xiaomi **MediaTek** devices running a **5.10 kernel**.
Single file, no flashing, no bootloader unlock required.

Works on Xiaomi MTK 5.10 kernels in general (verified on multiple models and firmware builds),
not tied to a single device.

| Item | Details |
|---|---|
| Supported kernels | 5.10.66 / 101 / 136 / 168 / 198 / 209 (generic; K50 Pro `matisse` uses 209k) / 226 / 236 |
| Detection | Auto-detected from `uname -r`; can also be forced with `--v` |
| Root type | Temporary root, **lost on reboot** (BL locked + AVB, cannot be made persistent) |
| Bundled | `su` / `rsh` / `ns_install` / KernelSU (optional) |

## Repository layout

```
src/mi_pearl_root.c     Main program: pick kernel -> unpack the matching exploit -> run -> start su / optional KSU late-load
src/blobs.S             .incbin the binaries from blobs/ into the single-file executable
src/blobs/              Exploit + helper binaries per kernel version (build artifacts)
src/su.sh               su wrapper
src/tapd.c              Optional helper: simulate taps/keys as root
src/ghostlock/          Exploit source (per-kernel profiles, GPL-3.0)
build.sh                Build script (NDK)
mi_pearl_root           Prebuilt single-file binary
run.sh                  One-shot push + run
```

`src/blobs/ksu.apk` and `src/blobs/ksud.bin` are unmodified official KernelSU release files.

Exploit source lives in `src/ghostlock/ports/<version>/`; see `src/ghostlock/README.md` for build steps.

## Building from source

```bash
NDK=/data/android-ndk-r29 ./build.sh
```

Outputs `mi_pearl_root` (dynamically linked PIE, stripped). With `WITH_TAPD=1` it also builds `tapd`.

## Usage

```bash
adb push mi_pearl_root /data/local/tmp/
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root
```

Or use the bundled script (pushes and executes in one go):

```bash
./run.sh          # auto-detect kernel
./run.sh --v 226  # force a specific kernel version
```

On success you will see output like:

```
[*] target=226
[*] starting exploit
[+] root ready: uid=0(root) ... Permissive
```

Then:

```bash
adb shell su -c id
```

## Arguments

```
mi_pearl_root [--v 66|101|136|168|198|209|209k|226|236] [ksu]
```

- `--v`: force the kernel version; omit it for auto-detection (also accepts `--target` / `-t`, or a bare number such as `226`)
- `66` / `101`: kernel 5.10.66 / 5.10.101 (auto-detected from `uname -r` like 136/226/236, or force with `--v 66` / `--v 101`)
- `209` picks the right exploit for the same kernel build based on the device codename:
  `ro.product.device=matisse` (Redmi K50 Pro) uses the 209k blob, all other 209 devices use the generic 209 blob;
  `--v 209k` forces the K50 Pro build
- `ksu`: also late-load KernelSU after gaining root (omit for plain root)

## KernelSU

```bash
adb shell /data/local/tmp/mi_pearl_root --v 226 ksu
```

- Installs the KernelSU APK (skipped if already installed), pushes `ksud`, and runs `ksud late-load` after escalation
- Granting root is manual on the phone: open KernelSU -> Settings -> enable **SuCompat** ->
  run `adb shell /system/bin/su -c id` and tap Allow in the prompt
- late-load switches SELinux back to Enforcing
- You have to re-run it after every reboot

## Notes

- **For your own devices only.**
- Not persistent: root is gone after a reboot; just run it again.
- The UAF occasionally panics the kernel and reboots the device; simply run it again, no dirty state is left behind.
- If the screen goes black after gaining root, it may just be the display timeout (60s by default) — press the power button,
  or wake it as root:
  ```bash
  su -c 'sendevent /dev/input/event0 1 116 1; sendevent /dev/input/event0 0 0 0; \
         sendevent /dev/input/event0 1 116 0; sendevent /dev/input/event0 0 0 0'
  ```
- If `su` is not found: make sure the tool printed `uid=0`; after a KernelSU late-load the ghostlock `su` is gone —
  use `/system/bin/su` instead (requires SuCompat + granting permission); `/product/bin/su` may shadow it in `PATH`,
  so use the full path.

## Checksum

```
bbe13d551017d718ff61d3b24431eaf1  mi_pearl_root
```

## How it works

Exploits a use-after-free in futex PI (priority inheritance) to obtain uid 0 with full capabilities
without unlocking the bootloader, then fixes the SELinux state and patches creds via kernel writes.

## License & Credits

Released under the **GNU General Public License v3.0**, see `LICENSE`.

- Exploit skeleton from **Urey0219/ghostlock** (GPL-3.0). Source under `src/ghostlock/` is a port of it:
  keeps its futex PI UAF trigger and exploitation framework, adjusts symbol addresses / struct offsets /
  perf return sites per kernel version, and adds drain, an in-process root daemon, and `ns_install`
  to mount `/product/bin/su`.
- Vulnerability: **CVE-2026-43499** (Linux futex PI `remove_waiter()` use-after-free).
  Fixed by commit 3bfdc63 (Keenan Dong, merged by Thomas Gleixner); reported by Yuan Tan / Yifan Wu / Juefei Pu / Xin Liu.
- References:
  - `x-spy/CVE-2026-43499-popsicle` (kernelsnitch leaking `mm_struct`, su setns into adbd mount ns)
  - community tool `mi_mt6895_43499` (198 profile constant cross-checking, su daemon + socket design, `--target` arg style)
  - `dnlid/CVE-2026-43499` (`remove_waiter` disassembly comparison method)
- Bundled `ksud` / `ksu.apk` are official **tiann/KernelSU** v3.3.1 (32680) release files (GPL-3.0).
