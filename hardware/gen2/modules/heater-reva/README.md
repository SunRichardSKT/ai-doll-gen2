# 二代加温控制模块 RevA

J1 使用接口 v1 的 JST PA 6P 智能模块口。5V 仅给控制板供电，额定预算 100mA。打样修订的 J5 为 JST B2P-VH(LF)(SN) 顶插座，线端 VHR-2N，1 脚接稳压 12V，2 脚接 GND，首轮负载预算 0.5A。插头从板上方插入。装配须留出插头、锁扣和线束弯折空间。负载功率经保险丝、反接保护、J6 外接机械过温断开器、J7 电阻加热片和低侧 MOSFET。控制与负载共地。[JST VH 尺寸](https://www.jst.com/wp-content/uploads/2025/06/cVH.pdf)

- J3 为软件调温探头，J4 为硬件保护探头。两只独立 10kΩ B3950 NTC 各用一个 XH 2P 口，1 脚为测量端、2 脚为 GND。
- 硬件比较器检测过温、探头断线与短路，拉低硬件锁存器的清除脚。首次启动或故障恢复后，控制器须收到有效命令并产生新的 ARM 边沿。PWM、EN、硬件锁存输出同时有效时才允许加热。
- 当 NTC 标称参数和分压取典型值时，硬件过温阈值约 38.8°C。这是探头处的计算值。加热器、机械断开器、安装位置和材料温升仍需配套选型与实测。
- J6 必须串入外接机械过温断开器，工程没有跨接该端子。J2 为 SWD 调试口，Vref 只供调试器检测电平。

[控制策略参考](control_model.py)已有 9 项软件测试，涉及默认关闭、失联和故障复位。实体控制器固件待实现，其中 USART1 须完成 PA11／PA12 的引脚重映射。加热支路、失联关断与过温保护待实物验收。

[STM32C011 数据手册](https://www.st.com/resource/en/datasheet/stm32c011f4.pdf) · [TLV1702 数据手册](https://www.ti.com/lit/ds/symlink/tlv1702.pdf) · [接口 v1](../../core-reva/INTERFACES_V1.md)

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。
控制参考代码遵循 [AGPL-3.0-only](../../../../LICENSE)。


PCB 已完成布线并保存重开复核。65 × 60 mm，456 段走线、43 个过孔、双面 GND 铺铜，原生 DRC 0 项。

[顶层走线](二代_加温控制_RevA_已布线_顶层.png) · [底层走线](二代_加温控制_RevA_已布线_底层.png) · [布线检查](PCB_ROUTING_CHECKS.json) · [BOM](BOM.csv)
