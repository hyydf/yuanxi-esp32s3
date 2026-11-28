# 鸢息（Yuanxi）墨水屏烧录产物

当前版本：**1.3.0**

## 项目归属

- 软件研发：会咬鸢的风（hyydf）
- 固件项目：鸢息（Yuanxi）墨水屏
- 硬件平台：喵哎 MiaooAim ESP32-S3 4.2 英寸四色墨水屏
- 本固件不是喵哎官方软件
- 项目按 PolyForm Noncommercial License 1.0.0 发布，不得当作官方商业版本转售
- 重新分发时必须保留根目录 `LICENSE`、`NOTICE.md` 和
  `lib/official_epd/` 中的上游许可证

界面预览：[高清网页与墨水屏图册](../docs/03-界面图册.md)
无需设备体验网页：[独立网页演示](../docs/demo/yuanxi-web-demo.html)

## 应用 OTA 包

```text
firmware.bin
大小: 2,649,664 bytes
SHA256: 010B2285375A8D205E4130B6F3D1AF76BD4215180F6DAACA265CB18064732115
```

用途：

- 网页“固件 OTA 升级”
- `flash.ps1` 串口烧录（构建后写入 factory、`ota_0` 和 `ota_1`）
- 已明确从 factory 启动时，可直接写入 `0x20000`
- 若设备此前已从 OTA 槽启动，单独写 `0x20000` 可能仍启动旧镜像
- 不要把它写到 `0x0`

`flash.ps1` 不再使用 PlatformIO 默认 upload：默认 upload 会把 `boot_app0.bin` 写到 `0xe000`，覆盖本项目位于 `0x9000–0x15000` 的 NVS。当前脚本只写应用和两个 OTA 槽，Wi‑Fi、管理员密码、低功耗阈值等设置会保留。

## 完整烧录镜像

```text
yuanxi_full_16MB.bin
大小: 2,780,736 bytes
SHA256: 1AD562CB69586EE8D138FAF50F5FE7089FCC3C7C43A2A8042006756A95AC80E7
```

用途：

- 首次烧录或重建 bootloader/分区表
- esptool 从 `0x0000` 写入
- 完整镜像包含 NVS 区域的 `0xFF` 填充，会覆盖旧 Wi-Fi、密码、低功耗阈值和 API Key
- 需要保留 NVS 时使用 `firmware.bin` + 应用更新流程，不要写完整镜像

```powershell
.\flash.ps1 -Port COM10 -Full
```
