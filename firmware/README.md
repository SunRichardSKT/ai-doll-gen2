# 二代核心固件 v0.1.4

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
python tools/flash_gen2.py check AI_Doll_Gen2_v0.1.4_USB.zip
python tools/flash_gen2.py write AI_Doll_Gen2_v0.1.4_USB.zip --port COMx
```

`check` 不访问设备。`write` 确认芯片和 Flash 容量后写入四个镜像，保留 NVS 和事件存储。成功后工具打印新 `device_id`、`flash_id` 和热点名，重新配对时使用本次输出。若工具已报告写入校验通过，随后提示未读到启动状态，先检查板子是否仍在原生 USB 口并点按 RST，再读状态。

重打包时，给 `pack` 依次传入编译输出目录、同一 Arduino ESP32 框架的 `tools/partitions/boot_app0.bin`、新 ZIP 路径。`test_flash_gen2.py <bundle.zip>` 使用模拟 USB 校验拒绝错板和新身份回读流程。对应固件源码和许可见[二代仓库](https://github.com/SunRichardSKT/ai-doll-gen2)。

v0.1.0 的网页升级会拦住二代 S3 镜像。从 v0.1.0 迁移时用 USB 烧录 v0.1.4。已安装 v0.1.1 至 v0.1.3 的核心可直接网页升级。在设备设置页选取烧录包中的 `firmware.bin` 和 `FLASH_MANIFEST.json`，页面按设备返回的 OTA 分区容量检查镜像大小。

## 本机模拟

使用 Python 3.12 与支持 C++11 的 g++ 运行以下命令。

```sh
python tools/test_core_sampling.py
```

模拟器使用 TCA9548A 与两块同地址 ADS1115 模型运行固件的 I²C 轮询，再用姿态和八路压力数据检查各部位的按压、释放和归档记录、读数恢复及校准有效性。体感板上的 ADC、电源和线束通过首批实物台架验收。

## 与一代客户端连接

配对网页、设备身份、局域网发现、设备事件、归档租约和 HTTP MCP 沿用一代线协议。一代客户端使用配对获得的地址与授权，向 `/mcp` 发送 JSON-RPC；`initialize` 握手版本为 `2025-11-25`。二代沿用 `get_channel_config`、`set_channel_state`、`read_channel_values` 和原有触摸事件字段。设备状态新增 `hardware`，包含 BMI270 采样、外部 I²C 错误和模块故障输入。广播版本沿用 `doll-lab-<版本>` 格式供一代客户端识别，硬件代际读取 `hardware.generation`。

板载 BMI270 走独立 I²C，总线地址 0x68。固件上电配置加速度计和陀螺仪，然后以 50 Hz 为目标读取。固件分别检查加速度与角速度的新数据标志。两组样本都在最近 200 ms 内更新时，状态页显示板坐标系的三轴分量。合加速度在 0.85–1.15 g 时，还显示由重力估算的倾角（板上 +Z 朝上约 0°，侧立约 90°，翻面约 180°）。在静止或缓慢转动时核对该值。实际装机轴向和姿态需结合娃娃的安装方向校准。

体感沿用客户端可识别的 `mux_adc` 与 `mux_port` 字段。端口 0–3 对应第一块 ADS1115，4–7 对应第二块，默认直连地址为 0x48、0x49。首次启用 CH0，其余按实际接线启用。硬件读取失败时端口读数报告故障，模拟通道继续标记为模拟。压力阈值、部位名及历史采用原有存储格式。按压途中 ADS1115 读写失败时，固件沿用原触摸 ID 记录一次结束事件，quality 携带读写错误，value 为空。校准中的端口失联时，本阶段需要重采，包含完成采集后尚未保存的阶段。正常松开时，读数页保留实测 ADC 值。

设备设置页的「总览」显示 BMI270 倾角、三轴读数、扩展 I²C 状态和通道波形。「体感」管理端口与压力校准，「连接」用于配网和手机配对，「系统」显示设备容量并提供无线升级。每个 OTA 应用槽为 6.25 MiB。PSRAM 是运行内存，断电后数据不会保留。

在「体感」打开「两块体感板的接线配置」，选择每块板的地址及直连或扩展板端口并保存。用 MCP 配置时调用 `set_gen2_pressure_banks`。例如下面把两个 0x48 的体感板分别接到地址 0x70 的 CH0、CH1。

```json
{
  "banks": [
    {"address": 72, "mux_address": 112, "channel": 0},
    {"address": 72, "mux_address": 112, "channel": 1}
  ]
}
```

单通道工具 `set_channel_state` 支持修改名称、模式、兼容类型和参数。单独改名会保留校准。显式传入 `options` 会替换该通道的参数，修改压力阈值时一并传入按下和松开两项。

直连时仅填写设备的 7 位 `address`。两组设定按列表顺序映射到 0–3、4–7。改绑后清空网页中的旧压力波形，已有名称和校准值保留。绑定到不同传感片时用实际读数复核旧阈值。模块地址由装配配置指定。

目前实现核心联网、协议、IMU 和体感采样。UART 智能模块、I²S 音频和 SPI 摄像头的使能默认拉低；这些执行器和多媒体驱动待各模块联调。

固件及网站源代码为 [AGPL-3.0-only](LICENSE)。BMI270 SensorAPI 按 [Bosch BSD-3-Clause](lib/BoschBMI270/LICENSE)，QR 生成器和压缩工具保留各自许可。
