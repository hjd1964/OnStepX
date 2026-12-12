# FYSETC E4 v1.0

The E4 is a widely used OnStepX controller.

Full board guide imported from the [OnStep Wiki](https://onstep.groups.io/g/main/wiki/32747) on 2026-12-11.
Source page credit: Howard Dutton; additional credits and notices are retained below.
Imported with permission; explicit third-party notices remain applicable.

## Set up this board with current OnStepX

| Choice | Setting |
| --- | --- |
| Controller selection in `Config.h` | `FYSETC_E4` |
| Processor selected separately in the IDE | ESP32 |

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
- [Power](#power)
- [USB](#usb)
- [Telescope stepper drivers and motors](#telescope-stepper-drivers-and-motors)
- [I2C Interface](#i2c-interface)
- [WiFi, Ethernet, and Bluetooth](#wifi-ethernet-and-bluetooth)
- [Limit Sense](#limit-sense)
- [DEW HEATERS](#dew-heaters)

## Board guide

The FYSETC E4 is a great low cost board that has the important advantage of single power supply 12 to 24V support, built-in UART mode TMC2209 stepper drivers, heater outputs for dew heaters, thermistor inputs for focuser and dew heaters, and an I2C port for expansion. There are drawbacks too due to its 3D printer origins as the pins devoted to the SD Card are largely unsuitable for our use but it still represents a vast improvement in simplicity and capability (and likely quality) over a CNC3 based build IMHO. There are two versions one with the ESP32 antenna built-in and one with an external antenna provision, either should work.

Please read the **[FYSETC E4 Wiki](<https://wiki.fysetc.com/docs/E4>)** for more information, especially about safety and limitations, and schematics that detail how the various pins are wired. Do not, however, pay too much attention to the Marlin related configuration options as we wire the board slightly differently.

One critical step is to remove all factory shunts from the board. Then, start with ONLY the **[jumper wire](<https://www.amazon.com/Elegoo-EL-CP-004-Multicolored-Breadboard-arduino/dp/B01EV70C78/ref=sr_1_4_sspa?crid=2BJHV3H1SDBKW&keywords=socket%2Bjumper%2Bwire&qid=1671715989&sprefix=socket%2Bjumper%2Bwire%2Caps%2C80&sr=8-4-spons&spLa=ZW5jcnlwdGVkUXVhbGlmaWVyPUEyRVdOMVBEWDBDVEZDJmVuY3J5cHRlZElkPUEwOTg0NjE3MVAxV0YzNk9KSldYNiZlbmNyeXB0ZWRBZElkPUEwOTQ1MzIxMUVLUFZPSjk1OTFYOSZ3aWRnZXROYW1lPXNwX2F0ZiZhY3Rpb249Y2xpY2tSZWRpcmVjdCZkb05vdExvZ0NsaWNrPXRydWU&th=1>)** shown below which connects the Z-Min pin to the TMC2209 stepper drivers (PDN) so OnStepX can setup the drivers.

![FYSETC E4 v1.0: FYSETC E4, illustration 1](images/image-01.png)

---

### Features

- Uses the ESP32 micro-controller, dual core, 32 bit, and runs at 240Mhz so it has very good performance when running OnStepX.

- Non-volatile memory/EEPROM: Built-in, no external device required. The ESP32 can emulate 4KB of EEPROM in flash memory which is nice for user catalog storage.

- Reasonably easy OnStepX firmware upload/update compared to other options with a simple to configure software environment and an upload that doesn't require physical access to the controller.

- WiFi command channels and website are built-in.

- Little or no soldering is needed.

- Connections:

  - The ESP32 USB port provides a USB virtual serial port interface for connection from a PC.

  - Power in for stepper motors and heaters is on a two screw terminal jack.

  - Stepper driver outputs, thermistors, limit sense, and status LED/Buzzer are on **[Xh2.54 pin-headers](<https://www.amazon.com/Connector-pre-crimped-Housing-Adapter-Compatible/dp/B08G18PWQ6/ref=sxin_15_pa_sp_search_thematic_sspa?content-id=amzn1.sym.d5d2dbeb-b217-4d41-ad6b-bc4af55d7521%3Aamzn1.sym.d5d2dbeb-b217-4d41-ad6b-bc4af55d7521&cv_ct_cx=xh2.54%2B4pin&keywords=xh2.54%2B4pin&pd_rd_i=B08G18PWQ6&pd_rd_r=48b5580e-9517-460c-90bb-f3e8dfd5b253&pd_rd_w=x71g2&pd_rd_wg=vCF36&pf_rd_p=d5d2dbeb-b217-4d41-ad6b-bc4af55d7521&pf_rd_r=20XYVC852M5K3Q7Z8737&qid=1671738705&sprefix=xh2.54%2B4%2Caps%2C91&sr=1-1-a73d1c8c-2fd2-4f19-aa41-2df022bcb241-spons&spLa=ZW5jcnlwdGVkUXVhbGlmaWVyPUFaR0s2NFUxQklCNUQmZW5jcnlwdGVkSWQ9QTAwODYzNzBaSklOTUlQU1JBTDgmZW5jcnlwdGVkQWRJZD1BMDQwNTE2NDFDTlRWUElUS01EVDkmd2lkZ2V0TmFtZT1zcF9zZWFyY2hfdGhlbWF0aWMmYWN0aW9uPWNsaWNrUmVkaXJlY3QmZG9Ob3RMb2dDbGljaz10cnVl&th=1>)** (or **[here](<https://www.amazon.com/Connector-pre-crimped-Housing-Adapter-Compatible/dp/B08G188ZQ8/ref=sr_1_26?crid=35LHK2JWZJKSY&dib=eyJ2IjoiMSJ9.CZ_zLwaqDzbmSx6m_a273jzqlzHjgUksHvqpr1HKtHyYMdVv9VzI7z2ynEKTVxQkWWnHAe8uyIEIMRTD0XRupsTPhMy3fxqQwLarcr0PqKim6xRVB3YhGKrZGB031XaYHCyXp79mCgkthgZcnR1Ao4ykaynEnP8S6dqRyrKh55lM4N4cZ_W5lDTlysaz0XkvC4ZjnZftbDTpa9wO7JIGU2_venTDjkLmlzyRvQyOGNvenmg0Uvk1jVoeSvAAJNGlQ2sWOjhRnlBjYMwSOC0SIsbpGS2trYdxG1vZ6oc0f3w.9EbeSfqBMclWtovDsf_FiTh_mZhLYGZ5I1pdYGekJHc&dib_tag=se&keywords=xh2.54&qid=1726689972&sprefix=xh2.5%2Caps%2C103&sr=8-26>)** or **[here](<https://www.aliexpress.com/w/wholesale-xh2.54.html?catId=0&initiative_id=SB_20230712111314&SearchText=xh2.54&spm=a2g0o.home.1000002.0>)**.)

  - Dew-heaters are on two 2-position screw terminals.

---

**Notes:**

*** It's up to you to understand the design, connection, limitations, and use of this device and its components, I accept no responsibility. ***

*You should read this entire page before starting the build...*

OnStepX can use different board designs and support for the FYSETC E4 is in **Config.h** file as the **PINMAP** **FYSETC_E4**.

**Even better, there is an OnStepX repository pre-configured for this board, just follow the instructions in the Wiki for [uploading OnStepX to your FYSETC E4](<https://onstep.groups.io/g/main/wiki/32794>) to help you get up and running more quickly.**

---

### Power
![FYSETC E4 v1.0: Features, illustration 2](images/image-02.png)

Power in is on a single 2-position screw terminal jack.

- Using a 12VDC supply is recommended. One rated at 5A is usually sufficient though with everything running you can easily exceed that so plan accordingly.

  - You should also not assume a 5A "rated" supply (for example) can really operate right at 5A but more like 3A or so.
- You can instead use a 24VDC power supply which might make the motors run a bit smoother. However, dew heaters are normally designed for 12VDC operation which then presents other challenges that must be overcome, **so** **this option is not** **recommend if you plan to use the heater outputs**.

---

### USB
![FYSETC E4 v1.0: Features, illustration 3](images/image-03.png)

The FYSETC E4 has a USB port (USB virtual serial via a bridge chip) that is used to upload OnStepX firmware to the device and to allow control of the telescope mount once finished.

Note:

- Unfortunately, some boards have problems with the Arduino supported method of placing the board in firmware upload mode. If you can't start a firmware upload it might be worth exploring the idea of adding a capacitor to the pins near the reset button:

  ![FYSETC E4 v1.0: Features, illustration 4](images/image-04.png)

  A 10uF capacitor such as **[this one](<https://www.amazon.com/Adafruit-10uF-50V-Electrolytic-Capacitors/dp/B01BT4N4UI/ref=sr_1_18?crid=2PQ53E0W8JJLJ&keywords=10uf+capacitor&qid=1680610856&sprefix=10uf+capacitor%2Caps%2C75&sr=8-18>)** (for example, others types can work too) soldered to a 2-pin socket header can plug into the pins shown... OR if you are reasonably confident with your soldering abilities you could solder the capacitor leads directly to these same contacts on the back of the PCB. Be sure to observe polarity (if needed) and connect the negative lead to the grounded terminal.

---

### Telescope stepper drivers and motors
![FYSETC E4 v1.0: Features, illustration 5](images/image-05.png)

> The Wiki contains a browser-only image reference here, with no retrievable image file. The preceding labeled motor-connector illustration is available locally.

Four TMC2209 stepper motor drivers are built-in and they are an excellent choice for most users. They can handle up to 2A peak current, operate silently while tracking, interpolate between steps for smooth motion, and allow a wide range of microstep modes to be set.

There are four drivers in total, two for the Telescope Mount (RA/Azm MOT-X and Dec/Alt MOT-Y) and two for Telescope Focusers (MOT-Z and MOT-E.)

Additionally, the Telescope Focusers have optional point temperature sensing for Temperature Compensated Focusing (TCF) using a **[Thermistor](<https://www.amazon.com/gp/product/B07LGL7S2G/ref=ppx_yo_dt_b_search_asin_title?ie=UTF8&psc=1>)** at the following input:

![FYSETC E4 v1.0: Features, illustration 7](images/image-07.png)

---

**ST4 interface:**No ST4 interface is supported. Guiding must be via the pulse-guide command and usually ASCOM or INDI which can be connected across USB/Serial or WiFi/IP.

One other use of the ST4 port is to allow for a [**Smart Hand Controller**](<https://groups.io/g/onstep/wiki/Smart-Hand-Controller>) wired connection, but fortunately that can now be done across WiFi/IP instead so this is not a major concern.

---

**Hardware SPI interface:**No SPI interface is easily accessible or used in the default OnStepX E4 branch. These (four) unused pins associated with SPI are present on the SD Card reader.

---

### I2C Interface
![FYSETC E4 v1.0: Features, illustration 8](images/image-08.png)

These pins are present on the header shown. They provide a way to connect a Real Time Clock (DS3231 RTC), and weather sensor (BME280 set for address 0x76), and even an external GPIO device to expand I/O capabilities (MCP23008, or others.)

Note: you'll must use 3.3V devices on this I2C bus (SDA/SCL levels) and the 5V power present on this header will often (always?) need to be converted to 3.3V to power those devices. This can easily be done with an **[3.3V voltage regulator](<https://www.aliexpress.us/item/2251832830841496.html?spm=a2g0s.9042311.0.0.27424c4d4KzDJu&gatewayAdapt=glo2usa4itemAdapt&_randl_shipto=US>)**.

The BME280 and DS3231 RTC would require circuitry similar to the following:

![FYSETC E4 v1.0: Features, illustration 9](images/image-09.png)

![FYSETC E4 v1.0: Features, illustration 10](images/image-10.png)

![FYSETC E4 v1.0: Features, illustration 11](images/image-11.png)

---

### WiFi, Ethernet, and Bluetooth
WiFi is built-in and provides IP command channels (at ports 9996, 9997, 9998, 9999) and website.

Though it is possible, we usually don't recommend using/adding Ethernet or external devices for Bluetooth due to that lack pins dedicated to a second Serial interface.

If, however, you really want that **[Smart Web Server (Ethernet/WiFi)](<https://onstep.groups.io/g/main/wiki/26881>)** or external **[Bluetooth](<https://www.ebay.com/itm/201252331587?hash=item2edb92e043:g:6jIAAOSwkNZUoRz5&amdata=enc%3AAQAHAAAA0A4kBa9Y5RNIyoVilFDoBvuwP8ugzay6WrqX98l4JI%2BwaitQA6sNCQ6%2Bg58yPmsOVubFHht0aSZPIHeHY%2FLSgMFUD5NZn6qAgCVD1fdxFkUG2JU1uFHMxsaO7dRWOFQeiMFpIwifWTyKvGaP8wMnjtbqWsRTko5D8TdhqTv%2BRpvmeErENnq8vu6e262E1SkkoUK5%2Fn%2BRxOgwRh0gaGI4dkZDO5vE%2FVvT%2FKBH6J%2FgY5XjrVOkxRPpMZAlEtVB29APDdvy5PrCnus%2FiP0DWcaySUk%3D%7Ctkp%3ABFBM5P2i_7Bh>)** perhaps consider using the SD Card reader pins (requires changes to Config.h) or attach to the main USB/Serial interface RX/TX pins (in which case you would have to disconnect the device to flash new firmware.)

---

**Status LED and Buzzer**:

![FYSETC E4 v1.0: Features, illustration 12](images/image-12.png)

The status LED is considered an essential feature in OnStepX as it flashes useful error codes if trouble is detected at boot, then once tracking is enabled the Buzzer then becomes active instead so you can have both on one microcontroller pin. You should install a shunt/jumper where the green connection is shown to enable operation at 5V.

There's an onboard status LED, but another external status LED and Buzzer can be connected to the fan header.

It is highly recommended to use a mini-speaker like the **[CEM1203](<https://www.mouser.com/ProductDetail/CUI-Devices/CEM-120342?qs=WyjlAZoYn50KzVdoYfaqpA%3D%3D>)** and not a piezo buzzer. The external status LED and buzzer requires circuitry similar to the following:

![FYSETC E4 v1.0: Features, illustration 13](images/image-13.png)

---

### Limit Sense
![FYSETC E4 v1.0: Features, illustration 14](images/image-14.png)

The two position connector has ground and the limit input sense connections. A switch (or series of switches wired in parallel) can close connecting the two pins together to stop slew and tracking. This can be physical limit switches and/or a emergency stop button. Note: this uses a built in 10K pull-up resistor, if RFI/EMI noise on the this signal line is unacceptable add a 2K (or even 1K) resistor pulling the signal up more strongly to 3.3V to the line.

---

### DEW HEATERS
![FYSETC E4 v1.0: Features, illustration 15](images/image-15.png)

There are two dew heater outputs assigned to Auxiliary Features in OnStepX and they can be setup/controlled from the website, Smart Hand Controller, etc.

They are shown above the first (to the left) is called "DEW HEAT 1" and the second (to the right) "DEW HEAT 2".

"DEW HEAT 1" does approximate temperature regulation based on the ambient temperature vs. dew-point temperature only. Both require a BME280 (on the I2C port) or other source of Temperature and Humidity to function. "DEW HEAT 2" has a **[Thermistor](<https://www.amazon.com/gp/product/B07LGL7S2G/ref=ppx_yo_dt_b_search_asin_title?ie=UTF8&psc=1>)** associated with it for point temperature measurement and precision temperature control (of a Newtonian secondary mirror for instance.)

This is the input for the Thermistor associated with "DEW HEAT 2":

![FYSETC E4 v1.0: Features, illustration 16](images/image-16.png)

[Board family](../README.md) · [All controllers](../../README.md) · [Source and image records](sources.json)
