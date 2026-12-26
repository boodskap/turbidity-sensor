# Turbidity Sensor (Cloudy Water)

A small solar box with a probe on a cable that you can print and build yourself. It tells you **how cloudy the water is and how warm**, and warns when it stays too cloudy. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> It has no certificate of any kind.

**Who it is for:** fish and shrimp farms, irrigation and storage ponds, water and wastewater works, building sites and quarries with settling ponds, food plants that watch their rinse water, and people who watch a stream or lake.

> [!WARNING]
> **What it must not be used for**
> - **Judging whether water is safe to drink.** Clear water can still carry germs, arsenic or pesticides. Only a laboratory can tell.
> - **Drinking water itself.** The printed parts, the epoxy and the cheap probe are not approved for it. Do not hang them in a drinking water tank or pipe.
> - **Protecting people, animals or machines.** Reports take minutes and can get lost. Never let it control dosing or a pump by itself, and never use it in place of a certified alarm.
> - **Explosive areas.** Never fit it in sewers, digesters, closed pits or anywhere that sewage gas, fuel or solvent could collect. Those places also kill people who climb in.
> - **Proving that you keep a legal limit.** Discharge permits name the instrument and the method. This is neither.

## What it does

- **Measures turbidity in NTU,** the usual unit for cloudy water, and the water's temperature.
- **Takes one of two bought probes:** a cheap one for muddy water, or a better one for clean water. The box is the same.
- **Can be calibrated by radio,** with clear water and, if you want, with a known standard.
- **Warns when the water stays too cloudy** for as long as you choose, so that a fish or a leaf passing by does not count.
- **Notices a cut cable or a silent probe,** and says so instead of showing a wrong value.
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside. The probe gets power only while it is read.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

