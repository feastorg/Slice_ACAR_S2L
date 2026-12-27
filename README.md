# 1-Channel Atlas EZO Carrier (ACAR_S2L)

A BREAD Slice that carries one Atlas Scientific EZO circuit on an Atlas
Electrically Isolated EZO Carrier Board Gen 2. Any EZO circuit the
carrier supports fits: pH, ORP, dissolved oxygen, conductivity, RTD
temperature and others, but not the EZO Embedded Flow Meter Totalizer. The carrier provides the galvanic isolation and
the probe's SMA connector.

Slice_ACAR_S2L is the one-channel S board, with the Nano at the fleet's
standard position. The two-channel board is Slice_ACAR_L2L (L format).
Both grew out of the 2022 pH and dissolved-oxygen board SLC_PHDO.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_ACAR_S2L/)

## Connections

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J1 | `3V3 SUPPLY, 5V BUS LINES` | 3.3 V supply, untranslated bus lines (JST SH, 4 pin): pin 1 GND, 2 +3V3, 3 SDA, 4 SCL, on the slot bus I2C |
| J3 | `VCC` at pin 1 | Carrier cable: pin 1 VCC (3.3 V or 5 V, set by SW1), 2 OFF, 3 GND, 4 TX/SDA, 5 RX/SCL |

J1 has the Qwiic plug, and its supply pin is 3.3 V, but SDA and SCL are the slot
bus lines with no translation, at 5 V on every Loaf. **Do not plug a 3.3 V device
into it:** its SDA and SCL would be at 5 V. SW1 does not change that.

J3's pin 1 (VCC) is the end of the header nearer the board's top edge
and the bus edge. **Check pin 1 to VCC before power:** the plug has no key, and a
cable turned round puts the supply on RX/SCL.

**Stack bus dead after fitting the carrier? Check its cable first.** In `3V3 I2C` a cable
turned round puts the carrier's supply pin on the slot's SCL, so the whole stack can
go silent. In `5V UART`, once firmware holds TX HIGH, it makes the Nano's D7
supply the carrier: 53 to 82 mA from a pin rated 40 mA.

The probe plugs into the carrier's own SMA jack, not into the Slice; see Fitting the
carrier.

## Nano pin map

| Nano pin | Net | Use |
| --- | --- | --- |
| D2 | E_STOP | E-stop input, LOW = stop, through the buffer U4 |
| D3 | INT | slot bus |
| D4 | SYNC | slot bus |
| A4 / A5 | I2C_DAT / I2C_CLK | slot bus I2C |
| D5 | CH1_OFF | carrier OFF |
| D7 | CH1_TX | Nano TX to carrier RX (proxy) |
| D8 | CH1_RX | carrier TX to Nano RX (proxy) |
| D12 | LED | status LED D1, a side-emitting WS2812B-4020 at the bottom edge |

D5, D7 and D8 keep the 2022 board's channel-1 pins; D6, D9 and D10
(its channel 2) are free here and carry channel 2 on Slice_ACAR_L2L.
The status LED, on D5 in the Slice template, moves to D12.

