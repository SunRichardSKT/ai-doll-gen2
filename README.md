# AI 共感娃娃二代 _(ai-doll-gen2)_

用一块 ESP32-S3 核心感知娃娃的姿态，再按需要接入四路或八路压力片。电脑和手机可以在局域网里读取设备状态。

[![核心 RevE](https://img.shields.io/badge/Core-RevE-blue)](hardware/gen2/core-reve/README.md) [![ESP32-S3 N16R8](https://img.shields.io/badge/ESP32--S3-N16R8-blue)](hardware/gen2/core-reve/RevE_开发板44脚核对.csv) [![设备 MCP](https://img.shields.io/badge/MCP-2025--11--25-brightgreen)](mcp/README.md) [![硬件许可](https://img.shields.io/badge/Hardware-CERN--OHL--S--2.0-green)](hardware/LICENSE) [![软件许可](https://img.shields.io/badge/Software-AGPL--3.0--only-blue)](LICENSE)

[核心采购单](hardware/gen2/core-reve/RevE_采购核对单.pdf) · [原尺寸孔位图](hardware/gen2/core-reve/RevE_布局及原尺寸孔位核对.pdf) · [压力板接线](hardware/gen2/modules/body-revb/README.md) · [MCP 部署](mcp/README.md)

**找固件和手机界面，请到 [Thymos OS](https://github.com/SunRichardSKT/ThymosOS)。** [下载开发预览](https://github.com/SunRichardSKT/ThymosOS/releases/tag/v0.7.0) · [首次烧录与配对](https://github.com/SunRichardSKT/ThymosOS/blob/main/RevE_首次上手.md)

RevE 核心已完成 PCB 打样，装配和通电待验。Thymos OS v0.7.0 标准包锁定实物马达和加热，BOOT 键不能试跳。

## 目录

- [先选板](#先选板)
- [打样与采购](#打样与采购)
- [第一次读数](#第一次读数)
- [八路体感与心跳接线](#八路体感与心跳接线)
- [MCP 接入](#mcp-接入)
- [扩展模块与外壳](#扩展模块与外壳)
- [维护者](#维护者) · [如何贡献](#如何贡献) · [许可证](#许可证)

## 先选板

| 想先试什么 | 需要的板子 | 从哪里开始 |
| --- | --- | --- |
| 只看手机上的互动 | 无需硬件 | 下载 [Thymos OS 完整包](https://github.com/SunRichardSKT/ThymosOS/releases/download/v0.7.0/Thymos_OS_Gen2_RevE_v0.7.0_Full.zip)，解压后打开 `ThymosOS_离线预览.html` |
| 拿起或放平娃娃 | [RevE 核心](hardware/gen2/core-reve/README.md) × 1 | BMI270 已集成在核心上，先观察三轴读数和倾角 |
| 试一只手或最多四个部位 | 核心加 [RevB 四路压力板 PCB3](hardware/gen2/modules/body-revb/README.md) × 1 | 先测 CH0，再逐路增加压力片 |
| 八个部位同时接入 | 核心加同款压力板 × 2 | 两板直连 J2、J3，分别设置地址 |
| 八路体感并预留心跳 | 再加[一扩八](hardware/gen2/modules/hub8-reva/README.md)和[心跳板 PCB2](hardware/gen2/modules/heartbeat-reva/README.md) | 两块压力板改接一扩八，核心 J3 留给心跳板 |

一代 ESP32-C3 的板型、固件和外壳请查阅 [AI 共感娃娃一代](https://github.com/SunRichardSKT/ai-doll-mcp)。二代旧载板见[历史资料](hardware/gen2/README.md#旧版资料)。

## 打样与采购

| 文件 | RevE 核心 | RevB 压力板 |
| --- | --- | --- |
| 打样包 | [核心制造资料 ZIP](https://github.com/SunRichardSKT/ai-doll-gen2/releases/download/v0.3.0/AI_Doll_Gen2_Core_RevE_Fabrication.zip) | [PCB3 制造资料 ZIP](https://github.com/SunRichardSKT/ai-doll-gen2/releases/download/v0.3.0/AI_Doll_Gen2_Pressure_RevB_PCB3_Fabrication.zip) |
| 嘉立创工程 | [核心原生工程](hardware/gen2/core-reve/二代核心_RevE.epro2) | [九板工程，选 PCB3](hardware/gen2/modules/二代模块工程_RevB_九板_统一接口.epro2) |
| 备料 | [立创导入表](hardware/gen2/core-reve/RevE_立创导入_另补J8.csv) · [散件及外购](hardware/gen2/core-reve/RevE_散件及外购.csv) | [两块板备料](hardware/gen2/modules/body-revb/README.md#两块板备料) · [逐件 BOM](hardware/gen2/modules/body-reva/BOM.csv) |
| 焊接核对 | [原理图](hardware/gen2/core-reve/RevE_逐脚原理图.pdf) · [器件与位号](hardware/gen2/core-reve/RevE_器件与位号.csv) | [跳帽位置、插座方向](hardware/gen2/modules/body-revb/README.md#直连与焊接) |

制造资料保留在本仓库的 [v0.3.0 历史发布页](https://github.com/SunRichardSKT/ai-doll-gen2/releases/tag/v0.3.0)。打样时先解压资料包，再选 `CAM/` 里的单板 Gerber ZIP。做八路体感只需一种压力板，取两块相同的 PCB 分别装配。

**直焊开发板前先试放。** RevE 是 80 × 80 mm 的矩形载板，使用双 Type-C、向下焊针的 ESP32-S3-DevKitC-N16R8。把[孔位图](hardware/gen2/core-reve/RevE_布局及原尺寸孔位核对.pdf)第 2 页按 100% 打印，先量 50 mm 校准线，再核对每排 22 针、两排中心距 22.86 mm、USB 伸出量和底面净空。

- 逐针核对[开发板 44 脚](hardware/gen2/core-reve/RevE_开发板44脚核对.csv)。立创导入表之外还要补 J8、开发板和电源线。
- J2、J10 各有两种装配方式。默认装背面 R38～R41，留空 U6、U16。选配缓冲器前先看[对应关系](hardware/gen2/core-reve/README.md#j2-和-j10-分别二选一)。
- J1 接外置模块输出的稳压 5 V。USB 维护前断开 J1、模块电源和线束。详见[手焊与首次上电](hardware/gen2/core-reve/README.md#手焊与首次上电)。

## 第一次读数

### 只接核心看姿态

1. 按[首次上手](https://github.com/SunRichardSKT/ThymosOS/blob/main/RevE_首次上手.md)完成烧录，用本次返回的设备 ID 配对。
2. 进入设备设置的「总览」，把核心从平放缓慢转到侧立，静置后观察三轴读数和倾角。
3. 固定装机方向后，在「试板」记录参考姿态。重启复核，避免把板子的安装方向当成娃娃的姿势。

### 接第一片压力片

断电后，把核心 J2 接到 A 板 J1，A 板 JP1 接 1–2。把测试头或两线无源压力片接到 A 板 J2，对应 CH0。

1. 打开「试板 → 压力片试接」，选「仅 A 板」，点「试读 60 秒」。试读不会自动启用通道。
2. 使用 10 kΩ 测试头时，按 3.30 V 供电计算，采样电压约 1.65 V，界面 `raw` 约 2048。换压力片后，按下时 `raw` 应上升。断线与松开都可能接近零。
3. 到「体感」启用实际接入的通道，按松开、轻按、重按三阶段校准。装棉后复测相邻部位，填写[实测记录](hardware/gen2/首批实测记录模板.csv)。

## 八路体感与心跳接线

下表中的 JP1 都在压力板上。换线或调整跳帽前先断电。

| 接法 | A 板 · CH0–CH3 | B 板 · CH4–CH7 | 核心 J3 |
| --- | --- | --- | --- |
| 双板直连 | 核心 J2，JP1 接 1–2，地址 0x48（72） | 核心 J3，JP1 接 2–3，地址 0x49（73） | 接 B 板 |
| 经一扩八 | 扩展板 J3 / CH0，JP1 接 1–2，地址 0x48 | 扩展板 J4 / CH1，JP1 接 1–2，地址 0x48 | 接心跳板 |

经一扩八时，把一扩八 J1 接核心 J2，扩展板地址为 0x70（112）。在「体感 → 两块体感板的接线配置」选择对应接法并保存。两块板可以使用相同地址，因为它们分属不同分支。

心跳板使用 DRV2605L 和 3 V 两线 ERM 马达。[安装与双拍试验](hardware/gen2/modules/heartbeat-reva/ERM_PROTOTYPE.md)列出待验项目。实物输出仍需验证独立关断、供电、温升和压力误触。

## MCP 接入

已配对的 RevE 核心在局域网提供 `/mcp` 端点。客户端需支持 Streamable HTTP 和 Bearer 认证。令牌只填在可信客户端中，不要将设备端口直接映射到公网。

在仓库根目录用 Python 3.12 的独立环境执行。没有主板时运行前两行即可。有主板时，先把最后一行的示例 IP 换成设备当前地址。

```sh
python -m pip install -r mcp/requirements.txt
python mcp/test_check_device.py
python mcp/check_device.py 192.168.1.42
```

第二条命令运行两项模拟测试，通过时显示 `OK`。最后一条会提示输入配对令牌，连接成功后只打印板型、固件版本、协议版本和工具数量。

- 在客户端调用 `doll_get_status`，核对 `hardware.generation` 为 2、`hardware.carrier` 为 RevE。
- 调用 `get_gen2_live` 查看实时压力和姿态。未启用或过期通道可能无读数。
- [连接与故障排查](mcp/README.md) · [聊天应用和模型网关](https://github.com/SunRichardSKT/ThymosOS/blob/main/docs/架构与验证.md#网关部署)

## 扩展模块与外壳

[模块工程索引](hardware/gen2/modules/README.md) · [核心端口分配](hardware/gen2/core-reve/README.md#整机怎么接) · [九模块外壳装配图](hardware/gen2/modules/enclosures/九模块外壳装配总览.png)

[外壳目录](hardware/gen2/modules/enclosures/README.md)按模块提供分件 STL、STEP 和装配模型。下载仓库后用浏览器打开 `hardware/gen2/modules/enclosures/外壳预览.html`，可切换闭壳、开盖和爆炸视图。装配模型中的器件用于占位，打印前请核对真实插头和线束空间。

## 维护者

[SunRichardSKT](https://github.com/SunRichardSKT)

## 如何贡献

在 [Issues](https://github.com/SunRichardSKT/ai-doll-gen2/issues) 反馈时，请附上板号、接线方式、跳帽位置和实际测到的通道。提交硬件修改时请注明修订版，区分设计检查、模拟和实测。截图请遮住配对令牌。

## 许可证

© 2026 SunRichardSKT。硬件设计使用 [CERN-OHL-S-2.0](hardware/LICENSE)，MCP 部署工具及一般文档使用 [AGPL-3.0-only](LICENSE)。详见[许可说明](LICENSING.md)。
