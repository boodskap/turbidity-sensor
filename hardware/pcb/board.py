"""Turbidity sensor board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
import boardkit
from boardkit import Board, run
# The converter, the 5 V regulator and the RS485 chip are fed through transistors, which KiCad's check does not
# take for a supply. Their inputs are therefore marked as ordinary pins. The library is read once, so this stays inside this board.
for lib, part, number in (("Regulator_Switching", "MT3608", "5"), ("Regulator_Linear", "L78L05_SOT89", "3"), ("Interface_UART", "SP3485EN", "8")):
    boardkit.symbol(lib + ":" + part)
    for s in boardkit.kids(boardkit._libs[lib], "symbol"):
        # Some symbols take their pins from another one
        own = next(i for i in boardkit.kids(boardkit._libs[lib], "symbol") if boardkit.bare(i[1]) == part)
        if boardkit.bare(s[1]) not in (part, *(boardkit.bare(e[1]) for e in boardkit.kids(own, "extends"))): continue
        for unit in boardkit.kids(s, "symbol"):
            for pin in boardkit.kids(unit, "pin"):
                if boardkit.bare(boardkit.kids(pin, "number")[0][1]) == number: pin[1] = "passive"
# The whole tray, but for the corner where the wires come up
b = Board("turbidity_sensor", "Turbidity sensor board", version="0.1", date="2026-12-26",
          outline=[(-33, -20, 4.5), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, 9.8, 0), (-33, 9.8)],
          texts=[(t, x, y, dict(size=0.9)) for t, x, y in (("MUDDY", -19.4, 8.7), ("T", -22.5, 8.7), ("+", -7.8, 17.6), ("-", -5.3, 17.6),
                 ("12V", -29.15, -11.75), ("G", -26.65, -11.75), ("A", -24.15, -11.75), ("B", -21.65, -11.75))],
          notes=["Pins as in turbidity_sensor.ino: D6 HIGH = probe on. D0 the probe's voltage x 47/104, or data from U5.",
                 "D7 the thermometer's data, or data to U5. While D7 is LOW, U5 lets go of D0.",
                 "12 V is set by R7 and R8: 0.6 V x (1 + 191k / 10k). Fit one probe only: J4 or J5."])
b.core(xiao=(19.4, 9.6), wio=(19.4, -9.0), rot=-90, d0="SIGNAL", d6="PROBE_ON", d7="DATA")
b.battery(plug=(-15.3, 14.0), fet=(13.0, 10.4), res=(13.2, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(15.8, -6.4), schottky=(19.4, -6.4), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(27.6, -5.0), c100n=(23.7, -9.2), rot10=90)

S = "Switches the battery to the step-up converter"
b.add("Q2", "Transistor_BJT:SS8550", "Package_TO_SOT_SMD:SOT-23", "SS8550", {1: "Q2_B", 2: "BAT+", 3: "BOOST_PWR"}, (3.0, 4.6), 180, "SS8550", "PNP transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R2", "10k", {1: "BAT+", 2: "Q2_B"}, (7.0, 7.4), 90, block=S)
b.res("R3", "470", {1: "Q2_B", 2: "Q3_C"}, (7.0, 2.6), 90, block=S)
b.add("Q3", "Transistor_BJT:BC847", "Package_TO_SOT_SMD:SOT-23", "BC847", {1: "Q3_B", 2: "GND", 3: "Q3_C"}, (3.0, -1.0), 180, "BC847B", "NPN transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R4", "10k", {1: "PROBE_ON", 2: "Q3_B"}, (7.0, -2.2), 90, block=S)
b.res("R5", "100k", {1: "Q3_B", 2: "GND"}, (3.0, -4.8), 0, block=S)

U = "Step-up converter, 12 V"
b.cap("C3", "22uF", {1: "BOOST_PWR", 2: "GND"}, (-1.2, 7.1), 0, "1206", "X5R 10 V", U)
b.add("L1", "Device:L", "Inductor_SMD:L_Changjiang_FNR6028S", "22uH", {1: "BOOST_PWR", 2: "SW_PWR"}, (-4.6, 2.2), 180, "FNR6028S220MT", "Inductor 22 uH, at least 1 A, 6 x 6 mm", U)
b.add("U3", "Regulator_Switching:MT3608", "Package_TO_SOT_SMD:SOT-23-6", "MT3608", {1: "SW_PWR", 2: "GND", 3: "FB", 4: "BOOST_PWR", 5: "BOOST_PWR", 6: None}, (-4.6, -4.6), 0, "MT3608", "Step-up converter, SOT-23-6", U)
b.add("D3", "Diode:SS14", "Diode_SMD:D_SMA", "SS14", {1: "V12_PWR", 2: "SW_PWR"}, (-12.6, 1.6), 0, "SS14", "Schottky diode 40 V 1 A, SMA", U)
b.cap("C4", "10uF", {1: "V12_PWR", 2: "GND"}, (-12.6, -2.4), 0, "1206", "X5R 35 V", U)
b.cap("C5", "10uF", {1: "V12_PWR", 2: "GND"}, (-12.6, -5.4), 0, "1206", "X5R 35 V", U)
b.res("R7", "191k", {1: "V12_PWR", 2: "FB"}, (-9.6, -8.6), 0, block=U)
b.res("R8", "10k", {1: "FB", 2: "GND"}, (-4.6, -8.6), 0, block=U)

P = "Supplies for the probes, with surge protection"
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_BelFuse_0ZRE0005FF_L8.3mm_W3.8mm", "100mA 60V", {1: "V12_PWR", 2: "OUT12_PWR"}, (-24.6, -9.6), 180, "RXEF010 or MF-R010", "Resettable fuse, 100 mA hold, 60 V, pins 5.1 mm apart", P)
b.add("D4", "Diode:SMAJ16A", "Diode_SMD:D_SMA", "SMAJ16A", {1: "OUT12_PWR", 2: "GND"}, (-31.0, -2.4), 90, "SMAJ16A", "Surge diode 16 V, one way, SMA", P)
b.add("U4", "Regulator_Linear:L78L05_SOT89", "Package_TO_SOT_SMD:SOT-89-3", "78L05", {1: "V5_PWR", 2: "GND", 3: "OUT12_PWR"}, (-26.4, -2.6), 90, "78L05, SOT-89", "Regulator 5 V 100 mA, SOT-89, pins 1 out, 2 ground, 3 in", P)
b.cap("C6", "1uF", {1: "OUT12_PWR", 2: "GND"}, (-22.4, -4.6), 90, "0805", "X7R 25 V", P)
b.cap("C7", "10uF", {1: "V5_PWR", 2: "GND"}, (-22.4, -0.8), 90, "0805", "X5R 16 V", P)
b.add("D5", "Diode:SMAJ5.0A", "Diode_SMD:D_SMA", "SMAJ5.0A", {1: "V5_PWR", 2: "GND"}, (-19.4, -2.6), 90, "SMAJ5.0A", "Surge diode 5 V, one way, SMA", P)

M = "Probe for muddy water: J4"
b.jst("J4", "XH", 5, "MUDDY", {1: "V5_PWR", 2: "GND", 3: "SIG_OUT", 4: "TEMP_OUT", 5: None}, (-30.0, 5.0), 0, {1: "5V", 2: "G", 3: "S", 4: "T"}, M)
b.add("U6", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "SIG_OUT", 2: "GND", 3: "TEMP_OUT", 4: "TEMP_OUT", 5: None, 6: "SIG_OUT"}, (-14.95, 8.9), 180, "USBLC6-2SC6", "Protection against static and surges for two wires, SOT-23-6", M)
b.res("R9", "10k", {1: "SIG_OUT", 2: "SIG_RC"}, (-14.7, 5.6), 0, block=M)
b.cap("C8", "100nF", {1: "SIG_RC", 2: "GND"}, (-10.4, 6.6), 0, block=M)
b.res("R10", "47k", {1: "SIG_RC", 2: "SIGNAL"}, (-10.4, 4.6), 0, block=M)
b.res("R11", "47k", {1: "SIGNAL", 2: "GND"}, (-10.4, 8.6), 0, block=M)
b.res("R12", "100", {1: "TEMP_OUT", 2: "DATA"}, (-6.2, 9.0), 0, block=M)
b.res("R13", "4.7k", {1: "RS_PWR", 2: "DATA"}, (3.4, -14.8), 0, block=M)

R = "Probe for clean water: J5, RS485 at 3.3 V"
b.jst("J5", "XH", 4, "CLEAN", {1: "OUT12_PWR", 2: "GND", 3: "BUS_A", 4: "BUS_B"}, (-29.15, -15.0), 0, {}, R)
b.add("D6", "Diode:SM712_SOT23", "Package_TO_SOT_SMD:SOT-23", "SM712", {1: "BUS_A", 2: "BUS_B", 3: "GND"}, (-16.6, -11.2), 90, "SM712", "Surge diodes for RS485, SOT-23", R)
b.res("R14", "470", {1: "RS_PWR", 2: "BUS_A"}, (-16.6, -15.0), 0, block=R)
b.res("R15", "470", {1: "BUS_B", 2: "GND"}, (-16.6, -17.8), 0, block=R)
b.add("U5", "Interface_UART:SP3485EN", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "SP3485EN", {1: "SIGNAL", 2: "RS_DIR", 3: "RS_DIR", 4: "GND", 5: "GND", 6: "BUS_A", 7: "BUS_B", 8: "RS_PWR"}, (-9.8, -14.6), 180, "SP3485EN-L/TR", "RS485 chip for 3.3 V, SOIC-8", R)
b.add("Q5", "Transistor_BJT:BC847", "Package_TO_SOT_SMD:SOT-23", "BC847", {1: "Q5_B", 2: "GND", 3: "RS_DIR"}, (-3.4, -13.0), 180, "BC847B", "NPN transistor, SOT-23. Turns the line round while D7 sends", R)
b.res("R16", "47k", {1: "DATA", 2: "Q5_B"}, (1.4, -11.2), 0, block=R)
b.res("R17", "1k", {1: "RS_PWR", 2: "RS_DIR"}, (-3.4, -16.4), 180, block=R)
b.cap("C9", "100nF", {1: "RS_PWR", 2: "GND"}, (-3.4, -18.4), 0, block=R)
b.add("Q4", "Transistor_FET:AO3401A", "Package_TO_SOT_SMD:SOT-23", "AO3401A", {1: "Q3_C", 2: "+3V3", 3: "RS_PWR"}, (3.2, -8.4), 180, "AO3401A", "P-channel MOSFET, SOT-23, switches the RS485 chip on with the probe", R)
b.cap("C10", "1uF", {1: "RS_PWR", 2: "GND"}, (2.4, -18.4), 0, "0805", "X7R 16 V", R)
run(b)
