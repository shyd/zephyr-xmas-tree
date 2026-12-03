# Sparkling Tree für The Pi Hut 3D RGB Xmas Tree

Vorbereitete Zephyr-Anwendung: 24 zufällig funkelnde LEDs mit weichem Ausblenden,
dezentes grünes Grundlicht und eine dauerhaft goldene Spitze. Stand: 02.12.2026.

**Status:** Der eigenständige Effektcode ist auf dem Host geprüft. Der Zephyr-Build
für `rpi_zero_w` mit dem gepinnten PiZZa-Fork und SDK 1.0.1 war erfolgreich.
Boot und Ausgabe auf dem echten Pi Zero W mit aufgestecktem Baum stehen noch aus.

## Hardware und Ausgabe

Die Firmware steuert den **RGB-Baum mit 25 einzeln adressierbaren LEDs**. [The Pi Hut 3D RGB Xmas Tree](https://thepihut.com/products/3d-rgb-xmas-tree-for-raspberry-pi)

| Funktion | Wert |
| --- | --- |
| Daten / MOSI | BCM GPIO 12, physischer Header-Pin 32 |
| Takt | BCM GPIO 25, physischer Header-Pin 22 |
| LEDs | 25, APA102-kompatibles serielles Protokoll |
| Spitze | Index 3, also die vierte LED in der Kette |
| Zephyr-Ausgabe | `zephyr,spi-bitbang` + `apa,apa102` |
| SPI-Takt | 250 kHz angefordert; reale Frequenz durch Software-Overhead geringer |
| Frame-Abstand | 20 ms Zielwert, entsprechend maximal 50 Bildern/s |

Der Baum bleibt normal auf dem Pi aufgesteckt. Es sind keine zusätzlichen Leitungen
und kein Umbau auf Hardware-SPI vorgesehen. Pinbelegung und Frameformat stammen
aus dem Originaltreiber [1]; die Spitzenzuordnung aus dem alternativen Treiber [2].
Die Kompatibilität zum Zephyr-Treiber folgt aus diesem Protokollvergleich, nicht aus
einem bereits erfolgten Hardwaretest.

Der Originaltreiber überträgt bei jeder Änderung einer einzelnen LED die gesamte
Kette erneut. Außerdem liegen GPIO 12/25 außerhalb des üblichen SPI0-Pinpaars,
sodass gpiozero Software-SPI benutzt [1,3]. Python-`random()` allein ist daher keine
plausible Erklärung für die beobachtete Langsamkeit; genaue Laufzeitanteile wären
auf dem Pi zu messen. Dieses Projekt berechnet einen vollständigen Frame und sendet
ihn genau einmal. Auch unter Linux ließe sich derselbe Grundansatz umsetzen.

## Modell feststellen

Auf dem noch laufenden Raspberry Pi OS:

```bash
tr -d '\0' </proc/device-tree/model
```

| Pi-Modell | Zephyr-Basis dieses Projekts |
| --- | --- |
| Raspberry Pi Zero / Zero W, ARM1176 | Community-Fork `jetpax/zephyr`, Board `rpi_zero_w` [4] |
| Raspberry Pi Zero 2 W, Cortex-A53 | Aktueller Upstream, Board `rpi_zero_2w/bcm2710` [5] |

Der Name `rpi_zero_w` im Fork umfasst laut Boarddefinition auch den ursprünglichen
Zero ohne WLAN. Upstream-Zero-2-W ist derzeit als nicht aktiv gepflegt markiert.
Der beschriebene Build wurde für das Ziel `rpi_zero_w` geprüft.

## Dateien

- `app.overlay`: Software-SPI und APA102-Kette auf den vorhandenen Baum-Pins.
- `prj.conf`: GPIO-, SPI- und LED-Treiber.
- `src/main.c`: Zephyr-Ausgabe und zeitgesteuerte Frames.
- `src/sparkle.c`: unabhängiger C-Effekt, ohne Heap und ohne Float-Arithmetik.
- `src/sparkle.h`: Effektparameter und Zustandsstrukturen.
- `boot/config-zero.txt`: Boot-Konfiguration für den ursprünglichen Zero/Zero W.
- `boot/config-zero2w.txt`: Boot-Konfiguration für den Zero 2 W.

## Effekt einstellen

In `src/sparkle.h`:

| Parameter | Standard | Wirkung |
| --- | --- | --- |
| `TREE_BRIGHTNESS_PERCENT` | 30 | RGB-Kanäle aller LEDs einschließlich Spitze skalieren |
| `TREE_FRAME_MS` | 20 | Gewünschter Abstand zwischen Frames |
| `TREE_ATTACK_MS` | 40 | Schnelles Aufleuchten |
| `TREE_FADE_MIN_MS` / `MAX` | 180 / 420 | Zufällige Dauer des Ausblendens |
| `TREE_PAUSE_MIN_MS` / `MAX` | 700 / 2200 | Zufällige Pause pro LED |
| `TREE_STAR_INDEX` | 3 | Spitze, nullbasiert |
| `TREE_STAR_TEST` | 0 | Auf 1 setzen: ausschließlich Spitze anzeigen |

`gold`, `background` und `palette` stehen am Anfang von `src/sparkle.c`.
Gold ist als RGB `(255, 132, 0)` definiert und wird mit der Gesamt-Helligkeit skaliert.
Für einen ganz dunklen Hintergrund `background` auf `{0, 0, 0}` ändern.
Für ausschließlich warmes Funkeln kann die Palette auf warme Weiß- und Goldtöne
reduziert werden. Die Wiederholungen sind Pseudozufall; es ist keine Hardware-
Entropiequelle erforderlich.

Der Zephyr-APA102-Treiber setzt die globale LED-Helligkeit intern auf 31/31 [6].
Die Anwendung begrenzt daher die RGB-Werte. Außerdem überschreibt dieser Treiber
den übergebenen Frame beim Kodieren. `main.c` baut den separaten Sendepuffer vor
jedem Aufruf vollständig neu auf; die Effektzustände bleiben davon unberührt.

## Bauen

Für den vorgesehenen Raspberry Pi Zero W der ersten Generation wird die App als
`rpi_zero_w` aus dem Projektroot gebaut. Die [Anleitung im Projektroot](../README.md)
richtet den PiZZa-Workspace, die Python-Abhängigkeiten und das SDK lokal ein.
Für diese LED-Anwendung wird kein WLAN eingerichtet.

Der gemeinsame Overlay benutzt `mosi-gpios`, da der gepinnte PiZZa-Fork nur diesen
Namen kennt. Upstream akzeptiert ihn noch, meldet aber eine Deprecation-Warnung.
Für ein ausschließlich aktuelles Upstream-Projekt kann die Property in
`sdo-gpios` umbenannt werden [7]. Es wird weder MISO noch Chip Select benötigt.

## Klassische Baumvariante

`-DTREE_VARIANT=classic` baut die Firmware für den Bausatz mit 24 roten LEDs an BCM4 bis BCM27 und einer weißen Spitze an BCM2. Die Baumvariante wird beim Build oder über das passende SD-Paket gewählt. [The Pi Hut – Soldering Kit, SKU 102353](https://thepihut.com/products/3d-xmas-tree-for-raspberry-pi?variant=38284925265)

Die roten LEDs funkeln über einem schwachen Grundlicht. Die Software-PWM zielt auf 200 Hz und erlaubt gleichzeitig bis zu zwei rote LEDs plus die weiße Spitze. Beim ersten Start mit `-DTREE_STAR_TEST=1` prüfen, ob ausschließlich die Spitze leuchtet. Im Normalbetrieb Ausblenden, sichtbares Flimmern und den Spitzenstrom am Gerät prüfen.

Für ein manuell erstelltes klassisches SD-Paket die Vorlage [`config-zero-classic.txt`](boot/config-zero-classic.txt) oder [`config-zero2w-classic.txt`](boot/config-zero2w-classic.txt) als `config.txt` verwenden. Die Vorlage lässt die Mini-UART aus, damit BCM14 und BCM15 für LEDs verfügbar sind. Der klassische Zephyr-Build schaltet außerdem SPI und I²C ab.

## Booten

Für den **Pi Zero W der ersten Generation** eine separate microSD mit Master Boot Record (MBR) und einer FAT32-Partition vorbereiten. Beim Formatieren werden die bisherigen Daten der Karte gelöscht. Diese sechs Dateien gehören direkt ins Hauptverzeichnis der Partition.

| Datei auf der microSD | Herkunft |
| --- | --- |
| `bootcode.bin` | [Raspberry Pi Firmware: bootcode.bin][9] |
| `start.elf` | [Raspberry Pi Firmware: start.elf][10] |
| `fixup.dat` | [Raspberry Pi Firmware: fixup.dat][11] |
| `bcm2708-rpi-zero-w.dtb` | [Raspberry Pi Firmware: bcm2708-rpi-zero-w.dtb][12] |
| `zephyr.bin` | Build-Ausgabe `build/zero-w/zephyr/zephyr.bin` relativ zum Projektroot |
| `config.txt` | [`boot/config-zero.txt`](boot/config-zero.txt) unter diesem Namen kopieren |

Die vier Raspberry-Pi-Dateien stammen aus derselben Firmware-Revision. Die Karte auswerfen, in den Pi Zero W stecken und USB-Strom an **PWR IN** anschließen. Eine einzelne Bootpartition genügt.

Die Vorlage für den Zero W lädt `zephyr.bin` bei `0x8000`. Die Vorlage für den Zero 2 W gehört zum separaten 64-Bit-Target mit Ladeadresse `0x200000`.

Beim RGB-Baum läuft die Debug-Ausgabe über die Mini-UART, GPIO 14/15, 115200 8N1. Für einen
USB-UART-Adapter 3,3-V-Pegel verwenden. Dieses Projekt enthält keinen USB-CDC-
Stack; die USB-Konsole der kompletten PiZZa-Images ist hier daher nicht vorhanden.

## Grenzen und erster Hardwarecheck

- Host-Prüfung bestanden: C11-Kompilierung mit `-Wall -Wextra -Wpedantic -Werror`
  sowie 36.000 berechnete Frames mit mehreren Seeds, konstanter goldener Spitze,
  begrenzten RGB-Werten und Zeitstempeln über den 32-Bit-Uptime-Überlauf hinweg.
- Zephyr-Build für `rpi_zero_w` erfolgreich. Im generierten Devicetree sind
  BCM12 für Daten, BCM25 für Takt und 25 LEDs eingetragen.
- Boot und LED-Ausgabe am echten Pi stehen noch aus. Den Spitzenindex 3 und die
  tatsächliche Framerate am Baum prüfen.
- 50 Bilder/s sind ein Ziel, kein gemessener Leistungswert. Reine serielle
  Übertragung von 108 Bytes benötigt bei 250 kHz rechnerisch ca. 3,46 ms;
  Software-Overhead kommt hinzu. Verpasste Frame-Zeitpunkte werden übersprungen.
- Sinnvolle Erstprüfung: `TREE_STAR_TEST=1`, Spitze und Farbe kontrollieren,
  danach `TREE_STAR_TEST=0` und Funkeln prüfen.

## Quellen

[1]: https://github.com/ThePiHut/rgbxmastree/blob/master/tree.py
[2]: https://github.com/fangfufu/FastRGBChristmasTree/blob/master/tree.py
[3]: https://gpiozero.readthedocs.io/en/stable/api_spi.html
[4]: https://github.com/jetpax/PiZZa
[5]: https://docs.zephyrproject.org/latest/boards/raspberrypi/rpi_zero_2w/doc/index.html
[6]: https://github.com/zephyrproject-rtos/zephyr/blob/53892211b7071547e83b147ae385646d4c5a6392/drivers/led_strip/apa102.c
[7]: https://docs.zephyrproject.org/latest/build/dts/api/bindings/spi/zephyr,spi-bitbang.html
[8]: https://docs.zephyrproject.org/latest/develop/getting_started/index.html
[9]: https://github.com/raspberrypi/firmware/blob/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot/bootcode.bin
[10]: https://github.com/raspberrypi/firmware/blob/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot/start.elf
[11]: https://github.com/raspberrypi/firmware/blob/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot/fixup.dat
[12]: https://github.com/raspberrypi/firmware/blob/46c2fa49622d28b4d48f2c536f9693831b824f8f/boot/bcm2708-rpi-zero-w.dtb

1. [Originaltreiber und Pinbelegung][1]
2. [Alternativtreiber mit Spitzenindex][2]
3. [gpiozero: Hardware- und Software-SPI][3]
4. [PiZZa: Unterstützung des ursprünglichen Zero und Boot-Dateien][4]
5. [Upstream: Zero-2-W-Board und Bootvorgang][5]
6. [Zephyr-APA102-Treiber][6]
7. [Zephyr-SPI-Bitbang-Binding][7]
8. [Zephyr-Host-Vorbereitung][8]
