# 共感娃娃二代 · AI Doll Gen2

ESP32-S3 N16R8 控制的模块化娃娃。核心板保存角色、处理触摸和姿态、驱动心跳。手机在局域网里打开设备网页，就能查看状态、修改规则或发起一次虚拟拥抱。

**当前版本为 RevE 核心和共感 OS v0.3.0 开发版。** 核心已打样，装配与通电待验。固件已有交叉编译和离线测试结果，尚未完成实机联调。

[首次烧录与配对](firmware/RevE_首次上手.md) · [共感 OS 使用和 AI 接入](firmware/共感OS.md) · [固件构建](firmware/README.md) · [版本下载](https://github.com/SunRichardSKT/ai-doll-gen2/releases)

## 从单块核心开始

| 阶段 | 需要的硬件 | 要验证的内容 |
| --- | --- | --- |
| 独立核心 | [RevE 核心](hardware/gen2/core-reve/README.md)，双 Type-C N16R8 焊针开发板 | 配网、配对、板载 BMI270 和手机握手 |
| 八路体感 | [RevB 四路压力板 PCB3](hardware/gen2/modules/body-revb/README.md) 两块，压力片最多八个 | 先试一块、一个通道，再检查双板地址、按压和松手 |
| 心跳 | [RevB 心跳板 PCB2](hardware/gen2/modules/heartbeat-reva/README.md)，3 V 两线 ERM 马达 | 先试 [本机按键双拍](hardware/gen2/modules/heartbeat-reva/ERM_PROTOTYPE.md)，再测互动模式与停止操作 |
| 同时运行 | 另加 [一扩八](hardware/gen2/modules/hub8-reva/README.md) | 两块压力板经一扩八接核心 J2，心跳板接 J3，验证供电、温升和传振误触 |

单测八路时，两块压力板可直连 J2 和 J3。新设备的压力输入、自动心跳和 AI 接入默认关闭。请按实物和通道填写 [实测记录](hardware/gen2/首批实测记录模板.csv)。

## 共感 OS

- **陪伴**　显示心情和心跳状态，支持摸头、握手、拥抱。手机触摸和实体读数分别记录。
- **体感**　观察各路压力和板载姿态。动作规则可组合多个通道、按住时间和稳定朝向。
- **互动**　已授权的外部 AI 会话优先，断开后可由独立 API 接手。两者都不可用时按本地规则处理。情绪随时间平复，性格由用户设置。
- **记录**　手机回看和 AI 参考各自限制时间和数量。外部 AI 使用 [专用客户端桥](firmware/tools/os_client.py)。模型密钥只在可信的本地网络配置。
- **后续工作**　实测压力、姿态、双拍、联网内存和断电恢复，再逐步接入实体小屏和其他模块。

## 设计文件

[RevE 嘉立创工程](hardware/gen2/core-reve/二代核心_RevE.epro2) · [采购核对单](hardware/gen2/core-reve/RevE_采购核对单.pdf) · [孔位与焊接图](hardware/gen2/core-reve/RevE_布局及原尺寸孔位核对.pdf) · [九板模块工程](hardware/gen2/modules/二代模块工程_RevB_九板_统一接口.epro2) · [硬件索引](hardware/gen2/README.md)

模块工程还包括音频、加温、舵机、双 UART、摄像头和动画眼睛。现有固件尚未集成全部模块。旧版载板的接口和装配方式请按对应修订查阅。

一代 ESP32-C3 的客户端和协议资料见 [AI Doll 一代](https://github.com/SunRichardSKT/ai-doll-mcp)。固件和软件使用 AGPL-3.0-only，硬件设计使用 CERN-OHL-S-2.0，详见 [许可与第三方声明](LICENSING.md)。
