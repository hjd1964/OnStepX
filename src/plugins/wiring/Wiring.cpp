// [改动 2026-12-17 15:00] 插件开关守卫：包含 Plugins.config.h 以读取 PLUGIN2。
// 当 PLUGIN2 == OFF 时整个文件不参与编译，避免 Wiring 自检代码残留到固件；
// 注意不能用“注释掉 #define”的方式关闭，需保留 #define PLUGIN2 OFF（OFF = -1）。
#include "../Plugins.config.h"

#if defined(PLUGIN2) && (PLUGIN2 != OFF)

// 上电接线自检插件（TMC2209 UART/状态、共享使能脚、STEP/DIR 通断、CN4 输入、I2C 扫描）
// [新增 2026-12-17 13:53]
// 说明：
//   - init() 在 telescope.init()（轴/驱动已完成初始化）之后调用，只执行一次，不占用周期任务。
//   - STEP/DIR 自检会短时翻转引脚并临时关闭共享使能，测试结束恢复原电平，不会让电机走步。
//     [改动 2026-12-17 14:05] 新增 STEP/DIR 通断自检。
//   - 串口输出走 SERIAL_DEBUG（Extended.config.h 默认 Serial，命令通道 SERIAL_A 同为该口 9600）。

#include "Wiring.h"

#include "../../Common.h"
#include "../../telescope/Telescope.h"

#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>

#if defined(MOUNT_PRESENT)
  #include "../../telescope/mount/Mount.h"
#endif

#if defined(STEP_DIR_MOTOR_PRESENT)
  #include "../../lib/axis/motor/stepDir/StepDir.h"
#endif

#ifndef SERIAL_DEBUG
  #define SERIAL_DEBUG Serial
#endif

// [新增 2026-12-17 13:53] I2C 扫描单次传输超时（毫秒）。
// 总线未接上拉或短路时，默认 50ms 超时会让 112 个地址扫描卡住数秒；
// 扫描结束后恢复默认 50ms，避免影响 OLED 插件后续刷新。
#ifndef WIRING_I2C_TIMEOUT_MS
  #define WIRING_I2C_TIMEOUT_MS 10
#endif

// [新增 2026-12-17 13:53] 自检计数：PASS 为关键项通过，FAIL 为关键项失败，WARN 为可选外设提示
static uint8_t wiringPass = 0;
static uint8_t wiringFail = 0;
static uint8_t wiringWarn = 0;

static void wiringResult(bool ok, const char *item, const char *detail) {
  if (ok) wiringPass++; else wiringFail++;
  SERIAL_DEBUG.print("MSG: Wiring, ");
  SERIAL_DEBUG.print(item);
  SERIAL_DEBUG.print(": ");
  SERIAL_DEBUG.print(ok ? "PASS" : "FAIL");
  if (detail && detail[0]) {
    SERIAL_DEBUG.print(" (");
    SERIAL_DEBUG.print(detail);
    SERIAL_DEBUG.print(")");
  }
  SERIAL_DEBUG.println();
}

static void wiringWarnItem(const char *item, const char *detail) {
  wiringWarn++;
  SERIAL_DEBUG.print("MSG: Wiring, ");
  SERIAL_DEBUG.print(item);
  SERIAL_DEBUG.print(": WARN");
  if (detail && detail[0]) {
    SERIAL_DEBUG.print(" (");
    SERIAL_DEBUG.print(detail);
    SERIAL_DEBUG.print(")");
  }
  SERIAL_DEBUG.println();
}

