# 🔋 BatteryMonitor（任务栏显示无线设备电量）

把无线鼠标、耳机、键盘、手柄的电量，直接显示在 Windows 任务栏右下角。不用打开厂商软件，不用装驱动。

> 免驱动 · 小米 / VXE 国产配色默认开启 · 完全免费 · 设备数据不上传

[⬇️ 下载最新版](https://github.com/HongBing5/battery-monitor/releases/latest) · [📝 更新记录](CHANGELOG.md) · [💬 反馈 / 打赏](https://ifdian.net/a/hongbing5)

当前版本：**v1.0.9-hb9** ｜ Windows 🪟 ｜ GPL-3.0 开源协议

![任务栏显示效果](docs/screenshot.png)

---

## ✨ 它能做什么

- 🖥️ **任务栏直显**：右下角显示 `🎧 30%  🖱 93%`，自动跟随系统深色 / 浅色模式
- 🎨 **品牌配色**：小米橙、VXE 青绿、Razer 绿、Logitech 蓝等，默认开启
- 🔴 **电量提醒**：≤15% 变红；充电时旁边出现蓝色 ⚡；休眠时灰色显示最后一次电量
- 🏷️ **同类区分**：同品牌有多个设备时显示角标 —— VXE 显示「VXE」、小米显示「小米」，其他品牌优先用型号（PRO / MCH / ROG）
- 🌏 **中文界面**：跟随 Windows 系统语言，也可在菜单「语言」里手动切换
- 🆕 **更新提醒**：发现新版本时，托盘菜单变为「发现新版本 · 点击下载」并弹一次气泡（hb8 起支持）

**右键点击**任务栏上的电量数字，可以隐藏单个设备、切换显示方式、立即刷新、设置开机启动或退出。

---

## 📥 下载与安装

打开 [Releases 下载页](https://github.com/HongBing5/battery-monitor/releases/latest)，找到最新版本（标有 **Latest**）：

| 下载文件 | 用法 |
|---|---|
| `BatteryMonitor-HB-Setup-...exe` | 双击运行，一路「下一步」；不需要管理员权限，直接覆盖安装也不丢设置 |
| `BatteryMonitor-HB-...-portable.zip` | 解压后运行 `WirelessBattery.exe`，免安装 |

> Windows 提示「已保护你的电脑」时，点 **更多信息 → 仍要运行**。程序未做代码签名，这是正常提示，不是病毒。

---

## 🔌 支持哪些设备

- **常见品牌**：Logitech、Razer、SteelSeries、Corsair、HyperX、小米、VXE、ROG、JBL、Jabra、PlayStation / Xbox 手柄等
- **迈从 V9 Pro 耳机**（`291D:385D`）、**A5 V2 Ultra 鼠标**（`3837:100C / 41E4:1101 / 1102`）已加入支持，欢迎实机反馈
- **HECATE G3M PRO**（`320F:706E / 706B`）已加入支持，欢迎实机反馈
- **任意蓝牙设备**：只要 Windows「设置 → 蓝牙和其他设备」里能看到电量，这里就能显示
- **耳机**：内置 HeadsetControl，支持大量型号

少数 2.4G 设备使用未公开的私有协议，暂时读不到电量。**蓝牙设备需要先连接 / 配对**：未连接时 Windows 没有电量数据，任务栏不会显示；连接后即可显示并套用品牌配色（例如小米 Air4 SE 显示橙色、VXE R1SE+ 显示青绿色）。

### 🔎 确认自己的设备能不能用

打开命令提示符，运行：

```
WirelessBattery.exe --list
```

会列出程序识别到的设备和电量。若列表里没有你的设备，可运行 `WirelessBattery.exe --dump` 导出 HID 信息一并反馈，便于补充适配。

---

## 🙋 常见问题

<details>
<summary>任务栏上没显示电量？</summary>

先确认 Windows 自己能看到该设备的电量。能看到却仍不显示，右键菜单选「反馈 / 请求新设备...」到爱发电动态评论区留言说明设备型号。
</details>

<details>
<summary>启动后设备要手动刷新才出现？</summary>

hb7 已修复：启动阶段按 3 / 7 / 15 秒轮询，托盘图标添加失败会自动重试。若仍复现，请反馈设备型号与 Windows 版本。
</details>

<details>
<summary>品牌颜色没生效？</summary>

右键菜单确认「品牌颜色」是开着的。如果以前手动关过，旧设置会覆盖新默认值，执行下面的命令清除后重启程序：

```
reg delete "HKCU\Software\WirelessBattery" /v BrandColors /f
```
</details>

<details>
<summary>Windows 11 看不到托盘图标？</summary>

新图标默认收在任务栏的 `^` 里，把它拖到任务栏，或到「设置 → 个性化 → 任务栏 → 其他系统托盘图标」中打开。
</details>

<details>
<summary>旧版本能收到更新提醒吗？</summary>

不能。更新检测逻辑写在程序内，hb7 及更早版本没有这个功能，需手动升级一次到 hb8；从 hb8 起，后续新版会自动提醒。检测仅在启动后向 GitHub 只读查询最新版本号，不上传设备或使用信息，网络失败时静默跳过。
</details>

---


## ☕ 赞赏与致谢

省下来的时间，可以留给更重要的事。欢迎请作者喝杯咖啡 ☕ —— [爱发电❤️](https://ifdian.net/a/hongbing5)

> 软件永久免费，打赏完全自愿，不影响任何功能。你的支持会用于后续维护、测试设备和新工具的开发 💛

感谢每一位反馈问题、提出建议和分享给朋友的人，工具因你们而更好 ⭐

---

## 📚 开发者资料

- 本维护版更新记录：[CHANGELOG.md](CHANGELOG.md)
- 完整设备清单、协议说明、编译方法与原项目致谢：[README.upstream.md](README.upstream.md)

> 本项目基于 [krisgfx9/Wireless-Device-Battery-Monitor](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) 修改，原项目仍在更新。本仓库主要面向中文用户，补充国内常见设备配色与使用说明。

---

## 📄 许可

GPL-3.0-or-later。可以自由使用、修改和分发，但基于本项目发布的版本也必须开源并采用同一许可证。

项目地址：[HongBing5/battery-monitor](https://github.com/HongBing5/battery-monitor) · Made with 💜 by HongBing
