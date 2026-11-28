# 第三方源码说明

真正参与编译的喵哎官方墨水屏源码已经放在：

```text
lib/official_epd/
```

该目录包含 JD79668 驱动、framebuffer、16 px 清晰字库、LXGW 位图字库、
Unifont 日历字库和 qweather 图标，并保留 `LICENSE.miaomiao` 与
`NOTICE.miaomiao.md`。公开源码包包含这些文件，因此复刻者不需要另行克隆喵哎
整个仓库也能直接编译。

`reference/` 仅用于本地对账，保存上游公开仓库和 ZIP 快照。它体积大、与
`lib/official_epd/` 内容重复，并且可能随上游更新而过期，因此默认不进入 Git
仓库和公开发布包。
