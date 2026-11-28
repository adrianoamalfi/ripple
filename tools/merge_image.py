"""PlatformIO post-build script (ESP32): one image to flash at offset 0.

The ESP32 needs a bootloader, a partition table and the app at different
offsets. The web installer and `esptool write_flash 0x0` want a single file, so
this merges them into <build dir>/firmware-full.bin.
"""
import os
import subprocess
import sys

Import("env")  # noqa: F821  (provided by PlatformIO / SCons)

BOOT_APP0 = 0xE000  # selects the first app slot; fixed by the Arduino core


def merge(source, target, env):  # noqa: ARG001
    build = env.subst("$BUILD_DIR")  # noqa: F821
    platform = env.PioPlatform()  # noqa: F821
    esptool = os.path.join(platform.get_package_dir("tool-esptoolpy"), "esptool.py")
    boot_app0 = os.path.join(platform.get_package_dir("framework-arduinoespressif32"), "tools", "partitions", "boot_app0.bin")
    out = os.path.join(build, "firmware-full.bin")
    cmd = [
        sys.executable, esptool, "--chip", "esp32", "merge_bin", "-o", out,
        "--flash_mode", env.BoardConfig().get("build.flash_mode", "dio"),  # noqa: F821
        "--flash_size", "4MB",
        "0x1000", os.path.join(build, "bootloader.bin"),
        "0x8000", os.path.join(build, "partitions.bin"),
        hex(BOOT_APP0), boot_app0,
        "0x10000", os.path.join(build, "firmware.bin"),
    ]
    subprocess.check_call(cmd)
    print("Merged image: %s" % out)


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge)  # noqa: F821