```mermaid
flowchart LR
  P[Probe in the water] -- cable up to 5 m --> A[Solar case on the same pole]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [Which probe](#which-probe-for-which-water) · [How it works](#how-it-works) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Building the probe head](#building-the-probe-head-for-muddy-water) · [Assembly](#assembly) · [Fitting it](#fitting-it) · [Setting it up](#setting-it-up) · [Calibrating](#calibrating) · [Keeping the probe clean](#keeping-the-probe-clean) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the turbidity sensor on a pole in the water: the solar case on its shelf above, the cable, and the sealed probe head in its printed holder below](docs/images/cutaway.png)

![Exploded view of the turbidity sensor with every part named, and the ready-made probe for clean water beside the probe head](docs/images/exploded.png)

The pictures are drawn from the 3D model, with the pole and the cable shown short. They show the [circuit board](#circuit-board); a hand-wired unit has the two radio boards stacked and loose parts instead. Small details on the bought parts are simplified. Sellers do not give the size of the cheap probe, so its shape is our estimate.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## Which probe for which water

Look at the water first. **100 NTU is about a glass of water with a few drops of milk. At 1000 NTU you no longer see your hand a few centimetres down.** These are rough pictures, not a measurement.

| | Probe for muddy water | Probe for clean water |
|---|---|---|
| **Water** | Ponds after rain, settling ponds, wash water, streams in the monsoon: tens to 3000 NTU | Treated water, filters, clear ponds and lakes, tail water: 0 to 1000 NTU |
| **How it measures** | Shines through the water and sees how much light is lost | Looks at the light that dirt throws sideways, at 90° |
| **Type** | TSW-20M, sold as DFRobot SEN0189 and by many others, with its small adapter board | Renke RS-ZD-N01, sold by DFRobot as SEN0710, with RS485 output |
| **Smallest step that means something** | About 20 to 50 NTU, after you calibrate it (our estimate) | The maker states ±5% of the range, so up to 50 NTU for the 1000 NTU model. Its small changes should show earlier |
| **Can tell clear water from slightly cloudy?** | **No** | Yes, better with the 50 or 200 NTU model |
| **Watertight** | Only its lower end. You build a [sealed head](#building-the-probe-head-for-muddy-water) round it | Yes, IP68 by its maker |
| **Temperature** | A DS18B20 that you seal in beside it | Built in |
| **Price** | About ₹1,000 | US$229 at DFRobot. An Indian shop asked ₹28,159 for the 4000 NTU model |
| **Setting `probe_type`** | 1 | 2 |

**Buy the clean one if you ask "is it still clear?" and the muddy one if you ask "how bad is the mud?"** For rinse water or a filter that should stay below 5 or 10 NTU, neither the cheap probe nor the 1000 NTU model is good enough. Take the 50 NTU model and change `CLEAN_STEPS_PER_NTU` in `config.h` to 100, because it sends its value in smaller steps.

The two methods do not agree with each other or with a laboratory meter in every kind of dirt. Clay, algae and milk at the same NTU weaken and scatter light differently. So compare trends from one probe in one place, and check with a laboratory now and then.

## How it works

**Muddy water, every 15 minutes, about 2 seconds.** The board makes 5 V and switches the probe on. After a second for warming up it reads the voltage 50 times within a second, drops the highest and lowest quarter, because bubbles and specks cause those, and averages the rest. Clear water gives about 4.1 V, mud less. DFRobot's formula turns volts into NTU. The maker allows 0.3 V of difference between probes in clear water, **which is hundreds of NTU in that formula**, so the program first compares with your own probe's voltage in clear water. Below 2.5 V it says 3000 NTU, which means "at least".

**Clean water, every hour, about 32 seconds.** This probe needs up to 30 seconds to settle. The board gives it 12 V and then asks it three times over RS485, at 4800 baud, and takes the middle of the answers. The model with a smaller range works the same way.

**If a look fails,** it tries again after 5 minutes, and after two bad looks reports `sensor_fault`.

## Parts and cost

With the probe for muddy water it costs about **₹4,100**. With the one for clean water it is about ₹2,900 plus that probe. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,065** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode, 1N4733A zener diode 5.1 V 1 W | 1 each | 18 |
| MT3608 step-up board, adjustable ([Robocraze](https://robocraze.com/products/mt3608-dc-dc-boost-module-2v-24v)) | 1 | 35 |
| SS8550 transistor, the 25 V 1.5 A kind, and a BC547 | 1 each | 5 |
| Resettable fuse, 100 mA, 60 V, such as RXEF010 | 1 | 30 (est.) |
| Surge diode: P6KE6.8A for the muddy probe, P6KE18A for the clean one | 1 | 5 |
| Resistors and a 100 nF capacitor, as in the [table](#connections) | | 15 (est.) |
| **Probe for muddy water** | | **1,215** |
| Turbidity probe with its adapter board and lead ([Evelta](https://evelta.com), [Lion Circuits](https://www.lioncircuits.com)) | 1 | 977 |
| DS18B20 thermometer, bare, TO-92 | 1 | 50 (est.) |
| uPVC pipe 40 mm outside, 100 mm long, and an end cap for it | 1 | 55 (est.) |
| PG9 gland for the cap | 1 | 14 |
| Slow two-part epoxy for potting, about 30 ml, and uPVC solvent cement | | 119 (est.) |
| **Instead: probe for clean water**, with its 5 m cable, and for hand wiring a TTL to RS485 board that changes direction by itself (about ₹60, est.) and a 2N3906 | 1 | See above |
| **Cable and fixing** | | **274** |
| PG9 nylon cable gland with its nut, for 4 to 8 mm ([Flyrobo](https://www.flyrobo.in/pg9-waterproof-ip68-nylon-plastic-cable-gland-connector)) | 1 | 14 |
| Outdoor cable, 4 × 0.25 mm² or thicker, round, 5 to 8 mm (muddy probe only) | up to 5 m | 200 (est.) |
| Outdoor cable ties up to 7.5 mm wide, and 2 m of thin safety cord | 8 (2 are spare) | 60 (est.) |
| **Printing and assembly** | | **550 (est.)** |
| ASA filament, about 300 g; small screws as below; neutral-cure silicone, foam tape and soft foam that do not conduct, insulating tape, heat-shrink | | 550 |

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Shelf to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [The 3MF file](hardware/printed_parts_plates.3mf) holds everything, with the settings below. [The STEP file](hardware/turbidity_sensor.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `shelf_mount` | 1 | **6, 50%** | Carries the case and holds the cable's gland. For an upright pole of 15 to 34 mm. Prints upside down |
| `probe_holder` | 1 | **6, 50%** | Two V shapes back to back. One lies on the pole, the other holds the probe about 5 cm away from it |
| `probe_cup_..mm` | 1 | 5, 60% | Muddy probe only. **Print it in black**, so that daylight stays out |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

**Measure your probe before you print the cup.** We found no drawing of it. Measure the round body above the two prongs with a caliper, and take the cup whose number is 0.3 to 1 mm larger: 18, 20, 22, 24, 25, 26, 27 or 28 mm. The 3MF file has the 27 mm one. For another size, or a pipe that is not 40 mm outside and 36 mm inside, change `probe_d`, `pipe_od` or `pipe_bore` in `probe_cup.part.txt`.

Use a 0.4 mm nozzle, 0.2 mm layers and ASA, which stands the sun. PETG also suits the cup, which stays under water. Do not print the shelf or the holder with fewer walls or less infill, and do not use one whose layers come apart.

## Wiring

There are two ways to build it: wire it by hand as shown here, or use the [circuit board](#circuit-board). **A hand-wired unit is made for one kind of probe.** The circuit board takes either. The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named, with one part for the muddy probe and one for the clean probe](docs/images/wiring.png)

### First cut the D0 pin

Do this **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. They would spoil the reading.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them. Solder a wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else on the D0 wire, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

If the pin is not cut, a unit for muddy water should report `sensor_fault` and no value. We checked that by calculation only. One for clean water may seem to work.

### Connections

**For both probes**

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end, and 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery +, through the plug | XIAO BAT+ pad, and SS8550 emitter (E) |
| Battery −, through the plug | XIAO BAT− pad |
| 10 kΩ | Between SS8550 base (B) and emitter |
| SS8550 base | 470 Ω, then BC547 collector (C) |
| SS8550 collector (C) | Step-up board VIN+ |
| D6 | 10 kΩ, then BC547 base (B) |
| 100 kΩ | Between BC547 base and GND |
| BC547 emitter (E) | GND |
| Step-up board VIN− and VOUT− | GND |
| Step-up board VOUT+ | Resettable fuse, then the probe's supply wire |
| Surge diode, striped end | The probe's supply wire, after the fuse |
| Surge diode, plain end | GND |

**A. Muddy water: step-up board set to 5.0 V, surge diode P6KE6.8A**

| From | To |
|---|---|
| Supply wire | V of the probe's adapter board, and VDD of the DS18B20 |
| GND | G of the adapter board, and GND of the DS18B20 |
| Signal of the adapter board, its switch at **A** | 10 kΩ, then the "signal" point |
| 100 nF | Between the signal point and GND |
| Signal point | 47 kΩ, then the wire on D0 |
| 47 kΩ | Between D0 and GND |
| DQ of the DS18B20 | The "data" point |
| Data point | 100 Ω, then D7 |
| 8.2 kΩ | Between the data point and the 5 V supply wire |
| 15 kΩ | Between the data point and GND |

The probe gives up to 4.5 V and the XIAO stands 3.3 V. The resistors bring both signals down, **so do not leave out the second 47 kΩ or the 15 kΩ**.

**B. Clean water: step-up board set to 12.0 V, surge diode P6KE18A**

| From | To |
|---|---|
| Supply wire | Brown wire of the probe |
| GND | Black wire of the probe, and GND of the RS485 board |
| XIAO 3V3 | 2N3906 emitter (E) |
| BC547 collector | 3.3 kΩ, then 2N3906 base (B) |
| 2N3906 collector (C) | VCC of the RS485 board |
| D0 | The RS485 board's output, usually named TX |
| D7 | The RS485 board's input, usually named RX |
| Yellow wire of the probe | A |
| Blue wire of the probe | B |

The RS485 board must work from 3.3 V and change direction by itself. Makers use the names TX and RX, and A and B, both ways round. If the probe does not answer, swap one pair at a time. The colours are from the probe's manual, so compare them with the sheet that comes with yours. This hand wiring has no surge protection on A and B.

> [!CAUTION]
> **12 V destroys the muddy probe, and 5 V or 12 V on D0, D7, 3V3 or the battery can destroy the XIAO and set a lithium cell on fire.** Measure the step-up board's output before you join anything to it. Cover every joint with heat-shrink. Transistor legs differ between makers, so go by your parts' own sheets.

The radio board uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/turbidity_sensor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- **It takes either probe.** The step-up converter always makes 12 V, and a small regulator (78L05) makes 5 V from that for the muddy probe. There is no screw to turn. The two sockets have a different number of pins, so the plugs cannot be swapped.
- The RS485 chip (SP3485) is on the board and gets power only while the probe is on.
- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- Every wire to a probe has surge protection. It is meant for static and distant lightning, not for a direct or near strike.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `turbidity_sensor.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/turbidity_sensor_gerbers.zip`](hardware/pcb/fabrication/turbidity_sensor_gerbers.zip) | The board maker |
| [`turbidity_sensor_parts_list.csv`](hardware/pcb/fabrication/turbidity_sensor_parts_list.csv), [`turbidity_sensor_placement.csv`](hardware/pcb/fabrication/turbidity_sensor_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`turbidity_sensor_schematic.pdf`](hardware/pcb/fabrication/turbidity_sensor_schematic.pdf), [`turbidity_sensor_assembly_drawing.pdf`](hardware/pcb/fabrication/turbidity_sensor_assembly_drawing.pdf) | Reviewing and building |
| `turbidity_sensor.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs, the fuse and the two radio boards are soldered by hand.

