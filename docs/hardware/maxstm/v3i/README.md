# MaxSTM v3 onboard processor

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/24727) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

The entire MaxSTM series is [deprecated for new builds](../../deprecated.md).
OnStepX support and this guide remain available for existing controllers.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `MaxSTM3I` |
| Processor selected separately in the IDE | Fitted STM32F401/F411 |

1. Complete the assembly and power checks below for the actual board revision.
2. [Prepare and upload OnStepX](../../../setup/controller.md#stm32-controllers).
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
- [USB](#usb)
- [Stepper driver section](#stepper-driver-section)
- [ST4 interface](#st4-interface)
- [WiFi, Ethernet, and Bluetooth](#wifi-ethernet-and-bluetooth)
- [DS3231 RTC](#ds3231-rtc)
- [Buzzer](#buzzer)
- [Misc. I/O](#misc-io)
- [Errata and changes](#errata-and-changes)

## Board guide

The image below shows OnStep telescope controllers built on the MaxSTM Version 3.6 PCB. This design uses the STM32F411CE and offers a wonderful balance of features and performance including the ability to operate the mount and two focusers or a focuser and rotator. It provides an internal socket for Wifi (or Ethernet.) The DC3231 RTC is built in, just add the battery. It also has I/O brought out on a DB15 connector where it's easy wire other devices in, like a PEC sensor and encoders and home switches and BME280 (ambient/weather) and GPS, etc.

The case this Max series PCB is designed to fit is here: **[Aluminum Enclosure Electronic DIY PCB Instrument Project Box Case(120x97x40mm)](<https://www.ebay.com/sch/i.html?_from=R40&_trksid=p2510209.m570.l1313&_nkw=Case+120x97x40mm&_sacat=0>)**. The included case flat end panels can be prepared with very careful drilling, cutting, and filing to provide openings for the various connectors. Better, if a 3D printer is available the panels can be printed with little time or effort from **[these design files](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29/Max%20series%20panels>)**.

The very affordable EasyEDA service can be used to **[order this version of the PCB](<https://easyeda.com/hdutton/maxstm3-6_cp_p>)** (or obtain the Gerbers.) The catch is that EasyEDA must have all SMT components in stock including the MCU which has only been available occasionally. When ordering you must first go to the Fabrication menu and select BOM. From there export the bill of material. Next, go to the Fabrication menu and select Pick and Place File and export that. The Pick n' Place file for the STM32F411CE orientation has been incorrect for me, its rotation is 180 degrees off. Correcting that by editing the PNP file is the only change I have made when ordering. When ordering the PCB with EasyEDA's assembly service you get the option to pick which components you want assembled, which for most is going to be nearly all, or all SMT (surface mount.) Some might want to solder down the larger electrolytic capacitors (C1, C2, C3) and battery holder as they are fairly easy, if you omit those here remember to add them to your through hole parts order later. I suggest skipping anything that's "hand soldered" in their list as we can do that ourselves. Near the end of the ordering process you will get a preview of how the components will be installed on the PCB, examine it carefully to confirm component orientation. Aside from the STM32F411 orientation problem there were several little issues that EasyEDA caught and fixed during their DFM (design for manufacturing) review whenever I ordered. More information on ordering the remaining through hole parts you will need can be found below.

*Whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc.)*

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 1](images/image-01.png)

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 2](images/image-02.png)

---

### Features
- This controller was designed to be an elegant goto controller with support for the most desirable secondary features available in OnStep.

- Performance: An onboard STM32F411CE micro-controller has plenty of RAM and flash memory resources for this application. It also has a floating point unit for fast alignment model calculations. This micro-controller's performance is in the same general class as the ESP32 or Teensy3.5, that is, it's fast enough for OnStep in almost any use case.

- Non-volatile memory/EEPROM: Built into the MaxSTM3.6 (SMT) is 8KB of high write endurance EEPROM.

- Moderate difficulty for OnStep firmware upload/update. Some devices seem to require more effort though (Bluepill/S6) but others are easier.

- Easier WiFi firmware upload/update, the WeMos D1 Mini Pro ESP8266 has a built-in micro-usb to plug into (just unplug the module from the PCB first!)

- Supports TMC2130 or TMC5160 drivers in Axis1/2/3/4. All can be configured for steps per degree/micron, current, and microstep mode, at runtime if using the Smart Web Server (SWS.)

- Back connections:

  - A pair of jacks to the RA/Dec or Alt/Azm stepper motors. Both RJ45 (for Ethernet patch cords) and screw-down terminals are allowed for stepper motor outputs (pick one or the other.)

  - A pair of jacks to the focuser/rotator stepper motors.

  - A 1/8" mini stereo jack for Limit Sense and Illuminated Reticle connections.
- Front connections:

  - Durable full sized USB-B port provides a USB virtual serial port interface for connection from a PC.

  - Industry standard RJ12 jack ST4 interface with optional 5V power on pin 1. This supports the BHC and SHC but it is up to you to verify the compatibility of any other device attached (camera guide port, etc.)

  - A D-SUB 15-pin jack (DB15.) This has connections for the PEC index signal, encoders, home switches, I2C, spare LVTTL serial port, PPS. It also has both 5V and 3.3V power present. There are **[screw terminal DB15 plugs](<https://www.amazon.com/CERRXIAN-Connector-Terminal-Breakout-Plastic/dp/B07JPHR9JZ/ref=sr_1_4?crid=3HXUA7R6UU9IV&dchild=1&keywords=db15+connector+male&qid=1619868238&sprefix=db15+conn%2Caps%2C140&sr=8-4>)** to simplify hookup of these devices.

  - Coaxial DC power jack, up to 24VDC in.
- Internal connections:

  - Optional power switch.

  - The I2C bus pass-through is available on the DS3231 RTC module.
- Protection

  - All I/O on the panel connectors has diode clamp ESD protection.

  - All 5V and 3.3V power on the panel connectors is poly-fused (0.5A.)

---

### General Notes
*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page before starting the build...***

OnStep can use different PINMAP designs and support for this device is in the **Config.h** file. It is called the MaxSTM3I (using **[OnStep](<https://github.com/hjd1964/OnStep>)** release-4.24 or later.)

**Historical OnStep configuration:** A general purpose Config.h file for **[OnStep release-4.24](<https://github.com/hjd1964/OnStep>)** and the MaxSTM3I is **[here](<https://onstep.groups.io/g/main/files/MaxSTM3.6/SMT%20version>)**.

If you upload that firmware and install the **[Smart Web Server on the WeMos D1 Mini (etc.)](<https://onstep.groups.io/g/main/wiki/26881>)** you will then have the ability to configure all four axes (TMC2130 drivers by default) to match your mount/focusers from a web page.

Please review the Errata at the bottom of this page for any corrections or major revisions.

---

### Design Notes
- **Voltage and Current Handling:** Trace widths are sufficient for 3A (3 Amps) of current to the stepper drivers. Most 0.1" pin-headers are 3A rated. The Molex KK are 4A rated. Current/voltage ratings of all components should be followed also. I use a 2A fuse (the fuse is 32VDC rated.)

- **Component** Sources**:**

  - From LCSC.

    - I use LCSC to order most **through-hole** **components** and the exact components (where available) are listed in the EasyEDA bill-of-material (BOM.) To see the full BOM **[open the project](<https://easyeda.com/hdutton/maxstm3-6_cp_p>)**, then open the schematic, and select the Fabrication->BOM item from the toolbar. You can also click on the **[Order Parts/Check Stock]** button at that point to begin the ordering process. You only need a few parts ordered separately *since most are ordered/installed for you (SMT the surface mount stuff) when the PCB is fabricated* so it's easier to just list what you need here... So, those parts you might want to order from LCSC are a Power Jack [DC-005 5.5-2.0MM](<https://lcsc.com/product-detail/AC-DC-Power-Plugs-Receptacles_BOOMELE-Boom-Precision-Elec-DC-005-5-5-2-0MM_C16214.html>), a Fuse holder [XF-506P](<https://lcsc.com/product-detail/Fuse-Holders_XFCN-XF-506P_C492610.html>), a 2-pin Molex KK header [M2545V-02P](<https://lcsc.com/product-detail/Wire-To-Board-Wire-To-Wire-Connector_XFCN-M2545V-02P_C509147.html>), a 3.5mm audio jack [C26230](<https://lcsc.com/product-detail/Audio-Video-Connectors_BOOMELE-Boom-Precision-Elec-3-5mmAudio-sockets-PJ325_C26230.html>), 2 x RJ45 Jacks [DS1128-05-S8B8P](<https://lcsc.com/product-detail/Ethernet-Connectors-Modular-Connectors-RJ45-RJ11_CONNFLY-Elec-DS1128-05-S8B8P_C86577.html>) (or perhaps 2 x screw terminals instead [XY350V-3.5-4P](<https://lcsc.com/product-detail/Screw-terminal_Ningbo-Xinlaiya-Elec-XY350V-3-5-4P_C557656.html>)), 1 x RJ12 jack [5555165-1](<https://lcsc.com/product-detail/Ethernet-Connectors-Modular-Connectors-RJ45-RJ11_TE-Connectivity-5555165-1_C305981.html>), and a USB-B jack [U-USBBR04P-F001](<https://lcsc.com/product-detail/USB-Connectors_Ckmtw-Shenzhen-Cankemeng-U-USBBR04P-F001_C386743.html>). Usually we use RJ22 jacks (see below) for the focusers but there are screw-terminals as an option instead [KF128-2.54-4P](<https://lcsc.com/product-detail/Screw-terminal_Cixi-Kefa-Elec-KF128-2-54-4P_C474922.html>).
  - From elsewhere. The following parts must be ordered from eBay, AliExpress, Amazon, Mouser, Farnell, etc.

    - The **Breakaway Socket and Pin Headers**. These come in a variety of types but you want ones that look like [**this**](<https://www.amazon.com/OCR-2-54mm-Breakaway-Connector-Arduino/dp/B0774VBJ3J/ref=sr_1_3?dchild=1&keywords=breakaway+headers+2.54mm+male+female&qid=1621858760&sr=8-3>). Search for "breakaway headers 2.54mm male female".

    - The **DB15** female connector. **[Here's the exact part](<https://www.mouser.com/ProductDetail/Wurth-Elektronik/618015231121?qs=%2Fha2pyFadug4ZVR9R7JIQo5dzXhIoPWD96C5fHHQ%2FkWSLmATi0aAkw%3D%3D>)** from Mouser.com but I used **[these](<https://www.ebay.com/itm/172227531929>)**. Search for "DB15 right angle female". Don't get the "high density" smaller ones.

    - The **RJ22** jacks for the focusers/rotator P/N 5555980-1. **[Here's the exact part](<https://www.mouser.com/ProductDetail/TE-Connectivity/5555980-1?qs=%2Fha2pyFadugJqhpD1O07ouQ5YHcOAADR%252BByyAz20Zxs%3D>)** from Mouser.com (which I use) but eBay **[has them](<https://www.ebay.com/itm/143861728551?hash=item217ed3c527:g:HpMAAOSw~tpfvZme>)** too. Search for "RJ9 right angle jack" or "RJ22 right angle jack" (RJ9 and RJ22 are in theory identical 4P4C four position four contact.)

      - *Note: the plastic mounting stubs at the bottom are within the body footprint (width) for the correct part, some have those protruding and will not work.*
    - The Voltage Regulator(s) 5V and 12V are **OKI78SR5** and **OKI78SR12**. Searching those parts on Mouser.com will bring them up. If ordering these you want the ones that stand up not the ones that lay flat. Instead, I recommend using **[these](<https://www.ebay.com/itm/Mini-DC-DC-Buck-Step-down-Converter-Adjustable-Power-Module-3-3V-3V-5V-9V-12V-3A/312685449241>)** (instructions for setting them up are below.) Strictly speaking only the 5V one is required, the 12V regulator is optional.

    - The **WeMos D1 Mini Pro**, for WiFi. Search for "WeMos D1 Mini Pro", if building in the aluminum case be sure to get the external antenna kit too. This is strictly speaking optional, you can use Ethernet or Bluetooth here instead, or nothing at all. More information about those other options can be found below.

    - The Stepper Drivers, either **TMC2130** of **TMC5160**. Either use TMC2130's in all four sockets or TMC5160's (for handling higher current motors) in Axis1 and Axis2 with TMC2130's in Axis3 and Axis4. Many use the Bigtree (BTT) brand. I like Watterott stuff.
- **Modifying Breakaway Pin and Socket Headers:** The pin headers can be broken off to any length you need by hand (best with needle nose pliers though.) The standard socket headers often don't come in the correct length (or are cheaper to buy in standard sizes) so they take more effort to size. A jewelers file kit usually has a little triangular file that can score the plastic to snap them off where you need. I use an xacto razor saw but the concept is the same. Another file can be used to trim up the end so the extra ragged plastic doesn't interfere (like it will at the stepper driver sockets if not filed down to the correct size.) I use a little bench grinder.

- **Tip:**

  - When sizing the socket headers for the stepper drivers the spacing tolerances are tight so check them carefully to be sure you have a good fit with all installed before soldering. I like to purchase 8 position sockets to avoid this. You do get 4x 8-position with a WeMos D1 Mini Pro Kit too though.

  - Be careful to plug in the modules (WeMos D1 Mini, DS3231 RTC, stepper drivers, etc) correctly, plug one of these in backwards and it may very well be the end of the controller.

---

### Power, in
The OnStep MaxSTM3 is powered from a single supply that operates all stepper motors/drivers, micro-controllers, etc. This board has an input voltage range of 7V to 24VDC (or 15V to 24VDC if the 12V regulator for Axis3/4 is installed.)

- There is a 5.5mm x 2mm coaxial power jack, center positive, labeled **DC1** on the PCB. Solder this in place.

- There is a fuse holder for DC rated automotive blade fuses, labeled **FH1** on the PCB. Solder this in place. A fuse of *up to 3A* can be used, however please measure and/or estimate the maximum current draw and select an suitably rated fuse instead. A 2A rated fuse is often appropriate.

- There is a 2 position power switch connection on a Molex KK pin header, labeled **J1** on the PCB.

  - Option1: Solder a Molex KK 2-pin header in place and install a shunt so the board powers on when plugged in.

  - Option2: The 3D printed front panel has a knockout for a rocker switch.

    - You can solder the Molex KK part in place and use a KK or other quality connector/lead to connect the switch.

    - Or, you might want to solder a lead directly from the PCB to the switch.

    - I suggest using 24 AWG wire, or heavier, either way. NO cheap socket jumper leads here. Polarity doesn't matter.

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 3](images/image-03.png)

---

### Power, regulators
The 7V to 24V DC input power then needs to be dropped to 5V DC (and eventually to 3.3V too by an onboard linear regulator) to run the micro-controllers, etc, The focuser/rotator stepper drivers can (optionally) use 12V power from a regulator.

- The switching voltage regulator at U7 (an OKI78SR5 or one of **[these](<https://www.ebay.com/itm/Mini-DC-DC-Buck-Step-down-Converter-Adjustable-Power-Module-3-3V-3V-5V-9V-12V-3A/312685449241>)**, for example) provides 5V DC.  Solder this in place paying attention to the orientation (see PCB image at the top of this page.)

  - If using one of the eBay ones linked to above you should cut the trace where indicated (I use a very small common screwdriver to dig down into the PCB a little and clear a decent width of trace away.) Then solder-bridge the 5V selection:

    ![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 4](images/image-04.png)
  - ***Tips:***

    - We use only VO+, GND, and IN+ pads, the EN pad can be left disconnected.

    - I use a 3-position breakaway pin header inserted into the module from its front side (and soldered in place on the back.) Then I carefully pry the black plastic bridge that holds the 3 pins together off. Finally, I bend each pin to 90° and solder the module to the PCB.

    - Another suitable 5V switching regulator that requires less soldering is **[here](<https://www.aliexpress.com/item/33017156248.html?spm=a2g0s.9042311.0.0.27424c4d4KzDJu>)**.
- There is also provision for installing a switching voltage regulator (for 12VDC) OR bypass jumper (for full input voltage) at U6 to power the Axis3/4 stepper drivers.

  - If you decide to use the regulator (an OKI78SR12 or one of **[these](<https://www.ebay.com/itm/Mini-DC-DC-Buck-Step-down-Converter-Adjustable-Power-Module-3-3V-3V-5V-9V-12V-3A/312685449241>)**, for example) to provide 12V DC keep in mind the input voltage range will need to be in the 15V to 24VDC range.
    If using one of the eBay ones linked to above you should cut the trace where indicated (I use a very small common screwdriver to dig down into the PCB a little and clear a decent width of trace away.) Then solder-bridge the 12V selection:

    ![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 5](images/image-05.png)
  - If you decide to use the full input voltage for the focuser/rotator stepper drivers install a short wire (24 gauge) in the pads at U6 where the " ] " shaped symbol is on the silk-screen. Solder this in place. Be sure the wire doesn't contact the center terminal.

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 6](images/image-06.png)

---

### USB
This design has a rugged full-size USB connector on the PCB.

- Solder the USB-B receptacle in place.

- In order to upload firmware to the main micro-controller the BOOT0 button must be pressed before power is applied, then released after power is present. There is a button on the PCB for this purpose.

  - Optionally: If you'd like to be able to perform this operation without opening the case the 3D printed front panel has a knockout for a push button momentary switch. This switch gets wired to the highlighted BOOT0 pads. Either use socket jumper leads plugged into a 2-position pin header (soldered in place) or directly solder your wires. Polarity doesn't matter.

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 7](images/image-07.png)

---

### Stepper driver section
- Axis1/2 (RA/Dec or Azm/Alt):

  - Axis1 and Axis2 each consist of a socket for a TMC SPI driver at **U2** and **U3**. Solder the four 8 position 0.1" socket headers in place where highlighted (*be sure to read the Tips below*.) The output connectors can be RJ45 jacks at **RJ1** and **RJ2** modular **OR** 3.5mm spaced screw down terminals at **JS1** and **JS2** (for higher current handling.) Solder one or the other of these connectors in place for these axes also.

  - **Tip: The Stepper Driver socket headers must be soldered down with care to be sure they are flush** with the PCB surfaces (stepper driver and PCB!)

    - *I recommend first soldering one pin on each 8 position socket then examine and re-flow the solder if you need to adjust the socket.*

    - *You can use a stepper driver as a fixture while soldering to help position the socket headers accurately but do not remove the stepper driver until all soldering is done otherwise the socket might pull away leaving only the soldered contacts on the PCB.*
  - ![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 8](images/image-08.png)

  - These sockets are designed for Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers (OnStep has similar driver models available, refer to its Wiki **[here](<https://onstep.groups.io/g/main/wiki/Configuration-Mount#AXIS1>)**.)

  - The[**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>) can also work, but microcontroller performance might limit slew rates somewhat.

  - See the image at the top of this page for the correct stepper driver orientation when plugging in.

- ***Tips:***

  - Other stepper drivers can work as well, usually with limitations or greatly increased complexity in implementation, but they are not recommended and not officially supported for this board.

  - *The general purpose Config.h file is set for TMC2130 drivers in Axis1/2, you must edit the Motion Control section and upload for TMC5160's.*

  - *Warning never plug in or remove the stepper motor cables while powered up.*

  - *Warning pay attention to the driver orientation in the socket.*

- Axis3/4 (Focuser and/or Rotator):

  - Axis3 and Axis4 each consist of a socket for a TMC SPI driver at **U4** and **U5**. Solder the four 8 position 0.1" socket headers in place where highlighted (*be sure to read the Tips above*.) The output connectors can be **[RJ22 jacks](<https://www.mouser.com/ProductDetail/TE-Connectivity/5555980-1?qs=%2Fha2pyFadugJqhpD1O07ouQ5YHcOAADR%252BByyAz20Zxs%3D>)** at **RJ1** and **RJ2** modular **OR** 2.54mm (0.1") spaced screw down terminals at **JS3** and **JS4**. Solder one or the other of these connectors in place for these axes also.

    ![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 9](images/image-09.png)

- - These sockets are designed for Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers (OnStep has similar driver models available, refer to its Wiki **[here](<https://onstep.groups.io/g/main/wiki/Configuration-Mount#AXIS1>)**.)

  - The[**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>) can also work, but microcontroller performance might limit slew rates somewhat.

  - See the image at the top of this page for the correct stepper driver orientation when plugging in.

  - ***Tips:***

    - Other stepper drivers can work as well, usually with limitations or greatly increased complexity in implementation, but they are not recommended and not officially supported for this board.

    - The stepper driver/motor supply for this section can supply up to 1A continuous.

    - *Warning never plug in or remove the stepper motor cables while powered up.*

    - **Warning pay attention to the driver orientation in the socket.**

---

### ST4 interface
Enable the fitted ST4 interface with `ST4_INTERFACE ON`; select `ST4_HAND_CONTROL` for the intended guiding or hand-controller use. Solder the **RJ12** connector at RJS1 and the 2-pin header at **ST4**.

- There is also a pin header near the ST4's RJ12 modular jack labeled **ST4 +5V** where a shunt can be installed to place 5VDC on pin 1 of the jack (required if using a **[Smart Hand Controller](<https://onstep.groups.io/g/main/wiki/Smart-Hand-Controller>)**.)

- *Warning, it is up to you to confirm the electrical compatibility of anything you plug into this ST4 port.*

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 10](images/image-10.png)

---

### WiFi, Ethernet, and Bluetooth
There is one WeMos D1 Mini footprint socket that uses SerialB (at Serial2 and active by default in OnStep) and any of the following can plug in. This design uses the main serial port at WeMos D1 Mini pins labeled RX and TX.

For the WiFi and Ethernet devices follow **[these instructions](<https://onstep.groups.io/g/main/wiki/26881>)** to upload firmware.

- **WiFi** uses either an ESP8266 WeMos D1 Mini or ESP32 WeMos D1 Mini (a "TTGO T7 V1.3" for example.) A device with provision for external antenna is recommended, if using the standard aluminum case, i.e. a WeMos D1 Mini Pro.

- **Ethernet** uses a Teensy3.2, W5500 module, and a custom PCB. Once this module is assembled it plugs right into the WeMos D1 Mini socket and positions the Ethernet jack at the case edge where a cutout can be made to allow access to the RJ45 connector.

- **Bluetooth** uses an HC05 and **[custom PCB](<https://easyeda.com/hujer.roman/bt_for_minipcb2>)**. Once this module is assembled it plugs right into the WeMos D1 Mini socket. Experience so far has shown it works acceptably from within the case without an external antenna.

- **Tips:**

  - The WeMos D1 Mini Pro needs to have a "0 Ohm" SMT resistor moved (soldered in alternate position) to disable the on-board antenna and enable external antenna connection. This is a delicate process and requires moderate soldering skill. I moved the resistor first to see how difficult that was, then removed it and bridged the correct SMT pads with solder (0 ohm so either way is fine.) You can see info. about this process **[here](<https://raspi.tv/2017/how-to-use-external-antenna-on-wemos-d1-mini-pro-surface-mount-rework-video>)**.

  - **Warning, pay attention to the device orientation in the socket.**

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 11](images/image-11.png)

There is also a serial port SerialC (at Serial1 and NOT active by default in OnStep) on the DB15 connector where an additional device can be wired in, though that will take more effort.

---

### DS3231 RTC
This I2C device provides the date/time as well as a PPS signal.

- This is built into the MaxSTM3 board.

- The default Config.h has PPS disabled in favor of making Aux2 available on the DB15 connector.

- You must install the CR2032 battery (+ goes up) to keep time when power is off.

---

### Buzzer
A small buzzer (speaker really) can be installed for an alert signal. Solder this in place at **SP1**, polarity matters and the back of the speaker is marked with a +.

- Support for the buzzer is enabled but off at power up, turn it on from the website, Android App, etc.

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 12](images/image-12.png)

---

### Misc. I/O
**The 3.5mm mini stereo jack is** on the back panel all the way to the left. The jack gets soldered in place at **J2**.

- It has the **Limit Sense** (Aux7) input and the **Illuminated Reticule** (Aux8) output. The jack's collar is Gnd, it's ring (middle) is the Limit Sense, and its tip is the Illuminated reticule. The Limit Sense input is protected against ESD with a 0.1uF capacitor and a reasonably strong 2K pull-up resistor. A switch (or series of switches wired in parallel) can close pulling the limit sense LOW to stop any slew and tracking. This can be physical limit switches and/or an emergency stop button. The Illuminated reticule output is NOT current limited, if using this to drive an LED be sure to add a resistor in series to limit the current.

- *Warning never plug into or remove from the mini stereo jack while powered up.*

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 13](images/image-13.png)

**The DB15 Connector** (D sub-miniature 15-pin) provides easy external access to a variety of I/O signals.

A DB15 socket gets soldered in place it **JP1**:

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 14](images/image-14.png)

There are DB15 screw terminal jacks available from Amazon, eBay, etc. to make quick work of attaching devices to this port:

![MaxSTM v3 onboard processor: The MaxSTM Version 3 (SMT), illustration 15](images/image-15.jpg)

Pin 1: **AUX4**, default Home SW for Axis2 if enabled
 Pin 2: **AUX3**, default Home SW for Axis1 if enabled
 Pin 3: **Encoder 2A**, encoder input Dec/Alt A channel
 Pin 4: **Encoder 2B**, encoder input Dec/Alt B channel
 Pin 5: **Encoder 1A**, encoder input RA/Azm A channel
 Pin 6: **Encoder** **1B**, encoder input RA/Azm B channel
 Pin 7: **5V** 500mA, poly-fused
 Pin 8: **Ground**
 Pin 9: **3.3V** 500mA, poly-fused
  Pin 10: **AUX2**, default PPS if enabled
 Pin 11: **PEC**
 Pin 12: I2C, **SDA** Pin 13: I2C, **SCL**
 Pin 14: **AUX6**, default spare Serial port RX1
 Pin 15: **AUX5**, default spare Serial port TX1

**Notes:**

- The STM32F4X1 and ESP8266 pins are 5V tolerant.

- ***Warning never plug into or remove from the DB15 connector while powered up.***

In OnStep you can configure for numerous options but for the **default firmware** the plug design is as follows:

- Home switches are disabled and **AUX3/AUX4** are bound to Auxiliary Features 3 & 4 as **DEW_HEAT1** & **SWITCH1**, respectively. The dew heater functionality requires a BME280 to work properly and provides the ability to ramp up heating as the ambient temperature gets closer to the dew-point. This is intended for dew control of SCT/Maksutov or refractor telescopes.

- Signals from the **Encoder** pins travel to the WeMos D1 Mini (ESP8266.)

  - The Smart Web Server can be configured for A/B incremental encoders on these pins.

  - They are pulled up to 5V or down to Gnd by 2k resistors according to the shunt position labeled **ENC PULL** between the DB15 and WeMos D1 Mini.
- The **AUX2/PPS** pin is not assigned.

- The pin labeled **PEC** is pre-configured for **1-Wire** instead.

  - DS18B20 devices (measure temperature) are assigned in order of their serial number so swap the physical devices if needed.

  - The first DS1820 is configured for **Telescope Temperature** for focuser TCF control.

  - The second DS1820 and DS2413 GPIO (channel 1) are configured for **Feature7 DEW_HEAT2**.

    - The DS18B20 (point temperature) and BME280 (ambient/dew-point) for precision closed loop dew heater control.

    - Useful for Newtonian secondary mirrors or possibly SCT corrector plates where it's advantageous to keep the optics just above the dew point temperature.
  - The DS2413 (channel 2) is configured for **Feature8 SWITCH2**.
- The **I2C** interface:

  - Configured for a BME280 at address 0x76 providing temperature, pressure, and humidity. The BME280 also provides the fall back **Telescope Temperature** if a DS18B20 isn't present.
- At **AUX5/AUX6** is the spare TTL serial port, this is active as command channel SERIAL_C and set for 9600 baud.

  - You might attach an HC05 Bluetooth module or even Ethernet here.

  - The HC05 usually requires no configuration; for Ethernet see the **[Ethernet Wiki page](<https://groups.io/g/onstep/wiki/Ethernet>)** for more information.

---

### Errata and changes
- MaxSTM 3.6

  - The Reticle and Limit SW position graphic on the PCB is incorrect. Aux8 is at the tip and Aux7 the ring.

  - AUX2 should in theory allow flashing the WeMos D1 Mini through the main MCU, but it doesn't work due to software issues.

  - When setting up OnStep for this version it is required that #define **SERIAL_B_ESP_FLASHING ON** be used.

  - If using PPS add #define MAXSTM_AUX0_PPS to Config.h and make sure the status LED is OFF.
- MaxSTM 3.61

  - There is no provision for flashing the WeMos D1 Mini through the main MCU in this version. However, the WeMos D1 Mini now has connections to the STM32F4's Reset and Boot0 pins which enables the WiFi (or Ethernet) Addon to reset OnStep or to place it in firmware upload mode.

  - On the DB15 connector **AUX0/PPS** has been replaced with **AUX2/PPS**.

    - **AUX0** is now dedicated to the Status LED; with optional internal header if you need this pin for other purposes.

    - **AUX2/PPS** is not used in the default configuration.
  - When setting up OnStep for this version it is required that #define **SERIAL_B_ESP_FLASHING OFF** be used.

  - All four stepper driver sockets have the pin used for DCO/CLK on TMC5160 drivers pulled to ground through a 4.7k resistor. This allows TMC5160 StepStick drivers to function as-is without the usual modifications outlined elsewhere in our Wiki.
- MaxSTM 3.62

  - Added header to access Serial1 pins internally.

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
