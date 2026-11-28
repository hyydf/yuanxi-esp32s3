# 鸢息（Yuanxi）墨水屏

> ESP32-S3 · 4.2 英寸四色电子纸（e-paper）· 14 个墨水屏页面 · 九个网页功能区

**当前发布版本：1.3.0**

鸢息（Yuanxi）墨水屏是面向 **喵哎 MiaooAim ESP32‑S3 4.2 英寸四色墨水屏硬件平台** 的独立四色电子纸智能终端项目。应用架构、网页控制台、屏幕页面、网络监测、天气日历、音乐歌词、AI 额度和 OTA 等软件由 **会咬鸢的风（hyydf）** 研发。喵哎仅作为硬件平台出现在本项目说明中，本固件不是喵哎官方软件。

<table>
  <tr>
    <td width="50%" align="center">
      <a href="docs/images/panel/01-overview.png"><img src="docs/images/panel/01-overview.png" width="100%" alt="鸢息墨水屏总览"></a>
      <br><b>4.2 英寸四色墨水屏</b>
    </td>
    <td width="50%" align="center">
      <a href="docs/images/web/01-overview.png"><img src="docs/images/web/01-overview.png" width="100%" alt="鸢息网页控制台"></a>
      <br><b>响应式网页控制台</b>
    </td>
  </tr>
</table>

天气、农历、网络诊断、系统遥测、音乐歌词、DeepSeek 余额、MQTT、网页 OTA、
实体按键翻页和真实四色帧回传都集成在一个 ESP32-S3 固件中。网页主题会跟随当前
天气自动切换：雨、雪、大风、晴天或阴天；晴天夜间显示星空，无需手动选择主题。
雨雪优先级最高，大风只在持续风速 ≥ 30 km/h 或阵风 ≥ 45 km/h 时启用。

## 文档入口

- 新手先看：[复刻、烧录和网页使用](docs/01-新手复刻与刷机指南.md)
- 开发者看：[架构、并发与二次开发](docs/02-技术架构与二次开发指南.md)
- **无需设备直接看网页**：[独立网页演示](docs/demo/yuanxi-web-demo.html)
- **全部高清界面**：[逐页界面图册](docs/03-界面图册.md)（点击图片可看原图）
- 许可证与再分发：[NOTICE.md](NOTICE.md) / [许可证索引](docs/licenses/README.md)

## 界面预览

### 墨水屏：14 个页面

<a href="docs/images/panel-contact-sheet.png"><img src="docs/images/panel-contact-sheet.png" width="100%" alt="14 个墨水屏页面"></a>

