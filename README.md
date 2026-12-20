# GEKKO · Heltec V4

An OLED workbench for the **Heltec WiFi LoRa 32 V4** with native USB telemetry, Wi-Fi and Bluetooth tools. This source release targets an ESP32-S3 with 16 MB flash and 2 MB quad PSRAM. It is independent of the V3 Pocket Lab firmware.

![GEKKO V4 in an open black enclosure with an external antenna and magnetic lid](docs/images/gekko-v4.jpg)

[Explore the enclosure](docs/Hardware-gallery.md) · [Check board compatibility](HARDWARE.md) · [Build Core](#build-core)

## What works in this source release

| Capability | Core | Experimental V4.2 |
| --- | --- | --- |
| OLED menus, Wi-Fi and BLE tools, USB telemetry | Included | Included |
| LoRa radio | Disabled | Receive only on matching hardware |
| Meshtastic chat, private channels and relaying | Not included | Not included |
| GPS position sharing, voice and phone messaging | Not included | Not included |

The enclosure can accommodate additional hardware. A module in the case does not enable its features in firmware. The [design artwork](docs/Hardware-gallery.md#alternate-firmware-concepts) shows ideas for other configurations.

## Choose a build

| PlatformIO environment | Purpose |
| --- | --- |
| `core` (default) | GEKKO 4.0 Core starts at WiFi Laboratory. LoRa, RF sampling and battery ADC are disabled. |
| `v42` | Experimental receive profile for the V4.2 high-power 915 MHz circuit only. Check [board assumptions](HARDWARE.md) first. |

The generic ESP32-S3 PlatformIO target uses explicit memory and USB settings. Check the actual PCB, antenna variant and memory before considering an upload. Neither profile has been verified on a physical board in this release. The private Talk pairing workflow is excluded. No working group key is supplied.

## Build Core

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html), open the repository root and run

```sh
pio run -e core
```

Find the application image at `.pio/build/core/firmware.bin`. To compile the experimental profile separately, use `pio run -e v42`. Neither command flashes a device. Keep a full private backup and verify USB recovery before any hardware changes.

## Test without a board

Use Windows Visual Studio 2022 Build Tools with C++ support for the first command. The second uses Python 3 and a simulated serial port.

```bat
test\run.cmd
python -B test\twin_test.py
```

## Read telemetry

For a board already running compatible firmware, install pyserial with `python -m pip install pyserial`. Run `python tools/twin.py --help` for options. Replace PORT with the verified serial port in `python tools/twin.py PORT telemetry`. Close other serial monitors first. Keep logs local and read [privacy guidance](SECURITY.md).
