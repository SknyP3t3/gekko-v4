# GEKKO V4 hardware gallery

[Back to the firmware guide](../README.md) · [Board and pin reference](../HARDWARE.md)

## Inside the enclosure

![Overhead view of the open case, wired expansion module, OLED, USB-C port and detached lid](images/open-case.jpg)

The display sits between the upper expansion bay and the USB-C end of the case. The lid has a display window and two button pads. Four magnets hold the corners closed.

## Hardware anatomy

![Numbered diagram of the four corner magnets, upper module bay, OLED, USB-C and buttons, external antenna and magnetic lid](images/hardware-anatomy.jpg)

The diagram shows one enclosure configuration. Check your board revision and antenna before choosing a build. The expansion bay alone does not establish GPS support.

## Alternate firmware concepts

The two graphics below describe a broader product concept. Their feature labels refer to other firmware or proposed experiments. **Neither GEKKO build in this repository provides encrypted mesh chat, GPS sharing, voice calls or Meshtastic phone pairing.** Core disables LoRa and the experimental V4.2 profile is receive-only. The artwork does not establish transmit power or hardware validation.

- [View the off-grid mesh concept poster](images/mesh-concept.jpg)
- [View the original Meshtastic and voice concepts chart](images/alternate-firmware.png)

Use the [firmware comparison](../README.md#what-works-in-this-source-release) to choose a build.
