# MaxPCB v2

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/8960) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

MaxPCB2 is [deprecated for new builds](../../deprecated.md).
OnStepX support and this guide remain available for existing controllers.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `MaxPCB2` |
| Processor selected separately in the IDE | Teensy 3.5 or 3.6 |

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
- [Power](#power)
- [USB](#usb)
- [Choice of Stepper driver](#choice-of-stepper-driver)
- [ST4 interface](#st4-interface)
- [Hardware SPI interface](#hardware-spi-interface)
- [Bluetooth](#bluetooth)
- [WiFi, Ethernet, and Bluetooth](#wifi-ethernet-and-bluetooth)
- [DS3231 RTC (and I2C)](#ds3231-rtc-and-i2c)
- [Misc. I/O](#misc-io)

## Board guide

*If you are looking for information on an earlier version of the MaxPCB that page can be found **[here](<../v1/README.md>)**.*

The image below shows OnStep telescope controllers built on the MaxPCB Version 2 PCB. This design uses the Teensy3.5 or Teensy3.6 and offers a great balance of features and performance including the ability to operate the mount and two focusers or a focuser and rotator. It provides internal sockets for a DS3231 RTC and Wifi (or Ethernet.) It also has I/O brought out on a DB9 connector where it's easy wire other devices in, like a PEC sensor and encoders and home switches.

The case this Max series PCB is designed to fit is here: **[Aluminum Enclosure Electronic DIY PCB Instrument Project Box Case(120x97x40mm)](<https://www.ebay.com/sch/i.html?_from=R40&_trksid=p2510209.m570.l1313&_nkw=Case+120x97x40mm&_sacat=0>)**. The the included case flat end panels can be prepared with very careful drilling, cutting, and filing to provide openings for the various connectors. Better, if a 3D printer is available the panels can be printed with little time or effort from **[these design files](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29/Max%20series%20panels>)**.

The very affordable EasyEDA service can be used to **[order this version of the PCB](<https://easyeda.com/hdutton/maxpcb2>)** (or obtain the Gerbers.) You can see a comparison of micro-controller features **[here](<https://groups.io/g/onstep/wiki/Frequently-Asked-Questions-%28FAQ%29#performance>)** (again, this is an Teensy3.5 or Teensy3.6.) The BOM with most required components is present in the EasyEDA schematic, however, here in the US one can use **[this](<https://www.mouser.com/ProjectManager/ProjectDetail.aspx?AccessID=be36205d59>)****[Mouser.com project](<https://www.mouser.com/ProjectManager/ProjectDetail.aspx?AccessID=be36205d59>)** to order. That gets you most everything except the Teensy, stepper drivers, and 0.1" pin and socket headers, these can be obtained Amazon, eBay, etc.

*Whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc.)*

![MaxPCB v2: The MaxPCB Version 2, illustration 1](images/image-01.png)

---

### Features
- This controller was designed to be an elegant goto controller with support for the most desirable secondary features available in OnStep. The specified components are of very good quality wherever possible, reliability rather than absolute lowest cost was the objective.

- Performance: The MaxPCB2 supports the Teensy3.5 and Teensy3.6 micro-controllers. The Teensy3.5 has very good performance. The Teensy3.6 is *easily faster* than any other OnStep supported MCU, with the exception of the Teensy4.0.

- Non-volatile memory/EEPROM: Built-in, no external device required. The Teensy3.5 and 3.6 both have 4KB which is enough for user catalog storage. These also support an EEPROM chaining where the 4KB of EEPROM on the DS3231 RTC module is used alongside the Teensy's for 8KB total.

- Easier OnStep firmware upload/update compared to some other options with a simple to configure software environment and an upload that doesn't require physical access to the controller.

- Easier WiFi firmware upload/update, the WeMos D1 Mini ESP8266 has a builtin micro-usb to plug into (just unplug the module from the PCB first!)

- Back connections:

  - A pair of jacks to the RA/Dec or Alt/Azm stepper motors.

  - A pair of jacks to the focuser/rotator stepper motors.

  - A 1/8" mini stereo jack for Limit Sense and Illuminated Reticle connections.
- Front connections:

  - Teensy's Micro-USB port provides a USB virtual serial port interface for connection from a PC.

  - Industry standard RJ12 jack ST4 interface with optional 5V power on pin 1. This supports the BHC and SHC but it is up to you to verify the compatibility of any other device attached (camera guide port, etc.)

  - A D-SUB 9-pin jack (DB9.) This has connections for the PEC index signal, encoders, and home switches. There are **[screw terminal DB9 plugs](<https://www.amazon.com/Connector-Adapter-Terminal-Signal-Module/dp/B071DS5GTW/ref=sr_1_3?dchild=1&keywords=screw+terminal+db9&qid=1592736917&s=industrial&sr=1-3>)** to simplify hookup of these devices.

  - Coaxial DC power jack, 24V 5A rated.
- Internal connections:

  - The I2C bus pass-through is available on the DS3231 RTC module. This can accept an BME280 I2C weather sensor (Temperature, Pressure, and Humidity.)

  - An spare LVTTL (3.3V) serial port is available on the PCB under the DS3231 RTC module. This can be used to attach a Bluetooth module, a second USB virtual serial port, etc.
- Protection

  - Basic I/O ESD protection with capacitors and resistors where practical.

---

### General Notes
*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page and review the EasyEDA design and BOM before starting the build...***

OnStep can use different PINMAP designs and support for this device is in **Config.h** file. It is called the MaxPCB2 (*using **[OnStep](<https://github.com/hjd1964/OnStep>)** release-3.16 or later.)*

---

### Design Notes
- **Voltage and Current Handling:** Trace widths are sufficient for 3A (3 Amps) of current to the stepper drivers. Most 0.1" pin-headers are 3A rated. The Molex KK are 4A rated. Current/voltage ratings of all components should be followed also. The power jack in the BOM is rated at 5A and 24VDC, I use a 2A fuse (the fuse is 32VDC rated.)

- **Components** Sources**:** I often use Mouser.com and the exact components (where available) are listed in the EasyEDA bill-of-material. Since EasyEDA doesn't always show full BOM details you may need to open the schematic and select the BOM from the toolbar to see full details. Some components like resistors and capacitors are avaialbe in kits with a variety of values for relatively low cost from eBay, Amazon, etc. I would not expect the quality of those to be in the same class as a respectable brand sourced from Mouser.com or Digikey or Farnell. This can be especially important for electrolytic capacitors.

- **Generic Components:**  Some components, such as resistors, are generic so feel free to pick a 1/8 watt or 0.1 watt metal film or carbon resistor of approximately the same value I used, give or take even 50% of the value is ok in all cases. LED's will be brighter or dimmer depending on their associated resistor value so feel free to experiment (within the limits of the LED) before soldering those in if you like. You could even buy a resistor kit for future projects and have all common values on-hand they don't cost much.

- **Polarity:** Many components have polarity markings. The resistor networks (like RP1) have a dot on the pin 1 end which matches with the small box on the PCB silk-screen. The electrolytic capacitors have the negative side clearly marked, that goes near the wide marking inside the circle on the silk-screen (the + is also present on the **other** side.) For LED's the short lead is the cathode (-) and that goes on the flat side of the silk-screen circle. Other components have a silkscreen that matches up with their appearance, the diodes and voltage regulators for example. Finally, be careful to plug in the modules correctly also! (microcontroller, stepper drivers, etc.)

- **Power Header:** The J1 power switch connection should be a Molex KK as specified or directly soldered leads from a switch. Since the case doesn't really have room for a switch I simply add a shunt to short these contacts so the board powers up when plugged.

- **Alternate Stepper Driver Output Connections:** There's 3.5mm spaced pads at Axis1/2 stepper driver outputs for decent size screw down terminal blocks ([AMP 1776275-4](<https://www.mouser.com/ProductDetail/TE-Connectivity-AMP/1776275-4?qs=%2Fha2pyFaduh5oRLpYFqVQ8qcITUL7S0THq6hvJLzD9U%3D>) for example) or soldering leads from DIN (etc.) jacks directly should that be favored over the RJ45 motor connections. This may be helpful in applications driving stepper motors requiring higher power levels or where you anticipate heavy use/harsh conditions. The Axis3/4 stepper driver outputs (for focuser or rotator) have similar provision for 2.54mm screw down terminals ([Phoenix Contact 172672](<https://www.mouser.com/ProductDetail/Phoenix-Contact/1725672?qs=Ul7CXFMnlWXX93F9bOV2pQ%3D%3D>) for example) too.

- **Case Height**: If building into the case (and panels) this was designed for it is required that the microcontroller use standard 0.1" break-away pin and socket headers.

- **Breakaway Pin and Socket Headers:** These breakaway pin headers (both types) are available on eBay, Amazon, etc. The pin headers can be broken off to any length you need by hand (best with needle nose pliers though.) The standard socket headers often don't come in the correct length (or are cheaper to buy in standard sizes) so they take more effort to size. A jewelers file kit usually has a little triangular file that can score the plastic to snap them off where you need. I use an xacto razor saw but the concept is the same. Another file can be used to trim up the end so the extra ragged plastic doesn't interfere (like it will at the stepper driver sockets if not filed down to the correct size.) I use a little bench grinder.

- **Tip:**

  - When sizing the socket headers for the stepper drivers the spacing tolerances are tight so check them carefully to be sure you have a good fit with all installed before soldering. I like to purchase 8 position sockets to avoid this. You do get 4x 8-position with a WeMos D1 Mini Pro Kit too though.

---

### Power
The OnStep Max should be powered from the motor supply.  A switching regulator provides 5V DC to the micro-controller, etc. *This has an input voltage range of 15V to 36VDC* *(other components limit us to **24VDC** however*.) You can also omit the 12V regulator and bridge the pads as indicated on the silkscreen (with a jumper wire) to allow operation in the 7 to 12VDC range instead. The stepper drivers you choose will have a voltage ratings which must also be considered.

- The power switch header: There is a 2-pin power switch header labeled "J1", this header's pins must be connected together for the PCB to power up. A switch is not normally used for this build so a shunt should be placed over the pins.

---

### USB
The MaxPCB makes use of the Teensy3.5/3.6's Micro-USB port. To eliminate the possibility of powering the MaxPCB from the USB connection V+ (5V) power, the Teensy has a trace that should be cut. You can see where the trace is on **[this page](<https://www.pjrc.com/teensy/pinout.html>)** labeled "cut to separate VIN from VUSB".

***never use the Teensy3.5/3.6's micro USB connector to feed power into the Teensy and MaxPCB***

---

### Choice of Stepper driver
- Axis1/2 (RA/Dec or Azm/Alt):

  - SilentStepStick TMC2130 or TMC5160 ([**read about these drivers**](<https://onstep.groups.io/g/main/wiki/TMC2130-Information>) before buying!) are driver options described for this board (operating in SPI mode) and are the recommended drivers. Many options are available with these, see OnStep's configuration file. For the TMC5160 usually no heat-sink is required. For the TMC2130 use heat-sink shims (two aluminum bars 5/16" x 5/16" x 1-5/8" and 3/8" x 3/8" x 1-5/8" stacked to reach the case top they are held in place with electrically insulating heat-sink adhesive tape and have heat-sink compound between them.) To adjust Vref or access the drivers after the shim is in place you must gently pry the edge of the heat-sink shim up while holding the stepper drivers down. It helps if the controller was recently on and/or the shim is warmed up a bit to release the tape.

  - Many other drivers can work too but you'll have to devise your own aluminum shim or use the factory heat-sinks, there's a **[summary here](<https://onstep.groups.io/g/main/wiki/StepStick-Driver-Summary>)**.

  - ***Tip:***

    - Usually the maximum current for a pair of TMC2130 stepper drivers in this design is 1.5A peak which is 1.06A RMS, *however the exact limit will depend on the stepper motors, power supply voltage, typical ambient temperatures, etc.*
- Axis3/4 (Focuser and/or Rotator):

  - The SilentStepStick TMC2208 is the preferred driver for these sockets. Any available micro-step mode can be selected using the jumpers described above and they default to stealthChop mode for quiet operation.

  - The A4988, DRV8825, and LV8729 are great options as well due to their very low cost and especially for tin-can stepper motors there is often no advantage to using a more advanced stepper driver.

  - The stepper driver/motor supply for this section is regulated at 12V and can supply up to 1A continuous. I recommend staying at or under 0.7A to leave some margin in use. How much current should be supplied depends on the stepper motor and application and this limit. To figure out if it's ok to simply set Vref to give the full current for the stepper motor make sure the power P=IV (current * voltage) is <= 4.2 watts. For a NEMA17 3.9V 1.5A motor that's 5.8 watts, so a bit too much, but feel free to reduce the current to a level that can be handled and use that (or less) as a basis (1.0A) for the Vref setting instead. Setting Vref is covered **[here](<https://groups.io/g/onstep/wiki/4-Stepper-Driver-Adjustment>)**.

  - These stepper driver sockets allow a single fixed micro-step mode selected on the 3x3 pin headers under to each stepper driver.

  - Each header has pins labeled with M0, M1, and M2 (as they are called for a DRV8825 but named otherwise depending on the stepper driver.) Other pins on the headers are labeled "G" or "3V3". So, placing a jumper (shunt) between M0 and the 3V3 row will pull the M0 pin HIGH. Placing a jumper between M0 and the G row (if present) will pull the pin LOW. Omitting the jumper will leave the pin floating OPEN.

  - Normally these drivers use lower power levels and so no heat-sink is required but the small ones usually included with various Step Stick drivers fits within the case without issue.

*** always follow the safety instructions when working with heat-sink compound ***
*** warning: never plug in or remove the stepper motor cables while powered up ***

---

### ST4 interface
The ST4 interface is automatically setup for operation on the correct pins (10,11,12,13) by the configuration file. You simply have to turn the option on. If the hand-control option is used additional capabilities become available, read the configuration file for more information. The 2k resistor network RP1 is for pulling up the ST4 lines to +3.3V and offers better noise immunity than the weak built-in pull-up resistors of the micro-controller. There is also a pin header near the ST4's RJ12 modular jack **labeled "ST4 +5V"** (J12) where a shunt can be installed to place 5VDC on pin 1 of the jack (required if using a **[Smart Hand Controller](<https://onstep.groups.io/g/main/wiki/Smart-Hand-Controller>)**.) It is up to you to confirm the electrical compatibility of anything you plug into this port.

---

### Hardware SPI interface
Not supported. *Note: This is separate from the SPI interface used for the TMC2130 stepper drivers.*

---

### Bluetooth
A BT module like the HC05 can be attached to a spare serial port, see the "Misc. I/O" section below.

---

### WiFi, Ethernet, and Bluetooth
There is one WeMos D1 Mini footprint socket that uses SerialB (at Serial1 and active by default in OnStep) and any of the following can plug in. This design uses the alternate "swapped" serial port at WeMos D1 Mini D7 and D8. There is also a pin-header under the DS3231 RTC module that uses SerialC (at Serial4 and NOT active by default in OnStep) where an additional device can be wired in, though that will take more effort.

For the WiFi and Ethernet devices follow **[these instructions](<https://onstep.groups.io/g/main/wiki/26881>)** to upload firmware.

- **WiFi** uses either an ESP8266 WeMos D1 Mini or ESP32 WeMos D1 Mini (a "TTGO T7 V1.3" for example.) A device with provision for external antenna is recommended, if using the standard aluminum case, i.e. a WeMos D1 Mini Pro.

- **Ethernet** uses a Teensy3.2, W5500 module, and a custom PCB. Once this module is assembled it plugs right into the WeMos D1 Mini socket and positions the Ethernet jack at the case edge where a cutout can be made to allow access to the RJ45 connector.

- **Bluetooth** uses an HC05 and **[custom PCB](<https://easyeda.com/hujer.roman/bt_for_minipcb2>)**. Once this module is assembled it plugs right into the WeMos D1 Mini socket. Experience so far has shown it works acceptably from within the case without an external antenna.

- **Tips:**

  - The WeMos D1 Mini Pro needs to have a "0 Ohm" SMT resistor moved (soldered in alternate position) to disable the on-board antenna and enable external antenna connection. This is a delicate process and requires moderate soldering skill. I moved the resistor first to see how difficult that was, then removed it and bridged the correct SMT pads with solder (0 ohm so either way is fine.) You can see info. about this process **[here](<https://raspi.tv/2017/how-to-use-external-antenna-on-wemos-d1-mini-pro-surface-mount-rework-video>)**.

---

### DS3231 RTC (and I2C)
This provides the date/time as well as a PPS signal. The Teensy3.5/3.6 have a fairly accurate crystal oscillators and so PPS isn't needed for most users but if the DS3231 RTC available PPS can be used to improve tracking, though I doubt anyone will be able to tell the difference.

The typical DS3231 RTC modules have a second set of pads that let you access the I2C bus if you want to add other I2C devices.

OnStep currently supports three optional devices on this interface.

- The DS3231 RTC.

- The AT24C32 EEPROM (often onboard DS3231 modules.) Note: this selection isn't of much in this case use since the Teensy3.x already has faster EEPROM.

- The BME280 environmental sensor (for temperature, barometric pressure, humidity.)

***on the MaxPCB version 2.0, the PPS signal was incorrectly routed to the 32KHZ pin of the DS3231 where it should have gone to the SQW pin. If you really want the PPS feature (which again is not required) a quick fix would be to solder bridge the corresponding SQW and 32KHZ pins on the MaxPCB and cut off the module's 32KHZ pin***

---

### Misc. I/O
**Limit Sense** (Aux7) and the **Illuminated Reticule** (Aux8) output are on a 3.5mm mini stereo jack to the right of the stepper driver jacks. The jack's collar is Gnd, it's ring (middle) is the Limit Sense, and it's tip is the Illuminated reticule. The Limit Sense input is protected against ESD with a 0.1uF capacitor and a reasonably strong 2K pull-up resistor. A switch (or series of switches wired in parallel) can close pulling the limit sense LOW to stop any slew and tracking. This can be physical limit switches and/or an emergency stop button. The Illuminated reticule output is NOT current limited but is protected against ESD with a 0.1uF capacitor. If using this to directly drive an LED be sure to add a resistor in series to limit the current.

**A DB9 Connector** (D sub-miniature 9-pin) provides connections for:
 Pin 1: Ground
 Pin 2: Vsel (3.3V or 5V according to the **shunt position labeled "VSEL"** near the DB9 connector, J9)
 Pin 3: Encoder 1B, encoder input going to the WeMos D1 Mini (pulled up or down according to the **shunt position labeled "ENC PULL"** between the DB9 and WeMos D1 Mini, J10)
 Pin 4: Encoder 2B, encoder input going to the WeMos D1 Mini (as above, **shunt position "****ENC** PULL")
 Pin 5: PEC
 Pin 6: AUX3, typically used for a Home SW on RA or Azm
 Pin 7: AUX4, typically used for a Home SW on Dec or Alt
 Pin 8: Encoder 1A, encoder input going to the WeMos D1 Mini (as above, **shunt position "****ENC** PULL")
 Pin 9: Encoder 2A, encoder input going to the WeMos D1 Mini (as above, **shunt position "****ENC** PULL")

- The **shunt position labeled "VSEL"** also controls the pull-up voltage (if **shunt position "****ENC** PULL" is set for pull-up) for Encoder pins 3,4,8,9.

- **Tips:**

  - The Vsel shunt must be set to 3.3V or 5V, not omitted!

  - Signals from PEC, AUX3, and AUX4 travel to the main MCU.

  - The Teensy3.5 is 5V tolerant but the Teensy3.6 is NOT 5V tolerant.

  - Signals from the Encoder pins travel to the WeMos D1 Mini (ESP8266.)

  - The ESP8266 pins are not 5V tolerant (there was a time a year or three back when most everyone thought its pins were 5V tolerant and we have a long history of using it like it is.)

**SerialC (Teensy3.5/3.6 Serial4)** Located under the DS3231 RTC this pin header has +5V and +3.3V power available in addition to the RX4 and TX4 connections. I suggest using a right angle pin-header in these pads or solder the wires directly in.

- For a Bluetooth module most users go with the Sparkfun Bluetooth Mate Silver or an HC05. In both cases refer to the BT module's manual or hookup guide to be sure the device is in slave mode and operating at 9600 baud. I leave it to the user to figure out connectors or other provision to get the BT signal outside of the aluminum case!

*** warning: never plug in or remove the Limit SW/Reticule or DB9 Connector or Serial cables while powered up ***

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
