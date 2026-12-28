# spectrum-analyzer

![GitHub License](https://img.shields.io/github/license/antonioberna/spectrum-analyzer)
![GitHub repo size](https://img.shields.io/github/repo-size/antonioberna/spectrum-analyzer)
![GitHub Created At](https://img.shields.io/github/created-at/antonioberna/spectrum-analyzer)

## Demo

https://github.com/user-attachments/assets/eb3b91cd-cf6a-4602-b6fd-9f211323806a

> [!TIP]
> For more information you can access the detailed [explanation of the real-time spectrum analyzer](https://github.com/AntonioBerna/spectrum-analyzer/blob/master/pdf/spectrum-analyzer.pdf). The file contains several technical aspects ranging from computer science, electronics to signal theory and embedded devices. P.S. For now the explanation is only in Italian.

## Requirements

The project requires the following components:

- ESP32 DevKit V1
- OLED Display 128x64
- KY-037 Microphone with LM393 Comparator

The following is the schematic of the project:

<p align="center">
    <img src=".github/imgs/schema-di-montaggio.png" width="800" />
</p>

> [!NOTE]
> You can find the Fritzing project file in the `.github/fritzing/` directory.

> [!WARNING]
> You need [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html) v6.0 or later. The PDF still describes the previous PlatformIO/Arduino firmware.

## Mini docs

If you want to use the project, you need to clone the repository with the following command:

```
git clone https://github.com/AntonioBerna/spectrum-analyzer.git
```

Then activate the ESP-IDF environment (here with the `get_idf` alias), build the firmware and upload it to the ESP32 DevKit V1:

```
get_idf
cd firmware
idf.py -p PORT flash monitor
```

## Simulator (SDL2)

You can run the same `app_main()` on your computer, without the ESP32: the system microphone replaces the KY-037 and an SDL2 window replaces the OLED display. You need a C++17 compiler, `make` and SDL2 (`brew install sdl2` or `apt install libsdl2-dev`).

```
make -C sim run
```

`make -C sim test` checks the spectrum of synthetic signals, without microphone or window.

> [!NOTE]
> On macOS the terminal needs the microphone permission (System Settings > Privacy & Security > Microphone), otherwise the input is silent.