#if defined(MOUNT_PRESENT)
// [新增 2026-12-17 13:53] 检查单轴 TMC2209：
//   ready=0 表示轴/驱动初始化失败（MOTOR_DRIVER_DETECT 回读未通过等）；
//   comm 为 UART 回读失败；shortA/B 为相线对地短路；otw/ot 为过温预警/关断。
//   openA/B 仅作参考输出：源码注释明确“standstill 下 open load 指示不可靠”，不计入 FAIL。
static void wiringCheckTmc2209(const char *name, Axis &axis) {
  const bool ready = (axis.motor != nullptr && axis.motor->ready);
  DriverStatus s = axis.getStatus();
  const bool ok = ready && !s.communicationError && !s.fault &&
                  !s.overTemperature && !s.overTemperatureWarning &&
                  !s.outputA.shortToGround && !s.outputB.shortToGround;
  char detail[160];
  snprintf(detail, sizeof(detail),
           "ready=%d comm=%d fault=%d otw=%d ot=%d shortA=%d shortB=%d openA=%d openB=%d",
           ready ? 1 : 0, s.communicationError ? 1 : 0, s.fault ? 1 : 0,
           s.overTemperatureWarning ? 1 : 0, s.overTemperature ? 1 : 0,
           s.outputA.shortToGround ? 1 : 0, s.outputB.shortToGround ? 1 : 0,
           s.outputA.openLoad ? 1 : 0, s.outputB.openLoad ? 1 : 0);
  char item[32];
  snprintf(item, sizeof(item), "%s TMC2209 UART", name);
  wiringResult(ok, item, detail);
}
#endif

// [新增 2026-12-17 13:53] 扫描 I2C 总线（引脚取 pinmap 的 I2C_SDA_PIN/I2C_SCL_PIN），
// 列出 0x08~0x77 应答地址，并按 OLED 常见地址 0x3C/0x3D 给出 PASS/WARN。
static void wiringCheckI2C() {
#if defined(I2C_SDA_PIN) && defined(I2C_SCL_PIN)
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setTimeOut(WIRING_I2C_TIMEOUT_MS);

  uint8_t found[8];
  uint8_t foundCount = 0;
  bool oledFound = false;
  for (uint8_t address = 0x08; address <= 0x77; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      if (foundCount < sizeof(found)) found[foundCount++] = address;
      if (address == 0x3C || address == 0x3D) oledFound = true;
    }
  }
  Wire.setTimeOut(50);

  char list[64];
  list[0] = '\0';
  size_t pos = 0;
  if (foundCount == 0) {
    snprintf(list, sizeof(list), "none");
  } else {
    for (uint8_t i = 0; i < foundCount && pos + 6 < sizeof(list); i++) {
      int n = snprintf(list + pos, sizeof(list) - pos, "%s0x%02X", i ? "," : "", found[i]);
      if (n > 0) pos += (size_t)n;
    }
  }

  SERIAL_DEBUG.print("MSG: Wiring, I2C scan SDA=IO");
  SERIAL_DEBUG.print((int)I2C_SDA_PIN);
  SERIAL_DEBUG.print(" SCL=IO");
  SERIAL_DEBUG.print((int)I2C_SCL_PIN);
  SERIAL_DEBUG.print(" found: ");
  SERIAL_DEBUG.println(list);

  char detail[96];
  snprintf(detail, sizeof(detail), "addresses=%s", list);
  if (oledFound) {
    wiringResult(true, "OLED (0x3C/0x3D)", detail);
  } else {
    wiringWarnItem("OLED (0x3C/0x3D)", detail);
  }
#else
  SERIAL_DEBUG.println("MSG: Wiring, I2C pins not defined: SKIP");
#endif
}


// [改动 2026-12-17 14:05] STEP/DIR 通断自检：
//   逐脚输出 HIGH/LOW 各保持约 1ms，同时做两路回读：
//   1) ESP32 自身 digitalReadEx 回读（验证引脚能正常驱动、未被对地/对电源短路）；
//   2) 经 TMC2209 UART 读取 IOIN 对应位（数据手册 Rev1.08：bit7=STEP、bit9=DIR），
//      验证信号确实到达驱动芯片输入（开路时芯片读回不随 MCU 电平翻转）。
//   注意：STEP 的上升沿可能让驱动器走一步，因此测试前临时把共享使能脚置为非使能电平，
//   测试结束先恢复 STEP/DIR 原电平，再恢复共享使能脚，避免电机产生位移。
#if defined(MOUNT_PRESENT) && defined(STEP_DIR_MOTOR_PRESENT)
static bool wiringReadTmcInputs(Axis &axis, uint32_t &ioin) {
  if (!axis.motor || axis.motor->driverType != STEP_DIR) return false;
  StepDirMotor *motor = static_cast<StepDirMotor*>(axis.motor);
  if (!motor->driver) return false;
  return motor->driver->readInputs(ioin);
}

