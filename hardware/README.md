# Spectrum Analyzer PCB

KiCad 10 project of the board: 62 x 40 mm, 4 layers (the inner ones are GND and 3.3 V planes). All the parts are soldered on the back; the display is glued on the front.

- **SoC**: ESP32-H2FH4S, QFN-32 of 4 x 4 mm with 4 MB of flash inside. Its native USB does the programming and the serial monitor, so there is no USB-serial chip. The radio is not used: there is no antenna and the firmware must not start Bluetooth or 802.15.4.
- **Microphone**: Infineon IM69D128S, PDM MEMS. It is soldered on the back and hears through the hole marked MIC on the front: do not cover it, and do not wash the board or blow compressed air into the hole. R14 and C19 filter its supply: 100 mV of noise on it would show up at -80 dBFS, and the display goes down to -105.
- **Display**: ER-TFT019-1, a bare panel 1.43 mm thick. Its flat cable folds around the right edge into a connector on the back.
- **Power**: a BQ25185 runs the board from the USB and charges the battery at the same time. Without the USB, the battery takes over.

| Signal | GPIO | Signal | GPIO |
| --- | --- | --- | --- |
| LCD SCL | 4 | LCD RESET | 2 |
| LCD SDA | 5 | Backlight (Q1) | 3 |
| LCD CS | 1 | PDM clock | 22 |
| LCD DC | 0 | PDM data | 23 |

If the USB port does not show up, hold BOOT, press RESET and release BOOT.

## Battery

One LiPo cell, 3.7 V (4.2 V when full), of at least 300 mAh, **with its own protection circuit** and a JST PH plug, 2 mm. There is room for 25 x 30 mm, such as a 502530, on the flat cable of the display: hold it with foam tape.

> [!WARNING]
> The polarity of these plugs is not standard. Compare the wires with the + and - on the board before plugging in the battery: if they are swapped, the board and the battery can be damaged.

- D1 is on while the battery charges, and off when it is full. Without a battery it can blink.
- The charge current is 300 mA. For another one, R9 = 300 / current: do not exceed what the battery allows.
- The board does not measure the temperature of the battery: do not charge it below 0 or above 45 degrees.
- SW3 switches the board off, but the battery still charges. It must be on to upload the firmware.

## Display

Order the panel without touch, and the connector ER-CON30HT-1 from the same shop. To mount it:

1. Fold the flat cable around the right edge of the board, without a sharp crease, and push it into the open connector: the contacts face you. Close the connector.
2. Switch the board on and check the image. If it is upside down, set `LCD_FLIP` in `settings.h`.
3. Only then glue the panel between the marks on the front, with thin double-sided tape.

## Parts

| Reference | Part |
| --- | --- |
| U1 | ESP32-H2FH4S |
| U2 | USBLC6-2SC6, SOT-23-6 |
| U3 | AP2112K-3.3, SOT-23-5 |
| U4 | BQ25185DLHR |
| Q1 | AO3400A, SOT-23 |
| D1 | LED, 0603 |
| MK1 | IM69D128SV01XTMA1 |
| DS1 | EastRising ER-TFT019-1, with the connector ER-CON30HT-1 (30 contacts, 0.5 mm, top contact) |
| J1 | HRO TYPE-C-31-M-12 |
| J2 | JST S2B-PH-SM4-TB |
| Y1 | 32 MHz crystal, 10 ppm, CL 10 pF, 3225 |
| SW1, SW2 | C&K PTS810 |
| SW3 | C&K PCM12 |
| L1 | 24 nH, 0402 |
| R1, R2, R3, R10, R13 | 10 kohm 1%, 0402 |
| R4, R5 | 5.1 kohm 1%, 0402 |
| R6, R7 | 22 ohm, 0402 |
| R8 | 18 kohm 1%, 0402 |
| R9 | 1 kohm 1%, 0402 |
| R11 | 1 kohm, 0402 |
| R12 | 6.8 ohm, 0402 |
| R14 | 100 ohm, 0402 |
| C1, C13, C15, C19 | 10 uF X5R 10 V, 0603 |
| C12, C16 | 4.7 uF X5R 10 V, 0603 |
| C2, C11, C14, C17, C18 | 1 uF X5R 10 V, 0402 |
| C3 - C8 | 100 nF X7R, 0402 |
| C9, C10 | 15 pF C0G, 0402 |

