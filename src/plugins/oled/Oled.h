// I2C OLED 运行状态显示插件（U8g2，SSD1306 128x64）
// 创建日期：2026-12-17
#pragma once

#include "../../Common.h"
#include "../../lib/commands/CommandErrors.h"

class Oled {
  public:
    // 初始化方法名必须为 init()，由 OnStepX.ino 在启动阶段调用
    void init();

    // 可选命令处理入口，当前不处理任何命令
    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);

    // 周期刷新任务
    void loop();

  private:
    bool ready = false;
};

extern Oled oled;
