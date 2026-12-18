/* ---------------------------------------------------------------------------------------------------------------------------------
 * User plugins for OnStepX
 *
 * For each entery below one must specify the class instance name and #include the class header file.
 *
 * Each plugin should have a directory that contains all of its files, which gets dropped into to the /src/plugins directory.
 * The plugin main class instance name should match the directory name.
 * The plugin main class must have a "void init();" method for OnStepX to call when it starts up.
 * 
 * ---------------------------------------------------------------------------------------------------------------------------------
*/

// =================================================================================================================================

// *** Comment out PLUGIN1 above AND uncomment the following two lines to enable the sample plugin ***
//#define PLUGIN1                    sample //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "sample/Sample.h"                //         Specify the header file to include the class.

// #define PLUGIN1                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "website/Website.h"            //         Specify the header file to include the class.
#define PLUGIN1_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

// [改动 2026-12-17 13:39] 启用 I2C OLED 运行状态显示插件（U8g2 / SSD1306 128x64，目录 src/plugins/oled）
#define PLUGIN1                       oled //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
#include "oled/Oled.h"                     //         显示 RA/DEC、跟踪/回转/使能状态与两轴驱动故障标志

// [改动 2026-12-17 13:53] 启用上电接线自检插件（目录 src/plugins/wiring）：
// 每次上电在驱动/轴初始化之后执行一次，检查 TMC2209 UART 状态、ENN 电平、CN4 输入与 I2C 扫描，
// 结果从串口（SERIAL_DEBUG=Serial，9600）以 MSG: Wiring, ... 输出
#define PLUGIN2                       wiring //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
#include "wiring/Wiring.h"                  //         Specify the header file to include the class.
#define PLUGIN2_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN3                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin3/Name.h"               //         Specify the header file to include the class.
#define PLUGIN3_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN4                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin4/Name.h"               //         Specify the header file to include the class.
#define PLUGIN4_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN5                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin5/Name.h"               //         Specify the header file to include the class.
#define PLUGIN5_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN6                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin6/Name.h"               //         Specify the header file to include the class.
#define PLUGIN6_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN7                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin7/Name.h"               //         Specify the header file to include the class.
#define PLUGIN7_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing

#define PLUGIN8                       OFF //    OFF, Specify the class instance (same as plugin directory name) to enable.    Option
//#include "plugin8/Name.h"               //         Specify the header file to include the class.
#define PLUGIN8_COMMAND_PROCESSING    OFF //    OFF, Set to ON for plugins that allow command processing