static void wiringCheckStepDirPin(const char *axisName, const char *signal, int pin,
                                  uint8_t ioinBit, Axis &axis) {
  char item[40];
  snprintf(item, sizeof(item), "%s %s IO%d", axisName, signal, pin);
  if (pin == OFF || pin < 0) {
    wiringWarnItem(item, "pin not configured");
    return;
  }

  pinModeEx(pin, OUTPUT);
  const int original = digitalReadEx(pin) ? HIGH : LOW;
  const uint8_t targets[2] = {HIGH, LOW};
  int mcuLevel[2] = {0, 0};
  int tmcLevel[2] = {0, 0};
  bool mcuOk = true;
  bool tmcReadOk = true;

  for (uint8_t i = 0; i < 2; i++) {
    digitalWriteEx(pin, targets[i]);
    delay(1);
    mcuLevel[i] = digitalReadEx(pin) ? 1 : 0;
    if (mcuLevel[i] != (int)targets[i]) mcuOk = false;

    uint32_t ioin = 0;
    if (!wiringReadTmcInputs(axis, ioin)) {
      tmcReadOk = false;
    } else {
      tmcLevel[i] = (int)((ioin >> ioinBit) & 1UL);
    }
  }
  digitalWriteEx(pin, original);

  const bool tmcOk = tmcReadOk && tmcLevel[0] == (int)targets[0] && tmcLevel[1] == (int)targets[1];
  char detail[128];
  if (tmcReadOk) {
    snprintf(detail, sizeof(detail), "MCU H/L=%d/%d TMC IOIN H/L=%d/%d",
             mcuLevel[0], mcuLevel[1], tmcLevel[0], tmcLevel[1]);
  } else {
    snprintf(detail, sizeof(detail), "MCU H/L=%d/%d TMC IOIN read failed",
             mcuLevel[0], mcuLevel[1]);
  }
  wiringResult(mcuOk && tmcOk, item, detail);
}

static void wiringCheckStepDir() {
  int enableSaved = LOW;
  #if defined(SHARED_ENABLE_PIN) && SHARED_ENABLE_PIN != OFF
    // 临时关闭共享使能（非有效电平），防止 STEP 翻转驱动电机
    enableSaved = digitalReadEx(SHARED_ENABLE_PIN) ? HIGH : LOW;
    digitalWriteEx(SHARED_ENABLE_PIN, !SHARED_ENABLE_STATE);
    delay(2);
  #endif

  #if defined(AXIS1_STEP_PIN) && defined(AXIS1_DIR_PIN)
    wiringCheckStepDirPin("Axis1", "STEP", AXIS1_STEP_PIN, 7, axis1);
    wiringCheckStepDirPin("Axis1", "DIR",  AXIS1_DIR_PIN,  9, axis1);
  #endif
  #if defined(AXIS2_STEP_PIN) && defined(AXIS2_DIR_PIN)
    wiringCheckStepDirPin("Axis2", "STEP", AXIS2_STEP_PIN, 7, axis2);
    wiringCheckStepDirPin("Axis2", "DIR",  AXIS2_DIR_PIN,  9, axis2);
  #endif

  #if defined(SHARED_ENABLE_PIN) && SHARED_ENABLE_PIN != OFF
    digitalWriteEx(SHARED_ENABLE_PIN, enableSaved ? HIGH : LOW);
    delay(2);
  #endif
}
#endif

