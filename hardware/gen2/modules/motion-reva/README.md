# 二代四路舵机模块 RevB

J1 使用接口 v1 的 JST PA 6P 智能模块口，5V 供 STM32 控制电路，预算 100mA。J3 接独立稳压 5V 电源，四路舵机共用 1A 原型预算。选样时按舵机堵转及同时启停电流校核。RevB 的 J3 使用 PA 3P 侧插，1 GND、2 空、3 稳压 5V，板上标 `5V SERVO`。较早 RevA 使用螺钉端子。 [RevB 九板工程](../二代模块工程_RevB_九板_统一接口.epro2) · [外壳](../enclosures/外壳预览.html#motion)

- J4～J7 为 JST XH 2.5mm 3P，针序 GND、5V、PWM。若舵机线束针序不同，使用专用转接线。
- 主机 EN 与控制器 ARM 同时有效才接通舵机电源和 PWM 缓冲。TXU0104 将 3.3V PWM 转换至舵机侧 5V，并在单边掉电时隔离。板上开关由独立 5V 提供负载电流。
- 按实体舵机校准脉宽、行程和失联关断行为。控制器固件待实现，其中 USART1 须完成 PA11／PA12 的引脚重映射。

[TXU0104 数据手册](https://www.ti.com/lit/ds/symlink/txu0104.pdf) · [接口 v1](../../core-reva/INTERFACES_V1.md)

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。


PCB 已完成布线并保存重开复核。65 × 57 mm，415 段走线、34 个过孔、双面 GND 铺铜，原生 DRC 0 项。

[顶层走线](二代_四路舵机_RevA_已布线_顶层.png) · [底层走线](二代_四路舵机_RevA_已布线_底层.png) · [布线检查](PCB_ROUTING_CHECKS.json) · [BOM](BOM.csv)

辅助制造检查将 U3.6 的椭圆焊盘按外接矩形估算，与 M_EN 过孔相距约 5.7 mil。按回读的椭圆胶囊轮廓复算，铜边间距约 7.70 mil，高于 6 mil 规则。接插件护套间距仍需用实物复核。
