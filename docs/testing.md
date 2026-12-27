---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on.

- **You need** a Nano with the test sketch; a bench supply for 12 V with a current limit and an output
  switch; a meter; an oscilloscope; 1 kΩ on two clip leads, the **stop lead**; a female-female jumper
  wire; and from step 12 on the Atlas carrier, changed as the README says ("Fitting the carrier"), its
  five-wire cable, one EZO circuit that is still in UART mode at 9600 as it is delivered, its SMA probe,
  that probe's calibration solution in a beaker, and a bare metal rod.
- **The test sketch** is in `firmware/`. Load it with the Nano on the desk, from the repo's root:
  `pio run -d firmware -t upload`, then `pio device monitor -d firmware`, 115200 baud. Opening the monitor
  usually resets the Nano, and a second later the sketch prints
  `Slice_ACAR_S2L test sketch: off, on, d2, loop`. The monitor does not show what you type. A line ends
  with Enter, whatever the monitor sends for it.
  - `off` makes D5 an output LOW, which switches the carrier and its EZO off. `on` makes D5 an input again,
    and the carrier is on. It is also on after every reset. The sketch answers `off` or `on`.
  - `d2` prints the e-stop input, `D2=0` or `D2=1`, where 0 is stop.
  - `loop` sets D7 LOW, then HIGH, and prints D8 each time, such as `D8=0 1`.
  - Every other line goes to the EZO, and the sketch shows it as `> C,0`. What the EZO sends is printed.
    `not sent, type it again` means over 40 characters, or one that no command has, such as a backspace.
  - Type one line and wait for the answer. A character can get lost when both sides talk at once, above
    all in pasted text or from a monitor that sends whole lines. **Before `Cal`, `Factory`, `I2C` or
    `Baud` send `C,0` and wait for `*OK`:** then the EZO is silent. It keeps what a cut line did: `Cal,?`
    cut to `Cal` calibrates a dissolved oxygen EZO. If the line behind the `>` is not what you typed, do
    the whole calibration again. `C,1` starts the readings again. After `I2C` or `Baud` the sketch no
    longer hears the EZO.
  - D1 is blue for a second after a reset, then red while D2 is 0 and green while it is 1. **Without the
    stop lead red and `D2=0` are right.** On the desk D2 and D8 are not connected, so any D2 is right.
  - It has not run on a board.
- **What can hurt.** This board has no dangerous voltage. The board can be destroyed: nothing protects U1
  against reversed polarity, and 12 V on a signal pin destroys the Nano. A carrier cable turned round puts
  the supply on a data pin.
- **"Switch off"** means: take the USB cable out, switch the 12 V off, and wait until +5V reads under 0.5
  V. **If something smokes or gets hot: the 12 V first, at the supply's output switch, then USB.**
- **Where to clip.** Ground is pin 3 of J3, or pin 1 of J2. Oscilloscope ground only there. **Never on the
  carrier's SMA jack:** its shell belongs to the isolated side, and an oscilloscope's ground there would
  join probe and earth. "+12V" is the bare pad of D2, which is not fitted, nearer the bus socket J2, "+5V"
  the Nano's 5V pin (with the Nano out: the 4th hole from the end away from "USB", on the side away from
  the bus socket), "+3V3" the end of C6 nearer the board's top edge. J3's pin 1 is the end at the word
  `VCC`. With the cable on, measure at C10: the end nearer J3 is pin 1, the other end is ground.

## Before power

1. **Look.** Lay the board on something that does not conduct, with the Nano, the carrier and its cable
   off. D2, C14 and C15 stay empty. U2: the wide tab away from the board's top edge. JP1 to JP4 are
   bridged. SW1's slider stands at the end marked `5V UART`.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | +12V | GND | climbs above 10 kΩ | near 0: a short, or C1 |
   | +5V (socket, 5V) | GND | climbs above 1 kΩ | near 0: a short near U1, L1, D1 or U2 |
   | +3V3 | GND | climbs above 1 kΩ | near 0: a short near U2, C6 or J1 |
   | +5V | +3V3 | climbs above 1 kΩ | near 0: a bridge at U2 or SW1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | open: solder it. Without it +5V follows the 12 V and destroys D1, U2 and U3 |
   | J3 pins 2, 4 and 5, one by one | J3 pin 3 | above 1 kΩ | near 0: a bridge at J3 or U3 |

## First power