**Plugs:**

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The battery. Its + and − are printed beside it |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 MUDDY | JST XH, **5 pins** | As printed: **5V, G, S** (signal), **T** (temperature). The fifth pin stays empty |
| J5 CLEAN | JST XH, **4 pins** | As printed: **12V** (brown), **G** (black), **A** (yellow), **B** (blue) |

**Join only one probe.** The two share their wires to the XIAO.

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the sockets and the fuse.
2. **Measure both supplies before the radio boards go on.** Feed the battery socket from a bench supply at 3.7 V, limited to 0.3 A, plus to +. Join the hole of the XIAO's D6 pin to the supply's + for a moment. There should be 11.5 to 12.6 V between **12V** and **G** of J5, and 4.75 to 5.25 V between **5V** and **G** of J4. Take the wire away, and both should fall towards 0 V. If not, stop and look for the fault. Then take the supply off.
3. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
4. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it by USB first, without the battery, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in.

**In the case:** use no screws for the board, because the battery is right below. The tray's cable tie slots cannot hold it either: use tape and a foam pad.

1. **Cut every pin under the board to 2 mm or less, and the legs of the sockets and the fuse too.** Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. If you have to press the hood to close it, the pad is too thick.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards (1.2 mm), the pins of the fuse (5.1 mm apart), and the order of the legs of the SS8550 (1 B, 2 E, 3 C) and the 78L05 (1 out, 2 ground, 3 in). Compare them with your parts before you order.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.** If the probe is already in water, lift it out first: a computer joins our circuit to the mains earth.

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0** and **OneWire 2.3.8**.
3. Open `firmware/turbidity_sensor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Building the probe head for muddy water

Leave this out for the clean probe, which is already sealed. **Never put the cheap probe into water as it comes. Only its two prongs are watertight, and not its top.**

Work outside or with a window open, with nitrile gloves and glasses. Epoxy and uPVC cement irritate the skin and the lungs, and the cement burns easily. Keep flames away.

1. **Try everything on the table first,** with the finished unit: the probe in a glass of water, `turbidity` and `temperature` on the receiver. Once it is potted, nothing can be changed.
2. Saw a 100 mm piece of 40 mm uPVC pipe with square ends. Drill 15.8 mm into the middle of the cap and fit the gland with its nut.
3. Roughen the probe's round body, the inside of the cup and the last 15 mm of the pipe's inside with sandpaper. Wipe them with alcohol. Do not touch the insides of the prongs.
4. Push the probe through the cup from above, prongs down, until 1 to 3 mm of its round body stick out below the floor. Close the gap from below with tape, which also holds it for now. Make sure that the light from prong to prong is free.
5. Solder three thin wires to the DS18B20, cover each joint with heat-shrink, and set it upright near the cup's wall, so that it feels the water through 2 to 3 mm.
6. Glue the pipe over the cup's upper ring with epoxy. Stand it upright and pour in slow epoxy until the probe's body is covered, **about 20 mm deep. This is the real seal.** Pour in two layers if yours gets hot. Leave the plug on the probe's top free. Let it cure for as long as its packet says.
7. Lead the cable through the gland and the cap. Join its four cores to the probe's adapter board and the thermometer. Set the adapter's switch to **A**. Wrap the board in a bag or give it a coat of varnish, and put a small bag of silica gel beside it.
8. Cement the cap on and tighten the gland. Fill the cable's end at the gland with neutral-cure silicone.
9. **Test it:** 24 hours at the bottom of a bucket of water, unplugged. Dry it and weigh it before and after. If it is heavier or you see drops, do not use it.

The head is meant to stand up to 1 m of water. That is our aim and has not been tested. The clean probe takes more.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. Finish all soldering before the battery goes into the case. If the battery's plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

**The step-up board (hand wiring only)**

1. Solder the transistors, resistors, fuse and diode, and cover each joint with heat-shrink. **Do not join any of it to the XIAO, the battery's wires or the probe yet.**
2. **Set it to 5.0 V for the muddy probe, or 12.0 V for the clean one.** Feed the switched side from a bench supply at 3.7 V, limited to 0.3 A: + to the SS8550's emitter, − to GND. Touch the loose end of the 10 kΩ resistor for D6 to the supply's +. Measure between VOUT+ and VOUT−, and turn the small screw until it is right. It can take many turns. When you take the resistor away, the output should fall towards 0 V.
3. Put a drop of nail varnish on the screw, and write the voltage on the board. Then join the circuit to the XIAO and the battery socket's wires, and the resistor to D6.

**The cable, shelf and case**

4. Put the gland through the shelf from below, with its nut in the pocket on top, and tighten it. Screw the shelf to the base from below with four **M2.5 × 14 mm** screws, snug and no further.
5. Take the outer jacket off the last 120 mm of the probe's cable. Push it up through the gland until the jacket ends just above the nut, and lead **only the four thin wires** through the base and up through the tray's corner opening. Tighten the gland's cap, and pull on the cable by hand: it must not slip.
6. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
7. Crimp the four wires into the right plug, 5 pins for muddy and 4 pins for clean, and check each one against the letters on the board.
8. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the radio stack and the step-up board side by side on 2.5 mm foam tape that does not conduct, and stick a pad of soft foam on each, 1 to 1.5 mm thicker than the gap to the hood's roof and clear of the sunshade's nuts. Do not put cable ties round the tray.
9. Stick the LoRa antenna flat inside the hood's long wall.
10. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve, the screws and the cable's hole in the base with neutral-cure silicone. Let it dry for a day.
11. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.
12. [Set it up](#setting-it-up) and [calibrate it](#calibrating) now, before it goes outside.

## Fitting it

> [!CAUTION]
> **Water kills people who only wanted to fix something small.** Never work at the water alone, in the dark, in a flood or in a thunderstorm. Wear a life jacket at deep or flowing water. Never climb into a tank, sewer or pit. Ask the owner of the water before you put anything in it.

1. Choose a firm upright pole of 15 to 34 mm, in a place where the sun reaches the panel and the water is moving gently. Not beside an aerator or an inlet, because **bubbles look like dirt**, and not where silt piles up.
2. Strap the shelf with the case to the pole with two outdoor cable ties, **well above the highest water you can expect**. The case only sheds rain.
3. Lay the holder's one V on the pole and tie it with two cable ties through its two tunnels. Lay the probe in the other V and tie it with two more. The muddy head's cap rests on the holder's top. The clean probe hangs with **at least 7 cm free below it and 5 cm to every wall**.
4. The prongs or the probe's lower end must **always** be under water, at least 5 cm deep and 10 cm above the ground. In air the reading means nothing, and the muddy probe can then even look like clear water.
5. **Tie a safety cord** from the probe to the pole, separate from the cable. The head floats a little and would drift away if a tie broke. Do not let it hang on its cable.
6. Keep it shaded if you can: strong sun into the prongs can disturb it.
7. Fasten the cable along the pole so that nobody can trip over it and no animal can chew it. Leave a loop below the gland, so that rain drips off.
8. Keep it out of the way of boats, nets and swimmers. We designed it for ponds and slow channels, up to about 1 m/s. A tree branch in a flood takes it away.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The sensor gets its own card on the receiver's web page.
2. Open the card's settings, give it a name, and set these.

| Setting | At first | What it does |
|---|---|---|
| `probe_type` | 1 | **1 for the muddy probe, 2 for the clean one.** Set this first |
| `threshold` | 0 | Warn when cloudier than this many NTU. 0 means no warnings |
| `alarm_delay_min` | 30 | But only when it stays so for this many minutes |
| `calibrate` | 0 | The true NTU **times 100** of the water that the probe is in now. See [Calibrating](#calibrating) |
| `period_s` | 900 | Seconds between reports. Warnings come sooner |

A warning ends when the water is a tenth clearer than the limit. The clean probe is read once an hour, so a warning from it can take up to two hours with a delay of 30 minutes. To choose a limit, watch the normal readings for a week or two first.

It reports:

| Name | Meaning |
|---|---|
| `turbidity` | NTU. 3000 from the muddy probe means "3000 or more" |
| `temperature` | Of the water, in °C. The muddy head follows slowly, because the thermometer sits in epoxy |
| `alarm` | The water has stayed too cloudy |
| `sensor_fault` | No sensible answer from the probe: a cut wire, water in the head, the wrong `probe_type`, or a D0 pin that was not cut. The turbidity is then left out |
| `battery_mv`, `charging`, `battery_low` | Its battery |

### Settings over USB

**First lift the probe out of the water.** Then connect the sensor by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set probe_type 2`. Close the Serial Monitor and the sensor starts again with them. After 15 minutes it starts again by itself. Settings that were answered with OK are kept.

