// 上电接线自检插件（TMC2209 UART/状态、共享使能脚、STEP/DIR 通断、CN4 输入、I2C 扫描）
// [新增 2026-12-17 13:53] 上电后由 OnStepX 在初始化阶段调用 init() 自动执行一次，
// 结果通过 SERIAL_DEBUG（默认 Serial，9600）逐项输出 PASS/FAIL/WARN。
// [改动 2026-12-17 14:05] 新增 STEP/DIR 通断自检（MCU 回读 + TMC2209 IOIN 回读）。
#pragma once

#include "../../lib/commands/CommandErrors.h"

class Wiring {
  public:
    // 初始化方法名必须为 init()，由 OnStepX.ino 在启动阶段调用
    void init();

    // 本插件不处理命令，保留空实现
    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);
};

extern Wiring wiring;