[查看逐页原尺寸图片](docs/03-界面图册.md#14-个墨水屏页面)

### 网页：9 个功能区

<a href="docs/images/web-contact-sheet.png"><img src="docs/images/web-contact-sheet.png" width="100%" alt="网页控制台功能区"></a>

[查看逐页原尺寸截图](docs/03-界面图册.md#网页概览)

> **许可提示**：本项目包含喵哎 PolyForm Noncommercial 1.0.0 驱动源码，属于
> “源码公开、允许非商业使用”的项目，不是无限制商业使用的 OSI 开源许可。
> 公开发布必须保留许可证、Required Notice 和“非官方修改版”声明。

## 硬件

- 主控：ESP32‑S3 N16R8，16 MB Flash / 8 MB PSRAM
- 屏幕：4.2 英寸 400×300 黑白红黄，JD79668
- 电池检测：`BAT_DET=GPIO10`，硬件 1:2 分压，顶部状态栏显示百分比和电压
- 墨水屏：`SCK=GPIO4`、`MOSI=GPIO5`、`DC=GPIO7`、`CS=GPIO15`、`RST=GPIO6`、`BUSY=GPIO16`
- 按键：功能组上一组 `GPIO0(BOOT)`、下一组 `GPIO9`、组内上一页 `GPIO46`、组内下一页 `GPIO3`；50 ms 消抖、350 ms 冷却，按下确认后只执行一次；电源由外壳物理开关控制
- 功耗：电池供电，自动分阶段休眠。无按键或网页操作 **10 分钟**后进入浅睡；**30 分钟**后进入深睡（最省电）。浅睡和深睡都按「设置 → 全局刷新与心跳」的周期（默认 3 小时）自动拉取网络、天气、时间和余额数据，刷新完继续睡。睡眠时只有第 4 键（`IO3`，组内下一页）能唤醒网页；按键和网页真实操作会重置空闲计时。定时刷新只是设备内部唤醒，不计为用户操作，因此不会阻止 30 分钟转入深睡。阈值和全局刷新周期都在网页「设置」页；屏幕右侧竖排提示“睡眠时按第4键唤醒网页”
- 烧录：板载 USB Serial/JTAG，Windows 下通常显示为 `COMx`
- Telnet 串口桥：UART1 默认 `TX=GPIO43`、`RX=GPIO44`，TTL 3.3 V，必须共地

BUSY 极性按当前硬件实测采用“空闲低”。若屏幕批次或 FPC 不同，需要先核对实际 BUSY 电平，不能因为能编译就判断屏幕兼容。

## 编译与烧录

首次使用先创建仓库内 Python/PlatformIO 环境：

```powershell
.\setup.ps1
.\build.ps1
```

后续只运行：

```powershell
.\build.ps1
```

构建成功会生成 `.pio/build/esp32s3/firmware.bin`，并同步更新 `release/firmware.bin` 和 `release/yuanxi_full_16MB.bin`。

串口烧录：

```powershell
.\flash.ps1 -Port COM10
```

完全重刷 bootloader、分区表和应用：

```powershell
.\flash.ps1 -Port COM10 -Full
```

应用分区偏移是 `0x20000`。`platformio.ini` 已显式设置 `board_upload.offset_address = 0x20000`。设备曾经通过 OTA 启动时，`otadata` 会继续选择 OTA 槽，因此 `flash.ps1` 会同时写入 factory（`0x20000`）、`ota_0`（`0x320000`）和 `ota_1`（`0x620000`），避免出现“烧录成功但屏幕仍运行旧固件”。

`flash.ps1` 现在先构建，再用 esptool 直接写应用和两个 OTA 槽，不再使用 PlatformIO 默认 upload。原因是默认 upload 会把 `boot_app0.bin` 写到 `0xe000`，而本项目分区表中 NVS 占 `0x9000–0x15000`，会被覆盖并丢失 Wi‑Fi、低功耗等设置；本项目的 `otadata` 在 `0x15000`。

发布打包：

```powershell
.\package.ps1 -Version 1.3.0
```

会生成一个完整发布包 `dist/yuanxi-v1.3.0.zip`（源码、文档、许可证、`release/` 固件和完整镜像都在同一个压缩包里）以及对应的 `dist/SHA256SUMS.txt`。上传 GitHub/AT/立创时只需要上传这一个 zip。

## 当前网页功能

默认用户名 `admin`，默认密码 `yuanxi`。设备连上路由器后可访问：

```text
http://<设备IP>/
http://yuanxi-XXXX.local/
```

配网失败时启动热点：

```text
SSID: Yuanxi-XXXX
密码: yuanxi1234
地址: http://192.168.4.1/
```

网页包含九个标签页，顶部“场景”下拉可临时强制天气主题，“天气主题”徽标会显示当前生效主题（雨/雪/风/晴/阴/晴夜）：

- 概览：Wi‑Fi、RSSI、信道、互联网延迟、NTP、Heap、PSRAM、屏幕状态和事件日志
- 天气与空气：Open‑Meteo 当前天气、7 天预报、日出日落、UV、AQI、PM2.5、PM10、臭氧、城市搜索和 IP 定位
- 日历：公历、农历、24 节气、传统节日、法定节假日和调休补班；网页与墨水屏共用固件算法
- 网络诊断：Wi‑Fi 扫描、信道/RSSI、网络心跳、DNS 解析、百度 TCP 80 和延迟曲线；监测周期已统一到“设置 → 全局刷新与心跳”
- 系统信息：ESP32-S3 芯片型号、版本、核心和频率、复位原因、Heap/PSRAM 占用、应用分区与 Flash 占用、芯片温度、Wi‑Fi 信号质量、MAC/BSSID、IP/DNS、屏幕刷新状态和任务栈余量
- 屏幕：14 个墨水屏页面切换、真实设备显存预览、位置来源、最长 12 小时轮播停留、立即刷新
- AI 额度：DeepSeek API 余额、赠送余额、充值余额、API Key 保存；刷新跟随“全局刷新与心跳”（外部接口不低于 1 小时），也可手动立即刷新
- 音乐与电台：Radio Browser 国内电台、网易云快速搜索、官方播放器、歌词获取与手动编辑
- 设置：Wi‑Fi、管理员凭据、MQTT/Home Assistant、UART 波特率、Telnet 状态、配置备份恢复、重启、固件 OTA，以及 **全局刷新与心跳** 和 **低功耗休眠**（浅睡/深睡阈值）

网页和设备墨水屏的顶部状态栏都会显示电池电量与电压。当前官方 4.2 寸硬件的 TP4054 `CHRG` 未默认连接 MCU，因此充电状态只在定义可选充电检测 GPIO 后显示；电量和电压不受影响。

网页主题默认自动：雨、雪、晴、阴由 WMO 天气码决定，大风由风速/阵风阈值触发；设备 `/api/status` 同时返回 `weatherCode`、`weatherWind`、`weatherGust`、`weatherIsDay`，浏览器直连 Open‑Meteo 失败时会自动回退到设备缓存的天气数据。晴天和晴夜还会依据 Open‑Meteo 的日出/日落时间每 30 秒检查一次，白天自动用太阳、夜晚自动用月牙。顶部“场景”下拉可临时强制雨、雪、大风、晴天、阴天或晴夜，手动场景立即生效并在 **1 小时**后自动恢复自动模式，手动选择和到期时间会存入 `localStorage`，避免忘记切回导致天气与主题不匹配。太阳、月亮、云团、风线和雨滴使用内联的 Weatheo 卡通图标（MIT），雪花使用 Twemoji（CC-BY 4.0）；雨滴/雪花由 Canvas 粒子层绘制并覆盖在内容上方，云朵是半透明漂移层。所有素材均已嵌入固件网页，不需要外部 CDN；动效层不拦截鼠标操作，并在 `prefers-reduced-motion` 下关闭动画。

## 墨水屏页面

墨水屏共 14 页，网页和四个实体按键都可切换：

| # | 页面 | 内容 |
|---|---|---|
| 0 | 总览 | 时间、日期、天气、温度、RSSI、互联网、信道 |
| 1 | 实时天气 | 体感、湿度、风速、阵风、今日温度区间、降水、UV、日照 |
| 2 | 今日概览 | 日出、日落、白昼、UV、空气质量、PM2.5、PM10、臭氧 |
| 3 | 日历 | 月历、农历、24 节气、传统节日、法定假日、调休补班 |
| 4 | 网络状态 | SSID、IP、网关、互联网和网关延迟 |
| 5 | DNS / TCP | 同一目标的 DNS 解析延迟、TCP 连接延迟、IP 和端口 |
| 6 | 信号与信道 | RSSI、质量、信道和 1–13 信道占用柱状图 |
| 7 | 附近 Wi-Fi | 最近一次网页扫描的 8 个最强网络 |
| 8 | 系统信息 | 芯片、核心/频率、Heap/PSRAM、应用与 Flash 占用、温度、运行时间、信号质量、延迟和健康检查 |
| 9 | 公网信息 | 公网 IP、运营商、IP 定位、经纬度 |
| 10 | 未来 7 天 | 每日天气图标、高低温、降水概率 |
| 11 | 音乐与点歌 | 当前歌曲/电台、歌手、歌词页数和网页入口 |
| 12 | 歌词 | 双列每页 20 行，支持网页推送和上一页/下一页 |
| 13 | DeepSeek 余额 | 可用余额、赠送余额、充值余额、账户状态和更新时间 |

实体键按两层导航：上方两键切换功能组（总览、天气、日历、网络、系统、音乐、AI），下方两键切换当前组内页面。停留在歌词页时，下方两键用于翻歌词而不是切换屏幕页面；到第一页或最后一页会停住。网页推送会携带当前预览页码，推送后墨水屏显示同一页。

四色屏使用稳定全刷。固件优先等待 BUSY，若 BUSY 始终不产生有效忙状态则回退到 14 秒定时等待；网页状态会显示 `panelBusyHealthy` 与最近一次刷新耗时，便于判断接线或屏幕批次问题。

## 音乐与歌词说明

电子纸和 ESP32‑S3 没有音频功放/扬声器链路，因此音频仍在手机或电脑浏览器中播放。固件负责：

- 提供歌曲/电台搜索和官方播放器页面
- 获取、清理并缓存歌词
- 将标题、歌手和歌词通过 `/api/media` 持久化到 NVS
- 在墨水屏上分页显示歌词

这避免了把几分钟的音频流塞进 400×300 单色帧缓冲，也不会伪造电子纸无法实现的秒级滚动动画。

开源包**不包含私人网易云搜索云函数或代理地址**。需要在“音乐与电台 → 网易云搜索代理（自建）”填写自己部署的代理（支持 `/search` 和 `/lyric`），地址只保存在当前浏览器，保存后输入框隐藏；留空时搜索会打开网易云官方页面。开发和打包时不要把个人代理写进源码，`tools/check_release_privacy.ps1` 会在打包前拒绝包含硬编码云函数地址的发布包。

## DeepSeek 余额

网页“AI 额度”页可配置 DeepSeek API Base 和 API Key，余额刷新统一跟随“设置 → 全局刷新与心跳”（外部接口不低于 1 小时），不再有独立的刷新周期设置。墨水屏会显示：

- 可用总余额
- 未过期赠送余额
- 充值余额
- 账户是否可用
- 最近更新时间

默认请求 DeepSeek 官方 `GET /user/balance`，响应格式参考官方 API 文档。API Key 保存在设备 NVS，网页读取接口只返回“是否已保存”，不会返回完整 Key。当前为局域网 Basic Auth 保护，未额外做硬件级密钥加密。

## MQTT

启用后自动连接配置的 Broker，并发布 `mqttBase/state` 与 `mqttBase/status`。Home Assistant Discovery 包含：

- 互联网和网关在线状态
- RSSI、互联网延迟、网关延迟
- 运行时间、Heap、PSRAM
- 天气温度、湿度、AQI
- 当前屏幕页面和刷新次数

Discovery 前缀默认为 `homeassistant`，也可以配置为自己使用的主题前缀。

## Telnet 串口桥

连接：

```text
telnet <设备IP> 23
```

使用网页管理员用户名和密码认证。认证后透明桥接 UART1。默认引脚是 GPIO43/44；只有硬件上能接触到这两个焊盘/排针时，串口桥才有外部接线意义。该桥接是明文协议，只应在可信局域网使用。

## 低功耗与休眠

固件采用分阶段自动休眠，阈值在网页“设置 → 低功耗休眠”中调整：

- **0–10 分钟**：保持常在线；
- **10 分钟无操作**：进入浅睡。Wi‑Fi 仍保持关联，但关闭 Wi‑Fi 自动唤醒，网页请求不会自己把设备叫醒；
- **30 分钟无操作**：进入深睡。Wi‑Fi 和 USB PHY 关闭，功耗最低；
- 浅睡和深睡都按“设置 → 全局刷新与心跳”的周期（默认 3 小时）定时醒来，拉取网络、天气、时间、AI 余额等数据，刷新完成后继续休眠；
- 定时刷新只是设备内部唤醒，**不会重置空闲计时**，所以到 30 分钟仍会正常转入深睡；
- 睡眠时只有**第 4 个按键（IO3 / 组内下一页）**能唤醒网页；唤醒后进入常在线状态，10 分钟无操作再重新浅睡；
- 屏幕右侧竖排提示“睡眠时按第4键唤醒网页”。

浅睡/深睡阈值和全局刷新周期都保存在 NVS，重启和普通应用烧录不会丢失。完整烧录镜像 `yuanxi_full_16MB.bin` 会覆盖 NVS，需要保留配置时请使用 `firmware.bin`。

## OTA

网页“设置 → 固件 OTA 升级”上传 PlatformIO 生成的：

```text
.pio/build/esp32s3/firmware.bin
```

分区表保留 factory 和两个 3 MB OTA 槽位。不要上传合并整包 `yuanxi_full_16MB.bin` 作为 OTA 应用，否则镜像尺寸会超过单个应用槽。

## 主要 API

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/api/status` | 完整运行状态、网络历史、屏幕、MQTT、Telnet、媒体状态 |
| GET | `/api/panel/frame` | 当前 400×300 黑/红/黄三平面真机显存帧 |
| GET | `/api/public-ip` | 公网 IP 与 IP 定位 |
| GET | `/api/calendar?year=&month=` | 固件统一计算的农历、节气、节假日和调休 |
| GET | `/api/scan` | Wi‑Fi 扫描结果并同步到墨水屏缓存 |
| GET | `/api/tool?host=&port=` | DNS + TCP 诊断 |
| GET | `/api/events` | 最近 20 条事件 |
| GET/POST | `/api/media` | 读取或推送歌曲、歌手、歌词 |
| POST | `/api/media/page` | 切换墨水屏歌词页 |
| POST | `/api/page` | 切换墨水屏页面 0–13 |
| POST | `/api/panel` | 保存位置、轮播间隔和自动轮播 |
| POST | `/api/monitor` | 设置全局刷新/心跳周期（10–86400 秒） |
| GET/POST | `/api/power` | 读取或保存低功耗阈值（浅睡/深睡）和休眠配置 |
| POST | `/api/refresh` | 立即刷新当前页面 |
| GET/POST | `/api/ai/quota`、`/api/ai/config` | 读取或保存 DeepSeek 余额配置 |
| POST | `/api/ai/refresh` | 请求后台刷新 DeepSeek 余额 |
| POST | `/api/ota` | 上传应用固件 |
| POST | `/api/config` | 保存 Wi‑Fi 并测试连接 |
| POST | `/api/settings` | MQTT、UART 等集成设置 |
| POST | `/api/admin` | 修改管理员凭据 |
| GET/POST | `/api/backup`、`/api/restore` | 配置备份和恢复 |

除认证挑战本身外，所有 API 都要求 HTTP Basic Auth。

## 日历数据

农历表覆盖 1900–2100。24 节气使用标准分钟偏移算法。法定节假日与调休表来自 `chinese-days` 数据集，覆盖 2004–2026；超出范围仍显示农历和节气，但不会伪造法定假日。

重新生成节假日表：

```powershell
.\tools\generate_chinese_holidays.ps1
```

## 字库

屏幕文字直接使用 `lib/official_epd/` 内随固件编译的开源位图字体；大号时钟、
温度、RSSI、DNS/TCP 时延和余额数字由项目内 5×7 数字字形按整数倍缩放绘制。
公开源码不包含用 Windows 系统字体生成的无关字体缓存。

不要用微软雅黑、宋体、Consolas 等系统字体生成并公开新的固件字库，除非已经确认
字体许可允许嵌入和再分发。

## 已知边界

- 四色墨水屏只能稳定全刷，单次约 15–25 秒，不适合秒级动画。
- 设备不播放音乐音频，音频由浏览器输出；墨水屏展示当前歌曲和歌词。
- 网易云快速搜索需要用户自建代理并在网页中填写；开源包不包含私人云函数，失败时回退到官方搜索页或手动粘贴歌词。
- Open‑Meteo 和 IP 定位需要设备能直接访问公网，不能依赖电脑上的 Clash 代理。
- 自动轮播和页面切换在刷新期间会合并请求，不会在旧帧尚未完成时强行覆盖。
- 刷屏约需 15–25 秒；这段时间的连续按键会合并为最后一次操作，避免一次连按跨过多个页面。
- 网页层使用 ESP-IDF 原生 `httpd`，最多同时处理 7 个连接，并启用 LRU 空闲连接回收、5 秒接收超时和 3 秒发送超时。
- 按键在稳定按下后立即入队，长按不会关机，也不会重复触发；`/api/status` 的 `buttonPresses`、`buttonQueued`、`buttonDropped` 可用于区分触点、消抖和执行队列问题。
- BUSY 若一直不进入忙状态，固件会使用定时回退；这表示电气握手异常，页面仍可能正常显示，但建议检查 FPC 和 GPIO16。

## 工作区结构

```text
esp32s3/
├─ boards/                     自定义 N16R8/OPI PSRAM 板卡定义
├─ src/
│  ├─ main.cpp                启动流程
│  ├─ official_epd_adapter.*  JD79668 官方驱动适配
│  ├─ canvas.*                Canvas 到官方 fb_t 渲染适配
│  ├─ ui.*                    14 个墨水屏页面
│  ├─ ai_quota.*              DeepSeek 余额查询与页面状态
│  ├─ web_console.*           HTTP/API/OTA/扫描/渲染任务
│  ├─ httpd_compat.*          ESP-IDF httpd 多连接适配层
│  ├─ web_ui.h                内嵌网页控制台
│  ├─ weather.*               Open‑Meteo、AQI、公网定位
│  ├─ chinese_calendar.*      农历、节气、法定假日
│  ├─ mqtt_bridge.*           MQTT 与 Home Assistant
│  ├─ serial_bridge.*         Telnet/UART 桥
│  ├─ power_manager.*         低功耗分阶段休眠与唤醒
│  ├─ version.h               发布版本号
│  └─ media_store.*           歌曲与歌词持久化
├─ lib/official_epd/          上游 EPD 驱动、字库与天气图标（按原许可证保留）
├─ tools/                      节假日生成、帧渲染和网页检查
├─ docs/                       新手文档、技术文档、截图和许可证
├─ release/                    固件、完整镜像与发布说明
├─ artifacts/                  本地调试产物（不发布）
├─ third_party/reference/      上游仓库本地快照（不发布）
├─ setup.ps1                   创建本地 Python / PlatformIO 环境
├─ platformio.ini
├─ partitions.csv
├─ build.ps1
├─ flash.ps1
└─ LICENSE / NOTICE.md
```

## 已完成的自动检查

- PlatformIO 完全重新编译通过
- 应用大小约 2.53 MiB，占 3 MB factory 槽约 84%
- Web UI JavaScript 语法和 API 路由检查通过
- 独立网页演示生成通过，所有截图基于脱敏示例数据
- 实机启动、Wi‑Fi、状态 API、日历 API、屏幕刷新任务和配置持久化已验证
- 14 个墨水屏页面均通过真实四色显存截图复核，重点检查文字遮挡、符号缺失和卡片重叠
- 网页端完整检查概览、天气、日历、网络、系统、屏幕、音乐、AI 和设置页布局
- factory 与两个 OTA 应用槽同步写入，启动分区不再依赖 `otadata` 的历史选择

最终产物：

```text
firmware.bin              2,649,664 bytes
SHA256 010B2285375A8D205E4130B6F3D1AF76BD4215180F6DAACA265CB18064732115

yuanxi_full_16MB.bin      2,780,736 bytes
SHA256 1AD562CB69586EE8D138FAF50F5FE7089FCC3C7C43A2A8042006756A95AC80E7
```

## 项目归属与第三方组件

- 软件研发：会咬鸢的风（hyydf）
- 固件项目：鸢息（Yuanxi）墨水屏
- 硬件平台：喵哎 MiaooAim ESP32‑S3 4.2 英寸四色墨水屏
- 应用层、网页控制台、墨水屏页面和业务功能：独立研发实现
- 上游组件：EPD 驱动、`fb_render`、字库和 qweather 天气图标保留在 `lib/official_epd/`，其 PolyForm Noncommercial 许可和版权声明继续有效
- 单纯使用喵哎硬件平台本身不触发其软件许可；但当前发布包包含上述上游软件源码，因此这些文件及衍生分发继续受其许可证约束

本固件不代表喵哎官方版本；硬件产品来源与软件研发归属应分开理解。

完整声明见 [NOTICE.md](NOTICE.md)。本项目公开发布源码和免费固件属于非商业用途；
它不能替代喵哎或其他上游权利人的商业授权。

