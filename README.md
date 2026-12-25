# LoRa GPS Tracker

A LoRa GPS tracking system built on STM32F103C8T6 microcontrollers and SX1262 radios. It includes a custom GPS driver for an ATGM336H GPS module "drop-in ready" clone, and uses the SX1262 LoRa radio driver by NeutralSystem ([STM32_DX-LR20_LORA](https://github.com/NeutralSystem/STM32_DX-LR20_LORA)).

> **Status:** This project is still in progress. I'm currently waiting on parts to develop a battery power system for the transmitter, and then I plan on shipping the system on a custom PCB.

## Contents

- [How It Works](#how-it-works)
- [Hardware](#hardware)
- [Repository Layout](#repository-layout)
- [Build and Flash](#build-and-flash)
- [LoRa Configuration](#lora-configuration)
- [GPS Driver](#gps-driver)
- [LoRa Driver](#lora-driver)
- [Attribution](#attribution)

## How It Works

I merged the GPS and LoRa drivers under the `Build/` folder, where code is compiled based on a `-D role` value in the PlatformIO configuration. This role macro selects which parts of `main.cpp` are compiled depending on whether you're flashing the transmitter or receiver.

1. The **transmitter** receives raw data from the GPS module and validates it through the GPS driver.
2. It sends the unparsed raw sentence via LoRa to the receiver.
3. The **receiver** reconstructs the sentence, parses it with the GPS driver, and prints the coordinates and a Google Maps link over `Serial1`.

I haven't implemented any form of obfuscation over the data in transit yet, so I felt that for now keeping the fully parsed data with human-readable coordinates off the air was better than the alternative.

## Hardware

### MCU

According to the documentation, the board I built this project on is the STM32F103C8T6 with 64 kB of flash memory. However, since the STM32F103C8T6 shares a die with the STM32F103CB, it actually has 128 kB of flash, despite only being "officially rated" for 64 kB. In my `platformio.ini` configurations, I flash it as a `genericSTM32F103CB`, so I have access to that extra flash, but it isn't necessary, as the flashed code doesn't even come close to 64 kB.

The microcontroller and radio bundle can be found on AliExpress under "SX1262 LoRa Wireless Module 868MHz 915MHz 433 475MHz DX-LR30 22dBm 8KM Long Range SMD RF Module Power Supply".

### Peripherals

| Component | Details | Pins |
| --- | --- | --- |
| Radio | DX-LR20 module with SX1262 chip | SPI1: `NSS=PA4`, `RESET=PA3`, `BUSY=PA2`, `TXEN=PA0`, `RXEN=PA1` |
| GPS | ATGM336H clone, 9600 baud; supports GPS (US) and BeiDou (China) constellations | USART3: `PB10`/`PB11` |
| Debug/upload | 115200 baud | USART1 (USB-C port): `PA9`/`PA10` |

Radio pins are the ones on my specific dev board, if you're using a different hardware setup, you may need to adjust the pin mappings to match your module's documentation.

## Repository Layout

The repo contains three PlatformIO projects:

| Folder | Purpose |
| --- | --- |
| `GPS_Driver/` | GPS driver + standalone test sketch (manages UART communication, parses NMEA, prints lat/lon + Google Maps link over `Serial1`) |
| `STM32_DX-LR20_LORA_ADAPTED/` | LoRa driver + standalone test sketch (TX sends "hello world" every 5 s; RX prints received bytes), adapted from the SX1262 LoRa radio driver by NeutralSystem |
| `Build/` | The combined tracker: GPS + radio, selected by `-D role=1` (transmitter) or `-D role=2` (receiver) in `platformio.ini`. **Note:** This project imports the GPS and LoRa drivers as external libraries via `lib_extra_dirs`. |

Each project has its own `main.cpp` and `platformio.ini`. The `GPS_Driver/` and `STM32_DX-LR20_LORA_ADAPTED/` projects can be built and flashed independently for testing. `Build/` relies on these two libraries, linked as external code libraries in its `platformio.ini` file:

- `GPS_Driver/lib/ATGM336H_Clone_Module`
- `STM32_DX-LR20_LORA_ADAPTED/lib/SX1262_Custom`

**Building the standalone projects:** Use the `tx` or `rx` environment in their respective `platformio.ini` files. The standalone GPS Driver does not implement these flags.

**Building the combined tracker:** Use `pio run -e tx` or `pio run -e rx` in the `Build/` directory.

## Build and Flash

### Prerequisites

- **PlatformIO:** Install PlatformIO Core. I used VS Code as my IDE, so I also installed the PlatformIO extension. It will handle flashing the code.
- **USART3 handler:** In order to let my custom handler own USART3, delete `USART3_IRQHandler` from the `uart.c` file in PlatformIO's core.

### Configuration

**IMPORTANT:** The `upload_port` values below and in the preconfigured platform.ini files in the folders are examples. Adjust them to match your actual USB-Serial adapter ports. 

```ini
[env]
platform = ststm32
board = genericSTM32F103CB
framework = arduino
build_flags =
    -D ENABLE_HWSERIAL1
    -Wall
    -Wextra
upload_protocol = serial
monitor_speed = 115200

[env:tx]
upload_port = /dev/ttyUSB0
build_flags =
    ${env.build_flags}
    -D role=1

[env:rx]
upload_port = /dev/ttyUSB2
build_flags =
    ${env.build_flags}
    -D role=2
```

### Uploading

The board uses the serial bootloader:

1. Hold **RST**, click **KEY**, and then release **RST**.
2. Run the upload command for the board you're flashing:

   ```bash
   pio run -e tx -t upload   # transmitter
   pio run -e rx -t upload   # receiver
   ```

## LoRa Configuration

Both boards must match on every parameter. These are the defaults set in my code:

| Parameter | Value |
| --- | --- |
| Frequency | 913.125 MHz |
| Spreading Factor | SF9 |
| Bandwidth | 250 kHz |
| Coding Rate | 4/5 |
| Sync Word | `0x2B` |
| Preamble | 16 symbols |
| CRC | On |
| Header | Explicit |
| IQ | Normal |
| LDRO | Auto |
| TX Power | 14 dBm |

## GPS Driver

I wrote a driver for my ATGM336H GPS module clone in C++ and C, with manual UART configuration and a custom UART interrupt handler for the GPS data stream, a ring buffer, and checksum validation.

NMEA sentences are framed from the data stream and passed into a ring buffer, where they are stored until they can be processed. They are then validated with a checksum function and parsed from decimal minutes into decimal degrees. The small testing program reads this ring buffer to output the latitude and longitude through the `Serial1` interface, alongside a Google Maps link pinned to the coordinates.

This GPS module supports both the GPS (US) and BeiDou (China) constellations, and both are used to compute the output coordinate data. While the module provides various datasets such as altitude and speed, the current implementation only handles latitude and longitude.

Coordinates are stored as fixed-point `int32_t` (scaled by 10^7, ~1 cm precision) and formatted with integer-only conversion. There is no float `printf`, which saves ~10–15 KB of flash.

This driver, alongside a small testing program, can be found in the `GPS_Driver/` folder.

## LoRa Driver

I adapted the SX1262 driver from [NeutralSystem/STM32_DX-LR20_LORA](https://github.com/NeutralSystem/STM32_DX-LR20_LORA). This driver has so many features, and anyone interested in LoRa should definitely check it out. Out of the box, the driver was overkill for what I needed, so I adapted it by binning unnecessary capabilities and keeping only the LoRa TX/RX and configuration frameworks.

The driver, alongside a small testing program, can be found in the `STM32_DX-LR20_LORA_ADAPTED/` folder.

## Attribution

The SX1262 LoRa driver is adapted from [NeutralSystem/STM32_DX-LR20_LORA](https://github.com/NeutralSystem/STM32_DX-LR20_LORA), which is an open-source project available for personal and educational use. GFSK, chat, Meshtastic, scan, and terminal-shell code were removed; the LoRa TX/RX path, configuration setters, and standby/sleep were kept.