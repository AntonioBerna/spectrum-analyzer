# spectrum-analyzer

[![CI](https://github.com/AntonioBerna/spectrum-analyzer/actions/workflows/ci.yml/badge.svg)](https://github.com/AntonioBerna/spectrum-analyzer/actions/workflows/ci.yml)
![GitHub License](https://img.shields.io/github/license/antonioberna/spectrum-analyzer)
![GitHub repo size](https://img.shields.io/github/repo-size/antonioberna/spectrum-analyzer)
![GitHub Created At](https://img.shields.io/github/created-at/antonioberna/spectrum-analyzer)

## Demo

https://github.com/user-attachments/assets/eb3b91cd-cf6a-4602-b6fd-9f211323806a

> [!TIP]
> For more information you can access the detailed [explanation of the real-time spectrum analyzer](https://github.com/AntonioBerna/spectrum-analyzer/blob/master/pdf/spectrum-analyzer.pdf). The file contains several technical aspects ranging from computer science, electronics to signal theory and embedded devices. P.S. For now the explanation is only in Italian.

## Requirements

The project requires the following components:

- the board in [`hardware/`](hardware/README.md), with an ESP32-H2 and a PDM MEMS microphone (IM69D128S)
- [ER-TFT019-1](https://www.buydisplay.com/full-viewing-angle-spi-1-9-inch-ips-tft-lcd-display-panel-170x320-st7789) display, a bare 1.9" IPS panel, 320x170, ST7789
- a USB-C cable, for power, programming and charging
- optionally a LiPo battery: read [how to choose it](hardware/README.md#battery) first

### Schematic

<p align="center">
    <img src=".github/imgs/schema-elettrico.png" width="800" />
</p>

### PCB

<p align="center">
    <img src=".github/imgs/pcb-3d.png" width="800" />
</p>

| Front | Back |
| --- | --- |
| <img src=".github/imgs/pcb-fronte.png" /> | <img src=".github/imgs/pcb-retro.png" /> |

### Case

| Closed | Open | Back |
| --- | --- | --- |
| <img src=".github/imgs/case.png" /> | <img src=".github/imgs/case-open.png" /> | <img src=".github/imgs/case-back.png" /> |

### Breadboard prototype

The first version, with ESP32 DevKit V1, KY-037 microphone and 128x64 OLED display. The current firmware does not run on it.

<p align="center">
    <img src=".github/imgs/schema-di-montaggio.png" width="800" />
</p>

> [!NOTE]
> You can find the Fritzing project file in the `.github/fritzing/` directory.

> [!WARNING]
> You need [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32h2/get-started/index.html) v6.0 or later. The PDF and the video still describe the breadboard prototype.

## Project structure

```
firmware/main/    firmware in C for ESP-IDF
  main.c          acquisition, FFT and drawing loop
  settings.h      pins and parameters
  dsp/            PDM filter and FFT
  ui/             bars
  drivers/        microphone and display of the board
firmware/tests/   tests that run on a computer, with a fake ESP-IDF
emulator/         emulator of the board, that runs the whole firmware
  src/
  tests/
hardware/         KiCad project of the board
  case/           Blender project of the case, and STL files to print
  tests/
pdf/              explanation, in Italian
```

## Mini docs

If you want to use the project, you need to clone the repository with the following command:

```
git clone https://github.com/AntonioBerna/spectrum-analyzer.git
```

Then activate the ESP-IDF environment (here with the `get_idf` alias), build the firmware and upload it to the board through its USB-C connector:

```
get_idf
cd firmware
idf.py -p PORT flash monitor
```

If you built the previous version in the same directory, delete `firmware/sdkconfig` and `firmware/build` first: they still select the ESP32.

## Emulator

You can run the firmware on your computer, without the board. All of `firmware/main` runs unchanged, drivers included; what it calls of ESP-IDF drives models of the hardware:

- **Microphone** (IM69D128S): sensitivity, noise, low-frequency roll-off, offset and overload of the datasheet, as a PDM stream at the clock set by the firmware. The sound comes from the microphone of the computer.
- **SoC** (ESP32-H2): DMA buffers that overflow, SPI transfers and computing time, so it draws about as many images per second as the board should.
- **Display** (ST7789): memory, rotation, byte order, inversion and backlight, in an SDL2 window.

You need a C compiler, `make` and SDL2 (`brew install sdl2` or `apt install libsdl2-dev`).

```
make -C emulator run
```

The microphone of the computer adds its own noise, and each computer has a different sensitivity: compare the bars with a sound level meter and correct `FULL_SCALE_LEVEL` in `emulator/src/sound.c`. In a quiet room the low bars still move: they show fans and traffic. The emulator does not run the RISC-V code, does not model the noise of the supply, and has not been compared with a real board yet.

> [!NOTE]
> On macOS the terminal needs the microphone permission (System Settings > Privacy & Security > Microphone), otherwise the input is silent.

## Tests

```
make -C firmware/tests test              # PDM filter, FFT, bars, drivers
make -C emulator test                    # emulated microphone against its datasheet, whole board, SDL2 side
python3 hardware/tests/test_hardware.py  # ERC, DRC, connections, pins of the firmware, production files (needs KiCad 10)
```

GitHub Actions runs them on Linux for each push to `master` and each pull request, and builds the firmware. No test runs on the real board.

A tag that starts with `v` also publishes a release, with the production files of the board and a single firmware image:

```
esptool --chip esp32h2 write-flash 0x0 spectrum-analyzer-esp32h2.bin
```
