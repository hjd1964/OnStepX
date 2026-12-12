# MaxESP v4

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/33520) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `MaxESP4` |
| Processor selected separately in the IDE | ESP32 |

The v4i has two processors. Identify the OnStepX upload connection before flashing; the other processor can run SmartWebServer or an encoder bridge.

1. Complete the assembly and power checks below for the actual board revision.
2. [Prepare and upload OnStepX](../../../setup/controller.md#esp32-controllers).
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
- [Power, in](#power-in)
- [Power, regulators](#power-regulators)
- [Status and Power LEDs](#status-and-power-leds)
- [Microcontroller](#microcontroller)
- [Stepper driver section](#stepper-driver-section)
- [ST4 interface (optional but highly recommended)](#st4-interface-optional-but-highly-recommended)
- [WiFi, Ethernet, etc (optional but highly recommended)](#wifi-ethernet-etc-optional-but-highly-recommended)
- [Bluetooth (optional)](#bluetooth-optional)
- [Time Location Source (optional)](#time-location-source-optional)
- [Buzzer (optional)](#buzzer-optional)
- [Misc. I/O (all optional)](#misc-io-all-optional)
- [Errata and changes](#errata-and-changes)

## Board guide

The image below shows an OnStepX telescope controller built on the MaxESP Version 4.0 PCB. This design uses the ESP32 and offers a wonderful balance of features and performance including the ability to operate the mount and two focusers or a focuser and rotator. It provides an internal DS3231 RTC and external I/O brought out on a DB15 connector where it's easy wire other devices, like a PEC sensor and encoders and home switches and BME280 (ambient/weather) and GPS, etc. Additionally, this design uses some SMT components to make assembly and sourcing components much easier while still keeping the cost fairly low.

There are two variations of this board (this Wiki page focuses primarily on the **[Basic MaxESP4](<https://oshwlab.com/hdutton/maxesp4>)** but covers the differences where needed.) The very affordable EasyEDA service can be used to order any of these (or obtain the Gerbers to have them manufactured where you like.) The BOM with most required components is present in the EasyEDA schematic, nearly all components can be ordered from EasyEDA/LCSC, the sections below explain how to order everything needed to complete the build.:

- The **[Basic MaxESP4](<https://oshwlab.com/hdutton/maxesp4>)** (lowest cost) provides an internal socket for WiFi (or Ethernet) where you plug in a WeMos D1 Mini or similar.

- The **[MaxESP4i](<https://oshwlab.com/hdutton/maxesp4i>)** has two ESP32S microcontrollers integrated on the PCB and can provide BOTH WiFi and an Ethernet connections (**[Smart Web Server](<https://onstep.groups.io/g/main/wiki/26881>)** providing Ethernet on the secondary MCU while the primary MCU runs the website plug-in alongside OnStepX.) Or, for servos you can run the **[EncoderBridge](<https://github.com/hjd1964/EncoderBridge>)** on the secondary microcontroller. There are two front panel micro USB ports so both microcontrollers can be flashed with firmware updates without opening the case. Ethernet has its RJ45 port on the front panel positioned above the micro USB ports.

The case this Max series PCB is designed to fit is here: **[Aluminum Enclosure Electronic DIY PCB Instrument Project Box Case(120x97x40mm)](<https://www.ebay.com/sch/i.html?_from=R40&_trksid=p2510209.m570.l1313&_nkw=Case+120x97x40mm&_sacat=0>)**. The included case flat end panels can be prepared with very careful drilling, cutting, and filing to provide openings for the various connectors. Better, if a 3D printer is available the panels can be printed with little time or effort from **[these design files](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29/Max%20series%20panels>)**.

*Whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc.)*

![MaxESP v4: The MaxESP Version 4, illustration 1](images/image-01.png)

![MaxESP v4: The MaxESP Version 4, illustration 2](images/image-02.png)

---

### Features

- This controller was designed to be an elegant goto controller with support for the most desirable secondary features available in OnStepX.

- Performance:

  - The ESP32 micro-controller has plenty of RAM and flash memory resources for this application. It also has a floating point unit for fast alignment model calculations. This micro-controller's performance is in the same general class as the Blackpill STM32F411CE or Teensy3.5, that is, it's fast enough for OnStepX in almost any use case.
- Non-volatile memory/EEPROM

  - There is 4KB of EEPROM on the DS3231 RTC module and the ESP32 is capable of emulating 4KB of EEPROM as well.

  - The MaxESP4i board has an onboard MB85RC64 This is a 64-kbit (8-KiB) FRAM with high write endurance. It is used by setting NV_DRIVER to NV_MB85RC64 in Config.h
- Easy OnStepX firmware upload/update, most other controller options require more effort.

- Easy WiFi firmware upload/update, the WeMos D1 Mini Pro ESP8266 has a built in micro-usb to plug into (just unplug the module from the PCB first!)

- Supports TMC2209 or TMC2226 drivers in Axis1/2/3/4.

  - All can be configured for steps per degree/micron, current, and microstep mode, at runtime if using the Smart Web Server (SWS.)

  - GENERIC step/dir drivers and some other special cases (servos) are also possible.
- Back connections:

  - For the RA/Azimuth (Axis1) and Dec/Altitude (Axis2) stepper motors:

    - Choose either RJ45 jacks (uses Ethernet patch cords) or screw-down terminal blocks.
  - For the Rotator/Focuser2 and Focuser1 stepper motors:

    - Choose either RJ22 (4P4C phone style) or screw-down terminal blocks.
  - A 1/8" mini stereo jack for Limit Sense and Illuminated Reticle connections.
- Front connections:

  - The ESP32 has a micro-USB port and provides a USB virtual serial port interface for connection from a PC.

  - Industry standard RJ12 jack ST4 interface with optional 5V power on pin 1.

  - A D-SUB 15-pin jack (DB15.)

    - This has connections for the PEC index signal, encoders, home switches, I2C, spare LVTTL serial port, and PPS.

    - It also has both 5V and 3.3V power present.

    - There are **[screw terminal DB15 plugs](<https://www.amazon.com/CERRXIAN-Connector-Terminal-Breakout-Plastic/dp/B07JPHR9JZ/ref=sr_1_4?crid=3HXUA7R6UU9IV&dchild=1&keywords=db15+connector+male&qid=1619868238&sprefix=db15+conn%2Caps%2C140&sr=8-4>)** to simplify hookup of these devices.
  - Coaxial DC power jack, up to 24VDC in.
- Internal connections:

  - Optional power switch.

  - The I2C bus pass-through is available on the DS3231 RTC module.
- Protection

  - Basic I/O ESD protection with capacitors and resistors where practical.

---

### General Notes

*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page before starting the build...***

OnStepX can use different PINMAP designs and support for this device is in **Config.h** file. It is called the MaxESP4 (using **[OnStepX](<https://github.com/hjd1964/OnStepX>)**.)

If you upload that firmware and install the **[Smart Web Server on the WeMos D1 Mini (etc.)](<https://onstep.groups.io/g/main/wiki/26881>)** you will then have the ability to configure all four axes to match your mount/focusers from a web page.

Please review the Errata at the bottom of this page for any corrections or major revisions.

- **Tip:**

  - This board is NOT supported by OnStep release-4.24 and earlier.
- **Warnings:**

  - **Be careful to plug in the modules (WeMos D1 Mini, DS3231 RTC, stepper drivers, etc.) correctly, plug one of these in backwards and it may very well be the end of the controller.**

  - **Watch out for accidentally putting USB 5V power first before providing the** **7 to 24VDC** **into the controller power jack. When using stealthChop the drivers will calibrate based on the tiny 3.3V present on Vmot. Then when higher voltage is applied they will put way too much current into the motors. ALWAYS provide** **7 to 24VDC** **to the power jack** **before plugging USB in.**

  - **Ways around this problem:**

    - **Use the MaxESP4i since it doesn't have this issue.**

    - **Use spreadCycle only.**

    - **Tune the TMC2209 drivers Vref for the motors and leave current settings in Config.h OFF.**

    - **Use a USB cable with the 5V power conductor cut/disconnected.**

---

### Design Notes

- **Voltage and Current Handling:** Trace widths are sufficient for 3A (3 Amps) of current to the stepper drivers. Most 0.1" pin-headers are 3A rated. The Molex KK are 4A rated. Current/voltage ratings of all components should be followed also. I use a 2A fuse (the fuse is 32VDC rated.)

- **Component** Sources**:**

  - From LCSC.

    - I use LCSC to order most components and the exact components (where available) are listed in the EasyEDA bill-of-material (BOM.) To see the full BOM **[open the project](<https://easyeda.com/hdutton/maxstm3-6>)**, then open the schematic, and select the Fabrication->BOM item from the toolbar. You can also click on the **[Order Parts/Check Stock]** button at that point to begin the ordering process.
  - From elsewhere. The following parts can be ordered from **eBay, AliExpress, Amazon, Mouser, Farnell**, etc.

    - The micro-controller **ESP32**, search for "ESP32S" and be sure to get the model with 0.9" spacing between the pin-headers. These can normally be identified by their their lack of silkscreened pin labels on the top. For example, **[this](<https://www.ebay.com/itm/183392414182?hash=item2ab30a29e6:g:IvoAAOSwb1RhLabG&amdata=enc%3AAQAHAAAAwNFS1TaYi4HvXArd4YQxfBQ36RTIztAatmEM4%2FOkalegddxCvsfd9S%2BevNs0eBkXs2nCqH4Bkv%2FD8%2FycIqwF0GNPZLLLJXk%2Faj%2BCggb%2FFkSMRCtjP7s3qqxYDlTIuHuXYOdFb0E1SQI3ojz00UxrYvMyfPBBHY8ds5dNGU0OyM%2FjAY1SjGjaGTolFrpHT1WwXEyUyntVuj%2B4eCTpbLAD8paaxct0dlrmFCK2zzV7UizUAVXY6YfES%2Fb7U%2BgLoFjAYg%3D%3D%7Ctkp%3ABk9SR4CZlYjcYQ>)** appears to be the correct model.

    - The **Breakaway Socket and Pin Headers**. These come in a variety of types but you want ones that look like [**this**](<https://www.amazon.com/OCR-2-54mm-Breakaway-Connector-Arduino/dp/B0774VBJ3J/ref=sr_1_3?dchild=1&keywords=breakaway+headers+2.54mm+male+female&qid=1621858760&sr=8-3>). Search for "breakaway headers 2.54mm male female".

      - The pin headers can be broken off to any length you need by hand but this is best done with the help of needle nose pliers though.

      - The socket headers often don't come in the correct length, or are cheaper to buy in standard sizes, so they take more effort to size.

        - A jewelers file kit usually has a small triangular file, or use an Xacto razor saw, these can score the plastic to help snap the headers off where you need.

        - Another file, or small hobby bench grinder, can be used to carefully trim up the ends as sometimes they are against each other when installed. This is especially the case for the stepper drivers socket headers so check those carefully to be sure you have a good fit with all installed before soldering.

        - *Tips:*

          - *I like to purchase the 8 position socket headers to avoid this.*

          - *You get 4x 8-position sockets with an WeMos D1 Mini Pro Kit so that helps.*
    - The **DB15** female connector. **[Here's the exact part](<https://www.mouser.com/ProductDetail/Wurth-Elektronik/618015231121?qs=%2Fha2pyFadug4ZVR9R7JIQo5dzXhIoPWD96C5fHHQ%2FkWSLmATi0aAkw%3D%3D>)** from Mouser.com but I used **[these](<https://www.ebay.com/itm/172227531929>)**. Search for "DB15 right angle female". Don't get the "high density" smaller ones.

    - The two **RJ22** jacks for the focusers/rotator P/N 5555980-1. **[Here's the exact part](<https://www.mouser.com/ProductDetail/TE-Connectivity/5555980-1?qs=%2Fha2pyFadugJqhpD1O07ouQ5YHcOAADR%252BByyAz20Zxs%3D>)** from Mouser.com (which I use) but eBay **[has them](<https://www.ebay.com/itm/143861728551?hash=item217ed3c527:g:HpMAAOSw~tpfvZme>)** too. Search for "RJ9 right angle jack" or "RJ22 right angle jack" (RJ9 and RJ22 are in theory identical 4P4C four position four contact.)

      - *Note: the plastic mounting stubs at the bottom are within the body footprint (width) for the correct part, some have those protruding and will not work.*
    - The Voltage Regulator(s) 5V and 12V are **OKI78SR5** and **OKI78SR12**. Searching those parts on Mouser.com will bring them up. If ordering these you want the ones that stand up not the ones that lay flat. Instead, I recommend using **[these](<https://www.ebay.com/itm/175569869721?hash=item28e0c79b99:g:AhcAAOSwnwth57VL&amdata=enc%3AAQAHAAAA8KGW2G4PssMeDdGvrOA977bjDul6YAk4Ll7KPUN4wXEuLEYe8sJa1%2BRm1VsSBM%2B3kT77kmQrbxiw4jP4Oyh0QkgEG7rGd2T%2FQ9U0jZUgvPYw832SXJSuE%2BNphfUX3YT31P3IJI9cNToKALUWNSwsGb9Fn6EoqHKZNquCdB8rGu6hgq5xOKVVAHi4J0NGCQpZlBe1Z70XTLT%2FaOmOxR6UYyi4xwhcJmQOuhcP7eiwKXJlAem%2Fu2Nvt4tt%2F4qFL5kDVI4Q6IJYq9tCKQDHg5OISrx2hzZ8kBA8xrT%2FI%2BlWuIJ6hOxJZTG1NWbFO3V5HLhdCw%3D%3D%7Ctkp%3ABk9SR-7SwMzcYQ>)** (instructions for setting them up are below.) Strictly speaking only the 5V one is required, the 12V regulator is optional.

    - The **ZS042** module, for RTC (real time clock) and EEPROM. Search for "ZS042".

    - The **WeMos D1 Mini Pro**, for WiFi. Search for "WeMos D1 Mini Pro", if building in the aluminum case be sure to get the external antenna kit too. This is strictly speaking optional, you can use Ethernet or Bluetooth here instead, or nothing at all. More information about those other options can be found below.

    - The stepper drivers, see sections below.

---

### Power, in

The OnStep MaxESP4 is powered from a single supply that operates all stepper motors/drivers, micro-controllers, etc. This board has an input voltage range of 7V to 24VDC (or 15V to 24VDC if the 12V regulator for Axis3/4 is installed.)

- **Assembly:**

  - There is a 5.5mm x 2mm coaxial power jack, center positive, labeled **DC1** on the PCB. Solder this in place.

  - There is a fuse holder for DC rated automotive blade fuses, labeled **FH1** on the PCB. Solder this in place. A fuse of *up to 3A* can be used, however please measure and/or estimate the maximum current draw and select an suitably rated fuse instead. A 2A rated fuse is often appropriate.

  - There is a 2 position power switch connection on a Molex KK pin header, labeled **J1** on the PCB.

    - Option1: Solder a Molex KK 2-pin header in place and install a shunt so the board powers on when plugged in.

    - Option2: The 3D printed front panel has a knockout for **[a rocker switch](<https://www.amazon.com/gp/product/B08276JLGN/ref=ppx_yo_dt_b_search_asin_title?ie=UTF8&psc=1>)**.

      - You can solder the Molex KK part in place and use a KK or other quality connector/lead to connect the switch.

      - Or, you might want to solder a lead directly from the PCB to the switch.

      - I suggest using 24 AWG wire, or heavier, either way. NO cheap socket jumper leads here. Polarity doesn't matter.

![MaxESP v4: Power, in, illustration 3](images/image-03.png)

---

### Power, regulators

The 7V to 24V DC input power then needs to be dropped to 5V DC (and eventually to 3.3V too by an onboard linear regulator) to run the micro-controllers, etc, The focuser/rotator stepper drivers can (optionally) use 12V power from a regulator.

- The switching voltage regulator at **U7** (an OKI78SR5 or one of **[these](<https://www.ebay.com/itm/113831704809?hash=item1a80e5f8e9:g:y2cAAOSwPdNdOBjt&amdata=enc%3AAQAIAAAA0JD5UEgKWdBIvOnrIBzKDOTq4a1FFEDd0bMbCwwjCf1sKkXBYG7W%2FKS0WZXDck5HIGMnH6awRS59de3bzmB4iZmGDdSPBMqfDkgA65An9o%2F2%2BGUf5blrmMLA9%2B1h7%2BzMo1nAdtG22Yau0Z7F3OVzqZt1CPPz%2FadXmBc79Po2JrC8vepf8dZO%2FxnMn0r5842SgC3m4gGNQclk4rhJ6YhiI%2F4qE3bQeSSe%2BVfdhDDj5uiocGAHutP0u5l%2BLUB1JBkVl1okAv3RBPgqou8rPfbr7eY%3D%7Ctkp%3ABk9SR-7R69-jYw>)**, for example) provides 5V DC.  Solder this in place paying attention to the orientation (see PCB image at the top of this page.)

  - If using one of the eBay ones linked to above you should cut the trace where indicated (I use a very small common screwdriver to dig down into the PCB a little and clear a decent width of trace away.) Then solder-bridge the 5V selection:

    ![MaxESP v4: Power, regulators, illustration 4](images/image-04.png)
  - ***Tips:***

    - We use only VO+, GND, and IN+ pads, the EN pad can be left disconnected.

    - I use a 3-position breakaway pin header inserted into the module from its front side (and soldered in place on the back.) Then I carefully pry the black plastic bridge that holds the 3 pins together off. Finally, I bend each pin to 90° and solder the module to the PCB.

    - Another suitable 5V switching regulator that requires less soldering is **[here](<https://www.aliexpress.com/item/33017156248.html?spm=a2g0s.9042311.0.0.27424c4d4KzDJu>)**.
- There is also provision for installing a switching voltage regulator (for 12VDC) OR bypass jumper (for full input voltage) at **U6** to power the Axis3/4 stepper drivers.

  - If you decide to use the regulator (an OKI78SR12 or one of **[these](<https://www.ebay.com/itm/113831704809?hash=item1a80e5f8e9:g:y2cAAOSwPdNdOBjt&amdata=enc%3AAQAIAAAA0JD5UEgKWdBIvOnrIBzKDOTq4a1FFEDd0bMbCwwjCf1sKkXBYG7W%2FKS0WZXDck5HIGMnH6awRS59de3bzmB4iZmGDdSPBMqfDkgA65An9o%2F2%2BGUf5blrmMLA9%2B1h7%2BzMo1nAdtG22Yau0Z7F3OVzqZt1CPPz%2FadXmBc79Po2JrC8vepf8dZO%2FxnMn0r5842SgC3m4gGNQclk4rhJ6YhiI%2F4qE3bQeSSe%2BVfdhDDj5uiocGAHutP0u5l%2BLUB1JBkVl1okAv3RBPgqou8rPfbr7eY%3D%7Ctkp%3ABk9SR-7R69-jYw>)**, for example) to provide 12V DC keep in mind the input voltage range will need to be in the 15V to 24VDC range.
    If using one of the eBay ones linked to above you should cut the trace where indicated (I use a very small common screwdriver to dig down into the PCB a little and clear a decent width of trace away.) Then solder-bridge the 12V selection:

    ![MaxESP v4: Power, regulators, illustration 5](images/image-05.png)
  - If you decide to use the full input voltage for the focuser/rotator stepper drivers install a short wire (24 gauge) in the pads at U6 where the " ] " shaped symbol is on the silk-screen. Solder this in place. Be sure the wire doesn't contact the center terminal.

![MaxESP v4: Power, regulators, illustration 6](images/image-06.png)

---

### Status and Power LEDs

The Power LED simply illuminates when 5V power is present.

The **[Status LED](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#STATUS_LED>)** output is activated with STATUS_LED ON and will illuminate steady at boot if everything is ok otherwise it will flash error codes.

- **Assembly:**

  - There are two 3mm LEDs on the PCB, one at PWR and one at STA1.

  - Place the **PWR** LED with the long lead (Anode) in the lower through hole and solder in place so the plastic LED body is 3/16" above the PCB.

  - Place the **STA1** LED with the long lead (Anode) in the lower through hole and solder in place so the plastic LED body is 3/16" above the PCB.

  - Bend ea. LED lead set so the lens extends approximately 1/8" past the edge of the PCB so it can fit a little way through the front panel of the case. There should be a small gap between the PCB surface and the bottom of the lens, about 1/16".

  - ***Tips:***

    - ***For the MaxESP4i this step is not required.***

    - *The LEDs are best soldered in before the socket headers for the ESP32 are placed.*

      ![MaxESP v4: Status and Power LEDs, illustration 7](images/image-07.png)

---

### Microcontroller

This design uses an ESP32 microcontroller and they normally come with pin-headers already installed.

- **Assembly:**

  - Solder the two 19 position 0.1" socket headers in place near **IC1** where highlighted being careful to make them flush with the PCB surface and stand up straight.

  - ***Tip: For the* *MaxESP4i this step is not required.***

    ![MaxESP v4: Microcontroller, illustration 8](images/image-08.png)

---

### Stepper driver section

Axis1 (RA/Azm,) Axis2 (Dec/Alt,) Axis3 (Rotator or Focuser2,) and Axis4 (Focuser1):

- These sockets are designed for Trinamic **[UART Interface Type](<https://onstep.groups.io/g/main/wiki/30068#UART%20DRIVER>)** drivers.

- The bi-directional signal to/from the ESP32 is present on the pins labeled **RX** at U2, U3, U4, U5 for the TMC2209/TMC2226 drivers.

  - IF you use **[FYSETC TMC2209 v3.1](<https://wiki.fysetc.com/Silent2209/#v31-hardware-connection>)** or **[FYSETC TMC2226 v1.1](<https://wiki.fysetc.com/TMC2226/#tech-support>)** drivers no modifications are required.

  - IF you want to use another brand/model TMC2209 it might need modification by closing soldering jumpers on the driver or by solder bridging the drivers RX and TX pins on the top of the module so the MaxESP4 pins labeled **RX** connect directly to each TMC2209 chips PDN pin (refer to the driver schematic.)

- The[**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#GENERIC%20DRIVER>) can also work, but ESP32 performance tends to limit slew rates in this case.

- ***Tips:***

  - The pins marked **TX** and **DCO** are not used and are not connected to anything.

  - See the image at the top of this page for the correct stepper driver orientation when plugging in.

  - *Warning never plug in or remove the stepper motor cables while powered up.*

  - *Warning pay attention to the driver orientation in the socket.*
- **Assembly of Axis1/2 (RA/Dec or Azm/Alt):**

  - Solder the four 8 position 0.1" socket headers for **U2** and **U3** in place where highlighted (*be sure to read the Tip below*.)

  - The output connectors can be RJ45 jacks at **RJ1** and **RJ2** modular **OR** 3.5mm spaced screw down terminals at **JS1** and **JS2** (for higher current handling.) Solder one or the other of these connectors in place for these axes also.

    ![MaxESP v4: Stepper driver section, illustration 9](images/image-09.png)
  - **Tips:**

    - **The Stepper Driver socket headers must be soldered down with care to be sure they are flush** with the PCB surfaces (stepper driver and PCB!)

      - *I recommend first soldering one pin on each 8 position socket then examine and re-flow the solder if you need to adjust the socket.*

      - *You can use a stepper driver as a fixture while soldering to help position the socket headers accurately but do not remove the stepper driver until all soldering is done otherwise the socket might pull away leaving only the soldered contacts on the PCB.*
- **Assembly of Axis3/4 (Focuser and/or Rotator):**

  - Solder the four 8 position 0.1" socket headers for **U4** and **U5** in place where highlighted (*be sure to read the Tips above*.)

  - The output connectors can be **[RJ22 jacks](<https://www.mouser.com/ProductDetail/TE-Connectivity/5555980-1?qs=%2Fha2pyFadugJqhpD1O07ouQ5YHcOAADR%252BByyAz20Zxs%3D>)** at **RJ1** and **RJ2** modular **OR** 2.54mm (0.1") spaced screw down terminals at **JS3** and **JS4**. Solder one or the other of these connectors in place for these axes also.

![MaxESP v4: Stepper driver section, illustration 10](images/image-10.png)

- - ***Tips:***

    - *See Axis1/2 (RA/Dec and Azm/Alt) Assembly tips above.*

---

### ST4 interface (optional but highly recommended)

This connection allows plugging in a **[Basic Hand Controller](<https://groups.io/g/onstep/wiki/Basic-Hand-Controller>)** (for centering objects and a few other functions) or a **[Smart Hand Controller](<https://groups.io/g/onstep/wiki/Smart-Hand-Controller>)** (for full control.) It can also be used for autoguiding instead though that isn't common as better control methods are available (ASCOM or INDI pulse guiding for example.)

The OnStep **[ST4 Interface](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#ST4>)** is activated with ST4_INTERFACE ON

The Smart Hand Controller requires a shunt to be installed on the pin header near the ST4's RJ12 modular jack labeled **ST4 +5V** to place 5VDC on pin 1 of the jack.

*Warning: It is up to you to confirm the electrical compatibility of anything you plug into this ST4 port.*

- **Assembly:**

  - A shunt can be installed on the pin header near the ST4's RJ12 modular jack labeled **ST4 +5V** to place 5VDC on pin 1 of the jack (required if using a **[Smart Hand Controller](<https://onstep.groups.io/g/main/wiki/Smart-Hand-Controller>)**.)

    ![MaxESP v4: ST4 interface (optional but highly recommended), illustration 11](images/image-11.png)

---

### WiFi, Ethernet, etc (optional but highly recommended)

To provide WiFi or Ethernet connections there is provision for a second microcontroller device running the **[Smart Web Server](<https://onstep.groups.io/g/main/wiki/26881>)**. OnStepX then communicates with this device using a **[Serial Port](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#SERIAL_PORTS>)** command channel (SERIAL_B which is associated with the primary ESP32 Serial2 port.)

- **Tips**:

  - *The MaxESP4 ESP32 Serial2 port is connected to:*

    - *MaxESP4**: the WeMos D1 Mini socket pins labeled D7 (RX) and D8 (TX.)*

    - *MaxESP4i**: the secondary ESP32S swapped serial port (equivalent of the above WeMos D1 Mini socket design.*)
  - *There is an alternate firmware called the **[EncoderBridge](<https://github.com/hjd1964/EncoderBridge>)** for advanced users implementing **[Servos](<https://onstep.groups.io/g/main/wiki/29973>)** that can be used instead of the Smart Web Server.*

  - *Warning, pay attention to the device orientation in the socket.*

Any of the following can plug into this WeMos D1 Mini socket to provide:

- **WiFi** ESP8266 WeMos D1 Mini Pro (type with external antenna option.)

  - *The WeMos D1 Mini Pro needs to have a "0 Ohm" SMT resistor moved (soldered in alternate position) to enable the external antenna connection.*

  - *This is a delicate process and requires moderate soldering skill.*

    - *I moved the resistor first to see how difficult that was, then removed it and bridged the correct SMT pads with solder (0 ohm so either way is fine.)*

    - *You can see info. about this process **[here](<https://raspi.tv/2017/how-to-use-external-antenna-on-wemos-d1-mini-pro-surface-mount-rework-video>)**.*
- **WiFi** ESP32 WeMos D1 Mini (a "TTGO T7 V1.3" for example.)

  - A device with provision for external antenna is recommended if using the standard aluminum case.
- **Ethernet** uses a Teensy4.0 and W5500 module and a custom PCB for running the Smart Web Server.

  - Once this module is assembled it plugs right into the WeMos D1 Mini socket and positions the Ethernet jack at the case edge where a cutout can be made to allow access to the RJ45 connector.

**Assembly:**

- First, solder the 3-pin header at **ENC PULL** in place.

- Then, solder the two 8 position 0.1" socket headers in place where highlighted.

  - ***Tip: for the* *MaxESP4i this step is not required.***

![MaxESP v4: WiFi, Ethernet, etc (optional but highly recommended), illustration 12](images/image-12.png)

---

### Bluetooth (optional)

The ESP32 microcontroller running OnStepX can provide a Bluetooth SPP slave (but not WiFi also from the ESP32 running OnStepX, at the same time.)

This is activated in the **Extended.config.h** file with by setting SERIAL_RADIO BLUETOOTH

---

### Time Location Source (optional)

Select the appropriate **[Time Location Source](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** for one of the options below to activate support for it.

- **An ZS042 module with DS3231 RTC:**

  - Activate this option with the **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** setting: TIME_LOCATION_SOURCE DS3231

  - This I2C device provides the date/time as well as a PPS (pulse per second) signal and a AT24C32 4KB EEPROM to (optionally, instead of using ESP32 EEPROM emulation) hold runtime settings when OnStepX is powered off. They come with pins at a 90 degree angle but you can simply bend those pins straight with a pair of needle nose pliers then trim the little excess length off with a pair of diagonal cutters if you like.

  - *Tip:* *You must also install the CR2032 battery on the ZS042 (+ goes up) to keep time when power is off.*

    ![MaxESP v4: Time Location Source (optional), illustration 13](images/image-13.png)
  - **Assembly (the Aux7 jumper at J4 is required even if not using an ZS042 module):**

    - Solder the 6 position 0.1" socket header in place where highlighted. Also, solder a 5 position 0.1" pin header in place at **J4** for the optional **AUX7** pin connections.

      ![MaxESP v4: Time Location Source (optional), illustration 14](images/image-14.png)
- **GPS module:**

  - A GPS module can automatically supply Date/Time/Location when OnStepX is first started.

  - Activate this **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)**  option by setting TIME_LOCATION_SOURCE GPS and by doing the following:

    - There is no spare hardware serial UART, all are typically in use, so we setup a **[SoftwareSerial](<https://www.arduino.cc/reference/en/libraries/espsoftwareserial/>)** device.

    - The following example has the GPS serial interface attached to the Aux3/Aux4 pins (in lieu of any other functionality they might provide) on the DB15 connector.

      - *Tips:*

        - *See the DB15 diagram at the bottom of this page to help with wiring.*

        - *Per the usual with serial interfaces, RX on one device gets wired to TX on the other in both directions (though only GPS-TX to ESP32-RX at Aux3 is needed.)*

        - *GND and usually 5V are also required.*
    - The **[SoftwareSerial](<https://www.arduino.cc/reference/en/libraries/espsoftwareserial/>)** device is setup for GPS communications by adding the following lines to Config.h:
      #define SERIAL_GPS SoftSerial
      #define SERIAL_GPS_RX 14 // Aux3
      #define SERIAL_GPS_TX 13 // Aux4
      #define SERIAL_GPS_BAUD 9600 // or as the GPS device requires

- **Pulse Per Second:**

  - This option improves tracking accuracy by comparison of the microcontroller clock rate with an external source of higher accuracy and applying compensation for any inaccuracy.

  - Activate this feature with the **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** setting: TIME_LOCATION_PPS_SENSE LOW

  - The Pulse Per Second input on the DB15 connector can be wired to the GPS.

  - The Pulse Per Second signal from a DS3231 requires placing a shunt/jumper as shown below.

  - *Tips:*

    - *It is recommended to not use this option so Aux7 is available for other purposes since the ESP32 has a crystal oscillator of sufficient accuracy for most users even without PPS.*

    - *It is ok to provide 3.3V to the back stereo mini even while using Aux7.*

    - *Set the jumper/shunt at **J4** as required for your configuration, **the default is "Limit SW on back stereo mini jack"**:*

![MaxESP v4: Time Location Source (optional), illustration 15](images/image-15.png)

![MaxESP v4: Time Location Source (optional), illustration 16](images/image-16.png)

![MaxESP v4: Time Location Source (optional), illustration 17](images/image-17.png)

---

### Buzzer (optional)

This device is equipped with a **[Tone](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** (at GPIO12) for audible alerts. The **[Mount Status](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** setting STATUS_BUZZER ON activates a piezo buzzer.

**Assembly:**

- Use an active buzzer (search eBay, Amazon, etc. for "Active Buzzer 12mm 3V".)

- First, solder a short wire at R4 to bridge those pads.

- Then, solder the active buzzer in place at **SP1**, polarity matters and the + side is identified as shown below.

![MaxESP v4: Buzzer (optional), illustration 18](images/image-18.png)

- Another option: Use a small mini speaker (**[CUI CEM-1203](<https://www.mouser.com/ProductDetail/CUI-Devices/CEM-120342?qs=WyjlAZoYn50KzVdoYfaqpA%3D%3D>)**.) The **[Mount Status](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** setting STATUS_BUZZER 2000 activates a mini speaker.

![MaxESP v4: Buzzer (optional), illustration 19](images/image-19.png)

---

### Misc. I/O (all optional)

- **The 3.5mm Mini Stereo Jack:**

  - Located on the back panel all the way to the left.

  - By default its connections are associated with the [**Limit Sense**](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#LIMITS>) (Aux7 at GPIO23) input and the [**Illuminated Reticle**](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#RETICLE_CONTROL>) (Aux8 at GPIO25) output.

  - Activate the **[Limit Sense](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#LIMITS>)** by setting: LIMIT_SENSE LOW (normally open switches) or LIMIT_SENSE HIGH (normally closed switches.)

  - Activate the **[Reticle Contro](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#RETICLE_CONTROL>)**l by setting RETICLE_LED_DEFAULT 64 (which sets a brightness of 64 out of a range of 0 to 255.)

  - *Tips:*

    - *The jack's collar is GND, its ring (middle) is the Limit Sense, and its tip is the Illuminated reticle.*

    - *A switch (or series of switches wired in parallel) can close pulling the limit sense LOW to stop any slew and tracking. This can be physical limit switches and/or an emergency stop button:*

      ![MaxESP v4: Misc. I/O (all optional), illustration 20](images/image-20.png)
    - *The Illuminated reticle output is NOT current limited, if using this to drive an LED be sure to add a resistor in series to limit the current.*

    - *Warning never plug into or remove from the mini stereo jack while powered up.*
  - **Assembly:**

    - The jack (BOOMELE PJ-325M/3.5MM) gets soldered in place at **J2**.

      ![MaxESP v4: Misc. I/O (all optional), illustration 21](images/image-21.png)

**The DB15 Connector** (D sub-miniature 15-pin:)

- This rugged jack provides easy external access to a variety of I/O signals.

- For those who intend to use the encoders there are handy boards available for a variety encoder interfaces that plug into this port:

  - [For single ended AB encoders (and some others.)](<https://oshwlab.com/hdutton/db15exp-ab>)

  - [For differential AB encoders (and some others.)](<https://oshwlab.com/hdutton/db15exp-abd>)

  - [For BiSS-C interface encoders (only a few models are supported.)](<https://oshwlab.com/hdutton/db15exp-bissc>)
- There are also DB15 screw terminal jacks available from Amazon, eBay, etc. to make quick work of attaching devices to this port as shown below:

  ![MaxESP v4: Misc. I/O (all optional), illustration 22](images/image-22.png)
- The pins are as follows:

  - Pin 1: **AUX4**, default Home SW for Axis2 if enabled (ESP32 GPIO13)

  - Pin 2: **AUX3**, default Home SW for Axis1 if enabled (ESP32 GPIO14)

  - Pin 3: **Encoder 2A**, encoder input Dec/Alt A channel (WeMos D1 Mini socket)

  - Pin 4: **Encoder 2B**, encoder input Dec/Alt B channel (WeMos D1 Mini socket)

  - Pin 5: **Encoder 1A**, encoder input RA/Azm A channel (WeMos D1 Mini socket)

  - Pin 6: **Encoder** **1B**, encoder input RA/Azm B channel (WeMos D1 Mini socket)

  - Pin 7: **5V,** 500mA (from the on-board switching regulator)

  - Pin 8: **Ground**

  - Pin 9: **3.3V,** 150mA (from the ESP32 3.3V regulator)

  - Pin 10: **AUX7**, default PPS if enabled  (ESP32 GPIO23)

  - Pin 11: **PEC,** Periodic Error Correction (ESP32 GPIO39)

  - Pin 12: **I2C SDA**  (ESP32 GPIO21)

  - Pin 13: **I2C SCL** (ESP32 GPIO22)

  - Pin 14: Default ESP32 Serial port RX0 (normally USB.)

  - Pin 15: Default ESP32 Serial port TX0 (normally USB.)
- **Tips:**

  - *ESP32 pins aren't 5V tolerant.*

  - *For the device in the WeMos D1 Mini socket:*

    - *Teensy4.0 pins are NOT 5V tolerant.*

    - *The ESP8266 pins aren't 5V tolerant either really, but we have a long history of successfully ignoring that.*
  - *Warning never plug into or remove from the DB15 connector while powered up.*
- **Assembly:**

  - Just solder the DB15 socket in place at **JP1** as shown:

    ![MaxESP v4: Misc. I/O (all optional), illustration 23](images/image-23.png)

---

### Errata and changes

- MaxESP Version 4.0

  - Initial release.
- MaxESP Version 4.01

  - Encoder pullup was 5V now 3.3V

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
