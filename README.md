# Sparkling Tree auf dem Raspberry Pi Zero W

Die C-Firmware für den Raspberry Pi Zero W der ersten Generation läuft mit Zephyr RTOS aus dem PiZZa-Fork. Sie steuert 25 APA102-kompatible LEDs über Software-SPI. Die LEDs funkeln sanft, die Spitze leuchtet dauerhaft goldfarben. [The Pi Hut 3D RGB Xmas Tree](https://thepihut.com/products/3d-rgb-xmas-tree-for-raspberry-pi)

Effektcode, Devicetree-Overlay und Boot-Konfiguration liegen in [`sparkling_tree/`](sparkling_tree/README.md). Der Projektroot ist zugleich der PiZZa-Workspace.

## Workspace einrichten

Vorausgesetzt werden Python 3.13, Git, CMake, Ninja, der Device Tree Compiler (`dtc`) und `wget` für die SDK-Installation. Das Setup startet im Projektroot.

```bash
bash setup-pizza.sh
```

Das Skript legt `.venv/`, `.west/`, `zephyr/`, `.cache/` und `.tmp/` im Projektroot an. `requirements.txt` enthält `west`, `jsonschema` und `pyelftools`. Für die LED-App genügt der gepinnte PiZZa-Fork. Zusätzliche West-Module und WLAN-Firmware werden für diesen Build nicht benötigt.

## SDK und Build

Das passende Minimalpaket aus [Zephyr SDK 1.0.1](https://github.com/zephyrproject-rtos/sdk-ng/releases/tag/v1.0.1) im Projektroot als `zephyr-sdk-1.0.1/` entpacken und die ARM-Toolchain lokal installieren. Die Option `-t` installiert nur die gewünschte Toolchain. Für den Build wird das SDK explizit angegeben, eine globale CMake-Registrierung ist dafür unnötig.

```bash
export TMPDIR="$PWD/.tmp"
export XDG_CACHE_HOME="$PWD/.cache"
(cd zephyr-sdk-1.0.1 && ./setup.sh -t arm-zephyr-eabi)

. .venv/bin/activate
export ZEPHYR_BASE="$PWD/zephyr"
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
export ZEPHYR_SDK_INSTALL_DIR="$PWD/zephyr-sdk-1.0.1"
west build -b rpi_zero_w -s sparkling_tree -d build/zero-w -- \
  -DZEPHYR_MODULES="$ZEPHYR_BASE" \
  -DUSER_CACHE_DIR="$PWD/.cache/zephyr" \
  -DCMAKE_EXPORT_NO_PACKAGE_REGISTRY=ON
```

`ZEPHYR_MODULES` überschreibt die automatische Modulsuche. Zephyr überspringt sein Basisverzeichnis in dieser Liste, sodass auch bereits heruntergeladene Module beim Build nicht eingebunden werden.

Die erwartete Firmware liegt unter `build/zero-w/zephyr/zephyr.bin`. Vorbereitung der microSD und Spitzenprüfung stehen in der [App-Dokumentation](sparkling_tree/README.md#booten).

## Lizenz

Für den Projektcode gilt [Apache-2.0](LICENSE). Für die separat bezogenen Raspberry-Pi-Bootdateien gelten die Lizenzbedingungen der jeweiligen Datei. [Raspberry-Pi-Firmware](https://github.com/raspberrypi/firmware/tree/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot)
