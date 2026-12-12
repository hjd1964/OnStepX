# BTT SKR PRO v1.2

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/36080) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

SKR PRO is [deprecated for new builds](../../deprecated.md) because the boards
are no longer sold, as reported by the project maintainer. OnStepX support and
this guide remain available for existing controllers.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `BTT_SKR_PRO` |
| Processor selected separately in the IDE | STM32F407 |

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
- [Power, in](#power-in)
- [Power, regulators](#power-regulators)
- [Microcontroller](#microcontroller)
- [Status and Power LEDs](#status-and-power-leds)
- [Reticle LED](#reticle-led)
- [Stepper driver section](#stepper-driver-section)
- [ST4 Interface (optional)](#st4-interface-optional)
- [WiFi (optional)](#wifi-optional)
- [Bluetooth or Ethernet (optional)](#bluetooth-or-ethernet-optional)
- [Time Location Source](#time-location-source)
- [Weather (optional)](#weather-optional)
- [Buzzer (optional)](#buzzer-optional)
- [Misc. I/O (all optional)](#misc-io-all-optional)
- [Limit switch](#limit-switch)
- [Home switches](#home-switches)
- [PEC Sense](#pec-sense)
- [Dew Heaters](#dew-heaters)
- [Temperature compensated focusing](#temperature-compensated-focusing)
- [Other (advanced users only)](#other-advanced-users-only)
- [Errata and changes](#errata-and-changes)

## Board guide

**WARNING: This is a newer design and while all features described below have had basic testing done it's** **probably a good idea to cross check connections against the schematic. USE AT YOUR OWN RISK.**

The image below shows an OnStepX telescope controller built around the **[BTT SKR PRO V1.2](<https://biqu.equipment/products/bigtreetech-skr-pro-v1-1-32-bit-control-board?gad_source=1&gclid=CjwKCAiAt5euBhB9EiwAdkXWO5ybeQ4jv-v3zT2ap48sGERKWK3c_vIEUcDGyzaNStU03TRUo4NSuRoC7mMQAvD_BwE>)**

This design offers a wonderful balance of features and speedy performance for cases where the user wants an all-in-one Telescope control solution that can operate the Mount, Rotator, and up to three Focusers... along with controlling dew heaters and operating accessories.

The user Reiner contributed a **[3D printable case design](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29/BTT%20SKR%20PRO%20V1.2%20controller%20case>)** for this board, you can read about it **[here](<https://onstep.groups.io/g/main/files/3D-printables/Board%20enclosures%20%28Cases%29/BTT%20SKR%20PRO%20V1.2%20controller%20case/Case%20Notes%20-%20BTT%20SKR%20PRO%20V1.2%20%28thanks%20Reiner%29.pdf>)**.

*Whatever you build use an appropriate DC rated fuse (current rating depends on stepper drivers/motors/etc. **and the fuses provided are likely higher current than needed for our application**.)*

![BTT SKR PRO v1.2: The Big Tree Tech SKR PRO Version 1.2, illustration 1](images/image-01.png)

---

### Features

- A near ideal feature set to work as a Telescope controller, even though it was designed for 3D Printers.

- A processor with good performance that is several times faster than the popular ESP32 is capable of (for our purposes.)

- Fairly easy DFU firmware upload, some other controller options require much more effort to get OnStepX running.

- This board has provision for an ESP-01 (ESP8266) module to more easily add WiFi for wireless operation and a website for control.

- Six StepStick stepper driver sockets. Supports Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)**, **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)**, and [**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#GENERIC%20DRIVER>) drivers in all axes.

- Four dew heater outputs (from the 3D printer Bed and Extruder heater outputs, these are n-channel MOSFETS 85A rated.)

- Three fan outputs (these are n-channel MOSFETS 5.8A rated.)

- Four thermistor inputs (for point temperature sensing dew heaters, focuser.)

- Six limit switch inputs.

- Lots of spare I/O for adding features.

---

### General Notes

*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page AND the* *[BTT SKR PRO V1.2](<https://biqu.equipment/products/bigtreetech-skr-pro-v1-1-32-bit-control-board?gad_source=1&gclid=CjwKCAiAt5euBhB9EiwAdkXWO5ybeQ4jv-v3zT2ap48sGERKWK3c_vIEUcDGyzaNStU03TRUo4NSuRoC7mMQAvD_BwE>)* *page before starting the build...***

OnStepX can use different PINMAP designs and support for this device is enabled in the **Config.h** file. It is called the BTT_SKR_PRO (using the **[OnStepX](<https://github.com/hjd1964/OnStepX>)** GitHub *main branch.*)

There is also an OnStepX **[Config.h](<https://onstep.groups.io/g/main/files/Configuration%20Files/OnStepX%20BTT%20SKR%20PRO%20V1.2%20Config.h>)** file and Smart Web Server **[Config.h](<https://onstep.groups.io/g/main/files/Configuration%20Files/BTT%20SKR%20PRO%20V1.2%20SWS%20Config.h>)** file for this board (read the file comments.)

If you **[Upload the Firmware](<https://groups.io/g/onstep/wiki/Getting%2C-Configuring-and-Uploading-Firmware>)** and install the **[Smart Web Server on the ESP-01 ESP8266 (etc.)](<https://onstep.groups.io/g/main/wiki/26881>)** you will then have the ability to configure all six axes to match your mount/rotator/focusers from a web page.

Please review the Errata at the bottom of this page for any corrections or major revisions.

- **Tip:**

  - *This board is only supported by OnStepX version 10.22f and later.*

  - *The **[BTT SKR PRO Wiki](<https://github.com/bigtreetech/BIGTREETECH-SKR-PRO-V1.1>)** has* *technical information for* *advanced users, including the **[schematic](<https://github.com/bigtreetech/BIGTREETECH-SKR-PRO-V1.1/blob/master/SKR-PRO-V1.2/Schematic/SKR-PRO-V1.2.PDF>)** (with no errors I know of), and a handy **[pin reference](<https://github.com/bigtreetech/BIGTREETECH-SKR-PRO-V1.1/blob/master/SKR-PRO-V1.2/manual/SKR-PRO-V1.2PIN.PDF>)** (which has errors, I2C and UART connectors have 5V not 3.3V as shown, for example.)*

---

### Power, in

This board has three separate power in connections, one called **MOTOR POWER** (going to the stepper drivers,) one called **POWER** (going to 3.3V, 5V, 12V voltage regulators and so powering most of the board,) and one called **BED POWER** (going to the HOT BED.)

They are all rated for 12 to 24VDC, but ***the design described below assumes the input labeled POWER is at 12VDC only***.

- It should be ok to wire all three in parallel to one power supply if you like so long as it's capable of supplying the required current.

- You will have to size the power supply(s) current capability to match what's attached since that can cover a wide range.

  - One might have two stepper drivers working and no dew heaters and only need a couple of Amps at 12VDC.

  - Or one might have all six stepper drivers and all four dew heaters going (etc. etc.) and use 10A easily *or more*.

  - Powered at 24V the current requirement is less (half of what a 12V would be all else being equal.)

    - Being able to power the dew heaters separately some will want to use 24V for the motors (for better stepper motor performance) and 12V for the dew heaters (since that is the standard voltage for dew heaters.)
- The connections and recommended voltages are shown below:

![BTT SKR PRO v1.2: Power, in, illustration 2](images/image-02.png)

---

### Power, regulators

This board uses:

- An AMS1117 3.3V linear regulator rated for 1A.

- A switching 5V regulator rated for 3A.

- A switching 12V linear regulator rated for 1A (max.)

---

### Microcontroller

- The **[STM32F407ZGT6](<https://www.st.com/en/microcontrollers-microprocessors/stm32f407zg.html>)** micro-controller has plenty of RAM, flash memory resources, and GPIO pins for this application.

  - ARM M4 with Single Precision FPU

  - Clocked at 168MHz

  - 192KB RAM

  - 1MB Flash memory

  - Plenty of hardware timers including two 32bit ones, though we don't leverage those yet.
- Firmware upload to the STM32F407 is accomplished across USB by using DFU (Device Firmware Upload) mode. You must place the ST32F407 in DFU mode by adding a shunt/jumper across the pins (Boot0 and +3.3V) highlighted to the left then pressing the reset button over to the lower right (or power on while this shunt/jumper is in place.) Once reset (or powered on) remove the shunt/jumper as you are ready to upload the firmware.

- *Tip: A push button on the outside of a case can short the indicated contacts together while you power on to accomplish a firmware upload without opening the case.*

  ![BTT SKR PRO v1.2: Microcontroller, illustration 3](images/image-03.png)

---

### Status and Power LEDs

There are power good LEDs, LEDs on the individual dew heaters, and LEDs on the limit switches.

The **[Status LED](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#STATUS_LED>)** **FAN2**(PE6) output is activated with STATUS_LED ON and will illuminate steady at boot if everything is ok otherwise it will flash error codes. The **[Mount Status](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** is activated with STATUS_MOUNT_LED ON and can also be present on this same LED and it will flash at a rate proportional to the fastest tracking rate. You can see the built-in LED flash any error codes but you can also add another LED on the screw terminal connector to make it visible once installed in a case. Keep in mind that this output will be at 12V so choose a current limiting resistor accordingly  (about 10K Ohms should be good.)

![BTT SKR PRO v1.2: Status and Power LEDs, illustration 4](images/image-04.png)

The red jumper/shunt to the left of the highlighted power good LED's should always be in the **IN** position as shown:

![BTT SKR PRO v1.2: Status and Power LEDs, illustration 5](images/image-05.png)

---

### Reticle LED

There is also an LED output devoted to dimming an illuminated reticle at the **FAN1**(PE5) output.

The OnStep [**Reticle Control**](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#RETICLE_CONTROL>) is activated with RETICLE_LED_DEFAULT 64 (which sets a brightness of 64 out of a range of 0 to 255.)

Keep in mind that this output will be at 12V so choose a current limiting resistor accordingly (about 10K Ohms should be good.)

![BTT SKR PRO v1.2: Reticle LED, illustration 6](images/image-06.png)

---

### Stepper driver section

- Axis1 through 6:

  - Axis1 is for RA/Azm (labeled **X** on the SKR PRO.)

  - Axis2 is for Dec/Alt (labeled **Y** on the SKR PRO.)

  - Axis3 is for the Rotator or Focuser 4 (labeled **Z** on the SKR PRO.)

  - Axis4/5/6 are for Focusers 1, 2, and 3 (labeled **E0, E1, E2** on the SKR PRO.)
- Sockets are intended for Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers.

  - The shunts/jumpers for configuring the sockets (as shown below) came from the factory with SPI mode enabled and required no changes for these drivers.
- Sockets also work with **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)** drivers where the microstep mode is set on shunts/jumpers under the drivers.

  - This board is an good choice for these drivers due to fairly high step rates it's capable of.

  - It is desirable to configure OnStep for the same driver type and microstep mode used even if it can't configure the driver itself due to the lack of mode control connections between the microcontroller and driver.
- Sockets also work with [**Generic Motor Driver Type**](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)  drivers.

  - This board is an good choice for these drivers due to fairly high step rates it's capable of.

  - It is desirable to configure OnStep for the same driver type and microstep mode used even if it can't configure the driver itself due to the lack of mode control connections between the microcontroller and driver.
- ***Tips:***

  - See the **[BTT SKR V1.2 webpage](<https://biqu.equipment/products/bigtreetech-skr-pro-v1-1-32-bit-control-board?gad_source=1&gclid=CjwKCAiAt5euBhB9EiwAdkXWO5ybeQ4jv-v3zT2ap48sGERKWK3c_vIEUcDGyzaNStU03TRUo4NSuRoC7mMQAvD_BwE>)** for instructions concerning how to position the shunts/jumpers under the drivers for the various stepper driver types.

  - **Remember to follow the instructions on the** **[Stepper Driver Adjustment](<https://groups.io/g/onstep/wiki/4-Stepper-Driver-Adjustment>)** **Wiki Page.**

  - *Warning never plug in or remove the stepper motor cables while powered up.*

  - *Warning pay attention to the driver orientation in the socket.*

![BTT SKR PRO v1.2: Stepper driver section, illustration 7](images/image-07.png)

---

### ST4 Interface (optional)

This connection allows plugging in a **[Basic Hand Controller](<https://groups.io/g/onstep/wiki/Basic-Hand-Controller>)** (for centering objects and a few other functions) or a **[Smart Hand Controller](<https://groups.io/g/onstep/wiki/Smart-Hand-Controller>)** (for full control.) It can also be used for autoguiding instead though that isn't common as better control methods are available (ASCOM or INDI pulse guiding for example.)

The OnStep **[ST4 Interface](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#ST4>)** is activated with ST4_INTERFACE ON

- ST4 connections typically use an RJ12 **[breakout board](<https://www.amazon.com/Electronics-Salon-Right-Breakout-Terminal-Connector/dp/B01GNO4L6K/ref=pd_ci_mcx_pspc_dp_d_2_t_1?pd_rd_w=hGEJK&content-id=amzn1.sym.568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_p=568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_r=499DJFTWM50Q0WXJ00GA&pd_rd_wg=3Etie&pd_rd_r=94b5919f-6e54-464f-896c-a286e4a22e74&pd_rd_i=B01GNO4L6K>)** or **[connector](<https://www.googleadservices.com/pagead/aclk?sa=L&ai=DChcSEwj4ze-IlJ6EAxWdb0cBHZC9CUkYABAIGgJxdQ&gclid=CjwKCAiAt5euBhB9EiwAdkXWO66JmBe6fDkeDFIIrtoe0jJaGJ9OV_XKKuQOvh5X8oT_HsL9_Zcq-RoClZAQAvD_BwE&ohost=www.google.com&cid=CAESVeD2ySrpN3OPqqnwbHvNzM9LKk-UPFaQGFMO-nkSnPQFBGfp2mQCkNIHgTgDdmXBK-MdbZveFDVuDmv1Omsd4jF4YUS8puZzF86G773wugJPPi3-igw&sig=AOD64_25XwZanKAVdTt85GyYpCNaDBx_zg&ctype=5&q=&ved=2ahUKEwid9-iIlJ6EAxVTnokEHYGLC-IQ9aACKAB6BAgHEBU&adurl=>)** (google for more.) To maintain compatibility with other builds it is suggested that you use the following pin connections if an RJ12 connector is used. The order of pins shown here match those of the RJ12 jack they should be connected to:

  **Pin 1: +5V**
  **Pin 2: GND**
  **Pin 3: RA- (PD0)**
  **Pin 4: DE- (PD2)**
  **Pin 5: DE+ (PD5)**
  **Pin 6: RA+ (PE0)**
- Probably the best approach to adding this feature is to get an RJ12 breakout board and wire it as shown below into the connector labeled **EXTENSION-2**:

![BTT SKR PRO v1.2: ST4 Interface (optional), illustration 8](images/image-08.png)

![BTT SKR PRO v1.2: ST4 Interface (optional), illustration 9](images/image-09.png)

- *Warning, it is up to you to confirm the electrical compatibility of anything you plug into this ST4 port.*

- On the BTT SKR PRO 1.2 board (or on the **[breakout board](<https://www.amazon.com/Electronics-Salon-Right-Breakout-Terminal-Connector/dp/B01GNO4L6K/ref=pd_ci_mcx_pspc_dp_d_2_t_1?pd_rd_w=hGEJK&content-id=amzn1.sym.568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_p=568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_r=499DJFTWM50Q0WXJ00GA&pd_rd_wg=3Etie&pd_rd_r=94b5919f-6e54-464f-896c-a286e4a22e74&pd_rd_i=B01GNO4L6K>)** or **[connector](<https://www.googleadservices.com/pagead/aclk?sa=L&ai=DChcSEwj4ze-IlJ6EAxWdb0cBHZC9CUkYABAIGgJxdQ&gclid=CjwKCAiAt5euBhB9EiwAdkXWO66JmBe6fDkeDFIIrtoe0jJaGJ9OV_XKKuQOvh5X8oT_HsL9_Zcq-RoClZAQAvD_BwE&ohost=www.google.com&cid=CAESVeD2ySrpN3OPqqnwbHvNzM9LKk-UPFaQGFMO-nkSnPQFBGfp2mQCkNIHgTgDdmXBK-MdbZveFDVuDmv1Omsd4jF4YUS8puZzF86G773wugJPPi3-igw&sig=AOD64_25XwZanKAVdTt85GyYpCNaDBx_zg&ctype=5&q=&ved=2ahUKEwid9-iIlJ6EAxVTnokEHYGLC-IQ9aACKAB6BAgHEBU&adurl=>)**) four control lines RA-, Dec-, Dec+, RA+ need to be "pulled up" to 5 volts.

  - The easiest way to do that is to use a SIP (single inline package) resistor network (or array) as shown below:

    ![BTT SKR PRO v1.2: ST4 Interface (optional), illustration 10](images/image-10.png)

    ![BTT SKR PRO v1.2: ST4 Interface (optional), illustration 11](images/image-11.png)
  - SIP networks are available with 4 to 14 resistors (plus the pin 1 connection) as well as in many different resistance values. Common values around 2K ohms are appropriate and usable with no bad effects. In a pinch, regular axial lead resistors can be used to create a resistor network as shown above.

    - *Tip: there are two kinds of resistor networks be sure to get the type where all resistors have a shared connection to pin 1.*
  - By connecting pin 1 of the Network to the 5 volts, you supply a 5v reference through a separate resistor to each line (called a pullup in this case.) This ensures that each ST4 hand pad line is not acting as an antenna where stray voltages could change the logic level of the line and give spurious results.

---

### WiFi (optional)

There is provision for an ESP-01 module (ESP8266) on this board for that can run our **[Smart Web Server](<https://onstep.groups.io/g/main/wiki/26881>)** in the socket labeled **ESP8266** which uses RX6 (PC7) and TX6 (PC6.) Note that the antenna is orientated toward the front edge of the board when plugged in properly.

![BTT SKR PRO v1.2: WiFi (optional), illustration 12](images/image-12.png)

![BTT SKR PRO v1.2: WiFi (optional), illustration 13](images/image-13.png)

**[This device](<https://www.aliexpress.us/item/2255801061046919.html?src=google&src=google&albch=shopping&acnt=708-803-3821&slnk=&plac=&mtctp=&albbt=Google_7_shopping&albagn=888888&isSmbAutoCall=false&needSmbHouyi=false&albcp=19623912707&albag=&trgt=&crea=en2255801061046919&netw=x&device=c&albpg=&albpd=en2255801061046919&gad_source=1&gclid=CjwKCAiAt5euBhB9EiwAdkXWOysfQ72NiD4VAP3RKEg5vLs2eINK9CBQaC4ZXEu1LZkfVuVoaqdwVRoC4RsQAvD_BwE&gclsrc=aw.ds&aff_fcid=5644ece8dbbb404691442ab6f46f044a-1707481489442-03184-UneMJZVf&aff_fsk=UneMJZVf&aff_platform=aaf&sk=UneMJZVf&aff_trace_key=5644ece8dbbb404691442ab6f46f044a-1707481489442-03184-UneMJZVf&terminal_id=4e50f90a6ad34c1492486ea50dde532a&afSmartRedirect=y&gatewayAdapt=glo2usa>)**, or similar, is recommended to help with uploading firmware to the ESP-01. Notice that they sell them as a pair, ESP-01 module and the USB adapter, or individually.

---

### Bluetooth or Ethernet (optional)

This **[Serial Port](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#SERIAL_PORTS>)** can be activated using SERIAL_C_BAUD_DEFAULT 9600 (for example.)

There are pins devoted to attaching an HC-05 Bluetooth module (or any other device that uses TTL serial, like an SWS, or true RS232) socket labeled **TFT Display** which uses RX1(PA10) and TX1(PA9.)

![BTT SKR PRO v1.2: Bluetooth or Ethernet (optional), illustration 14](images/image-14.png)

![BTT SKR PRO v1.2: Bluetooth or Ethernet (optional), illustration 15](images/image-15.png)

---

### Time Location Source

Select the appropriate **[Time Location Source](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** (TLS) for one of the options below to activate support for it.

- **An ZS042 module with DS3231 RTC (REQUIRED!):**

  - The BTT SKR PRO V1.2 REQUIRES an NV/EEPROM device and using the AT24C32 EEPROM on this module is the most common way of meeting that requirement.

    - Change the following line in Config.h to activate it:

      - #define NV_DRIVER NV_AT24C32
  - Activate the DS3231 real time clock option with the **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** setting: TIME_LOCATION_SOURCE DS3231

    - This I2C device provides the date/time as well as a PPS (pulse per second) signal and a AT24C32 4KB EEPROM to hold runtime settings when OnStepX is powered off.

    - There are pins devoted to attaching an ZS-042 RTC & EEPROM module the location labeled **I2C** the I2C1 port uses SCL(PB6) and SDA(PB7.)

      ![BTT SKR PRO v1.2: Time Location Source, illustration 16](images/image-16.png)

      ![BTT SKR PRO v1.2: Time Location Source, illustration 17](images/image-17.png)
    - You must also install the CR2032 battery on the ZS042 (+ goes up) to keep time when power is off.

      ![BTT SKR PRO v1.2: Time Location Source, illustration 18](images/image-18.png)
    - *Tips:*

      - *Some documentation on this board says 3.3V is here while the schematic and my board have 5V.*

      - *The ZS042 can run on a 5V or 3.3V supply, but many other devices require 3.3V so using 3.3V is generally recommended.*

- **GPS module:**

  - Activate this option with the **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** setting: TIME_LOCATION_SOURCE GPS

    - The pinmap automatically sets up the SERIAL_GPS interface as described below.
  - A GPS module can automatically supply Date/Time/Location when OnStepX is first started.

  - There are pins devoted to attaching an GPS at the socket labeled **UART** which uses RX3(PD9) and TX3(PD8) at 9600 baud.

  - *Tip: Some documentation on this board says 3.3V is here while the schematic and my board have 5V.*

    ![BTT SKR PRO v1.2: Time Location Source, illustration 19](images/image-19.png)

    ![BTT SKR PRO v1.2: Time Location Source, illustration 20](images/image-20.png)

- **Pulse Per Second**

  - There is also a Pulse Per Second (PPS, pin PF13) signal for a precision clock source from the GPS or DS3231 RTC.

  - Activate this feature with the **[TLS](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#TLS>)** setting: TIME_LOCATION_PPS_SENSE HIGH

  - *Tip: This **option** improves tracking accuracy and is highly recommended* *since I suspect this board does not have a crystal oscillator.*

    ![BTT SKR PRO v1.2: Time Location Source, illustration 21](images/image-21.png)

---

### Weather (optional)

You can use the highly recommended BME280 device for weather monitoring. That allows more accurate atmospheric refraction calculations, dew heater control, and even temperature compensated focusing in some cases (as a secondary telescope tube temperature source.)

- Activate this feature by setting: WEATHER_SENSOR_TPH_BME280 0x76 usually, or sometimes WEATHER_SENSOR_TPH_BME280 0x77.

- Attaches to the I2C bus interface along with other I2C devices (see the "Time Location Source" ZS042 section above as an example of wiring in an I2C device.) I recommend powering the device from 3.3V as that is most compatible.

  ![BTT SKR PRO v1.2: Weather (optional), illustration 22](images/image-22.png)

---

### Buzzer (optional)

This build can be configured with a **[Buzzer](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** pin (+, PF11, associated with the **EXP2** connector near the top right) for audible alerts; a Ground (-) is also required and is highlighted below as well.

- Use an active buzzer (search eBay, Amazon, etc. for "Active Buzzer 12mm 3.3V".)

- Activate this feature by setting: STATUS_BUZZER ON

- Be sure to observe polarity and attach on the terminals shown below:

![BTT SKR PRO v1.2: Buzzer (optional), illustration 23](images/image-23.png)

![BTT SKR PRO v1.2: Buzzer (optional), illustration 24](images/image-24.png)

---

### Misc. I/O (all optional)

### Limit switch
- Activate the **[Limit Sense](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#LIMITS>)** (at **E0** connector PB10) by setting: LIMIT_SENSE LOW (normally open switches) or LIMIT_SENSE HIGH  (normally closed switches)

- This input has a bypass capacitor, to protect against ESD, and pullup resistor (4.7K Ohm.)

- Keep in mind that OnStepX can be reconfigured for separate min and max limit switch inputs for any axis you like, but in this case all limits sense inputs associated with Axis1 and Axis2 are triggered by this one input at **E0**.

![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 25](images/image-25.png)

![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 26](images/image-26.png)

### Home switches
- For allowing the Telescope Mount to automatically find the home position.

- Activate the **[Home Sense Axis1](<https://onstep.groups.io/g/main/wiki/Configuration_Axes>)**  (**E1** connector PE10) and **[Home Sense Axis2](<https://onstep.groups.io/g/main/wiki/Configuration_Axes>)** (**E2** connector PG5) by setting: AXIS1_SENSE_HOME LOW or HIGH  and AXIS2_SENSE_HOME LOW or HIGH  (as needed for correct motion toward where the switch changed state.)

- These inputs have bypass capacitors, to protect against ESD, and pullup resistors (4.7K.)

![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 27](images/image-27.png)

![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 28](images/image-28.png)

### PEC Sense
- The **[Periodic Error Correction](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#PEC>)** input PEC(PF12).

- Activate  by setting PEC_SENSE LOW or HIGH (etc. depending on the sensor type) and PEC_STEPS_PER_WORM_ROTATION as needed.

- Often the critical RA axis of the mount uses a gear reduction worm-wheel gear.

  - The worm usually has minor machining errors that repeat once per cycle and a physical sensor makes sure OnStep always knows where the worm is in that cycle.

  - The sensor can be an optical encoder, optical interrupter, hall-effect (magnetic,) etc.

  - Some ESD protection on the sense pin with a 0.1uF capacitor usually doesn't hurt.
- This input located on the **EXP2** connector as shown below:

![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 29](images/image-29.png)

### Dew Heaters
- There are five dew heater/switch outputs labeled as **HEAT0**, **HEAT1**, **HEAT2**, **BED**, and **FAN0.**

  - It is customary to use 12VDC so most off-the-shelf dew heater straps will work by simply plugging in.

    - The 12VDC source arrives on the inputs **BED POWER** (for **BED** only which seems to be for higher currents) and **POWER**.
  - These outputs switch the low side (GND) on/off and can carry many Amps of current each (except for the **FAN0** output has a MOSFET that's only rated for 5.8A.)

    - I'm not sure of the ratings (can't find mention of them) but limits are probably due to PCB trace width and connectors, not the n-channel MOSFET transistors.

    - Make sure your power supplies are suitable to supply whatever current you design for.

    - *Tip: Take precautions (quality wire/insulation and connectors and appropriate fuses come to mind, for example) and remember that 12VDC will be present on the dew heater wires even when they are switched off by the controller!*
- The outputs are mapped to OnStepX **[Auxiliary Features](<https://onstep.groups.io/g/main/wiki/Configuration_Aux>)** number 1 to 4 (in order **HEAT0**, **HEAT1**, etc.)

- For example **HEAT2** can be activated by changing the following settings:
  FEATURE3_PURPOSE DEW_HEATER
  FEATURE3_PIN AUX
- Or you could use **HEAT0** as a switch by changing the following:
  FEATURE1_PURPOSE SWITCH
  FEATURE1_PIN AUX
- The FEATUREn_TEMP THERMISTOR setting activates using thermistor point temperature sensing for the respective **HEATn** output.

  - *Tips:*

    - *The default Config.h file provided above has the thermistor settings for this board.*

    - *Dew Heater outputs need to know the Dew Point Temperature and that requires a BME280 device**, see the "Weather" section above.*
- The thermistors associated with **HEAT0**, **HEAT1**, **HEAT2** are mapped to **[Auxiliary Features](<https://onstep.groups.io/g/main/wiki/Configuration_Aux>)** number 1 to 3 also (in order **T0**, **T1**, **T2**) as shown below:

  ![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 30](images/image-30.png)

### Temperature compensated focusing
- Activate  using the [**Focuser**](<https://onstep.groups.io/g/main/wiki/Configuration_Focuser>) setting FOCUSER_TEMP THERMISTOR

- The fourth thermistor input labeled **T3** is devoted to Temperature Compensated Focusing; this is useful for only one of the focusers, on the main optical tube usually.

  ![BTT SKR PRO v1.2: Misc. I/O (all optional), illustration 31](images/image-31.png)
- *Tips:*

  - *The default Config.h file provided above has the thermistor settings for this board.*

  - *Temperature Compensated Focusing can use a BME280 instead of the thermistor, see the "Weather" section above.*

### Other (advanced users only)
- OnStepX supports a wide variety of sense and control possibilities not covered here. This board has lots of I/O available even after implementing everything outlined here. Have fun but don't burn anything!

---

### Notes

- Most STM32F407 pins are 5V tolerant.

- The ESP8266 pins aren't 5V tolerant really, but we have a long history of successfully ignoring that.

- Hopefully we won't need it but the factory custom bootloader is **[here](<https://github.com/GadgetAngel/BTT_SKR_13_14_14T_SD-DFU-Bootloader/tree/main/bootloader_bin/backed_up_original_bootloaders/SKR%20PRO%20V1.2>)**.

---

### Errata and changes

- Version 1.2, no changes.

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
