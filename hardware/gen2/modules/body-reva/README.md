# 二代体感压力模块 RevA

四路无源压力／接触电阻输入。ADS1115 按通道采样，I²C 接核心低速口或一扩八任一通道。J1 使用接口 v1 的 JST PA 5P，针序为 GND、5V、SDA、SCL、NC。模块从 J1 取电，TMUX154E 和模块侧上拉用于分别掉电的场景。

- J2～J5 为 JST XH 2.5mm 2P，1 脚接传感器，2 脚接 GND。每路采用 10kΩ 上拉和 1kΩ／10nF 滤波。适配无源 FSR 或触点，外接传感器按阻值实测校准。
- JP1 的 1–2 对应 0x48，2–3 对应 0x49。断电移动短路帽。同地址传感器放在一扩八的不同通道，由核心逐路读取。
- 四路共享 ADC，单芯片标称最高 860 次转换每秒。每路采样间隔由通道轮询和总线占用共同决定。

[ADS1115 数据手册](https://www.ti.com/lit/ds/symlink/ads1115.pdf) · [接口 v1](../../core-reva/INTERFACES_V1.md)

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。


PCB 已完成布线并保存重开复核。50 × 50 mm，211 段走线、9 个过孔、双面 GND 铺铜，原生 DRC 0 项。

[顶层走线](二代_体感压力_RevA_已布线_顶层.png) · [底层走线](二代_体感压力_RevA_已布线_底层.png) · [布线检查](PCB_ROUTING_CHECKS.json) · [BOM](BOM.csv)