Supply minus to J2 pin 1 ("GND", at the end toward the board's top edge), plus to J2 pin 2 ("12V"),
**limit 0.2 A**. Check the polarity at the wire ends with the meter first. Pin 3, beside the plus, is the
bus clock SCL: 12 V must not touch it. Use the output switch, not a live plug.

3. Nano out. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V: +5V comes at 7.1 to 8.1 V
   and reads 4.95 to 5.10 V, +3V3 reads 3.2 to 3.4 V, J3 pin 1 reads the same as +5V, and under 0.05 A
   flows. Lower the supply: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.2 V: the 12 V off at once, then check U1's pin 1. From 5.1 to 5.2 V: write it down and go
     on. Supply at its limit: back to step 2.
   - +5V missing, or at other voltages: check R4, R5, U1 and L1. +3V3 wrong: check U2 before anything goes
     on J1 or J3.
4. **The `3V3 I2C` end.** Switch off, slide SW1 there, switch on: J3 pin 1 reads 3.2 to 3.4 V, and the end
   of R1 nearer U3 reads 0 V. Now the stop lead from J3 pin 1 to J3 pin 4: JP2 (SDA) reads 3.2 to 3.4 V,
   and JP1 (SCL) does not. Move it to J3 pin 5: now JP1 reads 3.2 to 3.4 V, and JP2 does not.
   - J3 pin 1 at 5 V: SW1's marks or joints are wrong. Never plug a carrier in there. SDA and SCL changed
     over, or neither: check U3.
5. **The `5V UART` end.** Switch off, slide SW1 back, switch on: J3 pin 1 reads the same as +5V, and the
   end of R1 nearer U3 the same. The stop lead from pin 1 to pin 4, then to pin 5: JP2 (SDA) and JP1 (SCL)
   both stay under 0.5 V. This is what keeps a 5 V carrier off the bus. SW1 stays at this end for the rest
   of the page.
   - SDA or SCL rises: check U3 and R1. In both cases switch off and take the stop lead off.

## USB and 12 V together

6. Put the Nano in, its USB socket over the word "USB". No Loaf, limit 0.3 A. USB in, 12 V off: +5V reads
   4.3 to 4.9 V (calculated), and +12V about 4 V, or less with the supply connected. D1 is blue for a
   second, then red, as the stop line is open.
   - +5V outside 4 to 5.3 V: USB out, back to step 2. D1 dark: check D1, and that the test sketch is
     loaded.
7. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on with USB in: the peak stays
   under 5.5 V, and +5V then reads 4.95 to 5.10 V. This once: normally the 12 V comes first. Switch the 12
   V off, wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must fire, or
   the first result proves nothing.
   - Above 5.5 V: check R4 and R5, and until then never have USB and 12 V on together.

## Functions, without the carrier

From here on: 12 V on first, then USB.

8. **The data path.** `loop` prints `D8=1 1`, from the pull-up that `SoftwareSerial` puts on D8. Switch
   off, join J3 pins 4 and 5 with the jumper wire, switch on: `loop` prints `D8=0 1`. If not: check U3, R1
   and SW1. `D8=0 1` without the wire: a bridge at J3. In both cases switch off and take the wire off.
9. **OFF.** The stop lead from J3 pin 1 to pin 2: pin 2 reads about 5 V, `off` brings it under 0.3 V, `on`
   back to about 5 V. If not: the sketch's D5, or the Nano's seat. Then switch off and take the stop lead
   off.

## E-stop

This Slice drives nothing on a stop: the EZO goes on measuring. It must read the line.

10. J2 pin 6 ("ESTOP") open: it reads 0 V, `d2` prints `D2=0`, and D1 is red. Switch off, clip the stop
    lead from the Nano's 5V pin through its 1 kΩ to J2 pin 6, and check that it touches neither pin 5,
    which is GND, nor pin 7. Never leave the 1 kΩ out. Switch on: pin 6 reads about 4.9 V, `d2` prints
    `D2=1`, and D1 is green. Take the clip off pin 6: `D2=0`, red.
    - Always 0: check R3, R6 and U4. Always 1: check R2 and U4. In both cases switch off and take the stop
      lead off before you go on.
11. **On a Loaf** with its e-stop wired and no other Slice in it. Switch off and take the supply wires
    off. Seat the Slice with the Loaf off. Loaf on, then USB. Stop released: `d2` prints `D2=1`, D1 green.
    Pressed: `D2=0`, red. Released: `D2=1`, green. USB out **first**, then the Loaf off, and the Slice
    out. Then back on the bench supply: the supply's wires as under First power, polarity checked with the
    meter again, limit 0.3 A.
    - Wrong only here: check the Slice's seat and the Loaf's e-stop.

## The carrier

12. **On the desk,** no EZO, no cable, meter on ohms, your fingers on one tip at most: from the carrier's
    GND pin to the SMA jack's shell, and to the socket hole that takes the EZO's GND pin, no reading,
    above 20 MΩ. Then from the ring of each mounting hole to the shell, to that socket hole, and to the
    GND pin: write down which it joins, if any. Atlas's datasheet does not say. A ring that joins the
    shell or that hole puts its standoff and screws on the probe's side: no clip, no earthed metal and no
    metal part of a case may touch them. If one ring joins the shell or that hole and another the GND pin,
    nothing metal may join those two standoffs, or the isolation is gone. If one ring joins both, do not
    use the carrier.
    - A reading in the first test: the carrier isolates nothing. Do not use it.
13. **The cable.** Everything off. Before the cable goes on: switch on, note the supply's current, switch
    off. Carrier on its standoffs as the README says, `SMA` toward the `SMA` on the board. Cable on.
    Before power, with the meter, from J3's joints on the back of the board to the joints on the carrier:
    J3 pin 1 to the carrier's VCC, pin 2 to OFF, pin 3 to GND, pin 4 to TX, pin 5 to RX, each under 1 Ω.
    Turned round: turn it. The standoffs must not touch any part. Do not unplug the cable again.
14. **Without an EZO.** Switch on: the carrier takes 15 mA at 5 V (datasheet), about 8 mA more at 12 V
    than without it (calculated). J3 pin 1, read at C10, is within 0.1 V of +5V. `off`: the current falls
    by about 6 mA. `on`: it comes back. If the supply shows only 10 mA steps, put the meter in the plus
    lead, on its mA range, with the 12 V off. Move its lead back to volts afterwards.
    - Much more current: switch off, and check the cable again.
15. **With the EZO,** limit 0.3 A. Switch off, plug it in the way its own pin names say, no probe. Switch
    on: its LED is green, blinking cyan at each reading. Type `C,0`: it answers `*OK`, and the readings
    stop. Then `i`: it answers `?i`, its type and a version, then `*OK`. `Status` ends in the EZO's own
    supply, about 3.9 V, which the carrier makes. The Slice's 12 V current is 25 to 45 mA higher than
    without the carrier (calculated from 53 to 82 mA at 5 V).
    - `*ER`: it did not understand the line behind the `>`: type it again. LED blue: it is in I2C mode.
      Change it back as its datasheet says ("Change to UART mode"). No answer: SW1, and TX and RX of the
      cable. LED dark: `on`.
    - `off`: its LED goes dark and it does not answer. `on`: `*RE`, and it answers again.
16. **An hour in the case,** the EZO in, `C,1`: a reading comes every second and never stops. Note +5V and
    the supply's current at the start and the end: +5V moves by less than 0.1 V, the current by less than
    10 mA. Nothing is too hot to touch. If it stops: note when, whether the Nano restarted (the sketch's
    first line comes again), and feel U1.

## Probe

17. Switch off, plug the probe into the SMA jack, and stand it in its calibration solution, in a beaker.
    Switch on: the reading settles, and lies near the solution's value (an EZO without calibration can be
    off; calibrate as its datasheet says, with `C,0` first). Note the supply's current again: conductivity
    takes more in water than any figure I have.
    - It does not move between two solutions: the probe, its plug, or the EZO's type. C10 under 4.8 V:
      switch off, and check SW1's joints.
