# 二代动画眼睛模块 RevA

[动画眼睛成品选型](../装配与演示.html#buy) · [眨眼、视线和睡眠演示](../装配与演示.html#eyes)

用一块 **Raspberry Pi Pico（RP2040）** 驱动两只 **Waveshare 1.28 英寸圆屏（SKU 19192，GC9A01）**。核心经 UART 发出表情、视线位置或亮度指令。眨眼、看向一侧、睡眠和唤醒等动画由模块本地绘制。单眼画面为 240 × 240 RGB565，两只眼独立片选，共用 SPI 时钟和数据线。[Waveshare 屏幕规格](https://www.waveshare.com/1.28inch-LCD-Module.htm) · [Raspberry Pi Pico 数据手册](https://datasheets.raspberrypi.com/pico/pico-datasheet.pdf)

板组 `二代_动画眼睛_RevA` 已并入二代模块工程。PCB 为 68 × 62 mm 双层板，251 段走线、17 个过孔，双面 GND 铺铜。保存重开后，原生 PCB DRC 为 0 项。原理图无错误，两只同型号 Pico 排母有一项属性匹配提示。辅助制造检查仍有 22 项警告，主要为平行线间距、局部地线宽度和连接器装配估算。[RevB 九板工程](../二代模块工程_RevB_九板_统一接口.epro2) · [原理图](二代_动画眼睛_原理图.png) · [顶层](二代_动画眼睛_RevA_已布线_顶层.png) · [底层](二代_动画眼睛_RevA_已布线_底层.png) · [检查记录](PCB_ROUTING_CHECKS.json)

## 接口和电源

| 位号 | 连接器 | 1 脚起的针序 |
| --- | --- | --- |
| J1 | PA 6P 智能模块口 | GND、HOST_5V、主机发送、主机接收、EN、FAULT_N |
| J2 | PA 3P 独立电源 | GND、空、稳压 5V |
| J3 | XH 8P 左屏 | GND、3.3V、SCK、DIN、CS_L、DC、RST、BL |
| J4 | XH 8P 右屏 | GND、3.3V、SCK、DIN、CS_R、DC、RST、BL |
| J5／J6 | 两条 2.54 mm 20P 排母 | J5.1～20 接 Pico 1～20，J6.1～20 接 Pico 40～21 |

双屏线束用同一针序，屏端按 Waveshare 标注的信号逐一配线。屏本体带 PH 8P，使用随机线转接到板侧 XH 8P。XH 8P 与核心音频的 PA 8P 不同，板侧继续使用 PA、XH 两个系列。J2 的稳压 5V 与其他 PA 3P 入口针序相同。[核心接口规范](../../core-reva/INTERFACES_V1.md) · [整机接口与线束表](../../二代RevA_接口与线束分配.md)

J1 上的 5V 只给 UART 接口侧供电。双屏和 Pico 从 J2 的独立 5V 支路取电，原型电源分配 **5V／0.5A**。D1 串在外部 5V 和 Pico VSYS 之间，Pico 内置 USB 到 VSYS 的二极管。Pico 的 3.3V 输出供两只屏和本地逻辑。Waveshare 资料给出单屏 3.3V 下最大约 31.2 mA，首件同时开双屏实测启动峰值。所有数字信号为 3.3V。[Pico 双电源接法](https://datasheets.raspberrypi.com/pico/pico-datasheet.pdf) · [屏幕电流和针脚](https://www.waveshare.com/wiki/1.28inch_LCD_Module)

TXU0304 将核心侧与 Pico 侧分开供电，任一侧掉电时接口转高阻。FAULT_N 由 2N7002 开漏拉低，模块侧上拉到主机派生的 3.3V。硬件背光使能为 `HOST_EN 经隔离后的电平 AND Pico 背光 PWM`，核心撤销 EN 或掉电时背光关。CS_L、CS_R 各自上拉，避免 Pico 启动时误选屏。上电先初始化屏幕再亮背光。[TI TXU0304](https://www.ti.com/lit/ds/symlink/txu0304.pdf)

## Pico 引脚

| 功能 | GPIO |
| --- | --- |
| UART0 TX、RX | GP0、GP1 |
| 主机 EN、故障开漏驱动 | GP9、GP10 |
| 共享背光 PWM、左屏片选 | GP16、GP17 |
| SPI0 SCK、MOSI | GP18、GP19 |
| 右屏片选、DC、RST | GP20、GP21、GP22 |

## 装配和联调

- 控制板有四个 Ø2.2 mm 安装孔。Pico USB 朝板上边，两排针中心距 17.78 mm。J1、J2 从板左边进线，屏幕插头从顶部插拔。两只圆屏单独装到脸部，单个屏板约 40.4 × 37.5 mm，外壳按实际头部间距开窗。装壳前用 Pico 和实购胶壳复核插拔位置。[屏幕外形](https://www.waveshare.com/1.28inch-LCD-Module.htm)
- 先只接一只屏，用短线从 4 MHz SPI 开始，验证初始化、反色和方向。再接双屏，核对左右片选各自选通、背光变化和两屏全亮时的 3.3V 压降。
- UART 原型用 9600、8N1，核心只下发动作参数。首版动作用局部刷新和逐行绘制，避免持续传输整张图。先验收眨眼、视线移动、睡眠三种动作，然后测试断开主机时背光熄灭。

本轮范围为硬件设计和 PCB 布线。动画固件与实物联调待完成。

## 备料

| 位号 | 器件 | 数量 |
| --- | --- | --- |
| J1、J2 | JST PA 6P C495643、PA 3P C265095 | 各 1 |
| J3、J4 | JST XH 8P C157972 | 2 |
| J5、J6 | 1 × 20P 2.54 mm 排母 C50984 | 2 |
| U1、U2、U3 | AP2112K-3.3 C51118、TXU0304PWR C4364118、SN74LVC1G08DBVR C7666 | 各 1 |
| D1、Q1 | SS34 C8678、2N7002 C8545 | 各 1 |
| C1～C2、C3～C5、C6～C8 | 1 µF C15849、100 nF C14663、10 µF C19702 | 2／3／3 |
| R1／R7／R8、R2～R4、R5～R6 | 10 kΩ C25804、100 kΩ C25803、33 Ω C23140 | 3／3／2 |
| 主控、显示屏 | 带两排插针的 Pico、Waveshare SKU 19192 | 1／2 |

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。
