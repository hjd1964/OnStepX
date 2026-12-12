# CNC v3 with ESP32 D1 R32

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/19670) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

The Wiki lists the WeMos R32/CNC v3 combination as
[deprecated for new builds](../../deprecated.md). OnStepX still supports it.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `CNC3` |
| Processor selected separately in the IDE | ESP32 D1 R32 |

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

- [Capabilities of this basic build include](#capabilities-of-this-basic-build-include)
- [Features](#features)
- [General Notes](#general-notes)
- [Design Notes](#design-notes)
- [Power](#power)
- [Serial Ports, WiFi, and Bluetooth](#serial-ports-wifi-and-bluetooth)
- [Choice of Stepper drivers](#choice-of-stepper-drivers)
- [Hardware SPI interface](#hardware-spi-interface)
- [Buzzer (optional)](#buzzer-optional)
- [ST4 Interface (optional)](#st4-interface-optional)
- [I2C Bus (optional)](#i2c-bus-optional)
- [GPS (optional)](#gps-optional)
- [Misc. I/O (optional)](#misc-io-optional)
- [Additional Resources](#additional-resources)
- [General Purpose Input/Output (GPIO) connections we use](#general-purpose-inputoutput-gpio-connections-we-use)
- [CNC V3 Schematic](#cnc-v3-schematic)
- [License](#license)
- [CNC shield schematic attribution](#cnc-shield-schematic-attribution)

## Board guide

This is the Basic OnStep configuration using the [WeMos D1 R32](<https://www.aliexpress.com/item/32920335664.html>) board and CNC V3 shield. We use these widely available and inexpensive boards for the simplicity and small package size they offer.

You can see a comparison of various micro-controller features [here](<https://groups.io/g/onstep/wiki/Frequently-Asked-Questions-%28FAQ%29#performance>)

The first photo below shows how the 2 boards appear after being stacked or mated.

The 2nd photo shows the WeMos D1 R32 board separated from the CNC V3 board which has 2 stepper drivers installed.

This simple combination of components provides a complete basic OnStep Telescope Controller once the OnStep software is uploaded.

Because the build is so modular, it is up to you to decide exactly what you need, you provide the sockets or connections for the optional hand controllers, GPS, Real Time Clock, Environmental, Wifi or Ethernet modules.

These parts are readily available from many sources including Amazon, AliExpress and eBay.
**[(be sure to select the CNC V3 Shield )](<https://www.aliexpress.com/item/2044795124.html?spm=a2g0o.productlist.0.0.7b594faanPTfJh&algo_pvid=70f7f5d9-3da7-47c8-b1fc-4f8e69eed43b&algo_expid=70f7f5d9-3da7-47c8-b1fc-4f8e69eed43b-21&btsid=0ab6f81e15911856988297550e66a5&ws_ab_test=searchweb0_0,searchweb201602_,searchweb201603_>)**

![CNC v3 with ESP32 D1 R32: The WeMos D1 R32 with CNC V3 Shield, illustration 1](images/image-01.jpg)

![CNC v3 with ESP32 D1 R32: The WeMos D1 R32 with CNC V3 Shield, illustration 2](images/image-02.jpg)

### Capabilities of this basic build include
User configuration of Right Ascension and Declination - **or** - Altitude and Azimuth motor control via the Micro USB port and/or the OnStep remote Bluetooth Application loaded onto your Android phone plus ASCOM Connection to many Astronomy, Astro photography and other software programs which are freely available., .

### Features

- The WeMos D1 R32 board uses the ESP32S microcontroller which has very good performance.

- Non-volatile memory/EEPROM is built-in, the ESP32S has 4KB available by flash memory emulation.

- A Micro-USB port provides a USB virtual serial port to upload the OnStep firmware and allow control of the telescope mount once finished.

- Easy OnStep firmware (software) upload compared to some other options.

- WiFi, Ethernet, Real Time Clock or GPS, weather sensor, and many other options are easily added.

- Built-in Bluetooth on the ESP32 micro-controller OR WiFi with a website if using OnStepX (recommended.)

- Little or no soldering needed.

  - Most connections on this build can be made using **[Dupont 0.1" jumper leads](<https://www.amazon.com/EDGELEC-Breadboard-Optional-Assorted-Multicolored/dp/B07GD2BWPY/ref=sr_1_4?crid=21FPXVIG78HNI&keywords=jumper%2Bleads%2Bdupont&qid=1707609030&sprefix=jumper%2Bleads%2Bdupon%2Caps%2C259&sr=8-4&th=1>)**.

  - Various adapters and breakout boards are available for most of the options and it's up to you to decide your own particular needs.

  - Start basic, decide on the additional options you want and add them as you go along.

  - Once you arrive at the perfect solution, it's time to find a suitable case for YOUR OnStep Controller.
- Stepper driver outputs on 0.1" pin-headers.

- Power in for stepper motor drivers on two screw terminal jacks on CNC V3 board.

---

### General Notes

*** Its up to you to understand the design, connection, limitations, and use of this device and it's components, I accept no responsibility. ***

***You should read this entire page before starting the build...***

OnStepX can use different PINMAP designs and support for this device is in **Config.h** file. It is called the **CNC3** (using **[OnStep](<https://github.com/hjd1964/OnStep>)** or **[OnStepX](<https://github.com/hjd1964/OnStepX>)**.)

If you upload that firmware and install the **[Smart Web Server on the WeMos D1 Mini (etc.)](<https://onstep.groups.io/g/main/wiki/26881>)** you will then have the ability to configure all four axes to match your mount/focusers from a web page.

Please review the Errata at the bottom of this page for any corrections or major revisions.

---

### Design Notes

### Power
- The CNC V3 stepper driver board should be powered from the motor supply (VMOT).

  - This power goes only to the stepper drivers on the board, all other power comes from the board it is mated to.

  - The CNC V3 stepper driver board is normally mated to an Arduino UNO which is a **5V** device but we use a WeMos D1 R32 board which is a **3.3V** device:

    For this reason, a single 10K resistor (which pulls stepper driver EN pins HIGH) must be cut off or un-soldered and removed (using diagonal cutters is the prefered method, or by unsoldering:)

    ![CNC v3 with ESP32 D1 R32: Design Notes, illustration 3](images/image-03.jpg)
  - *Tip: if you fail to cut off this resistor the WeMos D1 R32 will also fail to boot since the EN signal is attached to a pin that controls how the ESP32 starts up and it needs to be logic LOW.*
- The WeMos D1 R32 board requires an 8-12V supply.

  - Both boards can be supplied from the same power supply as long as the voltage remains less than 14V on the WeMos board:

    ![CNC v3 with ESP32 D1 R32: Design Notes, illustration 4](images/image-04.jpg)
  - Or, for higher voltages to the stepper motors while still avoiding the necessity of an additional power supply, an voltage regulator (adjustable or fixed) fed from the Motor Supply (VMot) can be used to supply voltage at a level usable for the WeMos.

    ![CNC v3 with ESP32 D1 R32: Design Notes, illustration 5](images/image-05.png)
  - *Tips:*

    - *When using a wall adapter choose a power supply with enough current to run all stepper motors, etc.*

      - *Typically 5A at 12VDC is sufficient but a higher rating might be required for larger motors.*
    - *The WeMos D1 R32* *regulates its input voltage down to* *5V and 3.3V for powering itself, parts of the CNC V3 board, etc.*

    - *Be sure to stay within the voltage and current limits of both the WeMos D1 R32, the CNC V3, etc.*

    - *Typical 12V vehicle batteries while being charged are around 13.6V*

---

### Serial Ports, WiFi, and Bluetooth

*When using* **OnStepX** (latest release) t*he* WeMos R32 (ESP*32)* *microcontroller* can provide IP command channels and a **[website by using a plugin](<https://github.com/hjd1964/OnStepX-Plugins>)** (read and follow the README instructions carefully) often eliminating the need and cost and hassle of adding a separate SWS device here. **Using this is highly recommended.**

OnStepX/OnStep on the WeMos D1 R32 has two or three command channels mapped.

- SERIAL_A goes to the USB connector and uses RX0 (GPIO3) and TX0 (GPIO1.)

- SERIAL_B goes to a **[Smart Web Server](<https://onstep.groups.io/g/main/wiki/26881>)** (SWS) or other device like an HC05 Bluetooth adapter (google it) at the pins RX2 (GPIO13) and TX2 (GPIO5.)

- In OnStep (only) SERIAL_C is associated with the ESP32's built-in Bluetooth. In OnStepX the ESP32's built-in Bluetooth is enabled in the Extended.config.h file.

- *Tips:*

  - The devices above also need +5V and Gnd connected for power.

  - *You can't use the ESP32's built-in Bluetooth and WiFi at the same time.*

---

### Choice of Stepper drivers

**The LV8729 or S109 (for higher current motors) are the recommend drivers due to their low cost, easy setup (since they don't have the power sequence requirement of Trinamic drivers,) and low audible noise.**

- This shows how the various stepper drivers are associated with OnStep's axes.
  It also shows black rectangles near IO17 and IO19 where shunts/jumpers must be inserted to properly activate the 4th stepper driver for a second focuser, filter wheel, rotator etc.

  ![CNC v3 with ESP32 D1 R32: Choice of Stepper drivers, illustration 6](images/image-06.png)

  - *Tips:*

    - *The CNC V3 design uses the ESP32 GPIO12 pin to enable/disable all drivers. This pin must not be logic HIGH at boot or the ESP32 will fail to startup. Most StepStick drivers pull this pin LOW so they are automatically enabled; if necessary install a 2k resistor between one of the stepper driver ENable pins and Ground to force the correct pin state at boot.*

    - *Never plug in or remove the stepper motor cables while powered up.*

- Axis1 (RA/Dec labeled **X** on the CNC V3) and Axis2 (Azm/Alt labeled **Y** on the CNC V3):

  - These sockets are designed for **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)** drivers where the microstep mode is set on shunts/jumpers under the drivers (OnStep has similar driver models available, refer to its Wiki **[here](<https://onstep.groups.io/g/main/wiki/Configuration-Mount#AXIS1>)**.)

  - **Tips:**

    - *Refer to your drivers documentation to determine appropriate shunt/jumper settings.*

    - *Since tracking and slewing must use the same microstep setting this may limit slew speeds.*

    - *It is desirable to configure OnStep for the same driver type and microstep mode used even if it can't configure the driver itself due to the lack of mode control connections between the microcontroller and driver.*
  - These sockets can *instead* work with Trinamic **[SPI Interface Type](<https://onstep.groups.io/g/main/wiki/30068#SPI%20DRIVER>)** drivers IF you remove all shuts/jumpers under the drivers and add connections to the ESP32 pins (OnStep has similar driver models available, refer to its Wiki **[here](<https://onstep.groups.io/g/main/wiki/Configuration-Mount#AXIS1>)**.)

    - To enable this functionality make the following connections between the Wemos and CNC V3 board (soldering required:)

      - Axis1 MOSI to Axis2 MOSI to the WeMos D1 R32 GPIO32 (MOSI.)

      - Axis1 SCK to Axis2 SCK to the WeMos D1 R32 GPIO33 (SCK.)

      - Axis1 CS to the WeMos R32 GPIO15 (CS1.)

      - Axis2 CS to the WeMos R32 GPIO0 (CS2.)

        ![CNC v3 with ESP32 D1 R32: Choice of Stepper drivers, illustration 7](images/image-07.jpg)

        ![CNC v3 with ESP32 D1 R32: Choice of Stepper drivers, illustration 8](images/image-08.jpg)

        Thanks to Chad Gray for graphic idea.
  - **Tips:**

    - *Among other options this allows using different microstep settings for tracking and slewing and so generally allows a wider range of slew speeds.*

    - *Axis1 and Axis2 MISO are NOT supported and don't get connected, so the status and error detection feature is not supported.*

    - **The stepper driver ENable control line is shared between the drivers, for this reason you can't use the auto power down option.**

    - *For TMC-SPI drivers the Logic power (5V USB for example) must be present at the same time or after the Motor power (12 or 24VDC usually.) We recommend that you use one of the following options to address this issue:*

      - Use a voltage regulator fed from the motor supply line to power the WeMos (along with a USB cable modified so it doesn't feed power into the WeMos,) see the suggested Power Supply connections above.

      - There are [TMC driver protection devices](<https://github.com/watterott/SilentStepStick/blob/master/hardware/StepStick-Protector_v20.pdf>) (that use Vio to power Vmot) which should avoid issues with this; available on aliexpress, eBay, etc.

- Axis3 (Rotator or Focuser2, labeled **A** or **S** on the CNC V3) and Axis4 (Focuser1 labeled **Z** on the CNC V3):

  - These sockets are designed for **[Legacy Type](<https://onstep.groups.io/g/main/wiki/30068#LEGACY%20DRIVER>)** drivers where the microstep mode is set on shunts/jumpers under the drivers (OnStep has similar driver models available, refer to its Wiki **[here](<https://onstep.groups.io/g/main/wiki/Configuration-Mount#AXIS1>)**.)

  - **Tips:**

    - *Refer to your drivers documentation to determine appropriate shunt/jumper settings.*

    - *Since tracking and slewing must use the same microstep setting this may limit slew speeds.*

    - *It is desirable to configure OnStep for the same driver type and microstep mode used even if it can't configure the driver itself due to the lack of mode control connections between the microcontroller and driver.*

---

### Hardware SPI interface

Not supported.

---

### Buzzer (optional)

The CNC V3 is equipped with a **[Buzzer](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** pin (GPIO2) for audible alerts.

- An active 3.3 or 5V buzzer works well here (GPIO 2 to + terminal, GND to - terminal)

  ![CNC v3 with ESP32 D1 R32: Buzzer (optional), illustration 9](images/image-09.jpg)

  Slightly easier to add the Buzzer this way if you have the room:

  ![CNC v3 with ESP32 D1 R32: Buzzer (optional), illustration 10](images/image-10.jpg)

---

### ST4 Interface (optional)

This connection allows plugging in a **[Basic Hand Controller](<https://groups.io/g/onstep/wiki/Basic-Hand-Controller>)** (for centering objects and a few other functions) or a **[Smart Hand Controller](<https://groups.io/g/onstep/wiki/Smart-Hand-Controller>)** (for full control.) It can also be used for autoguiding instead though that isn't common as better control methods are available (ASCOM or INDI pulse guiding for example.)

The OnStep **[ST4 Interface](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#ST4>)** is activated with ST4_INTERFACE ON

- ST4 connections typically use an RJ12 **[breakout board](<https://www.amazon.com/Electronics-Salon-Right-Breakout-Terminal-Connector/dp/B01GNO4L6K/ref=pd_ci_mcx_pspc_dp_d_2_t_1?pd_rd_w=hGEJK&content-id=amzn1.sym.568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_p=568f3b6b-5aad-4bfd-98ee-d827f03151e4&pf_rd_r=499DJFTWM50Q0WXJ00GA&pd_rd_wg=3Etie&pd_rd_r=94b5919f-6e54-464f-896c-a286e4a22e74&pd_rd_i=B01GNO4L6K>)** or **[connector](<https://www.googleadservices.com/pagead/aclk?sa=L&ai=DChcSEwj4ze-IlJ6EAxWdb0cBHZC9CUkYABAIGgJxdQ&gclid=CjwKCAiAt5euBhB9EiwAdkXWO66JmBe6fDkeDFIIrtoe0jJaGJ9OV_XKKuQOvh5X8oT_HsL9_Zcq-RoClZAQAvD_BwE&ohost=www.google.com&cid=CAESVeD2ySrpN3OPqqnwbHvNzM9LKk-UPFaQGFMO-nkSnPQFBGfp2mQCkNIHgTgDdmXBK-MdbZveFDVuDmv1Omsd4jF4YUS8puZzF86G773wugJPPi3-igw&sig=AOD64_25XwZanKAVdTt85GyYpCNaDBx_zg&ctype=5&q=&ved=2ahUKEwid9-iIlJ6EAxVTnokEHYGLC-IQ9aACKAB6BAgHEBU&adurl=>)** (google for more.) To maintain compatibility with other builds it is suggested that you use the following pin connections if an RJ12 connector is used. The order of pins shown here match those of the RJ12 jack they should be connected to:

  **Pin 1: +5V**
  **Pin 2: GND**
  **Pin 3: RA- (GPIO34)**
  **Pin 4: DE- (GPIO18)**
  **Pin 5: DE+ (GPIO4)**
  **Pin 6: RA+ (GPIO35)**
- On the CNC V3 board the 4 ST4 hand pad lines (RA-, DE-, DE+, RA+.) need to be "pulled up" to 3.3 volts.
  The easiest way to do that is to use a SIP (single inline package) network (also called an array):

  ![CNC v3 with ESP32 D1 R32: ST4 Interface (optional), illustration 11](images/image-11.jpg)

  ![CNC v3 with ESP32 D1 R32: ST4 Interface (optional), illustration 12](images/image-12.png)

  SIP networks are available with from 4 to 14 resistors (plus the pin 1 connection) as well as in many different resistance values. Common values around 2K ohms are appropriate and usable with no bad effects. In a pinch, regular axial lead resistors can be used to create a resistor network as shown above.

  By connecting pin 1 of the Network to the 3.3 volts, you supply a 3.3v reference through a separate resistor to each line (called a pullup in this case.) This ensures that each ST4 hand pad line is not acting as an antenna where stray voltages could change the logic level of the line and give spurious results.

  ![CNC v3 with ESP32 D1 R32: ST4 Interface (optional), illustration 13](images/image-13.jpg)

  In the above photo, the resistor network has pin 1 on the left end and each lead after that is a separate resistor tied to pin 1 which is connected to 3.3V. The 6 pin network in the photo I already had on hand so I cut the unused pin off but a 5 pin Network would have worked just the same.

---

### I2C Bus (optional)

- The pins for Aux3 (SDA) and Aux4 (SCL) are the I2C bus and are located on the WeMos R32 board only.

- GND and RST pins are for a remote RESET switch for the Wemos MCU (separate functionality from I2C.)

- See the photo below for the location of these pins.

  ![CNC v3 with ESP32 D1 R32: I2C Bus (optional), illustration 14](images/image-14.jpg)
- **I2C DS3231 (RTC)**

  The DS3231 module provides the date and time on the I2C bus and a Pulse Per Second (PPS) signal (using Aux7) if desired. Other RTC modules are available also.

  ![CNC v3 with ESP32 D1 R32: I2C Bus (optional), illustration 15](images/image-15.jpg)
- **I2C BME280**

  The BME280 can be used at the same time on the I2C bus. It provides temperature, humidity and Barometric pressure

  ![CNC v3 with ESP32 D1 R32: I2C Bus (optional), illustration 16](images/image-16.jpg)
- *Tips:*

  - *I2C use the Aux3/4 pins so no home switch connections are allowed there in this case.*

  - *Like named pins on the CNC V3 shield are NOT I2C.*

---

### GPS (optional)

- A GPS module can automatically supply Date/Time/Location when OnStep is first started.

- You can find information about setting up this TLS source (and others) **[here](<https://onstep.groups.io/g/main/wiki/30069#TLS>)**.

  ![CNC v3 with ESP32 D1 R32: GPS (optional), illustration 17](images/image-17.jpg)
- *Tip: The ESP32 Serial1 hardware UART is usually not in use and its RX/TX can be moved to most any (unused) pins you like.*

---

### Misc. I/O (optional)

- There are "Aux" pins that make it easier to configure OnStep.

  - Pins designated **Aux3** (GPIO18) and **Aux4** (GPIO21) provide Home switches for RA/Azm and Dec/Alt respectively.

    - Instead of home switches you can instead use these for I2C on these pins which is often more desirable.

      - Especially on OnStepX since I2C can provide even more I/O if you really want it in the form of a **[MCP23017](<https://www.amazon.com/Expansion-SG-IO-E017-Raspberry-Pi-Onboard-3-Digit-Compatible/dp/B0BQLTSF44/ref=sr_1_2_sspa?crid=2ICHX2GCG20LY&keywords=mcp23017&qid=1707571879&sprefix=mcp2301%2Caps%2C269&sr=8-2-spons&sp_csd=d2lkZ2V0TmFtZT1zcF9hdGY&psc=1>)**, etc.
  - Pins designated **Aux7** (GPIO39, input only) and **Aux8** (GPIO23) default to providing Limit Sense and Reticle control, respectively.

    - You can bring these out on a 3.5mm mini stereo jack for external access to them if you like.

    - The jack's collar is Gnd, its ring (middle) is the Limit Sense, and its tip is the Illuminated reticle.

    - An **Aux7** Limit Sense example is shown below as series of switches wired in parallel. Any switch (emergancy stop button, limit switch, etc.) can close pulling the limit sense input LOW to stop any slew and tracking. Notice the protect ESD protection with 0.1uF capacitor and a reasonably strong 2K2 pull-up resistor.

      ![CNC v3 with ESP32 D1 R32: Misc. I/O (optional), illustration 18](images/image-18.jpg)
    - Another option for the **Aux7** pin is to instead provide for an PPS (Pulse Per Second) signal input from a DS3231 or GPS.

      - This is to achieve better tracking accuracy but the WeMos has a crystal oscillator of sufficient accuracy that it's generally not needed.
    - **Aux8** is by default associated with **[illuminated reticle](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#RETICLE_CONTROL>)** control.

    - **Aux8** can instead be used for a **[status](<https://onstep.groups.io/g/main/wiki/Configuration_Controller#STATUS_LED>)** LED for the Telescope controller and the **[status](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#STATUS>)** LED for the Mount.

      - These can both be active at the same time in OnStepX.

      - This is a recommended option in OnStepX.
    - **Aux8** can also provide a OneWire interface in lieu of the other options above.

      - Supports DS2413 (dual GPIO) and DS18B20 (temperature sensors.)

        - Allows for temperature compensated focusing, dew heater control, intervalometer, etc.
      - *Tip: there can be performace impacts if you're also operating a Telescope Mount with OnStep so this is generally not recommended.*
- **PEC****, [Periodic Error Correction](<https://onstep.groups.io/g/main/wiki/Configuration_Mount#PEC>)** input at GPIO36 (input only pin, analog or digital.)

  - Often the critical RA axis of the mount uses a gear reduction worm-wheel gear.

    - The worm usually has minor machining errors that repeat once per cycle and a physical sensor makes sure OnStep always knows where the worm is in that cycle.
  - The sensor can be an optical encoder, optical interruptor, hall-effect (magnetic,) etc.

    - Perhaps use a mini (1/8") stereo jack with its collar as GND, ring (middle) as the PEC sense, and tip as a 3.3V or 5V source.

    - Some ESD protection on the sense pin with a 0.1uF capacitor doesn't hurt.

---

### Additional Resources

### General Purpose Input/Output (GPIO) connections we use
![CNC v3 with ESP32 D1 R32: Additional Resources, illustration 19](images/image-19.jpg)

### CNC V3 Schematic
![CNC v3 with ESP32 D1 R32: Additional Resources, illustration 20](images/image-20.png)

### [License](<https://github.com/staticboards/sb-cnc-shield/blob/master/LICENSE>)

### CNC shield schematic attribution

The CNC shield schematic (illustration 20) is from Staticboards' `sb-cnc-shield`
project, licensed under Creative Commons Attribution-ShareAlike 3.0 Unported.
The diagram is reproduced without alteration. The original Wiki's license link
is retained above; its [license text](LICENSE-sb-cnc-shield.txt) is stored here,
and the [source fork](https://github.com/cmsteinBR/sb-cnc-shield) preserves the
project and attribution. This notice applies to that third-party schematic.

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