## Case

<p align="center">
    <img src="../.github/imgs/case-open.png" width="600" />
</p>

`case/` has the Blender project and the two halves to print, `front.stl` and `back.stl`: 69.4 x 50 x 15.5 mm closed.

- **Print**: 0.2 mm layers, no supports, in the position of the files (the outside lies on the bed).
- **Screws**: four M2 x 12, self-tapping for plastic, head up to 4 mm wide, from the back through the holes of the board. Not longer: they would touch the bottom of the holes before closing the case. Tighten them gently, crosswise, until the edges meet.
- **Assembly**: board in the front half, with a ring of 0.5 mm foam around the microphone hole; battery on the flat cable with 1 mm foam tape; then the back half. The board has 0.2 mm of play between the posts, so that the case closes even if it is a little thicker than 1.6 mm: a dot of thin foam on each post stops it from rattling. No screw or sharp edge may press on the battery.
- **If it does not close**: change `GAP` in `case.py`, now 0.2 mm per side, and build it again. Print first a corner of both halves to try it.
- **Back**: RESET and BOOT are pressed with a paper clip, not a sharp one; the hole in the corner shows the charge LED.

In the `.blend` file the holes, the posts and the ribs are separate objects in the hidden collection `Tools`: show it, move them and the case follows. The project is generated from the positions of the parts in the KiCad file. If the board changes, run:

```
blender --background --factory-startup --python case/case.py
```

It overwrites the `.blend`, the STL files and the pictures, and stops if the case touches the board or the battery.

## Before ordering

This revision has not been built yet: order a few boards first. The QFN and the microphone need a stencil and hot air or an oven, or the assembly service of the manufacturer.

- Choose black solder mask and white silkscreen, like the display.
- Print the board at 1:1 and try the display, its flat cable and the battery on it.
- Check on the datasheet of SW3 that ON and OFF are on the right side.
- C9 and C10 depend on the crystal: `2 * (CL - stray)`, here with about 3 pF of stray capacitance.
- The smallest features are 0.15 mm tracks and gaps, and 0.5 mm vias with 0.3 mm holes; the vias under U1 and U4 have 0.2 mm holes. The copper ring of the microphone is 0.19 mm from its hole, as Infineon recommends: check that the manufacturer accepts it.

```
kicad-cli pcb drc --schematic-parity --severity-error --exit-code-violations spectrum-analyzer.kicad_pcb
kicad-cli pcb export gerbers -o gerbers/ spectrum-analyzer.kicad_pcb
kicad-cli pcb export drill -o gerbers/ spectrum-analyzer.kicad_pcb
kicad-cli pcb export pos --side back --format csv -o gerbers/positions.csv spectrum-analyzer.kicad_pcb
```

Without `--severity-error` the DRC also gives four warnings: the silkscreen of J1 and SW3 reaches the edge of the board, as intended for these parts.

## 3D models

KiCad has no model for these parts: they are in `3dmodels/`.

| File | Source |
| --- | --- |
| `ER-TFT019-1.wrl` | drawn for this project from the datasheets of the panel and of its connector |
| `JST_S2B-PH-SM4-TB.wrl` | drawn for this project, simplified |
| `IM69D128S.step` | [Infineon, package PG-TLGA-5-2](https://www.infineon.com/package/PG-TLGA-5-2) |
| `TYPE-C-31-M-12.step` | EasyEDA, LCSC part C165948 |
