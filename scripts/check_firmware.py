"""After every build: refuses a firmware that could crash at start-up or write where it must not.

Run by PlatformIO (extra_scripts), or by hand: python scripts/check_firmware.py firmware.elf nm
"""
import subprocess
import sys


def check(elf, nm):
    names = {}
    for line in subprocess.run([nm, elf], capture_output=True, text=True, check=True).stdout.splitlines():
        part = line.split()
        if len(part) == 3:
            names[part[2]] = (int(part[0], 16), part[1])
    bad = []
    # Used while the flash can't be read: they must be in ROM or RAM.
    for f in ("memcpy", "memset", "memcmp", "memmove"):
        if f in names and names[f][0] >> 24 == 0x42:
            bad.append(f"{f} is in flash")
    # The other firmware's settings, its place in the boot data, and the crash screen.
    # (nvs_open_from_partition isn't listed: only nvs_open calls it, after its guard.)
    for f in ("__wrap_nvs_open", "__wrap_esp_partition_erase_range", "__wrap_panic_abort", "verifyRollbackLater"):
        if names.get(f, (0, ""))[1] != "T":
            bad.append(f"{f} is missing")
    # custom_sdkconfig in platformio.ini took effect. If not: delete .pio, .dummy,
    # CMakeLists.txt and sdkconfig*, and build again.
    for f in ("__wrap_mbedtls_ssl_setup", "__wrap_mbedtls_ssl_read"):
        if f not in names:
            bad.append(f"{f} is missing: the framework was built with other settings")
    if "esp_core_dump_write" in names:
        bad.append("the crash dump writer is linked: it would write to the shared flash")
    return bad


def after_build(source, target, env):
    if any(".dummy" in str(s) for s in source):
        return  # the framework is being built first, with a program that does nothing
    bad = check(str(target[0]), env.subst("$CC").replace("gcc", "nm"))
    for b in bad:
        print("Firmware check:", b)
    if bad:
        env.Exit(1)
    print("Firmware check: fine")


if "Import" in globals() or "SCons" in sys.modules:
    Import("env")  # noqa: F821
    env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", after_build)  # noqa: F821
elif __name__ == "__main__":
    problems = check(sys.argv[1], sys.argv[2])
    print("\n".join(problems) or "fine")
    sys.exit(bool(problems))