## Calibrating

**The muddy probe needs step 1, or it can be wrong by hundreds of NTU.** The clean one comes calibrated, but its maker asks for a check every 3 months. Do it with the finished head, in the shade, with the probe's own cable.

You need a **black or dark bucket**, deep enough for 10 cm of water under the probe and 5 cm around it.

**1. Clear water**

1. Clean the probe. Fill the bucket with bottled or filtered water, and let it stand for an hour until all bubbles are gone.
2. Hang the probe in it and shake off the bubbles on the prongs. Cover the bucket.
3. Set `calibrate` to **1**, which means 0.01 NTU.
4. **Leave the probe in** until the reading has changed. The number arrives with the next report, so within 15 minutes, and the sensor then looks by itself. For the clean probe allow half a minute more.
5. `turbidity` should now show about 0. If it did not change, the sensor did not believe the number: the probe is dirty, or the voltage in clear water lies outside 3.2 to 4.8 V.

**2. A known standard, if you want better numbers**

1. Buy a ready-made turbidity standard near your usual reading, for example 100 or 800 NTU. **Do not mix formazin yourself:** one of its two powders, hydrazine sulfate, is poisonous and may cause cancer. Wear gloves with the ready-made one too, and do not pour it into water or a drain. Plastic-bead standards are made for one type of instrument, so ask the seller whether they suit an infrared probe.
2. Shake the closed bottle gently and pour it into a clean dark beaker that is wide enough for the probe. That takes about a litre.
3. Set `calibrate` to the standard's value **times 100**: 10000 for 100 NTU. Wait as before.