E_STOP (bus pin 6) reaches the buffer U4 (74LVC1G17) through R3 (1k), and U4
drives D2 through R6 (1k). R2 (100k) pulls U4's input to GND, so an open, unplugged or unseated line reads LOW, which is
stop. There is no pull-up in hardware. See [Firmware](#firmware) before you
load a sketch.

OFF has no pull-up on this board; the carrier pulls it up itself. Drive it
open-drain: output LOW turns the carrier and its EZO off, input (high
impedance) turns them on. Do not drive it high: a 5 V high would reach a
3.3 V carrier in direct mode.

**Do not use bread-slice-core's `StatusLed` on this board.** It drives D5, which here
is CH1_OFF: LOW at start switches the carrier and its EZO off, and the EZO is gone
from the bus as if it were broken. Each colour change then puts 5 V pulses on that line, which must
never be driven high. The status LED is on D12 and stays dark.
Use `bsc::StatusLedOn<12>`, in bread-slice-core from 0.2.2 on, as the test sketch does.

## Status

- Built: not yet built. The silkscreen title reads "G3 r1 11-2026".
- Hand parts: A1 (Arduino A000005), D1, J2 (Sullins PPTC101LGBN-RC), J3, SW1 (C&K
  JS202011CQN) and U2 (AP7361C-33E).
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
- Tested: no bench records.
- Known issues: [#9](https://github.com/feastorg/Slice_ACAR_S2L/issues/9)
  (buck jogs, e-stop firmware, Qwiic placement, panel notch and the
  first build, left after core v1),
  [#13](https://github.com/feastorg/Slice_ACAR_S2L/issues/13) (the carrier's
  height is worked out from drawings, not measured),
  [#7](https://github.com/feastorg/Slice_ACAR_S2L/issues/7) (move the
  mode switch to the front edge if it fits) and
  [#2](https://github.com/feastorg/Slice_ACAR_S2L/issues/2) (revive as
  ACAR: a 2-channel Atlas EZO carrier).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

### Modes

A slide switch (SW1) with two positions sets both the carrier's supply
and where its two data lines go. Each end of SW1 is marked on the silk;
the slider joins both commons to the two pins at one end.

| SW1 end (silk) | Carrier supply | Carrier TX/SDA, RX/SCL go to | Who talks to the EZO |
| --- | --- | --- | --- |
| `3V3 I2C`, direct (pads 1, 6) | 3.3 V | the slot bus SDA and SCL | the host (Loaf controller), over I2C |
| `5V UART`, proxy (pads 3, 4) | 5 V | the Nano's UART pins | the Nano, over UART |

The carrier pulls its data lines up to its own supply through 4.7 kOhm. A
carrier on the slot bus therefore always runs at 3.3 V, so it never pulls
a 3.3 V host's SDA and SCL up toward 5 V. A pull-up on the switch's control
line selects the UART side if the switch is between positions, which keeps
a carrier off the slot bus.

**Do not use `3V3 I2C` on a Loaf.** The slot bus runs at 5 V behind a level shifter
([SI1](https://github.com/feastorg/bread-infra/blob/main/spec/slice/slice-interface-1.md#logic-levels-and-pull-ups)),
and would pull a 3.3 V carrier's lines up to 5 V. Direct mode is only for a 3.3 V bus, which
no supported Loaf has. There it needs no Slice firmware: the host reads the EZO at
its own I2C address.

**On a Loaf use `5V UART`.** Today it works over USB only: the [bench test sketch](#firmware)
passes text between USB and the EZO. The Nano firmware that would relay the EZO to the
slot bus does not exist yet, so the Loaf's controller cannot read the EZO.
**An EZO that was set to I2C must first go back to UART,** on the bench: send it `Baud,9600` over
I2C, or switch it by hand as its datasheet shows. The sketch does not hear it before that.

#### Changing the mode

1. On the bench, set the EZO's protocol: `I2C,n` for direct mode, or
   `Baud,n` for proxy mode (Atlas EZO datasheets).
2. Power the Slice off.
3. Move SW1 to the end marked for the mode. On a new board, check it
   once with a meter before a carrier goes on: J3 pin 1 reads 3.3 V
   with SW1 at the `3V3 I2C` end and 5 V at the `5V UART` end.

An EZO left in UART mode on the slot bus drives SDA from its TX line and
can hang the bus.

A direct-mode carrier adds its 4.7 kOhm pull-ups to the host's own.
Keep to at most two direct-mode carriers on one bus, across all
Slices.

**Give each EZO its own address first,** with `I2C,n`. Two of one type collide on
the bus, on this Slice or on another. As shipped, dissolved oxygen is 97, ORP 98,
pH 99, conductivity 100 and RTD 102.

### Firmware

Only a bench test sketch, a PlatformIO project in `firmware/`. It passes text between
USB and the EZO in `5V UART` mode, switches the carrier off and on, and reads the e-stop
input, for the steps of [`docs/testing.md`](docs/testing.md). It has not run on hardware.
For the bus, Nano firmware that relays EZO traffic is still missing.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U4 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3 and D4 are INT and SYNC, and D5 is CH1_OFF, which must never
be driven high.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

## Fitting the carrier

Order the probe with an SMA plug. Atlas also sells the pH, conductivity and dissolved
oxygen probes with BNC, which does not fit the carrier's jack.

The carrier lies flat on four standoffs over the top right of the
Slice (A2: four holes, no pads), turned so its SMA jack points toward
the front panel and down, toward the Nano's USB side. Its holes also fit turned
round by 180 degrees: go by `SMA` and `HEADER` on the silk. The carrier is
modified before it goes on:

1. **Take the kit header off.** Desolder the right-angle 1x05 header
   the carrier ships with.
2. **Fit a new header on the bottom.** Solder a stock 1x05 2.54 mm
   right-angle male header to the carrier's **bottom** side, in the
   same holes, pins pointing inward (toward the middle of the
   carrier), with its plastic about 1 mm off the board.
3. **Cut the rear socket tails.** Cut the three tails of the rear EZO
   socket row flush with the carrier's bottom (0.5 mm or less), so
   the cable housing passes under them.
4. **Use 3/16 in (4.78 mm) #4-40 female-female hex standoffs**, 3/16 in
   across flats (RAF 2052-440-AL or equal), not the 11 mm ones in the
   Atlas kit, with a #4-40 x 1/8 in pan screw at each end (two 5/32 in
   ones can meet inside the standoff); the cable
   runs under the carrier in that gap. The EZO top then stands about
   18.4 mm above the Slice: 4.78 mm standoff, 1.59 mm carrier board,
   7.0 mm EZO socket (carrier datasheet, Gen 2, V 1.6, page 2) and
   5.0 mm of EZO above the socket (EZO-pH datasheet, V 6.2, page 6:
   10.8 mm overall, of which 5.8 mm is pin). With the taller parts of
   Atlas's 3D model (8.7 mm socket, 5.29 mm EZO) it is 20.4 mm, which
   `slice.yaml` declares. The slice case roof is 21.57 mm above the
   board. On the kit's 11 mm standoffs it would stand 24.6-26.6 mm.

The Slice keeps both copper layers 4 mm clear of each A2 hole centre,
so a #4-40 screw head (4.6 mm), a #4-40 or M3 nut, or a 1/4-in hex
standoff (corners at 3.67 mm) never touches its ground. The carrier's
datasheet (Atlas Scientific, Electrically Isolated EZO Carrier Board
Gen 2, V 1.6, pages 1-2) draws its four holes with plated rings, and
its schematic does not show which ground, isolated or not, those rings
join.

The Dupont housing on the new header then lies under the carrier, in
the 4.78 mm gap. The header plastic, 1 mm off the carrier, and the
housing reach about 3.5 mm below the carrier, about 1.1 mm above the
Slice; with the header plastic flush on the carrier that is about
2.1 mm. The five wires turn toward the carrier's DC/DC
converter side, pass under the converter and rise to J3 beside the
carrier. The board keeps the space under the carrier free: no part
inside the carrier's outline.

### The cable

J3 is a vertical 1x05 male header beside the carrier, its row turned
to the carrier's angle, in the carrier header's order: VCC, OFF, GND,
TX/SDA, RX/SCL (pin 1 nearest the board's top edge).

Requirement: a 5-wire female-female jumper, 2.54 mm Dupont housings,
26 AWG or finer, about 3 inches (75 mm) long. Candidate: Pololu's
3-inch premium F-F jumper wires, or their 10-wire ribbon cable
(item 4560) peeled down to 5 wires. The kit's own cable is not used.

### Probe plug and the front panel

The SMA jack and the mated probe plug stay inside the case, behind the
sliding front panel. The plug measured just over 20 mm long on the
author's probes; the fit allows 21 mm. The probe coax turns inside the
case on a radius of about 15 mm, a design assumption rather than a
datasheet figure (about 5 times the 2.8 mm outside diameter of
RG-174), and leaves through a notch in the front panel:

| Notch | Slot frame | Board frame (x from the bus edge, y from the top edge) |
| --- | --- | --- |
| centre | A -31.82 | y 81.8, at the front edge (x 70) |
| width | 6.1 mm along A, -34.87 to -28.77 | y 78.75 to 84.85 |
| height | open bottom to N 7.43 | 8.7 mm above the top copper |

CE1 (`KMLib_Mechanical:Cable_Exit_W5.1mm`, no pads, not in the BOM or
the position files) marks where the coax crosses the panel face.
`slice.yaml` excepts it from `zones.front_edge` and declares the coax
top, 8.2 mm above the top copper, in `hardware.heights`. The case
library cuts the notch over CE1's courtyard, 0.5 mm wider on each side,
from the slot up to 0.5 mm above the coax: N -1.27 + 8.2 + 0.5 = N 7.43.

The jack points 66 degrees off the panel's normal. A 20 to 21 mm plug
ends about 5 mm short of the front edge, so the coax, turning toward the
panel on the 15 mm radius from the end of the plug, crosses the 2.0 mm
panel face at 34 to 36 degrees and spans y 79.26 to 84.33, 5.07 mm; CE1
is 5.1 mm wide. The SMA axis sits 2.0 mm above the carrier's bottom face
(Atlas's STEP model), so on the 4.78 mm standoffs it is 6.78 mm above
the top copper, and the coax tops out at 8.18 mm (N 6.91), above the
slot's N 6.0 top.

## Power

- U1 (AP63205) makes +5V from the bus +12V: the Nano, the LED, the carrier in
  proxy mode and U2.
- U2 (AP7361C-33E LDO) makes +3V3 from +5V: the carrier in direct mode
  and the Qwiic jack (J1).

Per the Atlas carrier datasheet, a carrier with an EZO draws 53 to 82 mA
at 5 V and 84 to 97 mA at 3.3 V, depending on the circuit. The highest figures, 82 and
97 mA, are for conductivity with no probe: in water it takes more, and the datasheet
does not say how much. Measure it on the first board.

## Provenance

The circuit is re-entered from **SLC_PHDO R0 2022**, the BREAD pH and
dissolved-oxygen carrier published on OSF:
[osf.io/zbg98](https://osf.io/zbg98/). That board had two carrier sockets
with I2C/UART jumpers and ran both carriers from 5 V. This revision keeps
its socket order and Nano pins and adds the switched supply, the 3.3 V
rail, local decoupling and the G3 S-format Nano template, r2 (12 V buck,
slot bus links, option-B Nano supply, mounting).

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
