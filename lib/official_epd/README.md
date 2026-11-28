# MiaooAim official rendering components

These files are derived from the MiaooAim `miaomiao` Gitee repository,
version 2.3.7, commit
`3899605202dcc85d5cf121224aa4e6d7a11f2e88`.

Vendored files:

- `src/epd_stub.c`, `src/epd.h`: JD79668/BWRY EPD driver and panel table
- `src/fb_render.c`, `src/fb_render.h`: official framebuffer renderer
- `src/font_data.h`: official LXGW bitmap font
- `src/ui_crisp_font.c`, `src/ui_crisp_font.h`,
  `src/calendar_font_data.h`: official crisp 16 px font and calendar glyphs
- `src/weather_icons_qw.c`, `src/weather_icons_qw.h`: qweather-icons v1.8.0
  bitmaps
- `src/font_ext.c`, `src/font_ext.h`: optional external MEF font support

Local adaptation:

- `src/font_ext.c` marks the optional `fontfs` partition unavailable after the
  first failed probe. Yuanxi uses the official built-in and crisp fonts in
  the application image and does not flash the optional font partition.

Required Notice: Copyright (c) 喵哎-MiaooAim
https://gitee.com/gxp666111/miaomiao

See `LICENSE.miaomiao` and `NOTICE.miaomiao.md`. The upstream project is
licensed under PolyForm Noncommercial License 1.0.0; modified firmware must not
be presented as an official MiaooAim release.
