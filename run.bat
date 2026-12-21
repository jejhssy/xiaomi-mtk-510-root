@echo off
chcp 936 >nul
cd /d "%~dp0"
adb push mi_pearl_root /data/local/tmp/
adb shell chmod 755 /data/local/tmp/mi_pearl_root
adb shell /data/local/tmp/mi_pearl_root %*
pause
