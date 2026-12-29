Import("env")

from pathlib import Path


MAX_FIRMWARE_BYTES = 2_000_000


def check_firmware_size(target, source, env):
    firmware = Path(str(target[0]))
    size = firmware.stat().st_size
    if size >= MAX_FIRMWARE_BYTES:
        raise RuntimeError(
            f"Firmware com {size} bytes excede o limite de "
            f"{MAX_FIRMWARE_BYTES} bytes para uso com M5Launcher"
        )
    print(
        f"Firmware: {size} / {MAX_FIRMWARE_BYTES} bytes "
        f"({MAX_FIRMWARE_BYTES - size} bytes livres)"
    )


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", check_firmware_size)
