# AI Doll 第二代 · ESP32-S3

二代核心集成 BMI270，采用统一的 PA 板间接口接可拆模块。体感、心跳、音频、加温、舵机、低速扩展、双 UART、摄像头和动画眼睛各用一块独立板。

- [二代核心固件 v0.1.0 与构建](firmware/README.md)
- [首批打样与联调](hardware/gen2/首批打样与联调.md)
- [模块工程、线束与外壳](hardware/gen2/modules/README.md)
- [核心 RevB 嘉立创工程](hardware/gen2/core-reva/direct-solder/二代核心_RevB_含摄像头_原生工程.epro2)
- [核心接口 v1](hardware/gen2/core-reva/INTERFACES_V1.md)
- [许可与第三方声明](LICENSING.md)

核心固件沿用一代的配对、事件、归档和 MCP 2025-11-25 协议。一代客户端项目仍在原仓库。[AI Doll 一代](https://github.com/SunRichardSKT/ai-doll-mcp)

本版提供工程文件、几何模型和可编译固件。实体板调试及并发负载试验另行记录。
