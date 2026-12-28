#!/usr/bin/env python3
"""Checks the KiCad project: rules, connections, agreement with the firmware, production files.

Needs only Python and kicad-cli (KiCad 10), in the PATH or given by KICAD_CLI.
"""

import csv
import json
import math
import os
import re
import shutil
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree
from pathlib import Path

HARDWARE = Path(__file__).resolve().parent.parent
SETTINGS = HARDWARE.parent / "firmware" / "main" / "settings.h"
SCHEMATIC = HARDWARE / "spectrum-analyzer.kicad_sch"
BOARD = HARDWARE / "spectrum-analyzer.kicad_pcb"
MACOS_CLI = "/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"
KICAD_CLI = os.environ.get("KICAD_CLI") or shutil.which("kicad-cli") or MACOS_CLI

SOC, MICROPHONE, DISPLAY, USB, CHARGER = "U1", "MK1", "DS1", "J1", "U4"

# GPIO of the ESP32-H2 -> pin of the QFN-32, from table 2-1 of the datasheet
GPIO_PINS = {0: 3, 1: 4, 2: 5, 3: 6, 4: 7, 5: 8, 8: 10, 9: 11, 10: 12, 11: 13, 12: 14, 13: 15, 14: 16,
             22: 21, 23: 22, 24: 23, 25: 24, 26: 25, 27: 26}
SOC_SUPPLY_PINS = (1, 2, 9, 18, 19, 20, 27, 30, 31)
STRAPPING_GPIOS = (8, 9, 25)


def kicad(*arguments):
    result = subprocess.run([KICAD_CLI, *map(str, arguments)], capture_output=True, text=True)
    if result.returncode:
        raise AssertionError(f"kicad-cli {' '.join(map(str, arguments[:3]))}: {result.stdout}{result.stderr}")


def value_of(text):
    """'5.1k' -> 5100.0, '15pF C0G' -> 1.5e-11"""
    number, prefix = re.match(r"([\d.]+)\s*([pnumkM]?)", text).groups()
    return float(number) * {"p": 1e-12, "n": 1e-9, "u": 1e-6, "m": 1e-3, "": 1, "k": 1e3, "M": 1e6}[prefix]


class HardwareTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(directory.cleanup)
        cls.output = Path(directory.name)
        netlist = cls.output / "netlist.xml"
        kicad("sch", "export", "netlist", "--format", "kicadxml", "-o", netlist, SCHEMATIC)
        root = ElementTree.parse(netlist).getroot()
        cls.values = {c.get("ref"): c.findtext("value") for c in root.iter("comp")}
        cls.nets = {net.get("name").lstrip("/"): {(n.get("ref"), n.get("pin")) for n in net.iter("node")}
                    for net in root.iter("net")}
        cls.net_of = {node: name for name, nodes in cls.nets.items() for node in nodes}
        cls.settings = dict(re.findall(r"^#define (\w+) (\S+)", SETTINGS.read_text(), re.MULTILINE))

    def net(self, reference, pin):
        return self.net_of[reference, str(pin)]

    def between(self, prefix, first, second):
        """Values of the two-pin parts of a kind connected between two nets"""
        return sorted(value_of(self.values[ref]) for ref in self.values
                      if re.fullmatch(prefix + r"\d+", ref) and {self.net(ref, 1), self.net(ref, 2)} == {first, second})


class Rules(HardwareTest):
    def check(self, *arguments):
        report = self.output / "report.json"
        kicad(*arguments, "--severity-error", "--format", "json", "-o", report)
        return json.loads(report.read_text())

    def test_erc(self):
        report = self.check("sch", "erc", SCHEMATIC)
        self.assertEqual([v for sheet in report["sheets"] for v in sheet["violations"]], [])

    def test_drc_unconnected_and_schematic_parity(self):
        report = self.check("pcb", "drc", "--schematic-parity", BOARD)
        for kind in ("violations", "unconnected_items", "schematic_parity"):
            with self.subTest(kind):
                self.assertEqual(report[kind], [])


