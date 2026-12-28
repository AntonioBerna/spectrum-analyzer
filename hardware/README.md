# Spectrum Analyzer PCB

KiCad 10 project of the board that replaces the breadboard: 80 x 56 mm, 2 layers, M3 holes. The ESP32 DevKit V1 (30 pins), the KY-037 microphone and the 0.96" SSD1306 OLED plug into 2.54 mm sockets. Power comes from the USB connector of the DevKit.

## Differences from the breadboard

- **3.3 V instead of 5 V.** On the breadboard the KY-037 is powered from VIN, so its output can exceed the 3.3 V limit of GPIO34. Adjust the trimmer again until A0 is at about 1.6 V in silence.
- **Buffer and anti-aliasing filter.** A0 has a high output impedance, so an MCP6002 buffers it and then filters it (Sallen-Key, 12 dB/octave from about 9 kHz) before GPIO34.
- **Both OLED pinouts.** JP1 and JP2 come closed on 1-2, for modules with `GND VCC SCL SDA`. For `VCC GND SCL SDA`, cut 1-2 and bridge 2-3 on **both**. The wrong setting reverses the supply of the display.

GPIO34 (microphone), GPIO21 (SDA) and GPIO22 (SCL) are the same pins as on the breadboard.

## Parts

| Reference | Part |
| --- | --- |
| A1 | ESP32 DevKit V1, 30 pins, on two 1x15 sockets |
| DS1, MK1 | OLED and KY-037, on 1x4 sockets |
| U1 | MCP6002-I/SN, SOIC-8 |
| R1 | 10 ohm, 0805 |
| R2, R3 | 12 kohm 1%, 0805 |
| R4 | 100 ohm, 0805 |
| R5, R6 | 4.7 kohm, 0805 |
| C1, C7 | 10 uF X5R/X7R 10 V, 0805 |
| C2, C6, C8 | 100 nF X7R, 0805 |
| C3 | 2.2 nF C0G, 0805 |
| C4 | 1 nF C0G, 0805 |
| C5 | 10 nF X7R, 0805 |

## Before ordering

Print the board at 1:1 and lay the modules on it. In particular check that the pin rows of the DevKit are 25.4 mm apart, since clones differ, and the pin order of the OLED.

```
kicad-cli pcb drc --schematic-parity --exit-code-violations spectrum-analyzer.kicad_pcb
kicad-cli pcb export gerbers -o gerbers/ spectrum-analyzer.kicad_pcb
kicad-cli pcb export drill -o gerbers/ spectrum-analyzer.kicad_pcb
```
