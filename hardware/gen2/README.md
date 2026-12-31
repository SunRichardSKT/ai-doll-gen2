# 二代硬件索引

当前核心为 **RevE**。先看 [核对和装配](core-reve/README.md)，再对照 [固件首次上手](https://github.com/SunRichardSKT/ThymosOS/blob/main/RevE_首次上手.md)。实装前请核对所购开发板针序、排距、USB 方向和背面净空。

| 设计 | 工程与装配资料 |
| --- | --- |
| RevE 直焊核心 | [原生工程](core-reve/二代核心_RevE.epro2) · [布局及孔位](core-reve/RevE_布局及原尺寸孔位核对.pdf) · [原理图](core-reve/RevE_逐脚原理图.pdf) · [单核心采购](core-reve/RevE_单核心采购.csv) |
| RevB 九板模块 | [原生工程](modules/二代模块工程_RevB_九板_统一接口.epro2) · [接口与模块](modules/README.md) · [外壳](modules/enclosures/README.md) |
| 本批压力板 | [PCB3 接线和跳帽](modules/body-revb/README.md) · [逐件 BOM](modules/body-reva/BOM.csv) |
| 本批心跳板 | [PCB2 接线](modules/heartbeat-reva/README.md) · [两线马达试验](modules/heartbeat-reva/ERM_PROTOTYPE.md) |

核心已打样。压力板计划用同一板型装两块，先从单路验证。八路与心跳同时工作时，两块压力板经 J2 的一扩八接入，J3 留给心跳。原生检查与台架模拟不代表实机验收。

[设备 MCP 部署](../../mcp/README.md) · [Thymos OS 源码和下载](https://github.com/SunRichardSKT/ThymosOS)

## 旧版资料

- [RevD 核心](core-revd/README.md) · [RevD 整套备料说明](二代首批打板实验与分板采购清单.md) · [Word 版](二代首批打板实验与分板采购清单.docx)
- [RevC 排母式核心](core-reva/hand-solder/README.md)
- [RevB 直焊核心](core-reva/direct-solder/README.md) · [首批联调记录](首批打样与联调.md)

RevE 已把 BMI270 集成到载板。采购以 RevE 单核心清单为准，旧版的外接姿态小板、排母和 JP1 配置不适用于 RevE。
