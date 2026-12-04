# 二代双 UART 扩展模块 RevA

J1 接接口 v1 的 JST PA 5P 低速口。SC16IS752 带两组独立 UART FIFO，7 位 I²C 地址 0x4D。J2、J3 为两个 JST PA 6P 智能模块口，针序沿用核心端的 GND、5V、TX、RX、EN、FAULT_N。各口按 100mA 控制负载预算使用，上游 250mA 与扩展板自身消耗合并核算。加温与舵机的功率负载由各自外部电源承担。

原型通信参数为 9600、8N1。上电、硬件或软件复位后，两路 FIFO 默认关闭。驱动应保持两路 EN 关闭，分别设置波特率和帧格式，启用并清空各路收发 FIFO，再开始轮询。清空 FIFO 会丢弃其中的数据，应在初始化或通道恢复时执行。确认对应模块状态后再允许使能输出。

FIFO 启用后，每路 64 字节接收 FIFO 在持续满速时约 66.7 ms 填满。每路轮询目标不超过 20 ms，须将一扩八切换和其他事务计入实际间隔。空口 R4/R6 将 RX 拉低，可能产生 BREAK 或帧错误。驱动读线路状态寄存器并丢弃带错误的字节，结合 FAULT_N 和通信状态判定模块能否启用。验收覆盖一路空置、另一路连续收包，以及复位后重建 FIFO、断开和重新接入。

[SC16IS752 数据手册](https://www.nxp.com/docs/en/data-sheet/SC16IS752_SC16IS762.pdf) · [接口 v1](../../core-reva/INTERFACES_V1.md)

硬件设计遵循 [CERN-OHL-S-2.0](../../../LICENSE)。


PCB 已完成布线并保存重开复核。60 × 55 mm，373 段走线、30 个过孔、双面 GND 铺铜，原生 DRC 0 项。

[顶层走线](二代_双UART扩展_RevA_已布线_顶层.png) · [底层走线](二代_双UART扩展_RevA_已布线_底层.png) · [布线检查](PCB_ROUTING_CHECKS.json) · [BOM](BOM.csv)
