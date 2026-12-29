# 二代 RevB 九块模块

[嘉立创原生工程](二代模块工程_RevB_九板_统一接口.epro2)包含九块模块板。心跳输出用 PA 2P，舵机独立 5V 用 PA 3P，温度探头共用 XH 2P，12V 用 VH 2P。各板以功能和通道标明插口。[复核记录](REV_B_VERIFICATION.json)记录了八板原生 DRC 零项和加温板的网表提示。

- [RevB 四路压力板 PCB3](body-revb/README.md) · [RevB 心跳板 PCB2](heartbeat-reva/ERM_PROTOTYPE.md) · [RevE 核心](../core-reve/README.md)
- [接口与线束](../二代RevA_接口与线束分配.md)
- [装配与演示](装配与演示.html)
- [可旋转的外壳预览](enclosures/外壳预览.html)
- [外壳尺寸与 STL／STEP](enclosures/README.md)

`*-reva` 目录按模块保留 BOM、电路定义及接口数据。外壳基于板框、安装孔和接口包络建模。实际线束、温升和启停工况需首件验证。

| 模块 | 接入方式 | PCB |
| --- | --- | --- |
| [心跳](heartbeat-reva/README.md) | 低速口，3V 振动马达，BUS／EXT 供电 | 40 × 35 mm，RevB 使用 PA 2P 马达接口 |
| [体感压力](body-revb/README.md) | 低速口或一扩八，四路压力／接触电阻 | 50 × 50 mm，已布线 |
| [音频](audio-reva/README.md) | 8P 音频口，数字麦克风和 8Ω 扬声器 | 55 × 40 mm，已布线 |
| [加温控制](heater-reva/README.md) | 6P 智能口，独立 12V 加热，双探头和外接机械断开 | 65 × 60 mm，已布线 |
| [四路舵机](motion-reva/README.md) | 6P 智能口，独立 5V 供电，四路舵机 | 65 × 57 mm，已布线 |
| [一扩八](hub8-reva/README.md) | 低速口，I²C 八路逐路轮询，BUS／EXT 供电 | 80 × 70 mm，已布线 |
| [双UART扩展](uart-reva/README.md) | 低速口，两路 6P 智能口 | 60 × 55 mm，已布线 |
| [摄像头](camera-reva/README.md) | PA 7P 接核心，XH 6P 接 Arducam B0400 | 38 × 30 mm，已布线 |
| [动画眼睛](eyes-reva/README.md) | PA 6P 控制，PA 3P 独立 5V，两只 XH 8P 接双屏 | 68 × 62 mm，已布线 |
