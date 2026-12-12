# MiniPCB v1 and v1.3

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/3990) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

**MiniPCB v1 is [deprecated for new builds](../../deprecated.md); v1.3 remains
current.** This shared guide covers both revisions. Select the actual revision
when configuring an existing controller. [MiniPCB v2](../v2/README.md) also remains current.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `MiniPCB / MiniPCB13` |
| Processor selected separately in the IDE | Fitted Teensy model |

For v1 use `MiniPCB`; for v1.3 use `MiniPCB13`. Keep the revision-specific network-programming arrangement.

1. Complete the assembly and power checks below for the actual board revision.
2. [Prepare and upload OnStepX](../../../setup/controller.md#teensy-controllers).
3. [Check motor direction, travel, current, and Stop](../../../setup/mount.md).
4. [Check switches](../../../setup/inputs.md) and [establish the starting position](../../../operate/startup.md).

TMC drivers, GPS parsing, DS3231 support, and the supported ambient-sensor
drivers are built in. Older external TMCStepper, TinyGPSPlus, Makuna DS3231,
and Adafruit ambient-sensor library instructions do not apply to those paths.
Other selected features can still require libraries; see
[firmware prerequisites](../../../setup/controller.md#install-the-needed-software).

For a BME280, use `WEATHER_SENSOR_TPH_BME280` with the fitted address (`0x76`
or `0x77`). See [sensor setup](../../../setup/weather.md). Do not copy an older
`WEATHER` example over an explicit newer sensor selection.

The following Wiki guide retains its board-specific construction, connector,
component, and revision information. Older OnStep software procedures are
identified as historical where retained. Supplier links and prices are source
references, not a current stock or price check. Custom driver wiring is covered
by the [technical driver guide](../../../../src/lib/axis/motor/stepDir/WIRING.md).

## In this guide

- [OnStep Mini notes for Rev. 1.27x PCB](#onstep-mini-notes-for-rev-127x-pcb)
- [Power and USB](#power-and-usb)
- [Choice of Stepper driver](#choice-of-stepper-driver)
- [ST4 interface](#st4-interface)
- [Hardware SPI interface](#hardware-spi-interface)
- [WiFi, Ethernet, and Bluetooth](#wifi-ethernet-and-bluetooth)
- [PPS](#pps)
- [Misc. inputs](#misc-inputs)
- [Special notes for vertical builds (as done for my EM10 mount)](#special-notes-for-vertical-builds-as-done-for-my-em10-mount)

## Board guide

The image below shows an OnStep built on a **[MiniPCB Version 1](<https://easyeda.com/hdutton/OnStepMiniPCB_BT_v1_24-cb1f4ebb3e044cec91131b18f35d7f36>)**. This PCB is designed primarily for situations where we want the controller built into the mount though 3D printable case designs are available. If building a basic controller in its own case the MiniPCB Version 2 is the way to go.

The very affordable EasyEDA service can be used to order an updated version of the PCB used to build this (or obtain the Gerbers.) There's a **[BOM (bill-of-material)](<https://easyeda.com/hdutton/OnStepMiniPCB_BT_v1_24-cb1f4ebb3e044cec91131b18f35d7f36>)** that lists all of the components needed to assemble one of these also on EasyEDA.

In current OnStepX, select this controller with `PINMAP` in `Config.h` as shown above.

*Not shown here but whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc.)*

![MiniPCB v1 and v1.3: The MiniPCB Version 1, illustration 1](images/image-01.jpg)

---

### OnStep Mini notes for Rev. 1.27x PCB
It's up to you to understand the design, connection, limitations, and use of this device and its components, I accept no responsibility.

Use current OnStepX with the controller selection listed above. Older OnStep configuration files are not interchangeable with the current configuration.

Trace widths are sufficient for 3A (3 Amps) of current to the stepper drivers. Most 0.1" pin-headers are 3A rated. The Molex KK are 4A rated. Current/voltage ratings of all components should be followed also. The power jack in the BOM is rated at 5A and 24VDC, I use a 2A fuse (the fuse is 32VDC rated.)

I source most of my components from Mouser.com and again the exact components used are listed in the EasyEDA BOM (bill-of-material.)

Some components, such as resistors, are generic so feel free to pick a 1/8 watt or 0.1 watt metal film or carbon resistor of approximately the same value I used, give or take even 50% of the value is ok in all cases. LED's will be brighter or dimmer depending on their associated resistor value so feel free to experiment (within the limits of the LED) before soldering those in if you like. You could even buy a resistor kit for future projects and have all common values on-hand they don't cost much. I built with 1/4 watt resistors since that's what I have on-hand and they are a tight fit (a bit larger) but it worked out fine.

I specified Molex KK type connectors for the stepper drivers, fan, PEC, etc. These are not required in most cases (the J1 power switch connection should be a Molex KK as specified, or directly soldered leads, though.) There are other connectors like mini screw down terminals that can be used instead or break-away headers or right angle Molex KK. The list goes on and on, the 0.1" spacing on these is very common for components.

If you're planning to socket the Teensy3.2/4.0, Stepper Drivers, ESP-01, etc. I recommend, as part of your "kit" for building electronics stuff, that you get a pack of 0.1" break-away pin and socket headers. These are available on eBay, Amazon, etc. The pin headers can be broken off to any length you need by hand (best with needle nose pliers though.) The socket headers take more effort. A jewelers file kit usually has a little triangular file that can score the plastic to snap them off where you need. I use an xacto razor saw but the concept is the same. Another file can be used to trim up the end so the extra ragged plastic doesn't interfere (like it will at the stepper driver sockets if not filed down to the correct size.) I use a little bench grinder.

Now to wire up switches, sockets, etc. you can build up nice jumper leads with the matching Molex KK series. Or for a cheaper option get a good quality set of jumper wires with 0.1" pin/socket headers pre-installed (I use the SparkFun ones.) Again, quality is important, the cheap knockoff ones don't have heavy gauge wire.

---

### Power and USB
The OnStep Mini should be powered from the motor supply.  A switching regulator provides 5V DC to the Teensy3.2/4.0 etc. *This has an input voltage range of 7V to 36VDC* *(other components limit us to **24VDC** however*.) The stepper driver you choose will have a voltage rating which must also be considered.

- The power switch header: There is a 2-pin power switch header labeled "J1", this header's pins must be connected together for the PCB to power up.

For durability and to eliminate the possibility of powering the MiniPCB from the USB connection's V+ (5V) power, the MiniPCB has a full-sized USB-B connector.  The nearby header has D-, D+, and possibly V+ and/or Gnd pins. The D-, D+ pins provide a data connection between the PC and the Teensy3.2

- One option is to use the D- and D+ solder pads on the back of the Teensy3.2 near its Micro USB connector. I use a good quality socket header jumper (from Sparkfun) and twist the lead before cutting one side off to the lengths required and stripping about 1/8" bare. I then tin the bare wire with solder in preparation for soldering to the Teensy's D- and D+ pads. With the wire end parallel the bare section is laid across the pads and a light touch on the wire with the solder iron from above makes the connection. The jumper lead sockets can then be plugged into the USB connector pins D-, D+ (D- to D- and D+ to D+.)

*Note: For older MiniPCB designs where there is a ground pad "Gnd" next to the D- and D+ pads (for a 3 or 4-position Molex KK connector) near the MiniPCB USB connector run a ground wire from the Teensy through-hole* **near its reset button* (***[identified here](<https://www.pjrc.com/store/teensy32.html>) and marked "G" on the Teensy's back)* to this ground or its corresponding connector pin.*

*Note:* **For older MiniPCB designs where there is a* V+* *pad next to the D- and D+ pads* **(for a 4-position Molex KK connector)* **do not connect it to anything**.*

- Another option is to use a cut-off (right angle) Micro USB cable plugged into the Teensy3.2/4.0 with the D-, D+, and Gnd leads plugged into the MiniPCB's USB header's corresponding pins. Note that the 3D printable case design isn't made to accommodate this however and some modifications to the side panel will probably be necessary.

***never use the Teensy3.2/4.0's Micro USB connector to feed power into the MiniPCB***

---

### Choice of Stepper driver
- For Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers:

  - The MISO signal (driver status) is optional and requires jumpers connecting **RST** and **MISO** by installing shunts/jumpers at AUX1 to M3 and at AUX2 to M3 as shown below in lieu of the other options on these headers:

    ![MiniPCB v1 and v1.3: The MiniPCB Version 1, illustration 2](images/image-02.png)

- For **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)** drivers:

  - Install shunts/jumpers connecting **M3** to **M4** for both Axes as shown below:

    ![MiniPCB v1 and v1.3: The MiniPCB Version 1, illustration 3](images/image-03.png)

  For [**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)  drivers:

  - This board is an excellent choice due to high step rates it's capable of. No jumpers (as above) need to be installed for this.

---

### ST4 interface
Enable the fitted ST4 interface with `ST4_INTERFACE ON`; select `ST4_HAND_CONTROL` for the intended guiding or hand-controller use.

The 2k resistor network RP1 is for pulling up the ST4 lines to +3.3V and offers better noise immunity than the weak built-in pullups of the Teensy3.2/4.0. Be sure to solder the device to the bottom of the circuit board and watch that the pins/soldering doesn't interfere with the RJ12 modular connector.

---

### Hardware SPI interface
Not supported on the MiniPCB.

---

### WiFi, Ethernet, and Bluetooth
There is a ESP-01 ESP8266 and HC05 footprint sockets that use SerialB (at Serial1 and active by default in OnStep) and any of the following can plug in. This design uses the main serial port on the RX and TX pins.

For WiFi **[these instructions](<https://onstep.groups.io/g/main/wiki/26881>)** to upload firmware.

- **WiFi** uses an ESP-01 ESP8266. The antenna is positioned on the PCB corner to mitigate interference with other components on the PCB.

- **Bluetooth** uses an HC05 or HC06 module. Be sure to get one with pins matching the PCB silkscreen. In both cases refer to the BT module's manual or hookup guide to be sure the device is in slave mode and operating at 9600 baud.

- **Tips:**

  - This supports WiFi or Bluetooth, not both so pick one or the other.

  - If not using Aux1/2 for anything else (stepper driver SPI MISO) you can use shunts on AUX1 to ESP-GPIO0 and AUX2 to ESP-RST to enable firmware upload to the ESP8266 (ESP-01) through the Teensy3.2/4.0.

    ![MiniPCB v1 and v1.3: The MiniPCB Version 1, illustration 4](images/image-04.png)
  - If using BT and not the ESP-01 resistors at **R5**, **R6**, and **R7** can be omitted.

---

### PPS
A Pulse Per Second signal from a GPS or RTC can be used to improve the timing accuracy of OnStep even though the Teensy3.2/4.0 has a fairly accurate crystal oscillator and this isn't needed for most users.

The connection is, however, supported on Pin28 (solder pad) on the bottom of the Teensy3.2/4.0.

---

### Misc. inputs
**Limit Sense**, labeled "**Lm"** near the stepper driver outputs. The two position connector has ground on Pin 1 and an input signal on Pin 2 which is normally pulled HIGH (3.3V) by a resistor R4. A switch (or series of switches wired in parallel) can close (pulling Pin 2 LOW) to stop any slew and tracking. This can be physical limit switches and/or a emergency stop button.

**PEC,** periodic error correction input, labeled "**PEC**" near the stepper driver outputs. The three position connector has ground on Pin 1, an input signal on Pin 2, and 3.3v power on Pin 3. This arrangement can be used with an optical encoder or hall-effect (magnetic) sensor with minimal or no additional circuitry. Often the critical RA axis of the mount uses a worm-wheel gear. The worm has machining errors that repeat once per cycle and a physical sensor makes sure OnStep always knows where the worm is in that cycle.

**FAN,** This provides 5V power to run a little cooling fan if required. I've never used it since the idea of blowing damp air through my controller just doesn't appeal to me! In a larger sealed (metal?) case/box with proper design I can see using it.

---

### Special notes for vertical builds (as done for my EM10 mount)
- I used a panel mount DC power jack and just soldered the terminals down to the PCB. This takes a coaxial DC plug 5.5mm OD, 2mm center pin.

- The Fuse holder/fuse combination is too tall on the front of the PCB. It can be installed on the back or contacts bridged and install a fuse elsewhere.

- For the EM10 controller I soldered a mini toggle switch directly to the PCB. Actually I installed a pin header first then soldered the switch terminals to that.

- I did not use sockets for the Teensy3.2, stepper drivers, or ESP8266 in this build (too tall.)

- 0.1" Pin headers for the stepper motors, PEC, and the Stat2 LED (for polar 'scope illuminated reticule) were all soldered to the back of the PCB.

- Additional Parts for the 3D printed panel design:

  - Mouser #: 611-7101-001, Mfr: 7101SYZQE, Desc. Toggle Switches ON-ON SPDT SLDR MNT (not documented but likely to work)

  - Mouser #: 490-PJ-005A, Mfr: PJ-005A, Desc. DC Power Connectors Power Jacks (not documented but likely to work)

  - Mouser #: 154-UL-6662, Mfr: Same, Desc. Modular Connectors / Ethernet Connectors JACK PCB 6P-6C BLK

  - Mouser #: 710-61400413321, Mfr: 61400413321, Desc. USB Connectors WR-COM Type B 4Pin Vertical Female

  - Mouser #: 576-0297002.WXNV, Mfr. #: 0297002.WXNV, Desc.: Automotive Fuses32V 2A Mini

Here's the vertical built MiniPCB during test fitting with its 3D printed face plate (**[the STL and CAD files are available](<https://groups.io/g/onstep/files/OnStep%20Mini%20PCB,%20cases%20and%20panels,%20etc.>)**):

![MiniPCB v1 and v1.3: The MiniPCB Version 1, illustration 5](images/image-05.png)

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
