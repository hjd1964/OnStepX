// -------------------------------------------------------------------------------------------------
// OnStep MaxESP4 (ESP32S) 引脚映射（pinmap）
//
// 电路板：onstepx_maxesp4_v8.8（原理图工程 onstepx_maxesp4_v8.8 / 图页 v8.8_2）
//   U3 = ESP32 模组
//   U2 = TMC2209 第 1 轴（赤经/方位 RA/Azm），U4 = TMC2209 第 2 轴（赤纬/高度 Dec/Alt）
//   U5 = CH343 USB 转串口芯片（USB-B 接口），U6 = TLV1117LV33 稳压器，U7 = TPS2116 电源选择器
//
// 以下连接取自原理图（ESP32 的 GPIO 编号 -> 网络名）：
//   IO33 RA_STEP    IO25 RA_DIR     IO26 DEC_STEP    IO27 DEC_DIR
//   IO21 EN_TMC2209（同时接两颗 TMC2209 的 ENN，经 R10 4.7k 上拉到 VDD33，低电平使能）
//   IO14 TXTMC -> R12 1k -> PDN_UART 总线；IO32 RXTMC 直连该总线（经 R20 4.7k 上拉）
//   IO13 STA（经 R3 1k 接 LED2 到地，高电平点亮）
//   IO4  PARK（CN4 输入：经 R25 10k 上拉，R15 1k + C22 100nF 到地构成 RC 滤波）
//   IO16 WIFI_RX、IO17 WIFI_TX（CN3 接口）
//   IO1  TXD0、IO3 RXD0（接 CH343）
// 板上未引出的空闲 GPIO：2、5、18、19、22、23（双向输入输出），
// 34、35、36、39（仅输入）；12 和 15 带 10k 下拉（启动配置脚）。
//
// 修改记录（按 v8.8_2 原理图重写原版 MaxESP4 映射）：
//   2026-12-16 17:55  整份 pinmap 按原理图更新，所有改动位置均用 “[改动 2026-12-16 17:55]” 标注
//   2026-12-16 17:54  CN4（IO4）增加 PARK_SENSE_PIN 4，与 LIMIT_SENSE_PIN 4 并存
//   2026-12-16 17:58  全文件注释统一改为中文，代码定义未变
// -------------------------------------------------------------------------------------------------
#pragma once

// 默认值存储介质：NV_ESP（用 ESP32 的 flash 模拟 EEPROM）。

#if defined(ESP32)

// 串口 0：RX 为 GPIO3，TX 为 GPIO1（接 CH343 USB 转串口芯片）
// 串口 2：RX2 为 GPIO16，TX2 为 GPIO17（接 CN3 接口）
// [改动 2026-12-16 17:55] 串口说明按原理图补充 CH343/CN3 连接，引脚定义未变

#if SERIAL_A_BAUD_DEFAULT != OFF
  #define SERIAL_A              Serial
#endif
#if SERIAL_B_BAUD_DEFAULT != OFF
  #define SERIAL_B              Serial2
  #define SERIAL_B_RX           16
  #define SERIAL_B_TX           17
#endif

// TMC2209 单线 UART 使用 Serial1。
// U2 地址为 0（MS1/AD0 接地，MS2/AD1 接地），U4 地址为 1（MS1/AD0 接 VDD33，MS2/AD1 接地）。
// [改动 2026-12-16 17:55] 原版 SERIAL_TMC_RX=39、SERIAL_TMC_TX=4；
// 现按原理图改为 RX=32（IO32/RXTMC 直连 PDN_UART 总线）、TX=14（IO14/TXTMC 经 R12 1k 接总线）
#if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
  #define SERIAL_TMC_HARDWARE_UART
  #define SERIAL_TMC            Serial1          // 单个硬件串口，最多可接四颗驱动
  #define SERIAL_TMC_BAUD       460800           // 波特率
  #ifndef SERIAL_TMC_RX
    #define SERIAL_TMC_RX       32               // IO32（RXTMC），直接连在 PDN_UART 总线上
  #endif
  #ifndef SERIAL_TMC_TX
    #define SERIAL_TMC_TX       14               // IO14（TXTMC），经 R12 1k 接到 PDN_UART 总线
  #endif
  #define SERIAL_TMC_ADDRESS_MAP(x) ((x==4)?2 : x) // 第1轴(0)为0、第2轴(1)为1、第3轴(2)为2、第4轴(3)为3、第5轴(4)为2
#endif

// 本板 GPIO21 被 EN_TMC2209 占用，因此 ESP32 默认的 I2C SDA 引脚无法使用。
// 板上没有 I2C 连接器；这里把 I2C 分配到空闲 GPIO，若要接 I2C 器件需要自行飞线。
// [改动 2026-12-16 17:55] 新增 I2C_SDA_PIN=23、I2C_SCL_PIN=22（原版未定义，默认是 GPIO21/22，
// 其中 GPIO21 在本板已被 EN_TMC2209 占用）；这两个脚未引出，启用 I2C 需飞线
#ifndef I2C_SDA_PIN
  #define I2C_SDA_PIN           23
#endif
#ifndef I2C_SCL_PIN
  #define I2C_SCL_PIN           22
#endif

// CN4 开关输入（原理图网络名 PARK）：经 R25 上拉到 VDD33，并有 R15/C22 组成的 RC 滤波。
// 空闲时为高电平；开关闭合到地时变为低电平。
// 该连接器按 Config.h 里启用的项目，用作限位感应或停靠感应。
// [改动 2026-12-16 17:55] 原版 LIMIT_SENSE_PIN 指向 AUX7_PIN（23），现改为 IO4（PARK）；
// [改动 2026-12-16 17:54] 新增 PARK_SENSE_PIN=4，按用户要求与 LIMIT_SENSE_PIN 同时定义
#ifndef LIMIT_SENSE_PIN
  #define LIMIT_SENSE_PIN       4
