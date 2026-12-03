# Sparkling Tree auf dem Raspberry Pi Zero W

Die C-Firmware für den Raspberry Pi Zero W der ersten Generation läuft mit Zephyr RTOS aus dem PiZZa-Fork. Sie steuert 25 APA102-kompatible LEDs über Software-SPI. Die LEDs funkeln sanft, die Spitze leuchtet dauerhaft goldfarben. [The Pi Hut 3D RGB Xmas Tree](https://thepihut.com/products/3d-rgb-xmas-tree-for-raspberry-pi)

Die klassische Variante steuert 24 einzeln verdrahtete rote LEDs per Software-PWM. Die weiße Spitze leuchtet dauerhaft. [The Pi Hut 3D Xmas Tree – Soldering Kit, SKU 102353](https://thepihut.com/products/3d-xmas-tree-for-raspberry-pi?variant=38284925265)

Effektcode, Devicetree-Overlay und Boot-Konfiguration liegen in [`sparkling_tree/`](sparkling_tree/README.md). Der Projektroot ist zugleich der PiZZa-Workspace.

## SD-Paket aus GitHub Actions

Im Workflow **Raspberry Pi Zero SD cards** einen erfolgreichen Lauf für `main` oder einen manuellen Lauf öffnen. Unter **Artifacts** das Paket für das eigene Board laden:

| Raspberry Pi | RGB-Baum | Klassischer Baum |
| --- | --- | --- |
| Zero ohne WLAN | `sdcard-pi-zero` | `sdcard-pi-zero-classic` |
| Zero W (erste Generation) | `sdcard-pi-zero-w` | `sdcard-pi-zero-w-classic` |
| Zero 2 W | `sdcard-pi-zero-2-w` | `sdcard-pi-zero-2-w-classic` |

Das ZIP entpacken und die sechs Dateien **aus** `sdcard/` in das Hauptverzeichnis einer microSD mit Master Boot Record und FAT32 kopieren. Der Download enthält Prüfsummen und Lizenztexte neben `sdcard/`. Die Gerätebaum-Quellen liegen im Artefakt `rpi-dtb-source` desselben Laufs. Alle Artefakte bleiben sieben Tage verfügbar. Details zur Karte und zur ersten Inbetriebnahme stehen in der [Boot-Anleitung](sparkling_tree/README.md#booten).

Pull Requests prüfen beide Baumvarianten für ARM32 und ARM64. Der Zero und der Zero W teilen sich pro Variante den ARM32-Build und erhalten den jeweils passenden Boot-DTB. Der Zero 2 W erhält den ARM64-Build. Boot- und LED-Tests am echten Baum stehen aus.

## SD-Paket aus GitHub Packages

Erfolgreiche Läufe auf `main` veröffentlichen die sechs ZIPs zusätzlich als OCI-Paket unter `ghcr.io/shyd/zephyr-xmas-tree`. Jede Version trägt den Tag `<Artefaktname>-<vollständiger Commit-SHA>`. Im Beispiel steht `commit_sha` für den vollständigen SHA des gewünschten Laufs.

```bash
oras pull "ghcr.io/shyd/zephyr-xmas-tree:sdcard-pi-zero-w-classic-$commit_sha"
oras pull "ghcr.io/shyd/zephyr-xmas-tree:rpi-dtb-source-$commit_sha"
```

Der zweite Download enthält den zugehörigen Linux-Gerätebaum-Quellstand. Für private Pakete vor dem Download mit `oras login ghcr.io` anmelden. [ORAS CLI](https://oras.land/docs/installation/) · [GitHub Packages](https://github.com/shyd/zephyr-xmas-tree/packages)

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

Für den klassischen Baum im Build-Befehl `-d build/zero-w-classic` verwenden und nach `--` die Option `-DTREE_VARIANT=classic` ergänzen. Für einen Spitzen-Testbuild zusätzlich `-DTREE_STAR_TEST=1` setzen und ein separates Build-Verzeichnis wählen. [Klassische Baumvariante](sparkling_tree/README.md#klassische-baumvariante)

## Lizenz

Für den Projektcode gilt [Apache-2.0](LICENSE). Für die separat bezogenen Raspberry-Pi-Bootdateien gelten die Lizenzbedingungen der jeweiligen Datei. [Raspberry-Pi-Firmware](https://github.com/raspberrypi/firmware/tree/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot)
