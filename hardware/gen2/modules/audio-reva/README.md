# 二代音频模块 RevA

J1 使用接口 v1 的 JST PA 8P，针序为 GND、5V、MCLK（保留）、BCLK、WS、核心输出、核心输入、EN。核心提供 I²S 时钟，原型以 48kHz 采样和每帧 64 个 BCLK 周期为起点。ICS-43434 麦克风置于左声道。MAX98357A 在 EN 有效时接收左声道，板上增益设为 3dB。

- J2 为扬声器端子，1 脚 OUT+，2 脚 OUT−。接一个 8Ω 扬声器，两个输出均为浮地驱动端。
- 从核心音频口取电，按 500mA 端口预算验证实际音量、线束压降和温升。话筒与数字缓冲由板上 3.3V 供电，供电和信号方向沿用接口 v1。
- 话筒底部进音。嘉立创原生 Gerber 的 NPTH 钻孔文件确认库封装已包含 Ø0.40 mm 声孔，源坐标为 (34.73234, 7.28195) mm。TDK 建议 PCB 声孔最小 Ø0.50 mm。打样版拟将封装原孔改为 Ø0.60 mm，同心核对铜边、阻焊和钢网，再重新导出钻孔文件，保持该处只有一个声孔。[音频外壳](../enclosures/外壳预览.html#audio)已按该坐标设计 Ø3.4 mm 壳底声道。[原生钻孔复核](声孔钻孔复核.DRL) · [TDK 封装资料](https://invensense.tdk.com/wp-content/uploads/2016/02/DS-000069-ICS-43434-v1.2.pdf)

[TDK 麦克风数据手册](https://www.mouser.com/datasheet/2/400/ds_000069_ics_43434_v1_2-2581173.pdf) · [ADI 功放数据手册](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX98357A-MAX98357B.pdf) · [接口 v1](../../core-reva/INTERFACES_V1.md)

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。


PCB 已完成布线并保存重开复核。55 × 40 mm，231 段走线、15 个过孔、双面 GND 铺铜，原生 DRC 0 项。

[顶层走线](二代_音频_RevA_已布线_顶层.png) · [底层走线](二代_音频_RevA_已布线_底层.png) · [布线检查](PCB_ROUTING_CHECKS.json) · [BOM](BOM.csv)
