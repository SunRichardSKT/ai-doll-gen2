# 二代核心固件 v0.1.0

目标为 ESP32-S3-DevKitC-1 v1.1 N16R8 的二代 RevA／RevB 直焊载板。固件使用 16 MB Flash 与 8 MB 八线 PSRAM 配置。

## 构建

使用 Python 3.12 安装本目录的工具版本后运行以下命令。

```sh
python -m pip install -r requirements-firmware.txt
python -m platformio run -e gen2-reva
```

Windows 上若工具链无法读取含中文的路径，可把工作目录映射到空闲盘符再从该盘符构建。构建输出包含 bootloader、双 OTA 分区表和应用，默认生成在 `.pio/build/gen2-reva/`。S3 应用标识为 `ai-doll-gen2-reva`、芯片为 `esp32s3`，烧录及 OTA 均须选择此目标。

## 首件 USB 烧录

使用 DevKitC-1 标记 **USB** 的原生 ESP32-S3 口，断开载板外部 5V 并取下 JP1。确认 Windows 枚举出的 USB 串口，再运行独立的二代烧录入口。将命令中的 `COMx` 替换为本次识别的端口。

```powershell
python -m pip install -r tools/requirements-flash.txt
python tools/flash_gen2.py check AI_Doll_Gen2_v0.1.0_USB.zip
python tools/flash_gen2.py write AI_Doll_Gen2_v0.1.0_USB.zip --port COMx
```

`check` 不访问设备。`write` 确认芯片和 Flash 容量后写入四个镜像，保留 NVS 和事件存储。成功后工具打印新 `device_id`、`flash_id` 和热点名，重新配对时使用本次输出。若工具已报告写入校验通过，随后提示未读到启动状态，先检查板子是否仍在原生 USB 口并点按 RST，再读状态。

重打包时，给 `pack` 依次传入编译输出目录、同一 Arduino ESP32 框架的 `tools/partitions/boot_app0.bin`、新 ZIP 路径。`test_flash_gen2.py <bundle.zip>` 使用模拟 USB 校验拒绝错板和新身份回读流程。对应固件源码和许可见[二代仓库](https://github.com/SunRichardSKT/ai-doll-gen2)。

## 与一代客户端连接

配对网页、设备身份、局域网发现、设备事件、归档租约和 HTTP MCP 沿用一代线协议。一代客户端使用配对获得的地址与授权，向 `/mcp` 发送 JSON-RPC；`initialize` 握手版本为 `2025-11-25`。二代沿用 `get_channel_config`、`set_channel_state`、`read_channel_values` 和原有触摸事件字段。设备状态新增 `hardware`，包含 BMI270 采样、外部 I²C 错误和模块故障输入。广播版本保留 `doll-lab-0.1.0` 格式供一代客户端识别，硬件代际读取 `hardware.generation`。

板载 BMI270 走独立 I²C，总线地址 0x68。固件上电配置加速度计和陀螺仪，然后以 50 Hz 为目标读取。状态页报告安装在 PCB 上的坐标轴分量。实际装机轴向和姿态需结合娃娃的安装方向校准。

体感沿用客户端可识别的 `mux_adc` 与 `mux_port` 字段。端口 0–3 对应第一块 ADS1115，4–7 对应第二块，默认直连地址为 0x48、0x49。首次启用 CH0，其余按实际接线启用。硬件读取失败时端口读数报告故障，模拟通道继续标记为模拟。压力阈值、部位名及历史采用原有存储格式。

两块体感板接一扩八时，用新增 MCP 工具 `set_gen2_pressure_banks` 明确绑定。例如下面把两个 0x48 的体感板分别接到地址 0x70 的 CH0、CH1。

```json
{
  "banks": [
    {"address": 72, "mux_address": 112, "channel": 0},
    {"address": 72, "mux_address": 112, "channel": 1}
  ]
}
```

直连时仅填写设备的 7 位 `address`。两组设定按列表顺序映射到 0–3、4–7。改绑后已有名称和校准值保留，绑定到不同传感片时用实际读数复核旧阈值。模块地址由装配配置指定。

v0.1.0 实现核心联网、协议、IMU 和体感采样。UART 智能模块、I²S 音频和 SPI 摄像头的使能默认拉低；这些执行器和多媒体驱动待各模块联调。

固件及网站源代码为 [AGPL-3.0-only](LICENSE)。BMI270 SensorAPI 按 [Bosch BSD-3-Clause](lib/BoschBMI270/LICENSE)，QR 生成器和压缩工具保留各自许可。
