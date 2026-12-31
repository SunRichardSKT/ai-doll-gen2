# 共感娃娃二代 · 硬件与 MCP 部署

这里维护 ESP32-S3 N16R8 核心板、模块 PCB、接线、外壳、采购资料和设备 MCP 部署。

**固件与操作系统已迁至 [Thymos OS](https://github.com/SunRichardSKT/ThymosOS)。** [下载固件](https://github.com/SunRichardSKT/ThymosOS/releases) · [首次烧录与配对](https://github.com/SunRichardSKT/ThymosOS/blob/main/RevE_首次上手.md) · [手机端和角色设置](https://github.com/SunRichardSKT/ThymosOS/blob/main/ThymosOS.md)

## 硬件

当前核心为 RevE，已完成 PCB 打样，装配和通电待验。先核对开发板排距、针序、USB 方向和背面净空。仅对实际装配并逐路测过的通道记录验收结果。

| 部件 | 工程与装配 | 验收重点 |
| --- | --- | --- |
| RevE 核心 | [嘉立创工程](hardware/gen2/core-reve/二代核心_RevE.epro2) · [装配](hardware/gen2/core-reve/README.md) · [孔位](hardware/gen2/core-reve/RevE_布局及原尺寸孔位核对.pdf) · [采购](hardware/gen2/core-reve/RevE_采购核对单.pdf) | N16R8、板载 BMI270、供电与配对 |
| 八路体感 | [RevB 四路压力板 PCB3](hardware/gen2/modules/body-revb/README.md) × 2 | 先单路，再核对两板地址、按压、松开和相邻通道 |
| 胸口心跳 | [RevB 心跳板 PCB2](hardware/gen2/modules/heartbeat-reva/README.md) · [安装和试验](hardware/gen2/modules/heartbeat-reva/ERM_PROTOTYPE.md) | 3 V 两线 ERM、独立关断、电流、温升与传振 |
| 同时接入 | [一扩八](hardware/gen2/modules/hub8-reva/README.md) · [双串口](hardware/gen2/modules/uart-reva/README.md) | 两块压力板经 J2 扩展，心跳板接 J3。单测八路可直连 J2、J3 |

[九板嘉立创工程](hardware/gen2/modules/二代模块工程_RevB_九板_统一接口.epro2) · [完整硬件索引](hardware/gen2/README.md) · [外壳](hardware/gen2/modules/enclosures/README.md) · [实测记录](hardware/gen2/首批实测记录模板.csv)

**当前 Thymos OS v0.7.0 标准包禁止实物马达和加热。** 接线完成后仍需独立验证关断保护与功耗。

## MCP 部署

[设备接入指南](mcp/README.md) 提供局域网端点、配对说明、只读检查工具和故障定位。AI 网关、角色互动和协议实现由 [Thymos OS](https://github.com/SunRichardSKT/ThymosOS) 维护。

旧版发布记录保留当时的固件和制造资料。[RevE 核心打样包](https://github.com/SunRichardSKT/ai-doll-gen2/releases/download/v0.3.0/AI_Doll_Gen2_Core_RevE_Fabrication.zip) · [RevB 压力板打样包](https://github.com/SunRichardSKT/ai-doll-gen2/releases/download/v0.3.0/AI_Doll_Gen2_Pressure_RevB_PCB3_Fabrication.zip) · [许可说明](LICENSING.md)
