# Hardware gate and bring-up
Official [Heltec overview](https://wiki.heltec.org/docs/devices/open-source-hardware/esp32-series/lora-32/wifi-lora-32-v4/), [V4.2 datasheet pp. 8–12](https://resource.heltec.cn/download/WiFi_LoRa_32_V4/datasheet/WiFi_LoRa_32_V4.2.0.pdf), [V4.2 schematic](https://resource.heltec.cn/download/WiFi_LoRa_32_V4/Schematic/WiFi_LoRa_32_V4.2.pdf), [FEM truth table](https://github.com/HelTecAutomation/HeltecWiKi/blob/main/news/lna/lna.md).

Target ESP32-S3R2, 16 MB external flash, 2 MB quad PSRAM. USB-C native D−/D+ on GPIO19/20. RST drives CHIP_PU. Active-low PRG on GPIO0 is also a ROM boot strap. No assumed COM number. The flash size and reported chip alone cannot identify the PCB or antenna variant.

| Circuit | V4.2 connections and assumptions |
|---|---|
| OLED | SSD1315 128×64. SDA17 SCL18 reset21, Vext36 low. Probe 3C then 3D. Adafruit SSD1306 compatibility requires a visual test |
| SX1262 | CS8 SCK9 MOSI10 MISO11 RST12 BUSY13 DIO1 14. DIO2 controls CTX. FEM supply 7 and CSD 2 high for RX. Leave input-only CPS46 alone. TCXO 1.8 V is a driver assumption to verify. Never apply to another BOM without checking |
| Power | CN3165 charger, USB/solar input, LiPo connector. ADC enable37 high. Schematic R27/R28 390k/100k implies GPIO1 millivolts ×4.9. Datasheet footnote appears reversed. Confirm with meter before trusting. USB alone may produce misleading voltage. No current or charge measurement |
| GNSS | Reserve 34 and 38–42. No automatic module power |
| Sensors | Connect only a compatible 3.3 V SHT31 at 0x44/45 to the 17/18 bus with common ground. Probe uses SHT31 measurement commands at those addresses. Disconnect conflicting devices |
| Readers | No pins assigned. Edit include/expansion.h only after verifying available headers. PN532 I²C on Wire1 or SPI on HSPI or HSU on UART1. Match module switches, use 3.3 V logic, cross UART TX/RX. For RDM6300 use common ground and level-shift TX to 3.3 V before UART2 RX. Check default UART TX routing before enabling. Allowlist 4/5/6/33/47/48 excludes radio, USB, OLED, boot straps and GNSS. Confirm actual availability with attached accessories |
