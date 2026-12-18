// [改动 2026-12-17 15:00] 插件开关守卫：包含 Plugins.config.h 以读取 PLUGIN1。
// 当 PLUGIN1 == OFF 时整个文件不参与编译，避免 Oled 及依赖库（如 U8g2）残留到固件；
// 注意不能用“注释掉 #define”的方式关闭，需保留 #define PLUGIN1 OFF（OFF = -1）。
#include "../Plugins.config.h"

#if defined(PLUGIN1) && (PLUGIN1 != OFF)

// I2C OLED 运行状态显示插件（U8g2，SSD1306 128x64）
// 创建日期：2026-12-17
// 硬件接线：OLED SDA -> I2C_SDA_PIN，SCL -> I2C_SCL_PIN，VCC -> VDD33，GND -> GND
//           本板 Pins.MaxESP4.h 中为 SDA=GPIO23、SCL=GPIO22，对应 CN6 pin4/pin3；
//           地址默认 0x3C。I2C 上拉由 OLED 模块自带（板上未设 R29/R30，[改动 2026-12-17 15:04]）。

#include "Oled.h"

#include "../../lib/tasks/OnTask.h"

#if defined(MOUNT_PRESENT)
  #include "../../telescope/mount/Mount.h"
#endif

#include <U8g2lib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// [改动 2026-12-17 13:39] 显示刷新周期（毫秒），可按需覆盖
#ifndef OLED_REFRESH_MS
  #define OLED_REFRESH_MS 500
#endif

#if !defined(I2C_SDA_PIN) || !defined(I2C_SCL_PIN)
  #error "Oled plugin requires I2C_SDA_PIN and I2C_SCL_PIN in the pinmap."
#endif

// 构造参数顺序：rotation, reset, clock(SCL), data(SDA)
// 显式传入引脚，避免 U8g2 内部 Wire.begin() 回落到 ESP32 默认的 GPIO21/22
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, I2C_SCL_PIN, I2C_SDA_PIN);

static void oledWrapper() {
  oled.loop();
}

// 将驱动状态压缩为短字符串：C=通信错误 T=过温 W=过温预警 S=短路 F=故障，正常为 OK
static void formatDriverFlags(const DriverStatus &s, char *out, size_t size) {
  size_t i = 0;
  if (s.communicationError) { if (i + 1 < size) out[i++] = 'C'; }
  if (s.overTemperature) { if (i + 1 < size) out[i++] = 'T'; }
  if (s.overTemperatureWarning) { if (i + 1 < size) out[i++] = 'W'; }
  if (s.outputA.shortToGround || s.outputB.shortToGround) { if (i + 1 < size) out[i++] = 'S'; }
  if (s.fault) { if (i + 1 < size) out[i++] = 'F'; }
  if (i == 0) {
    if (size > 2) { out[i++] = 'O'; out[i++] = 'K'; }
  }
  if (size > 0) out[i < size ? i : size - 1] = '\0';
}

void Oled::init() {
  VLF("MSG: Plugins, starting: oled");

  u8g2.begin();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.clearBuffer();
  u8g2.drawStr(16, 24, "OnStepX OLED");
  u8g2.drawStr(22, 42, "starting...");
  u8g2.sendBuffer();

  ready = true;
  tasks.add(OLED_REFRESH_MS, 0, true, 7, oledWrapper, "Oled");
}

void Oled::loop() {
  if (!ready) return;

  char line1[22];
  char line2[22];
  char line3[22];
  char line4[22];
  char line5[22];

  #if defined(MOUNT_PRESENT)
    Coordinate pos = mount.getPosition();
    double raRad = pos.r;
    if (raRad < 0.0) raRad += 2.0 * M_PI;
    double raHours = raRad * 12.0 / M_PI;
    int rh = (int)raHours;
    double raMin = (raHours - rh) * 60.0;
    int rm = (int)raMin;
    int rs = (int)((raMin - rm) * 60.0 + 0.5);
    if (rs >= 60) { rs -= 60; rm++; }
    if (rm >= 60) { rm -= 60; rh = (rh + 1) % 24; }
    rh %= 24;

    double decDeg = pos.d * 180.0 / M_PI;
    char decSign = decDeg < 0.0 ? '-' : '+';
    double decAbs = fabs(decDeg);
    int dd = (int)decAbs;
    int dm = (int)((decAbs - dd) * 60.0 + 0.5);
    if (dm >= 60) { dm -= 60; dd++; }

    snprintf(line1, sizeof(line1), "RA  %02d:%02d:%02d", rh, rm, rs);
    snprintf(line2, sizeof(line2), "DEC %c%02d:%02d", decSign, dd, dm);

    const char *trk = mount.isTracking() ? "ON" : "OFF";
    const char *slw = mount.isSlewing() ? "ON" : "OFF";
    snprintf(line3, sizeof(line3), "TRK:%s SLW:%s", trk, slw);

    char f1[8];
    char f2[8];
    DriverStatus s1 = axis1.getStatus();
    DriverStatus s2 = axis2.getStatus();
    formatDriverFlags(s1, f1, sizeof(f1));
    formatDriverFlags(s2, f2, sizeof(f2));
    snprintf(line4, sizeof(line4), "EN:%d/%d AX1:%s",
             axis1.isEnabled() ? 1 : 0, axis2.isEnabled() ? 1 : 0, f1);
    snprintf(line5, sizeof(line5), "AX2:%s", f2);
  #else
    strncpy(line1, "No mount", sizeof(line1));
    line1[sizeof(line1) - 1] = '\0';
    line2[0] = '\0';
    line3[0] = '\0';
    line4[0] = '\0';
    line5[0] = '\0';
  #endif

  u8g2.clearBuffer();
  u8g2.drawStr(0, 10, line1);
  u8g2.drawStr(0, 20, line2);
  u8g2.drawStr(0, 32, line3);
  u8g2.drawStr(0, 44, line4);
  u8g2.drawStr(0, 54, line5);
  u8g2.sendBuffer();
}

bool Oled::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  UNUSED(reply);
  UNUSED(command);
  UNUSED(parameter);
  UNUSED(suppressFrame);
  UNUSED(numericReply);
  UNUSED(commandError);
  return false;
}

Oled oled;

#endif // PLUGIN1 != OFF
