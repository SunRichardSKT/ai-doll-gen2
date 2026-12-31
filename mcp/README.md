# 二代设备 MCP 部署

适用于已烧录并完成配对的 RevE 核心。设备和客户端先加入同一个可信局域网。设备端提供鉴权的 MCP HTTP 服务。只想接入设备时，无需配置模型或网关。

## 连接

1. 按 [Thymos OS 首次上手](https://github.com/SunRichardSKT/ThymosOS/blob/main/RevE_首次上手.md)完成烧录和配对。USB 写入会重新分配身份，请用本次回读的设备 ID。OTA 保留原身份。
2. 在配对客户端核对目标设备、当前局域网地址、设备配对令牌和 MCP 开关。不要把设备配对令牌填成外部 AI 授权码或 WSS 网关密钥。
3. 在支持 Streamable HTTP 和自定义请求头的 MCP 客户端中，将地址填为 `http://设备局域网IP/mcp`，认证头填为 `Authorization: Bearer <设备配对令牌>`。密钥通过客户端的凭据设置传入。局域网端点使用 HTTP，不应映射到公网。
4. 选择只读工具 `doll_get_status`，核对 `hardware.generation` 为 2、`hardware.carrier` 为 RevE。用 `get_gen2_live` 查看真实采样和姿态。未启用、过期或异常的端口可能没有读数。

## 只读连通性检查

在本目录用 Python 3.12 的独立环境运行。把示例 IP 换成设备地址。令牌在交互提示时输入，或由进程环境变量 `DOLL_MCP_TOKEN` 提供。

```sh
python -m pip install -r requirements.txt
python check_device.py 192.168.1.42
```

[检查脚本](check_device.py) 使用 MCP Python SDK 1.30.0，执行初始化、工具枚举与状态查询。只打印版本、板型和工具数量，不修改通道、校准或历史。它不会启动马达、加热、摄像头或麦克风。

## 常见问题

| 现象 | 检查项 |
| --- | --- |
| 401 | 设备配对令牌是否属于当前 ID，USB 重刷后是否重新配对 |
| 503 | 设备 MCP 开关与维护状态 |
| GET 返回 405 | 使用支持 JSON POST 的 Streamable HTTP 客户端。设备不提供独立 GET 事件流 |
| 已连接但无实时压力 | 检查接线、跳帽和有效通道。八路压力首次默认关闭，模拟事件与历史回放不代表实物接通 |
| 希望聊天应用控制心跳 | 见 [Thymos OS 网关](https://github.com/SunRichardSKT/ThymosOS/blob/main/docs/架构与验证.md#网关部署)。设备维护接口与网关工具分开授权。v0.7.0 标准包禁止实物马达输出 |