class FirmwareAgreement(HardwareTest):
    """The pins in settings.h must be the ones on the board"""

    PINS = {
        "PDM_CLOCK_PIN": (MICROPHONE, 2), "PDM_DATA_PIN": (MICROPHONE, 3),
        "LCD_CLOCK_PIN": (DISPLAY, 7), "LCD_DATA_PIN": (DISPLAY, 10), "LCD_CS_PIN": (DISPLAY, 6),
        "LCD_RESET_PIN": (DISPLAY, 5), "LCD_DC_PIN": (DISPLAY, 8), "LCD_BACKLIGHT_PIN": ("Q1", 1),
    }

    def test_every_pin_of_the_firmware_is_checked(self):
        self.assertEqual({name for name in self.settings if name.endswith("_PIN")}, set(self.PINS))

    def test_pins(self):
        for name, node in self.PINS.items():
            with self.subTest(name):
                gpio = int(self.settings[name])
                self.assertEqual(self.net(SOC, GPIO_PINS[gpio]), self.net(*node))

    def test_pins_are_distinct_and_free(self):
        gpios = [int(self.settings[name]) for name in self.PINS]
        self.assertEqual(len(set(gpios)), len(gpios))
        self.assertFalse(set(gpios) & {*STRAPPING_GPIOS, 26, 27})  # 26 and 27 are the USB


class Connections(HardwareTest):
    def test_soc_supply(self):
        for pin in SOC_SUPPLY_PINS:
            with self.subTest(pin=pin):
                self.assertEqual(self.net(SOC, pin), "+3V3")
        self.assertEqual(self.net(SOC, 33), "GND")

    def test_decoupling(self):
        capacitors = self.between("C", "+3V3", "GND")
        self.assertGreaterEqual(sum(c >= 9e-6 for c in capacitors), 2)            # regulator and SoC
        self.assertGreaterEqual(sum(90e-9 <= c <= 110e-9 for c in capacitors), 6)  # one per group of SoC pins
        self.assertGreaterEqual(sum(self.between("C", "VBUS", "GND")), 1e-6)
        self.assertLessEqual(sum(self.between("C", "VBUS", "GND")), 10e-6)  # limit of the USB specification

    def test_regulator(self):
        self.assertEqual([self.net("U3", pin) for pin in (1, 2, 3, 5)], ["VSYS", "GND", "EN", "+3V3"])
        self.assertEqual([self.net("SW3", pin) for pin in (1, 2, 3)], ["GND", "EN", "VSYS"])  # on and off

    def test_boot_and_reset(self):
        enable = self.net(SOC, 17)
        self.assertEqual(self.between("R", "+3V3", enable), [10e3])
        self.assertEqual(self.between("C", enable, "GND"), [1e-6])
        for gpio in (8, 9):  # both high for the download mode and for the normal boot
            self.assertEqual(self.between("R", "+3V3", self.net(SOC, GPIO_PINS[gpio])), [10e3])
        buttons = {frozenset((self.net(ref, 1), self.net(ref, 2))) for ref in ("SW1", "SW2")}
        self.assertEqual(buttons, {frozenset((enable, "GND")), frozenset((self.net(SOC, GPIO_PINS[9]), "GND"))})

    def test_crystal(self):
        self.assertTrue(self.values["Y1"].startswith("32MHz"))  # the only frequency of the ESP32-H2
        self.assertEqual(self.net("Y1", 3), self.net(SOC, 28))
        self.assertEqual({self.net("L1", 1), self.net("L1", 2)}, {self.net(SOC, 29), self.net("Y1", 1)})
        loads = [self.between("C", self.net("Y1", pin), "GND") for pin in (1, 3)]
        self.assertEqual(loads[0], loads[1])
        self.assertEqual(len(loads[0]), 1)

    def test_usb_power_and_role(self):
        for pin in ("A4", "A9", "B4", "B9"):
            self.assertEqual(self.net(USB, pin), "VBUS")
        for pin in ("A1", "A12", "B1", "B12"):
            self.assertEqual(self.net(USB, pin), "GND")
        self.assertNotEqual(self.net(USB, "A5"), self.net(USB, "B5"))
        for pin in ("A5", "B5"):  # one resistor each, or USB-C chargers give no power
            self.assertEqual(self.between("R", self.net(USB, pin), "GND"), [5100.0])

    def test_usb_data(self):
        for pins, gpio in ((("A7", "B7"), 26), (("A6", "B6"), 27)):  # D-, D+
            with self.subTest(gpio=gpio):
                line = self.net(USB, pins[0])
                self.assertEqual(line, self.net(USB, pins[1]))  # the cable goes in both ways
                self.assertEqual(self.between("R", line, self.net(SOC, GPIO_PINS[gpio])), [22.0])
                self.assertTrue(any(ref == "U2" for ref, _ in self.nets[line]))  # ESD protection
        self.assertNotEqual(self.net(USB, "A6"), self.net(USB, "A7"))

    def test_microphone(self):
        # Supply filtered from the noise of the SoC and of the display, but with a small drop at 0.65 mA
        supply = self.net(MICROPHONE, 1)
        (resistor,) = self.between("R", "+3V3", supply)
        capacitors = self.between("C", supply, "GND")
        self.assertIn(1e-6, capacitors)
        self.assertLess(1 / (2 * math.pi * resistor * sum(capacitors)), 170)  # Hz: below the first bar
        self.assertLess(resistor * 0.65e-3, 0.1)
        self.assertEqual(self.net(MICROPHONE, 5), "GND")
        self.assertEqual(self.net(MICROPHONE, 4), "GND")  # left channel, the one read by the firmware

    def test_display_supply_and_interface(self):
        for pin in (2, 3, 4):  # VDD, and IM2 = IM1 = 1 for the SPI
            self.assertEqual(self.net(DISPLAY, pin), "+3V3")
        for pin in (1, 9, *range(11, 19), 25, 30):  # GND, and the parallel bus that is not used
            self.assertEqual(self.net(DISPLAY, pin), "GND")

    def test_backlight(self):
        (resistor,) = self.between("R", "+3V3", self.net(DISPLAY, 20))
        self.assertLessEqual((3.3 - 2.8) / resistor, 80e-3)  # lowest voltage and highest current of the LEDs
        self.assertEqual([self.net("Q1", pin) for pin in (2, 3)], ["GND", self.net(DISPLAY, 22)])
        self.assertEqual(self.between("R", self.net("Q1", 1), "GND"), [10e3])  # off while the SoC starts

    def test_battery_charger(self):
        self.assertEqual([self.net(CHARGER, pin) for pin in (10, 1, 2, 4, 5, 11)],
                         ["VBUS", "VSYS", "VBAT", "GND", "GND", "GND"])
        self.assertEqual([self.net("J2", pin) for pin in (1, 2)], ["VBAT", "GND"])
        # Tables of the BQ25185: 18k = 4.2 V and 500 mA from the USB. Another value can overcharge the battery
        self.assertEqual(self.between("R", self.net(CHARGER, 7), "GND"), [18e3])
        (current_set,) = self.between("R", self.net(CHARGER, 8), "GND")
        self.assertLessEqual(300 / current_set, 0.3)
        self.assertEqual(self.between("R", self.net(CHARGER, 6), "GND"), [10e3])  # no thermistor
        self.assertGreaterEqual(max(self.between("C", "VSYS", "GND")), 9e-6)
        self.assertGreaterEqual(sum(self.between("C", "VBAT", "GND")), 1e-6)


