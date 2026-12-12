# MiniPCB v2

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/8768) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `MiniPCB2` |
| Processor selected separately in the IDE | Fitted Teensy model |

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

- [Features](#features)
- [General Notes](#general-notes)
- [Design Notes](#design-notes)
- [Power and USB](#power-and-usb)
- [Choice of Stepper driver](#choice-of-stepper-driver)
- [ST4 interface](#st4-interface)
- [Hardware SPI interface](#hardware-spi-interface)
- [WiFi, Ethernet, and Bluetooth](#wifi-ethernet-and-bluetooth)
- [PPS](#pps)
- [Misc. I/O](#misc-io)

## Board guide

The image below shows an OnStep built on a MiniPCB Version 2. This design uses the Teensy3.2/4.0 and is a nice compact two axis telescope mount controller with good performance.

This PCB is designed fit (slides into) this enclosure: **[Aluminum Enclosure Electronic DIY PCB Instrument Project Box Case(100x71x26mm)](<https://www.ebay.com/itm/Aluminum-Enclosure-Electronic-DIY-PCB-Instrument-Project-Box-Case-100x71x26mm/331174761867?hash=item4d1b8dd58b:rk:2:pf:0>)**. The included case flat end panels can be prepared with very careful drilling, cutting, and filing to provide openings for the various connectors. Better, if a 3D printer is available the panels can be printed with little time or effort from **[these design files](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29>)**.

The very affordable EasyEDA service can be used to **[order this version of the PCB](<https://easyeda.com/hdutton/minipcb2>)** (or obtain the Gerbers.) You can see a comparison of micro-controller features **[here](<https://groups.io/g/onstep/wiki/Frequently-Asked-Questions-%28FAQ%29#performance>)** (again, this is an Teensy3.2/4.0.) The BOM with most required components is present in the EasyEDA schematic. That gets you most everything except the Teensy, stepper drivers, and 0.1" pin and socket headers, these can be obtained Amazon, eBay, etc.

*Whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc.)*

![MiniPCB v2: The MiniPCB Version 2, illustration 1](images/image-01.png)

> Source illustration 2 (The MiniPCB Version 2) could not be retrieved; see the linked original Wiki page.

---

### Features

- This controller was designed to be a compact and elegant basic goto controller. The specified components are of very good quality wherever possible, reliability rather than absolute lowest cost was the objective.

- Performance: The MiniPCB2 supports the Teensy3.2/4.0 micro-controllers. The Teensy3.2 has decent performance. The Teensy4.0 is *far faster* than any other OnStep supported MCU.

- Non-volatile memory/EEPROM: Built-in, no external device required. The Teensy3.2 has 2KB which is limiting for catalogs but fine otherwise. The Teensy4.0 has 1KB which is just enough to work though there is basically no catalog support.

- Easier OnStep firmware upload/update compared to some other options with a simple to configure software environment and an upload that doesn't require physical access to the controller.

- Easier WiFi firmware upload/update, the WeMos D1 Mini ESP8266 has a builtin micro-usb to plug into (just unplug the module from the PCB first!)

- Easier to solder with a minimum of solder points compared to other options.

- Back connections:

  - 1/8" mini stereo jack for the PEC sensor.

  - Two RJ45 8-pin jacks for the RA/Dec or Alt/Azm stepper motors.

    - Optionally use [AMP 1776275-4](<https://www.mouser.com/ProductDetail/TE-Connectivity-AMP/1776275-4?qs=%2Fha2pyFaduh5oRLpYFqVQ8qcITUL7S0THq6hvJLzD9U%3D>) screw terminals instead for better reliability & current handling. One of these days I'll get around to designing a screw down wire clamping back cover.
  - 1/8" mini stereo jack for Limit Sense and illuminated Reticle connections.

    - Optionally, these connectors can serve other purposes instead of their primary function:

      - Home switches.

      - [Feature control](<https://onstep.groups.io/g/main/wiki/19055#AUXILIARY>) (you may need to omit a capacitor for this.)
- Front connections:

  - Teensy's Micro-USB port provides a USB virtual serial port interface for connection from a PC.

  - Industry standard RJ12 jack ST4 interface with optional 5V power on pin 1. This supports the BHC and SHC but it is up to you to verify the compatibility of any other device attached (camera guide port, etc.)

  - Coaxial DC power jack, 24V 5A rated.
- Protection

  - Basic I/O ESD protection with capacitors and resistors where practical.

---

### General Notes
*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page and review the EasyEDA design and BOM before starting the build...***

OnStep can use different PINMAP designs and support for this device is in the **Config.h** file. It is called the MiniPCB2 (*using **[OnStep](<https://github.com/hjd1964/OnStep>)** release-3.16 or later.)*

---

### Design Notes
- **Voltage and Current Handling:** Trace widths are sufficient for 3A (3 Amps) of current to the stepper drivers. Most 0.1" pin-headers are 3A rated. The Molex KK are 4A rated. Current/voltage ratings of all components should be followed also. The power jack in the BOM is rated at 5A and 24VDC, I use a 2A fuse (the fuse is 32VDC rated.)

- **Components** Sources**:** I often use Mouser.com and the exact components (where available) are listed in the EasyEDA bill-of-material. Since EasyEDA doesn't always show full BOM details you may need to open the schematic and select the BOM from the toolbar to see full details. Some components like resistors and capacitors are avaialbe in kits with a variety of values for relatively low cost from eBay, Amazon, etc. I would not expect the quality of those to be in the same class as a respectable brand sourced from Mouser.com or Digikey or Farnell. This can be especially important for electrolytic capacitors.

- **Generic Components:**  Some components, such as resistors, are generic so feel free to pick a 1/8 watt or 0.1 watt metal film or carbon resistor of approximately the same value I used, give or take even 50% of the value is ok in all cases. LED's will be brighter or dimmer depending on their associated resistor value so feel free to experiment (within the limits of the LED) before soldering those in if you like. You could even buy a resistor kit for future projects and have all common values on-hand they don't cost much.

- **Polarity:** Many components have polarity markings. The resistor networks (like RP1) have a dot on the pin 1 end which matches with the small box on the PCB silk-screen. The electrolytic capacitors have the negative side clearly marked, that goes near the wide marking inside the circle on the silk-screen (the + is also present on the **other** side.) For LED's the short lead is the cathode (-) and that goes on the flat side of the silk-screen circle. Other components have a silkscreen that matches up with their appearance, the diodes and voltage regulators for example. Finally, be careful to plug in the modules correctly also! (microcontroller, stepper drivers, etc.)

- **Power Header:** The J1 power switch connection should be a Molex KK as specified or directly soldered leads from a switch. Since the case doesn't really have room for a switch I simply add a shunt to short these contacts so the board powers up when plugged.

- **Alternate Stepper Driver Output Connections:** There's 3.5mm spaced pads at each stepper driver output for decent size screw down terminal blocks ([AMP 1776275-4](<https://www.mouser.com/ProductDetail/TE-Connectivity-AMP/1776275-4?qs=%2Fha2pyFaduh5oRLpYFqVQ8qcITUL7S0THq6hvJLzD9U%3D>) for example) or soldering leads from DIN (etc.) jacks directly should that be favored over the RJ45 motor connections. This may be helpful in applications driving stepper motors requiring higher power levels or where you anticipate heavy use/harsh conditions.

- **Case Height for Teensy & WeMos D1 Mini**: The case this is designed to fit is too small for traditional break-away pin/socket headers on the Teensy and WeMos D1 Mini. So if building into the aluminum case this was designed for it is required that the Teensy3.2/4.0 and WeMos D1 Mini Pro use 0.1" machined pin and socket headers. These are easy to work with and set the component height at the correct level. The Stepper Drivers must that use standard 0.1" break-away pin and socket headers (which are slightly taller) and **these must be soldered down with care to be sure they are flush** with the PCB surfaces (stepper driver and MiniPCB!) Otherwise, the 1/2" thick aluminum heat-sink shims may not fit properly between the case cover and stepper driver.

- **Breakaway Pin and Socket Headers:** These breakaway pin headers (both types) are available on eBay, Amazon, etc. The pin headers can be broken off to any length you need by hand (best with needle nose pliers though.) The machined socket headers break away easily same as the pin headers. The standard socket headers take more effort though. A jewelers file kit usually has a little triangular file that can score the plastic to snap them off where you need. I use an xacto razor saw but the concept is the same. Another file can be used to trim up the end so the extra ragged plastic doesn't interfere (like it will at the stepper driver sockets if not filed down to the correct size.) I use a little bench grinder.

---

### Power and USB
The OnStep Mini should be powered from the motor supply.  A switching regulator provides 5V DC to the Teensy3.2/4.0 etc. *This has an input voltage range of 7V to 36VDC* *(other components limit us to **24VDC** however*.) The stepper driver you choose will have a voltage rating which must also be considered.

- The power switch header: There is a 2-pin power switch header labeled "J1", this header's pins must be connected together for the PCB to power up. A switch is not normally used for this build so a shunt should be placed over the pins.

To eliminate the possibility of powering the MiniPCB from the Teensy3.2/4.0's Micro USB connection V+ (5V) power, the Teensy3.2/4.0 has a trace that should be cut. You can see where the trace is on **[this page](<https://www.pjrc.com/teensy/pinout.html>)** labeled "cut to separate VIN from VUSB".

***never use the Teensy3.2/4.0's Micro USB connector to feed power into the Teensy3.2/4.0 and MiniPCB***

---

### Choice of Stepper driver
- Axis1/2 (RA/Dec or Azm/Alt) can be used with:

  - Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers (OnStep has similar driver models available, refer to its Wiki here.)

  - **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)** drivers.

  - [**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)  drivers:

    - This board is an excellent choice due to high step rates it's capable of.
  - *Tip:*

    - *Others drivers can work, usually with limitations or greatly increased complexity in implementation, but they are not recommended and not officially supported for this board.*

*** always follow the safety instructions when working with heat-sink compound ***
*** warning: never plug in or remove the stepper motor cables while powered up ***

---

### ST4 interface
Enable the fitted ST4 interface with `ST4_INTERFACE ON`; select `ST4_HAND_CONTROL` for the intended guiding or hand-controller use.

The 2k resistor network RP1 is for pulling up the ST4 lines to +3.3V and offers better noise immunity than the weak built-in pullups of the Teensy3.2/4.0.

There is also a pin header near the ST4's RJ12 modular jack **labeled "ST4 +5V"** (J6) where a shunt can be installed to place 5VDC on pin 1 of the jack (required if using a **[Smart Hand Controller](<https://onstep.groups.io/g/main/wiki/Smart-Hand-Controller>)**.)

It is up to you to confirm the electrical compatibility of anything you plug into this port.

---

### Hardware SPI interface
Not supported on the MiniPCB Version 2.

---

### WiFi, Ethernet, and Bluetooth
There is one WeMos D1 Mini footprint socket that uses SerialB (at Serial1 and active by default in OnStep) and any of the following can plug in. This design uses the alternate "swapped" serial port at WeMos D1 Mini D7 and D8.

For the WiFi and Ethernet devices follow **[these instructions](<https://onstep.groups.io/g/main/wiki/26881>)** to upload firmware.

- **WiFi** uses either an ESP8266 WeMos D1 Mini or ESP32 WeMos D1 Mini (a "TTGO T7 V1.3" for example.) A device with provision for external antenna is recommended, if using the standard aluminum case, i.e. a WeMos D1 Mini Pro.

- **Ethernet** uses a Teensy3.2/4.0, W5500 module, and a custom PCB. Once this module is assembled it plugs right into the WeMos D1 Mini socket and positions the Ethernet jack at the case edge where a cutout can be made to allow access to the RJ45 connector.

- **Bluetooth** uses an HC05 and **[custom PCB](<https://easyeda.com/hujer.roman/bt_for_minipcb2>)**. Once this module is assembled it plugs right into the WeMos D1 Mini socket. Experience so far has shown it works acceptably from within the case without an external antenna.

- **Tips:**

  - The WeMos D1 Mini Pro needs to have a "0 Ohm" SMT resistor moved (soldered in alternate position) to disable the on-board antenna and enable external antenna connection. This is a delicate process and requires moderate soldering skill. I moved the resistor first to see how difficult that was, then removed it and bridged the correct SMT pads with solder (0 ohm so either way is fine.) You can see info. about this process **[here](<https://raspi.tv/2017/how-to-use-external-antenna-on-wemos-d1-mini-pro-surface-mount-rework-video>)**.

---

### PPS
A Pulse Per Second signal from a GPS or RTC can be used to improve the timing accuracy of OnStep even though the Teensy3.2/4.0 has a fairly accurate crystal oscillator and this isn't needed for most users.

The connection is, however, supported on Pin28 (solder pad) on the bottom of the Teensy3.2/4.0.

---

### Misc. I/O
**Limit Sense** and the **Illuminated Reticle** output are on a 3.5mm mini stereo jack to the right of the stepper driver jacks. The jack's collar is Gnd, it's ring (middle) is the Limit Sense, and it's tip is the Illuminated reticule. The Limit Sense input is protected against ESD/noise with a 0.1uF capacitor and a reasonably strong 2K pull-up resistor. A switch (or series of switches wired in parallel) can close pulling the limit sense LOW to stop any slew and tracking. This can be physical limit switches and/or an emergency stop button. The Illuminated reticle output is NOT current limited but is protected against ESD/noise with a 0.1uF capacitor. If using this to directly drive an LED be sure to add a resistor in series to limit the current.

Notes:

- It is also possible to use this jack for Home Switches instead. In this case a short wire (or provision for a shunt) should be installed on the PCB at D2 (STA2) to connect the strong pullup resistor R2 to the Aux4 line (otherwise used for Status LED2/Illuminated Ret) to provide better ESD/noise protection.

**PEC,** periodic error correction input, is on a 3.5mm mini stereo jack to the left of the stepper driver jacks (near the Wifi antenna.) The jack's collar is Gnd, it's ring (middle) is the PEC Sense, and it's tip is the 3.3V source. This arrangement can be used with an optical encoder or hall-effect (magnetic) sensor with minimal or no additional circuitry. This input is also protected against ESD with a 0.1uF capacitor.

*** warning: never plug in or remove the Limit SW, Reticle, or PEC cables while powered up ***

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
