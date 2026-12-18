# OnStepX V8.8 近期修改摘要

- 生成日期：2026-12-16
- 工程：`onstepx_maxesp4_v8.8`
- 留存板：`v8.8_2`
- 原始板：`v8.8_1`
- 当前桥接窗口：`d8e7a635-aad5-4e61-a760-0859f9dccec9`
- PCB UUID：`cce026d55b93b218`
- 原理图页 UUID：`72bf4037848db49a`

## 修改范围

所有近期修改均在复制板 `v8.8_2` 上完成，原始板 `v8.8_1` 作为对照保留。

### D6

- 器件：`SMBJ15A`
- 立创编号：`C357961`
- 封装：`SMB(DO-214AA)`，封装名 `SMB_L4.6-W3.6-LS5.3-RD`
- 作用：15 V 单向 TVS 保护
- PCB 位置：`(1378, -4705)`，底层，旋转 `0°`
- PCB 焊盘网络：
  - 焊盘 1：`EXT_12V`
  - 焊盘 2：`GND`
- 已添加过孔并完成重新铺铜
- 相关技术参数：`Vrwm=15 V`，钳位电压 `24.4 V`，峰值脉冲功率 `600 W`
- 数据手册：<https://item.szlcsc.com/datasheet/SMBJ15A/333045.html>

### D7

- 器件：`TPD2EUSB30DRTR`
- 立创编号：`C97502`
- 厂商：TI
- 封装：`SOT(9x3)`，封装名 `SOT-9X3-3_L1.0-W0.8-P0.35-LS1.0-BR`
- 作用：USB 2.0 双路 ESD 保护
- 按要求完成原理图符号的 1、2 脚对换处理，并复核 PCB 映射
- PCB 位置：`(130, -3865)`，底层，旋转 `270°`
- 当前 PCB 焊盘网络：
  - 焊盘 1：`USB_D-`
  - 焊盘 2：`USB_D+`
  - 焊盘 3：`GND`
- 原理图符号引脚名称按技术手册保持为：
  - Pin 1：`D+`
  - Pin 2：`D-`
  - Pin 3：`GND`
- 相关技术参数：`VRWM=5.5 V`，钳位电压 `8 V`，结电容约 `0.7 pF`
- 数据手册：<https://www.ti.com/cn/lit/ds/symlink/tpd2eusb30.pdf>
- 本地资料：`/private/tmp/onstepx-protect.xiZCKQ/ti-tpd2eusb30.pdf`

### R27、R28

两只电阻已在原理图和 PCB 中更换为 `0402` 封装，保留原 Unique ID、位号和网络关系。

| 位号 | 型号 | 立创编号 | 封装 | 阻值 | PCB 位置 | 层/旋转 | 焊盘网络 |
|---|---|---|---|---|---|---|---|
| R27 | `0402WGF0000TCE` | `C17168` | `R0402` | `0 Ω ±1%` | `(1075, -4705)` | 顶层 / `-135°` | 1=`RA_VREF`，2=`GND` |
| R28 | `0402WGF0000TCE` | `C17168` | `R0402` | `0 Ω ±1%` | `(1075, -5320)` | 顶层 / `-135°` | 1=`DEC_VREF`，2=`GND` |

- R27 Unique ID：`gge147`
- R28 Unique ID：`gge148`
- BOM 属性：`Add into BOM=no`，`Convert to PCB=yes`
- 额定功率：`62.5 mW`
- 数据手册：<https://item.szlcsc.com/datasheet/0402WGF0000TCE/17853.html>

## 复核结果

- 原理图页和 PCB 均可通过桥接 API 打开并处于就绪状态
- 原理图落盘状态：待写入文档为空，清单已排空
- PCB 当前飞线数量：`0`
- R27、R28 已保存并重新加载复核
- D6、D7 的 PCB 层、位置、封装和焊盘网络已复核
- 原理图 DRC 未发现 error 或 fatal error，当前为既有 warning 项

## 当前仍待处理的 DRC 项

PCB DRC 当前仍有 4 项，分组为 `Clearance Error (3)` 和 `Netlist Error (1)`：

1. D7 与 USB1 焊盘 `USB_D+` 的器件间距约 `0.254 mm`，规则要求 `≥0.3 mm`
2. D7 与 USB1 焊盘 `USB_D-` 的器件间距约 `0.256 mm`，规则要求 `≥0.3 mm`
3. 两个 GND 过孔重合，孔间距 `0 mm`，规则要求 `≥0.3 mm`
4. 原理图与 PCB 网表仍有 1 项差异

桥接生成的当前原理图制造网表中，D6 的 Pin 1 为 `EXT_12V`，Pin 2 尚未显示网络名。D7 的 Pin 1、Pin 2、Pin 3 也尚未显示网络名。PCB 侧焊盘网络已读到预期值，故本项保留为网表一致性问题，尚未标记为已解决。

## 相关记录

- 本摘要依据 2026-12-16 通过本地 EasyEDA 桥接 API 的复核结果生成
- 本次未通过窗口自动化操作 EasyEDA
- 本文件只记录近期修改和复核结果，不替代后续 DRC 修复记录

## 2026-12-17 原理图修改复核

昨晚修改后的当前状态已通过 EasyEDA 桥接 API 重新读取，目标仍为副本板 `v8.8_2`。

- 原理图页已就绪，落盘队列为空。
- D6 原理图位置由 `(300, 1020)` 改为 `(280, 1020)`，Pin 2 现在连接 `GND`，Pin 1 连接 `EXT_12V`。
- D7 当前网表连接为 Pin 1=`USB_D-`、Pin 2=`USB_D+`、Pin 3=`GND`。生成网表中 Pin 1、Pin 2 的引脚名称字段为空，但网络号已正确读取。
- R27、R28 已不再出现在当前原理图网表和 PCB 元件列表中，说明它们已从当前副本设计中移除。
- 因 R27、R28 移除，U2 Pin 17 `VREF` 和 U4 Pin 17 `VREF` 当前均变为未连接，原先分别为 `RA_VREF`、`DEC_VREF`。
- D6 当前 PCB 位置为 `(1180, -3955)`，顶层，旋转 `180°`。
- D7 当前 PCB 位置为 `(130, -3860)`，底层，旋转 `270°`。
- 当前 PCB DRC 返回空结果，飞线数量为 `0`。
- 当前原理图 DRC 仅有 warning，没有 error 或 fatal error。warning 统计为 `NETOBJECTONGRID=94`、`OBJECTOUTSIDESHEET=4`、`ATTRMATCHCODE=1`。

本节记录的是 2026-12-17 复核到的最新状态，前文保留 2026-12-16 修改时的历史位置和器件记录。