18. **Isolation, with the probe in the water.** Switch off. Meter on ohms: from the metal rod in the same
    water to C10's ground end no reading, above 20 MΩ. If there is one: find the path, wet cable or
    standoff, before the probe goes near an earthed tank. Then take the rod and the probe out, rinse the
    probe, and store it as its datasheet says.

**A board that passes this page is still not ready for** the `3V3 I2C` end with a host: that needs a 3.3 V
bus and an EZO set to I2C with its own address (README, "Modes"). The test sketch does not talk to the
bus, so nothing there can read the EZO in `5V UART` mode either. J1, INT and SYNC have not been tested,
and nobody has tried the closed case with a mated probe plug. Steps 12 and 18 show that nothing leaks at a
few volts, not that the isolation holds a surge.

## Results

| What | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch, EZO type and version, carrier | | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.95 to 5.10 V, 6.1 to 7.4 V | | |
| 3: +3V3 | 3.2 to 3.4 V | | |
| 7: peak on +5V | under 5.5 V | | |
| 12: what the mounting holes join | | | |
| 14: current for the carrier alone | about 8 mA at 12 V | | |
| 15: current with the EZO | 25 to 45 mA at 12 V | | |
| 17: reading, and current in water | | | |
| 4, 5, 8 to 11, 13, 16 and 18: as written | yes | | |