class Production(HardwareTest):
    def test_gerbers_and_drill(self):
        kicad("pcb", "export", "gerbers", "-o", f"{self.output}/", BOARD)
        kicad("pcb", "export", "drill", "-o", f"{self.output}/", BOARD)
        names = [path.name for path in self.output.iterdir()]
        for layer in ("F_Cu", "In1_Cu", "In2_Cu", "B_Cu", "F_Mask", "B_Mask", "B_Paste", "F_Silkscreen", "Edge_Cuts"):
            with self.subTest(layer):
                self.assertTrue(any(layer in name for name in names))
        self.assertTrue(any(name.endswith(".drl") for name in names))

    def test_every_smd_part_is_on_the_back(self):
        positions = self.output / "positions.csv"
        kicad("pcb", "export", "pos", "--side", "back", "--format", "csv", "-o", positions, BOARD)
        with positions.open() as file:
            placed = {row["Ref"] for row in csv.DictReader(file)}
        self.assertEqual(placed, set(self.values))

    def test_3d_models_of_the_project_exist(self):
        models = set(re.findall(r'\(model "\$\{KIPRJMOD\}/([^"]+)"', BOARD.read_text()))
        self.assertEqual(models, {f"3dmodels/{path.name}" for path in (HARDWARE / "3dmodels").iterdir()})

    def test_readme_lists_every_part(self):
        listed = set()
        for cell in re.findall(r"^\| ([A-Z]+\d[^|]*) \|", (HARDWARE / "README.md").read_text(), re.MULTILINE):
            for item in cell.split(","):
                (kind, first), *end = re.findall(r"([A-Z]+)(\d+)", item)
                last = end[0][1] if end else first
                listed |= {f"{kind}{number}" for number in range(int(first), int(last) + 1)}
        self.assertEqual(listed, set(self.values))


if __name__ == "__main__":
    unittest.main(verbosity=2)
