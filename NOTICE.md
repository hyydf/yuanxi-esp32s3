# 鸢息（Yuanxi）墨水屏第三方组件与发布声明

## 项目归属

- 应用软件、网页控制台、墨水屏页面与业务功能：会咬鸢的风（hyydf）
- 固件项目：鸢息（Yuanxi）墨水屏
- 硬件平台：喵哎 MiaooAim ESP32-S3 4.2 英寸四色墨水屏

喵哎仅作为硬件兼容平台被提及。本项目是独立修改版，不是喵哎官方固件，也不代表喵哎官方认可或背书。

## 许可边界

项目内置的 `lib/official_epd/` 来自喵哎 `miaomiao` 仓库 2.3.7（commit
`3899605202dcc85d5cf121224aa4e6d7a11f2e88`），上游采用
**PolyForm Noncommercial License 1.0.0**。因此本仓库整体按同一非商业许可公开，
并不属于 OSI 定义下允许无限制商业使用的许可证。

公开分发时必须保留：

- 根目录 `LICENSE` 中的全部条款和 `Required Notice`；
- `lib/official_epd/LICENSE.miaomiao`；
- `lib/official_epd/NOTICE.miaomiao.md`；
- 本文件中的来源、修改说明和第三方声明；
- 网页底部的项目署名、喵哎 Gitee 源码链接和“非官方修改版”声明。

不得把修改版称为喵哎官方版本。商业量产、销售、收费服务或其他营利性使用需要分别取得相关权利人的授权。

单纯使用喵哎硬件平台本身不触发其软件许可；但本固件实际包含了
`lib/official_epd/` 中的上游驱动、framebuffer、字体和天气图标源码，因此这些文件及其
衍生分发继续受上游 PolyForm Noncommercial 1.0.0 约束。

## 随源码发布的第三方组件

| 组件 | 位置 | 许可 |
|---|---|---|
| MiaooAim EPD 驱动、framebuffer、字体和天气图标 | `lib/official_epd/` | PolyForm Noncommercial 1.0.0，详见该目录许可证 |
| GNU Unifont 16.0.02 位图派生数据 | `lib/official_epd/src/calendar_font_data.h` | GNU Unifont License / GPLv2+ font embedding exception |
| LXGW975YuanSC 位图派生数据 | `lib/official_epd/src/font_data.h` | SIL Open Font License 1.1 |
| qweather-icons v1.8.0 | `lib/official_epd/src/weather_icons_qw.c` | MIT |
| Weatheo Icons | `src/web_ui.h`（内联 SVG） | MIT |
| Twemoji 雪花 2744 | `src/web_ui.h`（内联 SVG） | CC-BY 4.0 |
| chinese-days 节假日数据 | `tools/data/chinese-days/` | MIT |
| ArduinoJson | PlatformIO 构建依赖 | MIT |
| PubSubClient | PlatformIO 构建依赖 | MIT |
| Arduino-ESP32 / ESP-IDF | PlatformIO 构建依赖 | LGPL-2.1 / Apache-2.0 等上游条款 |

完整许可文本和来源链接见 `docs/licenses/`。网页天气主题的 Weatheo Icons（MIT）和
Twemoji 雪花（CC-BY 4.0）来源与署名见 `docs/licenses/weather-assets.md`。

## 文档截图

`docs/images/` 中的网页截图已替换或遮挡真实 Wi-Fi、IP、MAC、位置、余额和默认
热点密码等现场数据，仅用于展示界面布局。截图中的“示例数据 · 已脱敏”标记不可移除后再声称是实际运行数据。

## 硬件设计

本仓库只发布软件及其编译所需的第三方源码，不重新分发喵哎 PCB、外壳或生产文件。
硬件设计使用、复制和再分发应以其原始立创开源硬件工程和仓库许可证为准。