void Wiring::init() {
  wiringPass = 0;
  wiringFail = 0;
  wiringWarn = 0;

  SERIAL_DEBUG.println();
  SERIAL_DEBUG.println("MSG: Wiring, power-on wiring self-test start");

  // 1) TMC2209 UART 通信与驱动状态（Axis1 地址 0、Axis2 地址 1）
  #if defined(MOUNT_PRESENT)
    wiringCheckTmc2209("Axis1", axis1);
    wiringCheckTmc2209("Axis2", axis2);
  #else
    SERIAL_DEBUG.println("MSG: Wiring, mount/axes not present: TMC check SKIP");
  #endif

  // 2) 共享使能脚 ENN（IO21）：驱动初始化成功时应为有效电平 SHARED_ENABLE_STATE（低），
  //    初始化失败时按 Telescope.cpp 的门控逻辑应保持非有效电平（高）。
  //    digitalReadEx 读回的是引脚实际电平，可反映被外部短接/拉偏的情况。
  #if defined(SHARED_ENABLE_PIN) && SHARED_ENABLE_PIN != OFF
    const int enableLevel = digitalReadEx(SHARED_ENABLE_PIN);
    const bool driversOk = !initError.driver;
    const int expected = driversOk ? SHARED_ENABLE_STATE : !SHARED_ENABLE_STATE;
    char detail[128];
    snprintf(detail, sizeof(detail), "IO%d=%s expected=%s initError.driver=%d",
             (int)SHARED_ENABLE_PIN, enableLevel ? "HIGH" : "LOW",
             expected ? "HIGH" : "LOW", initError.driver ? 1 : 0);
    wiringResult(enableLevel == expected, "ENN shared enable pin", detail);
  #else
    SERIAL_DEBUG.println("MSG: Wiring, SHARED_ENABLE_PIN not defined: SKIP");
  #endif

  // 3) STEP/DIR 通断（Axis1/Axis2）：MCU 回读 + TMC2209 IOIN 回读
  //    [改动 2026-12-17 14:05] 新增，测试期间临时关闭共享使能
  #if defined(MOUNT_PRESENT) && defined(STEP_DIR_MOTOR_PRESENT)
    wiringCheckStepDir();
  #else
    SERIAL_DEBUG.println("MSG: Wiring, mount/axes not present: STEP/DIR check SKIP");
  #endif

  // 4) CN4 输入（PARK/LIMIT，IO4）：外部 R25 10k 上拉到 VDD33，开关闭合到地时为低。
  //    该项只报告当前电平，不判断 PASS/FAIL（取决于开关实际状态）。
  #if defined(PARK_SENSE_PIN) && PARK_SENSE_PIN != OFF
    pinModeEx(PARK_SENSE_PIN, INPUT_PULLUP);
    delay(2);
    const int parkLevel = digitalReadEx(PARK_SENSE_PIN);
    SERIAL_DEBUG.print("MSG: Wiring, CN4 PARK/LIMIT IO");
    SERIAL_DEBUG.print((int)PARK_SENSE_PIN);
    SERIAL_DEBUG.print(": ");
    SERIAL_DEBUG.println(parkLevel ? "HIGH (switch open / inactive)" : "LOW (switch closed / active)");
  #else
    SERIAL_DEBUG.println("MSG: Wiring, PARK_SENSE_PIN not defined: SKIP");
  #endif

  // 5) I2C 扫描（OLED 等）
  wiringCheckI2C();

  // 汇总输出
  SERIAL_DEBUG.print("MSG: Wiring, self-test summary: pass=");
  SERIAL_DEBUG.print((int)wiringPass);
  SERIAL_DEBUG.print(" fail=");
  SERIAL_DEBUG.print((int)wiringFail);
  SERIAL_DEBUG.print(" warn=");
  SERIAL_DEBUG.println((int)wiringWarn);
}

bool Wiring::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  UNUSED(reply);
  UNUSED(command);
  UNUSED(parameter);
  UNUSED(suppressFrame);
  UNUSED(numericReply);
  UNUSED(commandError);
  return false;
}

Wiring wiring;

#endif // PLUGIN2 != OFF
