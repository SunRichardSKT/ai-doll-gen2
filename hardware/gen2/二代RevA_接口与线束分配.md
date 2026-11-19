# 二代 RevA 接口与线束分配

核心与模块之间沿用 [接口 v1](core-reva/INTERFACES_V1.md)，用 PA 的针数区分电源、低速、UART、摄像头和音频。模块到内部器件优先复用 **PA 2.0 mm 和 XH 2.5 mm**，用板上丝印标出功能、通道和极性。12V 电源继续用现版 VH 2P，与 5V 和信号线在机械上区分。

[RevB 九板模块工程](modules/二代模块工程_RevB_九板_统一接口.epro2)已采用下表的 PA 2P 马达口和 PA 3P 舵机电源口。较早九板工程使用 PA 4P 马达座及舵机电源螺钉端子。

## 核心与模块之间

| 系列与针数 | 用途 | 按 1 脚起的针序 | 板端、线端参考 |
| --- | --- | --- | --- |
| PA 3P | 稳压 5V 输入 | GND、空、5V | S03B-PASK-2、PAP-03V-S |
| PA 5P | I²C 低速模块 | GND、5V、SDA、SCL、RESET_N 或空 | S05B-PASK-2、PAP-05V-S |
| PA 6P | UART 智能模块 | GND、5V、主机 TX、主机 RX、EN、FAULT_N | S06B-PASK-2、PAP-06V-S |
| PA 7P | SPI 摄像头 | GND、限流 5V、SCK、MOSI、MISO、CS_N、CAM_EN | S07B-PASK-2、PAP-07V-S |
| PA 8P | I²S 音频 | GND、5V、MCLK、BCLK、WS、主机 DOUT、主机 DIN、EN | S08B-PASK-2、PAP-08V-S |

核心 J1 接稳压 5V，J2／J3 接低速模块，J4 接音频，J5 接智能模块。核心 RevB 已布线 J8 摄像头口。 [核心工程](core-reva/direct-solder/二代核心_RevB_含摄像头_原生工程.epro2)PA 5P、6P、7P、8P 板间线按针号直连，通信口标注 `HOST` 或 `MODULE`。一扩八下游 PA 5P 第 5 脚为空，TP12 保留为故障探测焊盘。双 UART 的两路下游 PA 6P 沿用核心 UART 针序。音频板 MCLK 留空。

## 模块到内部器件

| 接口 | 使用位置 | 针序 | 板上标注 |
| --- | --- | --- | --- |
| XH 2P | 体感 J2～J5，加温 J3／J4，均为现版 | 采样、GND | `FSR0`～`FSR3`，`TEMP`／`LIMIT` |
| PA 2P | 音频 J2 扬声器，心跳 J3 马达 | OUT+、OUT−，浮地输出 | `SPK +−`、`MOTOR +−` |
| XH 3P | 舵机 J4～J7 | GND、舵机 5V、PWM | `SERVO0`～`SERVO3` |
| XH 6P | 摄像头适配板 J2 至镜头 | GND、3.3V、SCK、MOSI、MISO、CS_N | `CAM` |
| XH 8P | 动画眼睛 J3、J4 至左右屏，两口同针序 | GND、3.3V、SCK、DIN、CS、DC、RST、BL | `LCD_L`、`LCD_R` |
| PA 3P | 一扩八、心跳和眼睛的独立 5V 入口，舵机 J3 独立 5V 动力 | GND、空、稳压 5V | `5V IN` 或 `5V SERVO` |
| VH 2P | 加温 J5 的 12V 专用入口，沿用现版 | 12V、GND | `12V IN`、`+`、`−` |
| 2P 螺钉端子 | 加温 J6、J7 | 按加温原理图串接机械过温断开器和加热片 | `THERM CUT`、`HEATER` |

体感和加温探头共用 XH 2P 插座和端子。加温板的两只 10kΩ B3950 NTC 仍按各自位置安装，板端和线端对应标 `TEMP`、`LIMIT`。首件分别验证软件测温和硬件关断。原先拟议的 XH 4P、XH 5P 和 PA 9P 从线束分配中移除。 [加温板接线](modules/heater-reva/README.md)

扬声器与马达各用与器件匹配的固定线束，板端及线端分别标注 `SPK` 和 `MOTOR`。两者共用 PA 2P 胶壳意味着物理上可以互插，装配时按标签接回对应模块。RevB 心跳 J3 的 1 脚为马达正，2 脚为马达负。 [现版心跳接线](modules/装配与演示.html#heartbeat)

四路舵机共用 XH 3P 输出。舵机 J3 用 PA 3P 接独立动力支路。按实购舵机同时启动和堵转电流复核端子及线束。左右眼的板端线束可用同一针序，屏端按屏幕丝印接线。 [供电与支路预算](二代RevA_打样修改与供电方案.md) · [动画眼睛接线](modules/eyes-reva/README.md)

## 备料和装配

- PA 对应 PAP 胶壳，XH 对应 XHP 胶壳，VH 对应 VHR 胶壳。订国产替代时按板座、胶壳和端子成套核对。PA 的 SPHD-001T-P0.5 与 SPHD-002T-P0.5 分别适用 22～26 AWG 和 24～28 AWG。XH 的 SXH-001T-P0.6 适用 22～28 AWG。线束载流能力按选用的线径和端子核对。 [JST PA](https://www.jst.com/wp-content/uploads/2021/03/ePA-F.pdf) · [JST XH](https://www.jst.com/wp-content/uploads/2021/01/eXH-new.pdf) · [JST VH](https://www.jst.com/wp-content/uploads/2021/08/eVH.pdf)
- 装配时核对连接器旁的功能、通道及 1 脚丝印。量测 5V 和 12V 支路的针序、极性和电压后再接板。I²C 按原型约定验证单段不超过 30 cm 的线束，SPI 摄像头从短线开始验证。
