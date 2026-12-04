# 二代心跳 RevA.1 接线

| 接口 | 规格 | 针序 |
| --- | --- | --- |
| J1 输入 | JST PA 2.0mm，5P 侧插锁扣，S05B-PASK-2 | 1 GND、2 BUS 5V、3 SDA、4 SCL、5 RESET_N |
| J2 独立电源 | JST PA 2.0mm，3P 侧插锁扣，S03B-PASK-2 | 1 GND、2 NC、3 EXT 5V |
| J3 马达 | JST PA 2.0mm，2P 侧插锁扣，S02B-PASK-2 | 1 OUT+、2 OUT−；两根马达线均不接地 |

针号按器件原厂图和 PCB 的 1 脚标记核对，不按线色或观察方向判断。数字电平为 3.3V，供电脚为 5V；独立电源须共地，断电插拔。

断电后只安装一只 2.54mm 短路帽：JP1 为 BUS，JP2 为 EXT。首次建议使用限流的外接 5V 电源测试。输入峰值暂按 100mA 预算，尚无执行器实测结果；接扩展板时还须计入上游共享 250mA 或 EXT 总负载预算。两路 SS14 用于阻断正电源反灌，板载 AP2112K 输出 3.3V。

J1 可直连二代核心，或接一扩八板的任意独立通道。I²C 默认 100kHz，地址 0x5A，首轮单段线束不超过 30cm。同地址模块使用不同扩展通道，每次只选通目标通道。TMUX154E 不占用 I²C 地址。自身 4.7kΩ 上拉经已上电的 TMUX154E 服务本段线缆；核心仅在控制器侧上拉，扩展板下游没有另加到扩展板电源的上拉。自制适配板须保持这一供电归属。

RESET_N 由本地 10kΩ 上拉到自身 3.3V，直连核心时拉低关闭 DRV2605L。扩展板下游第 5 脚为 NC，驱动通过 I²C 的待机与有限序列停止输出。

另备 VCLP1020B002L 马达 1 只、2.54mm 短路帽 1 只和对应 PA 5P／3P／2P 线束。这些外接件不计入板上 19 器件的 BOM。马达先固定到小片圆角硬塑料，再靠近胸前软表皮试装；驱动板独立固定，马达焊线留应力释放。

驱动设置从 3V ERM 开环、有限双拍序列开始，参考项目中的样件实验说明；本包未附已实机验证的固件。更换执行器后重新核对电压、电流、制动与供电预算。

依据：[DRV2605L](https://www.ti.com/lit/ds/symlink/drv2605l.pdf)、[TMUX154E](https://www.ti.com/lit/ds/symlink/tmux154e.pdf)、[VCLP1020B002L](https://www.vybronics.com/wp-content/uploads/datasheet-files/Vybronics-VCLP1020B002L-datasheet.pdf)。设计许可：[CERN-OHL-S-2.0](LICENSE-CERN-OHL-S-2.0.txt)。
