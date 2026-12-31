# 二代心跳模块 RevB

现版 J3 为 PA 2P 侧插座 S02B-PASK-2(LF)(SN)，线端 PAP-02V-S。1 脚 OUT+，2 脚 OUT−，板端与线端标 `MOTOR`。使用 DRV2605LDGSR 和 3 V 两线 ERM 纽扣马达，首轮样件为 VCLP1020B002L。嘉立创原理图和 PCB 已保存重开复核。[RevB 九板工程](../二代模块工程_RevB_九板_统一接口.epro2) · [BOM](BOM.csv) · [电路定义](circuit.json) · [外壳](../enclosures/外壳预览.html#heartbeat)

现版选九板工程 PCB2，接 RevE 核心 J3。同步使用八路压力时，两块压力板经一扩八接核心 J2。**v0.7.0 标准包禁止驱动马达。** 独立关断和供电验收通过后再按 [马达安装与双拍](ERM_PROTOTYPE.md) 和 [Thymos OS 操作说明](https://github.com/SunRichardSKT/ThymosOS/blob/main/ThymosOS.md) 验证互动和持续模式。振感、温升和误触待实测。

## RevA.1 归档

采用 DRV2605LDGSR 与 TMUX154EDGSR，首轮试装选用 3V 有刷纽扣马达 VCLP1020B002L。当前有 19 个器件、两页原理图，61 个引脚已逐脚核对网络与 NC；两页保存重开后的原生 DRC、逐项检查均通过。整机安装、手感和供电待实测，目前没有可烧录的二代心跳固件。[样件接线与双拍设置](ERM_PROTOTYPE.md)

**当前文件已按用途改为中文名称，统一放在[二代心跳_RevA1_已布线](二代心跳_RevA1_已布线/README.md)。** EDA 板组名为“二代_心跳模块_RevA_3V马达”，原理图名为“心跳模块_RevA_3V纽扣马达”，两页分别为“01_BUS_EXT供电”“02_心跳驱动与断电隔离”，对应 PCB2。

[供电原理图](二代心跳_RevA1_已布线/二代心跳_01_供电原理图_RevA1.png) · [驱动原理图](二代心跳_RevA1_已布线/二代心跳_02_驱动与隔离_RevA1.png) · [BOM](二代心跳_RevA1_已布线/二代心跳_BOM_RevA1.csv) · [电路定义](二代心跳_RevA1_已布线/二代心跳_电路定义_RevA1.json) · [原理图核对](SCHEMATIC_CHECKS.json)

PCB 已完成 **40×35mm、双层、四个标称 Ø3.2mm M3 铣孔**的布局布线。19 个器件、61 个焊盘与原理图逐项匹配，共 147 段走线、11 个过孔和双面 GND 铺铜；安装孔周围设双面禁布区。J1 从左侧插拔，J2／J3 从右侧插拔；JP1／JP2 从顶面换短路帽。[顶层走线视图](二代心跳_RevA1_已布线/二代心跳_PCB顶层视图_RevA1.png) · [底层走线视图](二代心跳_RevA1_已布线/二代心跳_PCB底层视图_RevA1.png) · [PCB 检查](PCB_ROUTING_CHECKS.json)

PCB 连续两轮保存、关闭重开和新回读的器件、铜线、过孔、铺铜边界及禁布区一致，原生 PCB DRC 均为 **0 错误**。六组关键电容至指定芯片引脚的连接，由实际铜路径核对为顶层直连、零过孔。

官方 Gerber 钻孔数据与新回读交叉核对：11 个过孔的钻孔不穿入 47 个 SMT 焊盘，最小孔缘至 SMT 铜边约 0.171mm；走线不穿过 6 个连接器固定孔。可见顶层文字包围框无重叠，自动检查无丝印压焊盘、越界、重复线段或过孔压焊盘提示。

DFM 自动检查仍有 **7 条建议**：6 条电源线与 SCL 的短距离平行提示、1 条细地线提示；另有 8 条 INFO。工具对 9 个圆焊盘的精确间距检查未完整覆盖，报告保留该限制。当前为已布线原型，制造复核和实物验收尚未完成。

| 接口 | 板端 | 针序与用途 |
| --- | --- | --- |
| J1 | JST S05B-PASK-2，PA 2.0mm 锁扣 | 1 GND、2 BUS 5V、3 SDA、4 SCL、5 RESET_N |
| J2 | JST S03B-PASK-2，PA 2.0mm 锁扣 | 1 GND、2 NC、3 EXT 5V |
| J3 | JST S02B-PASK-2，PA 2.0mm 锁扣 | 1 OUT+、2 OUT−，驱动器的差分执行器输出 |

J1 与[低速接口 v1](../../core-reva/INTERFACES_V1.md)兼容，7 位 I²C 地址固定为 **0x5A**。多块心跳模块通过扩展器的不同通道接入；同一通道内不并联同地址驱动。扩展器下游第 5 脚为 NC，心跳模块靠自身上拉释放 EN，通过 I²C 软件待机控制；直连核心时 RESET_N 拉低会关闭驱动。

断电选择供电：JP1 装短路帽为 BUS，JP2 装短路帽为 EXT，仅装其中一个。两条输入各有 SS14 阻断正电源反灌，公共地保持连接。BUS 模式原型输入峰值按 **100mA 的选型预算**分配，该数值尚未经电机实测，也不是板上独立限流阈值。超过预算的执行器须改用符合自身额定值的独立功率方案。

AP2112K 将所选 5V 转为 3.3V。本轮将 U3 从 TCA4307 换为 **TMUX154EDGSR（C2870320）无缓冲双向开关**，消除经一扩八接入时的第三级缓冲，保留断电 I/O 高阻。SEL、EN# 接地，未用的 A1、B1 明确 NC。取消原 R1、R2 线缆侧 10kΩ 上拉；本地 R3、R4 的 4.7kΩ 上拉保留，模块上电后经开关为本段线缆提供上拉。核心仅在控制器侧上拉，扩展板下游也由各模块提供上拉，与既有接口约定一致。不同电源时序仍须联机验证。REG 脚接 1µF，未使用的 IN/TRIG 接地，电机两端均不接地。

后续驱动提供节奏、双脉冲间隔和振幅调节。首次按所选 VCLP1020B002L 的 3V ERM 参数设置，从有限波形序列验证双拍手感和停止行为。板载 3.3V 供电限制了可选执行器范围，更换执行器后须重新设置额定电压、钳位与制动参数。

原理图依据 [TI DRV2605L](https://www.ti.com/lit/ds/symlink/drv2605l.pdf)、[TI TMUX154E](https://www.ti.com/lit/ds/symlink/tmux154e.pdf)、[TCA4307 串联建议](https://www.ti.com/lit/ds/symlink/tca4307.pdf#page=13)与[执行器数据手册](https://www.vybronics.com/wp-content/uploads/datasheet-files/Vybronics-VCLP1020B002L-datasheet.pdf)。供电压降、驱动峰值、温升、震感和掉电反灌须进一步验证。

此前 `PCB_LAYOUT_*`、`PCB_GEOMETRY_REVIEW.json` 与旧编号图纸保留为未布线阶段记录，当前版本以本页和中文交付目录为准。

硬件设计许可：[CERN-OHL-S-2.0](../../../LICENSE)。
