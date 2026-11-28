# 天气主题图标与图形许可

鸢息（Yuanxi）墨水屏网页的天气主题使用以下可再分发的图标资产。它们以内联 SVG data URI 的方式
嵌入 `src/web_ui.h`，不依赖外部 CDN，也不需要设备联网加载图片。

## Weatheo Icons

- 组件：Weatheo Icons（53 个动画/静态天气图标）
- 仓库：<https://github.com/weatheo-com/weatheo-icons>
- 许可：MIT License，Copyright (c) 2026 CODELIO (Weatheo)
- 本项目的用法：
  - `clear-day.svg`：晴天太阳
  - `clear-night.svg`：晴夜月亮与星点
  - `cloudy.svg`、`overcast.svg`：阴天云朵
  - `rain.svg`、`snow.svg`：雨/雪云团
  - `wind.svg`：大风线条
  - `raindrop.svg`：雨滴粒子
- 修改：仅通过 CSS 调整尺寸、透明度、位置与漂移，并在 Canvas 中复用为粒子纹理；
  SVG 内部动画在 `prefers-reduced-motion` 下由上游样式自动关闭。
- 完整 MIT 文本：`weatheo-icons-MIT.txt`

## Twemoji 雪花

- 图形：Twemoji `2744.svg`（雪花）
- 仓库：<https://github.com/jdecked/twemoji>
- 许可：CC-BY 4.0，Copyright Twitter, Inc and other contributors
- 本项目的用法：以内联 SVG 作为 Canvas 雪花粒子纹理，按不同大小旋转和淡入淡出。
- 完整 CC-BY 4.0 文本：`twemoji-CC-BY-4.0.txt`

以上资产的许可与本项目整体的 PolyForm Noncommercial 许可相互独立；再分发时请保留
本页、对应许可文本和原始项目链接。Weatheo 与 Twemoji 的版权人均未对本项目背书。