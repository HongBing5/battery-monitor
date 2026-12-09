# 外接设备电量显示（BatteryMonitor · HB 维护版）

把无线鼠标、耳机、键盘、手柄的电量，直接显示在 Windows 任务栏右下角。不用打开厂商软件，不用装驱动。

![任务栏显示效果](docs/screenshot.png)

> 这是基于 [krisgfx9/Wireless-Device-Battery-Monitor](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) 的 HongBing 维护版：新增了小米、VXE 品牌配色，并把品牌颜色改为默认开启。原项目仍在更新；本仓库主要面向中文用户，补充国内常见设备配色与使用说明。

## 下载与安装

1. 打开 [Releases 页面](https://github.com/HongBing5/battery-monitor/releases)，下载最新的 `BatteryMonitor-HB-Setup-...exe`。
2. 双击运行，一路点“下一步”即可。**不需要管理员权限**，也不需要先卸载旧版本——直接覆盖安装，设置不会丢。
3. 不想安装：下载 `BatteryMonitor-HB-...-portable.zip`，解压后运行 `WirelessBattery.exe`。

> 如果 Windows 提示“已保护你的电脑”，点 **更多信息 → 仍要运行**。程序没有做代码签名，这是正常提示。

## 它长什么样

- 任务栏右下角显示 `🎧 30%  🖱 93%`，自动跟随系统的深色 / 浅色模式。
- 品牌颜色默认开启：小米橙、VXE 青绿、Razer 绿、Logitech 蓝等。
- 电量 ≤15% 显示红色；充电时旁边出现蓝色 ⚡；设备休眠时显示灰色（最后一次已知电量）。
- 同类设备有多个时，图标角标会显示两三个字母或序号，方便区分；VXE 显示「VXE」，小米显示「小米」，其他品牌仍优先用设备名里的型号（如 PRO / MCH / ROG）。
- 界面支持简体中文，跟随 Windows 系统语言；也可以在菜单的“语言”里手动切换。

**右键点击**任务栏上的电量数字，可以隐藏单个设备、切换显示方式、立即刷新、设置开机启动或退出。

## 支持哪些设备

- **常见品牌**：Logitech、Razer、SteelSeries、Corsair、HyperX、小米、VXE、ROG、JBL、Jabra、PlayStation / Xbox 手柄等。
- **任意蓝牙设备**：只要 Windows 的“设置 → 蓝牙和其他设备”里能看到它的电量，这里就能显示。
- **耳机**：内置 HeadsetControl，支持大量型号。

少数 2.4G 设备使用未公开的私有协议，暂时读不到电量。**蓝牙设备需要先连接 / 配对**：未连接时 Windows 没有电量数据，任务栏不会显示；连接后即可显示并套用对应品牌配色（例如小米 Air4 SE 连接后显示橙色，VXE R1SE+ 显示青绿色）。

**想确认自己的设备能不能用**：打开命令提示符，运行

```
WirelessBattery.exe --list
```

会列出程序识别到的设备和电量。

## 常见问题

**任务栏上没显示电量？**
先确认 Windows 自己能看到该设备的电量；能看到却仍不显示，可右键菜单选择“反馈 / 请求新设备...”到爱发电动态评论区留言说明设备型号。

**品牌颜色没生效？**
右键菜单里确认“品牌颜色”是开着的。如果以前手动关过，旧设置会覆盖新默认值，执行下面的命令清除后重启程序：

```
reg delete "HKCU\Software\WirelessBattery" /v BrandColors /f
```

**Windows 11 看不到托盘图标？**
新图标默认收在任务栏的 `^` 里，把它拖到任务栏，或在“设置 → 个性化 → 任务栏 → 其他系统托盘图标”中打开。

## 支持本项目

本维护版完全免费、开源，打赏纯属自愿，**不影响任何功能**。如果它对你有用，可以通过 [爱发电](https://ifdian.net/a/hongbing5) 支持后续的维护和新设备适配——微信、支付宝都可以，也能单次自选金额，不必订阅。软件右键菜单里的「打赏支持...」会打开同一个页面。

## 本维护版更新内容

见 [CHANGELOG.md](CHANGELOG.md)。开发者资料（完整设备清单、协议说明、编译方法、原项目致谢）保留在 [README.upstream.md](README.upstream.md)。

## 致谢

本项目基于 [krisgfx9/Wireless-Device-Battery-Monitor](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) 修改。想了解原项目的完整设备清单、协议资料与贡献者名单，请访问原仓库或查看 [README.upstream.md](README.upstream.md)。

## 许可

GPL-3.0-or-later。可以自由使用、修改和分发，但基于本项目发布的版本也必须开源并采用同一许可证。
