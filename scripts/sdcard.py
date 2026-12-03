"""Check a Zephyr build and optionally stage a model-specific SD-card bundle."""

import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import sys

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "zephyr/scripts/dts/python-devicetree/src"))
from devicetree import dtlib

FIRMWARE_REF = "46c2fa49622d28b4d48f2c536f9693831b824f8f"
LINUX_REF = "0509e035d8a0b97252df818d154518845decc210"
MODELS = {
    "pi-zero": ("zero", "EM_ARM", 32, 0x8000, "bcm2708-rpi-zero.dtb"),
    "pi-zero-w": ("zero", "EM_ARM", 32, 0x8000, "bcm2708-rpi-zero-w.dtb"),
    "pi-zero-2-w": ("zero2w", "EM_AARCH64", 64, 0x200000, "bcm2710-rpi-zero-2-w.dtb"),
}
BOOT_FILES = ("bootcode.bin", "start.elf", "fixup.dat")


def check_gpio(tree, prop, pin, description):
    phandle, number, flags = struct.unpack(">III", prop.value)
    if tree.phandle2node[phandle] is not tree.label2node["gpio0"] or (number, flags) != (pin, 0):
        raise ValueError(f"Expected BCM{pin}, active high, for {description}")


def check_build(build, model, variant):
    template, machine, bits, address, _ = MODELS[model]
    if variant == "classic":
        template += "-classic"
    config = ROOT / f"sparkling_tree/boot/config-{template}.txt"
    settings = dict(
        line.split("=", 1)
        for line in config.read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    )
    if (
        settings["kernel"] != "zephyr.bin"
        or int(settings["kernel_address"], 0) != address
        or int(settings["arm_64bit"]) != (bits == 64)
        or int(settings["enable_uart"]) != (variant == "rgb")
    ):
        raise ValueError(f"{config.name} does not match {model}")

    with (build / "zephyr.elf").open("rb") as stream:
        elf = ELFFile(stream)
        if elf.elfclass != bits or elf["e_machine"] != machine:
            raise ValueError(f"Expected {bits}-bit {machine} ELF for {model}")
        load_addresses = [
            segment["p_paddr"] for segment in elf.iter_segments()
            if segment["p_type"] == "PT_LOAD" and segment["p_filesz"]
        ]
        if not load_addresses or min(load_addresses) != address:
            raise ValueError(f"Expected ELF load base {address:#x} for {model}")

    tree = dtlib.DT(str(build / "zephyr.dts"))
    if variant == "classic":
        leds = tree.get_node("classic-tree")
        expected = {"star": 2, **{f"led-{pin}": pin for pin in range(4, 28)}}
        if leds.props["compatible"].to_string() != "gpio-leds" or leds.nodes.keys() != expected.keys():
            raise ValueError("Expected a white star and all 24 classic red LEDs")
        for name, pin in expected.items():
            check_gpio(tree, leds.nodes[name].props["gpios"], pin, name)
        config_lines = (build / ".config").read_text().splitlines()
        for option in ("CONFIG_SERIAL", "CONFIG_CONSOLE", "CONFIG_UART_CONSOLE", "CONFIG_SPI", "CONFIG_I2C"):
            if f"{option}=y" in config_lines:
                raise ValueError(f"{option} occupies classic LED pins")
        if tree.label2node["uart1"].props["status"].to_string() != "disabled":
            raise ValueError("Mini-UART must be disabled")
    else:
        leds = tree.get_node("led-strip")
        if leds.props["chain-length"].to_num() != 25:
            raise ValueError("Expected 25 LEDs")
        for prop, pin in (("mosi-gpios", 12), ("clk-gpios", 25)):
            check_gpio(tree, leds.parent.props[prop], pin, prop)

    binary = build / "zephyr.bin"
    if not binary.stat().st_size:
        raise ValueError(f"{binary} is empty")
    return binary, config


def stage_package(output, firmware, sdk, model, variant, binary, config):
    card = output / "sdcard"
    dtb = MODELS[model][-1]
    files = {name: firmware / name for name in (*BOOT_FILES, dtb)}
    files.update({"zephyr.bin": binary, "config.txt": config})
    notices = {
        "LICENSE": ROOT / "LICENSE",
        "LICENCE.broadcom": firmware / "LICENCE.broadcom",
        "COPYING.linux": firmware / "COPYING.linux",
    }
    toolchain = "aarch64-zephyr-elf" if MODELS[model][2] == 64 else "arm-zephyr-eabi"
    picolibc = sdk / "gnu" / toolchain / "share/licenses/picolibc"
    notices["COPYING.picolibc"] = picolibc / "COPYING.picolibc"
    notices["COPYING.NEWLIB"] = picolibc / "COPYING.NEWLIB"
    for source in (*files.values(), *notices.values()):
        if not source.is_file() or source.stat().st_size == 0:
            raise ValueError(f"Missing or empty bundle input: {source}")
    if (firmware / dtb).read_bytes()[:4] != bytes.fromhex("d00dfeed"):
        raise ValueError(f"Invalid flattened device tree: {dtb}")

    card.mkdir(parents=True, exist_ok=False)
    for name, source in files.items():
        shutil.copyfile(source, card / name)
    for name, source in notices.items():
        shutil.copyfile(source, output / name)

    (output / "SOURCES.txt").write_text(
        f"Model: {model}\n"
        f"Tree: {variant}\n"
        "Copy the six files in sdcard/ to the root of the FAT32 boot partition.\n\n"
        f"Raspberry Pi firmware: https://github.com/raspberrypi/firmware/tree/{FIRMWARE_REF}/boot\n"
        f"DTB source: https://github.com/raspberrypi/linux/tree/{LINUX_REF}\n"
        "The corresponding Linux source archive is in the rpi-dtb-source artifact of this run.\n",
        encoding="utf-8",
    )
    with (output / "SHA256SUMS").open("w", encoding="utf-8") as checksums:
        for path in sorted(card.iterdir()):
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            checksums.write(f"{digest}  sdcard/{path.name}\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", choices=MODELS)
    parser.add_argument("build", type=Path, help="directory containing zephyr.elf, zephyr.bin and zephyr.dts")
    parser.add_argument("--tree", choices=("rgb", "classic"), default="rgb")
    parser.add_argument("--firmware", type=Path, help="directory of Raspberry Pi boot files and licenses")
    parser.add_argument("--output", type=Path, help="destination bundle directory")
    args = parser.parse_args()
    if (args.firmware is None) != (args.output is None):
        parser.error("--firmware and --output must be supplied together")
    sdk = os.environ.get("ZEPHYR_SDK_INSTALL_DIR")
    if args.output is not None and not sdk:
        parser.error("Set ZEPHYR_SDK_INSTALL_DIR to include the SDK library notices")
    try:
        binary, config = check_build(args.build, args.model, args.tree)
        if args.output is not None:
            stage_package(args.output, args.firmware, Path(sdk), args.model, args.tree, binary, config)
    except (OSError, ValueError, KeyError, struct.error, dtlib.DTError) as error:
        parser.exit(1, f"{args.model}: {error}\n")


if __name__ == "__main__":
    main()