#endif
#ifndef PARK_SENSE_PIN
  #define PARK_SENSE_PIN        4
#endif

// 状态指示灯 LED2 接在 IO13（网络 STA，经 R3 1k 到地），高电平点亮
// [改动 2026-12-16 17:55] 原版 STATUS_LED_PIN 为 12，现按原理图 STA 改为 IO13
#ifdef STATUS_LED_ON_STATE
  #undef STATUS_LED_ON_STATE
#endif
#define STATUS_LED_ON_STATE     HIGH
#ifndef STATUS_LED_PIN
  #define STATUS_LED_PIN        13               // 默认接 LED 阳极（+）
#endif
#ifdef MOUNT_LED_ON_STATE
  #undef MOUNT_LED_ON_STATE
#endif
#define MOUNT_LED_ON_STATE      HIGH
#define MOUNT_LED_PIN           STATUS_LED_PIN   // 默认接 LED 阳极（+）

// 驱动共享使能脚（接 U2/U4 的 ENN）在 IO21，经 R10 4.7k 上拉到 VDD33（低电平使能）
// [改动 2026-12-16 17:55] 原版 SHARED_ENABLE_PIN 为 5，现按原理图 EN_TMC2209 改为 IO21
#ifndef SHARED_ENABLE_PIN
  #define SHARED_ENABLE_PIN     21               // 提示各轴的使能脚是共用的
#endif

// 第 1 轴（赤经/方位）步进/方向驱动（U2）
#define AXIS1_ENABLE_PIN        SHARED           // 使能脚由共享脚控制
#define AXIS1_M0_PIN            OFF              // 硬件固定为 TMC UART 地址 0
#define AXIS1_M1_PIN            OFF              // 硬件固定为 TMC UART 地址 0
#define AXIS1_M2_PIN            OFF              // 未连接（地址脚已硬件固定）
#define AXIS1_M3_PIN            OFF              // UART 经 SERIAL_TMC 连接
// [改动 2026-12-16 17:55] 原版 STEP=18、DIR=0；现按原理图改为 STEP=33（RA_STEP）、DIR=25（RA_DIR）
#define AXIS1_STEP_PIN          33               // 网络 RA_STEP
#define AXIS1_DIR_PIN           25               // 网络 RA_DIR

// 第 2 轴（赤纬/高度）步进/方向驱动（U4）
#define AXIS2_ENABLE_PIN        SHARED
#define AXIS2_M0_PIN            OFF              // MS1/AD0 接 VDD33（地址 1）
#define AXIS2_M1_PIN            OFF              // MS2/AD1 接地（地址 1）
#define AXIS2_M2_PIN            OFF              // 未连接
#define AXIS2_M3_PIN            OFF              // UART 经 SERIAL_TMC 连接
// [改动 2026-12-16 17:55] 原版 STEP=27、DIR=26；现按原理图改为 STEP=26（DEC_STEP）、DIR=27（DEC_DIR）
#define AXIS2_STEP_PIN          26               // 网络 DEC_STEP
#define AXIS2_DIR_PIN           27               // 网络 DEC_DIR

// 旋转器（场旋转）步进驱动（本板未布置）
// [改动 2026-12-16 17:55] 原版 AXIS3 映射（ENABLE=SHARED、STEP=2、DIR=15）全部改为 OFF，本板未布置
#define AXIS3_ENABLE_PIN        OFF
#define AXIS3_M0_PIN            OFF
#define AXIS3_M1_PIN            OFF
#define AXIS3_M2_PIN            OFF
#define AXIS3_M3_PIN            OFF
#define AXIS3_STEP_PIN          OFF
#define AXIS3_DIR_PIN           OFF

// 调焦器 1 步进驱动（本板未布置）
// [改动 2026-12-16 17:55] 原版 AXIS4 映射（ENABLE=SHARED、STEP=19、DIR=15）全部改为 OFF，本板未布置
#define AXIS4_ENABLE_PIN        OFF
#define AXIS4_M0_PIN            OFF
#define AXIS4_M1_PIN            OFF
#define AXIS4_M2_PIN            OFF
#define AXIS4_M3_PIN            OFF
#define AXIS4_STEP_PIN          OFF
#define AXIS4_DIR_PIN           OFF

// 调焦器 2 步进驱动（本板未布置）
// [改动 2026-12-16 17:55] 原版 AXIS5 映射（ENABLE=SHARED、STEP=2、DIR=15）全部改为 OFF，本板未布置
#define AXIS5_ENABLE_PIN        OFF
#define AXIS5_M0_PIN            OFF
#define AXIS5_M1_PIN            OFF
#define AXIS5_M2_PIN            OFF
#define AXIS5_M3_PIN            OFF
#define AXIS5_STEP_PIN          OFF
#define AXIS5_DIR_PIN           OFF

// [改动 2026-12-16 17:55] 原版以下定义已删除，交由 Pins.defaults.h 默认设为 OFF（原理图无对应硬件）：
//   删除 SHARED_DIRECTION_PINS（本板 RA_DIR/DEC_DIR 独立为 IO25/IO27）
//   删除 AUX2~AUX8、ONE_WIRE_PIN、PEC_SENSE_PIN、STATUS_BUZZER_PIN、PPS_SENSE_PIN、
//        RETICLE_LED_PIN、AXIS1_SENSE_HOME_PIN、AXIS2_SENSE_HOME_PIN、AXIS2_ENCODER_B_PIN、
//        ST4_RA_W_PIN / ST4_DEC_S_PIN / ST4_DEC_N_PIN / ST4_RA_E_PIN

#else
#error "Wrong processor for this configuration!"

#endif