**Or use your own water:** hang the probe in it, take a bottle from right beside it at the same moment, and have a laboratory measure it the same day. Calibrate later with that value only if the water is still the same.

Each number is used once. **To use the same number again, set 0 first,** wait for a report, and then set it. A number up to 10 NTU for the muddy probe, or 2 NTU for the clean one, moves the zero. A higher one changes the slope. Do them in that order. A calibration is kept when the battery is empty, and forgotten when you change `probe_type`.

## Keeping the probe clean

**Slime, algae and lime on the windows look exactly like cloudy water.** This is the most common reason for wrong readings, and the sensor cannot see it. A slow rise over days that does not fall again is usually dirt on the probe.

| How often | What to do |
|---|---|
| Every week in warm, green or dirty water, every two to four weeks in clean water | Lift the probe out. Wipe the insides of the prongs, or the flat windows of the clean probe, with a soft cloth and clean water. Never scratch them. For lime use household vinegar for a few minutes and rinse |
| After every cleaning | Look at the reading before and after. The jump shows how fast yours gets dirty, and so how often you should come |
| Every 3 months | Check in clear water, and [calibrate](#calibrating) if it is off |
| Twice a year | Look at the ties, the cord, the glands, the cable and the prints. Replace what has cracked, bent or turned chalky |

Never clean it with solvent or a high-pressure washer. The clean probe's black rubber cap comes off before use, and goes back on when it lies in a drawer. Its maker gives it a service life of 2 years.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` | Minutes between reports, 1 to 720 |
| `{"probe_type": 2}` | `00 45 04` | The probe for clean water |
| `{"threshold": 200}` | `00 07 90 03` | Warn above 200 NTU |
| `{"alarm_delay_min": 60}` | `00 1A 78` | But only after 60 minutes |
| `{"calibrate": 1}` | `00 6E 02` | The probe is in clear water now |
| `{"calibrate": 10000}` | `00 6E A0 9C 01` | The probe is in 100 NTU now |
| `{"calibrate": 0}` | `00 6E 00` | Nothing, but the same number can be used again after it |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The sensor keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** They are for a 500 mAh cell **without any sun**, reporting every 15 minutes to the receiver.

| Probe | Uses a day, about | Lasts, about |
|---|---|---|
| Muddy, 2 seconds every 15 minutes | 14 mAh | 5 weeks |
| Clean, 32 seconds every hour | 18 mAh | 4 weeks |

In direct sun the panel should refill a day's use within an hour. Under trees it may not keep up, so look at `battery_mv` in the first weeks. LoRaWAN over a long distance uses more.

Below 3.55 V it reports only once an hour. Below 3.3 V it no longer reads the probe, **sends nothing and gives no warnings** until the sun has charged it. So look into it when the receiver has not heard from it for a while. To charge by USB, lift the probe out of the water and take the hood off in a dry place. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes, which also switches the probe off.

## Limits and cautions

- **Not for drinking water and not a safety device:** see [the top of this page](#turbidity-sensor-cloudy-water).
- **Accuracy.** The muddy probe is made for washing machines. After calibration in clear water we would trust it to a quarter of its reading at best, and not at all below about 20 to 50 NTU. That is our guess. It also changes with temperature, which we do not correct.
- **Colour, bubbles and light count too.** Tea-coloured water, foam, air bubbles and direct sun all change the reading.
- **A dirty window looks like dirty water,** and a probe hanging in air can look like clear water. The sensor cannot tell.
- **Slow.** It sees one moment every 15 or 60 minutes. A short cloud passes unseen.
- **The seal is home-made.** If water gets into the head, the probe dies. The circuit then has at most 5 V, behind a 100 mA fuse. We worked out no danger from that to people or fish, but have not tested it.
- **Epoxy, ASA and cable are not made for contact with food or fish.** Rinse a new head in running water for a day. In a hatchery, try it with a few fish first.
- **Heat weakens the fuse.** It holds 100 mA at 20 °C and less in a hot case.
- **Lightning.** The surge diodes are meant for static and distant lightning only.
- **Rain.** The case sheds rain but is not sealed. No test for its rating was made.
- **Strength is only simulated,** for parts printed in ASA with the settings above, and for brief loads. Our goal was an estimated margin of 2. The probe holder at 40 °C, with 100 N (about 10 kg) on the probe 6 cm below it, gave 5.9 pushed down, 6.2 pulled away and **3.1 pushed aside**. The shelf at 60 °C gave 3.2 to 5.7 for 100 N at the top of the case, and **2.0, just the goal**, for a sudden tug of 200 N on the cable. No print was tested. One with badly bonded layers can break at about 60% of the tug and at about the full 100 N for the rest. Ties, the pole, the gland's grip and the case were left out. Do not lean on it or tie a boat to it.
- **Battery.** Do not use a swollen, dented or unprotected cell. If the case has been under water, do not charge it. Take the battery out, outdoors, and hand it in for recycling.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them. LoRaWAN encrypts them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the turbidity sensor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 375 x 255 x 125 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- Both probes against a laboratory turbidity meter, in formazin and in real pond, clay and algae water, from 0 to 3000 NTU and from 5 to 40 °C.
- Ten of the cheap probes side by side: how much they differ, and how they drift over a year.
- The potted head under 1 m of water for months, with heating and cooling, and at 2 m until it fails.
- How fast the windows get dirty in different waters, and what sunlight does to the reading.
- The step-up converter on a low battery, both supplies with a shorted probe, and the surge protection.
- The shelf and the holder, printed, loaded until they break, and after a year in sun and water.

**Improve**

- Replace the cheap probe with your own optical head at 850 to 860 nm and 90°, which the ISO method asks for, with a second light path to cancel out ageing and dirt.
- Add a wiper or a copper guard against slime. This is what makes a turbidity sensor last in the field.
- Mould the head in one piece with a wet-mate or IP68 connector, so that a probe can be changed at the water.
- Store the calibration in the probe, and correct for temperature.
- Mould the case with a seal (IP66 or better).
- Use materials approved for drinking water or fish farming, if you want to sell it there.
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Measuring turbidity | ISO 7027-1, US EPA method 180.1, IS 3025 (Part 10) in India |
| On-line water sensors | ISO 15839 |
| Contact with drinking water | NSF/ANSI/CAN 61, IS 10500 for the water itself |
| Discharge monitoring in India | Rules of the Central and State Pollution Control Boards for on-line systems |
| Safety of measuring equipment | IEC 61010-1 |
| EMC and surges | IEC 61326-1, IEC 61000-4-5, EN 301 489 |
| Water and dust | IEC 60529: IP68 for the probe, IP66 for the case |
| Calibration | ISO/IEC 17025, an NABL laboratory in India |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/turbidity_sensor`](firmware/turbidity_sensor) | The program. `turbidity_sensor.ino`, `turbidity_math.h` and `clean_probe.h` are about the water. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too, and [OneWire](https://github.com/PaulStoffregen/OneWire), which has its own free license.
