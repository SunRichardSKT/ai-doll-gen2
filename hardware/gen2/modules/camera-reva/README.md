# 二代摄像头接口模块

摄像头模块由 **Arducam Mega 3MP B0400** 和一块供电、信号适配板组成。首轮按拍照和低帧率 JPEG 取图设计。核心 J8 用 **JST PA 7P** 连到适配板 J1，一条线带独立 SPI、限流 5V 与使能。适配板 J2 用 XH 6P 短线接带壳的摄像头模组。B0400 最高 2048 × 1536，采用固定对焦，适用物距为 0.6 m 至无穷远。[摄像头规格](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-SPI-Camera/) · [接口定义](PORT.json)

适配板为 **38 × 30 mm 双层板**，有四个 Ø2.2 mm 安装孔和双面地铜。打样版修正了两处位号压焊盘及两处局部走线。保存重开后，原生 PCB DRC 为 0 项。制造审查还有 6 项平行线间距提示和 1 项局部地线宽度提示，首件量测 3.3V 压降与 SPI 波形。[打样原生工程](二代摄像头模块_RevA_打样设计.epro2) · [原理图](Camera_SPI_Adapter.png) · [打样 PCB 预览](Camera_Adapter_PCB_Prototype.png) · [Gerber 和钻孔](https://github.com/SunRichardSKT/ai-doll-gen2/releases)

整机维护使用[九板模块工程](../二代模块工程_RevB_九板_统一接口.epro2)，摄像头板组名为 `二代_摄像头_RevA`。

| PA 7P 脚 | 定义 | 核心信号与方向 |
| --- | --- | --- |
| 1 | GND | 公共地 |
| 2 | CAM_5V | 核心限流 5V 输出，目标预算 250 mA |
| 3 | SPI_SCK | GPIO2，核心发时钟 |
| 4 | SPI_MOSI | GPIO41，核心发送 |
| 5 | SPI_MISO | GPIO42，摄像头返回 |
| 6 | SPI_CS_N | GPIO39，核心片选，低有效 |
| 7 | CAM_EN | GPIO47，核心开启摄像头电源与接口，高有效 |

板端为 S07B-PASK-2(LF)(SN)，线端为 PAP-07V-S，两端按编号直连。数字信号均为 3.3V。GPIO2、41、42、39、47 分别在直焊载板 J7 的 5、7、6、9、17 脚，已接入核心新版原理图。GPIO39、41、42 用于摄像头之后，继续通过 USB 下载与调试。保留现有 I²S、外部 I²C 和姿态总线。[乐鑫 DevKitC-1 v1.1 排针表](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html#header-block) · [JST PA 原厂尺寸](https://www.jst.com/wp-content/uploads/2021/03/ePA-F.pdf)

## 适配板电路与供电

核心 U12（TPS2553DBVR）从 JP1 后的模块 5V 母线给摄像头口供电。R25 为 91 kΩ，端口计划持续负载上限为 250 mA。R26 将 CAM_EN 下拉，低电平关闭供电，U12 的故障输出接入原有 POWER_FAULT_N。加上该口后，接口分配从 1.10 A 增至 1.35 A。在核心输入仍按 2 A 设计的前提下，留给核心和余量的预算从 0.90 A 降为 0.65 A。压降与启动峰值按无线发射、音频输出与拍照同时运行的工况实测。[核心现有预算](../../core-reva/POWER_BUDGET.json) · [核心摄像头支路原理图](../../core-reva/direct-solder/09_Camera_SPI_Power.png) · [TI TPS2553](https://www.ti.com/lit/ds/symlink/tps2553.pdf)

适配板 U1（AP2112K-3.3）将 CAM_5V 转为摄像头侧 3.3V。U2（TXU0304PWR）两侧使用本地 3.3V，A 侧接核心，B 侧接摄像头。SCK、MOSI、CS_N 输出到摄像头，MISO 返回核心。CAM_EN 控制缓冲器 OE，R1 将摄像头侧 CS_N 上拉到本地 3.3V。断电插拔，实测稳压器温升及掉电时信号端的泄漏电流。[TI TXU0304](https://www.ti.com/lit/ds/symlink/txu0304.pdf) · [AP2112](https://www.diodes.com/datasheet/download/AP2112.pdf)

适配板 J2 使用 XH 6P 顶插座 B6B-XH-A(LF)(SN)，线端为 XHP-6。按板座针号依次接到模组印刷的 **GND、VCC、SCK、MOSI、MISO、CS**。VCC 输出本地 3.3V。按信号名配好摄像头一端后，用万用表查通断与极性。[摄像头接线](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/)

| 位号 | 器件 | 立创编号 | 数量 |
| --- | --- | --- | --- |
| J1 | JST S07B-PASK-2(LF)(SN)，PA 7P | C265397 | 1 |
| J2 | JST B6B-XH-A(LF)(SN)，XH 6P | C144397 | 1 |
| U1 | AP2112K-3.3TRG1 | C51118 | 1 |
| U2 | TXU0304PWR，TSSOP-14 | C4364118 | 1 |
| C1、C2 | 1 µF，0603 | C15849 | 2 |
| C3、C4 | 100 nF，0603 | C14663 | 2 |
| R1 | 10 kΩ，0603 | C25804 | 1 |

整套另备 1 个 Arducam B0400、1 条两端 PAP-07V-S 的同号直连线及 1 条 XHP-6 转摄像头的短线。PA 线端压接端子采用与线径匹配的 SPHD 系列，XH 线端采用 SXH 系列。首件台架可从 PA 线长 150 mm、XH 短线 60 mm 起步，装机线长用实测波形确定。[JST PA](https://www.jst.com/wp-content/uploads/2021/03/ePA-F.pdf) · [JST XH](https://www.jst.com/wp-content/uploads/2021/01/eXH-new.pdf)

## 安装

B0400 带壳标称 **33 × 33 × 17 mm**，镜头朝外。让摄像头壳体和适配板分别受力，给适配板 J1 留左侧插拔空间，给 J2 留顶部插拔和弯线空间。适配板可用 M2 紧固件，孔中心距为 **32.65 × 24.65 mm**。从打样 Gerber 的板框文件核对了四处安装铣孔。镜头开窗以实购物料的光轴和镜头外径定位，壳体就位后拍一张均匀亮背景检查画面四角遮挡。[接线与安装图](Camera_Assembly.png) · [Arducam 外形尺寸](https://blog.arducam.com/downloads/arducam-mega-product-brief.pdf)

## 落板和首轮验证

核心 RevB 的 J8 和供电支路已布线。板框在靠 USB 的右侧局部加长，外廓为 50 × 79 mm。保存重开后原生 PCB DRC 零项，全套线束和机壳试装待验证。[核心工程](../../core-reva/direct-solder/二代核心_RevB_含摄像头_原生工程.epro2) · [核心布局](../../core-reva/direct-solder/二代核心_RevB_布线.png)

1. 独立台架可用限到 250 mA 的稳压 5V 电源接适配板 J1.2，J1.1 与 S3 共地。SPI 和使能按上表接 S3，核心 USB 只给开发板供电。
2. 先置 CS 高、SCK 低，再拉高 CAM_EN。初次调试延时 100 ms 后开始模组初始化，以 1 MHz、SPI Mode 0 采集 640 × 480 JPEG。事务期间保持 CS 连续拉低。取图稳定后按实测波形调整速率，上限 8 MHz。[Arducam SPI 时序](https://cdn.arducam.com/downloads/datasheet/Arducam_MEGA_SPI_Camera_Application_Note.pdf)
3. 量测启动电流、3.3V 压降以及适配板稳压器温升。整机联调时启动 Wi‑Fi、对话音频和传感轮询，记录取图延迟与是否掉帧。B0400 在 136 mA 时，5V 转 3.3V 的稳压器估算耗散约 0.23 W，实际值以电流和温升数据为准。[Arducam 工作电流](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-SPI-Camera/)
4. 取图结束先释放 CS，再将 CAM_EN 拉低。检查复位、摄像头缺席和关机三种状态。本版已做 PCB 检查，实物取图和装壳验证待完成。
