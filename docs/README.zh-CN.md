<div align="center">

# SYBR — Save Your Bluetooth Remotes

**专为 M5Stack Cardputer ADV 打造的独立蓝牙 BLE HID 遥控器克隆与模拟工具**

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*，保存你的蓝牙遥控器）可以将 **M5Stack Cardputer ADV**（`ESP32-S3FN8`）变成一台独立的低功耗蓝牙（BLE）HID 遥控器克隆与多设备模拟神器 —— 纯 **NimBLE 2.x** 实现（不含任何红外功能）。

你可以直接学习实体蓝牙电视/机顶盒遥控器（如 Android TV、Google TV / Chromecast、Fire TV、ONN 以及免配对 BLE 翻页器/遥控器）的按键，将其绑定到 Cardputer ADV 键盘的任意按键上，并为每份遥控器配置独立的蓝牙 MAC 地址，实现一机控制多台互不干扰的蓝牙设备。

---

## 界面截图（支持机内一键截屏）

> SYBR 内置像素级截屏功能！在**任意界面**按下 **`Fn + P`**，即可将当前 `240×135` 的屏幕无损保存为 `.bmp` 图片到 microSD 卡的 `/sybr/screenshots/` 目录（未插卡时保存至内部 LittleFS）。随后可在电脑上运行脚本无损放大 3 倍为高清 PNG：
> ```bash
> python scripts/upscale_screenshots.py E:\sybr\screenshots docs\images 3
> ```
> <!-- 将转换后的截图放入 docs/images/ 后，可取消下方注释展示：
> | 主菜单 | 学习模式 | 模拟模式 |
> | :---: | :---: | :---: |
> | ![主菜单](images/sybr_001.png) | ![学习模式](images/sybr_002.png) | ![模拟模式](images/sybr_003.png) |
> -->

---

## 核心功能

- **模式 1 — 学习遥控器（BLE Central 主机模式）：**
  - 扫描附近 BLE 设备（优先置顶显示广播 HID 服务 `0x1812` 的设备，并按信号强度 RSSI 排序）。
  - **自适应加密兼容：** 连接后自动尝试 Chromecast / Fire TV / ONN 所需的 `"Just Works"` 配对加密（`secureConnection()`）；若目标遥控器无需加密，会自动降级并继续读取 GATT 特征与订阅通知，不中断学习流程。
  - 完整抓取设备名称、Appearance、厂商自定义数据、PnP ID（`0x2A50`）、完整 HID 报告描述符 Report Map（`0x2A4B`），以及所有 HID Input Report 特征（`0x2A4D` + `0x2908` Report ID）。
  - 交互式按键录制循环：按一下实体遥控器按键 -> 输入按钮名称 -> 按下你想绑定的 Cardputer 按键。
- **模式 2 — 模拟遥控器（BLE Peripheral 从机模式）：**
  - 仅暴露标准的 HID（`0x1812`）、设备信息（`0x180A`）和电池（`0x180F`）服务，自动剔除容易导致电视端配对失败的厂商私有语音/OTA 服务。
  - 内置 **Standard HID Fallback** 通用标准配置（标准键盘 + 多媒体 Consumer Control），适合直接通过 Fire TV 等设备的“其他蓝牙设备”菜单配对。
  - 针对 Android TV / 电视盒子深度优化配对兼容性（预填充初始 Input 报告、补全 Output/Feature 报告、主动发起安全请求与连接参数协商）。
  - 双操控视图（按 **`OPT`** 实时切换）：
    - **`[KEYS]` 快捷键模式：** 直接按绑定的 Cardputer 按键发送按下报文，松开时自动补发全零释放报文。
    - **`[LIST]` 列表模式：** 用上下方向键浏览全部已学按钮并按 **`Enter`** 触发（未绑定快捷键的冷门按键也能随时点按）。
- **多设备隔离（每份配置独立 Static Random MAC）：**
  - 每份遥控器配置都会在本地 ESP32 NVS 中分配并持久保存一个专属的**静态随机蓝牙 MAC 地址（Static Random MAC）**。
  - 当你从“客厅电视”切换到“卧室机顶盒”配置时，Cardputer ADV 的蓝牙身份随之切换，已配对的电视盒 A 不会在后台误连抢占当前会话。
- **分享配置文件不泄露隐私：**
  - 导出的 `/sybr/remotes/*.json` 配置文件中**不包含任何 MAC 地址和配对密钥（Bond Keys）**。
  - 将你的 `.json` 遥控器配置分享给他人后，对方的 Cardputer ADV 会在本地自动生成全新的静态随机 MAC 并独立配对。
- **机内全功能编辑与排序（`Tab` 操作菜单）：**
  - **重新映射按键（Remap Key）：** 随时修改任意按钮绑定的 Cardputer 按键（支持在配置文件列表中按 `Tab` 离线编辑）。
  - **重命名按钮（Rename Button）：** 配合 **`Aa`**（Shift）与 **`Tab` / `Fn+Aa`**（**CAPS 大写锁定**）轻松输入大小写名称。
  - **自由调整顺序：** 支持按钮上移 / 下移、按字母 `A–Z` 排序、按添加顺序排序；遥控器列表按 **`S`** 可在 `A–Z` 与 `Last Changed（最近修改）` 间切换。
  - **独立解绑：** 长按 **`Fn + Backspace`（3 秒）** 或在菜单中选择“解绑当前配置 / 更换新 MAC 并解绑”，不会影响其他遥控器的配对状态。
- **存储与自动迁移：**
  - 优先使用 **microSD 卡**（`/sybr/remotes/*.json`，引脚 `SCK=40, MISO=39, MOSI=14, CS=12`），未插卡时自动回退到内置 **LittleFS**。
  - 首次启动会自动将旧版 `/remotebox/remotes/*.json` 与 NVS MAC/配对数据无缝迁移至 `/sybr/`，无需重新学习或重新配对。

---

## 硬件要求

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A，8 MB Flash）
- 可选：**FAT32 格式 microSD 卡**（推荐用于导出 JSON 配置文件与保存截图；不插卡也可直接使用内置 LittleFS）
- USB-C 数据线（仅在通过电脑直接烧录时使用；使用 Launcher 则可纯 SD 卡/OTA 安装）

---

## 普通用户快速上手（3 种安装方式）

### 方式一：通过 Cardputer-Adv Launcher / M5Launcher 安装（最简单，无需电脑线刷）
如果你的 Cardputer ADV 已经安装了 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 页面下载 **`SYBR-CardputerADV-Launcher.bin`**。
2. 将该 `.bin` 文件复制到 microSD 卡（如 `/apps/` 目录或根目录），或在 Launcher 的固件目录（Catalog）上线后直接 OTA 安装。
3. 插入 microSD 卡开机进入 Launcher，选中 `SYBR-CardputerADV-Launcher.bin` 即可直接启动！

### 方式二：网页刷机工具 / `esptool` 整包烧录（独立固件安装）
如果你没有使用 Launcher，希望直接将 SYBR 刷入设备：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 页面下载 **`SYBR-CardputerADV-Merged-8MB.bin`**。
2. 让 Cardputer ADV 进入 **下载模式（Download Mode）**：
   - 将电源开关拨到 **OFF** -> 按住机身 **`G0`** 按键不放 -> 将电源开关拨回 **ON** -> 松开 **`G0`** 按键。
3. 打开浏览器刷机工具 [ESPTool-JS](https://espressif.github.io/esptool-js/)（选择串口，写入地址填 **`0x0`**，刷入 `SYBR-CardputerADV-Merged-8MB.bin`），或者使用命令行：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-CardputerADV-Merged-8MB.bin
   ```
4. 烧录完成后重启或拨动电源开关即可使用。

### 方式三：使用 PlatformIO 从源码编译
```bash
git clone https://github.com/tmeng94/SYBR.git
cd SYBR
pio run -t upload
pio device monitor -b 115200
```

---

## 分步使用教程

### 1. 克隆实体蓝牙遥控器（模式 1：Learn Remote）
1. 将你的实体电视遥控器进入**蓝牙配对模式**（具体按键请参考遥控器说明，通常为同时长按 `Home + Back` 或 `左键 + 菜单键` 数秒直到指示灯闪烁）。
2. 在 SYBR 主菜单按 **`1`**（或选中 **1. Learn Remote** 按回车）。
3. 扫描完成后（支持 HID `0x1812` 的设备会排在最前面），用 **`Up (;) / Down (.)`** 选中你的遥控器并按 **`Enter`**。
4. SYBR 会自动连接、尝试 `"Just Works"` 配对加密（若实体遥控器未加密则自动跳过并继续），然后读取完整 HID Report Map。
5. 出现提示 *"Press a button on the real remote..."* 时：
   - 按一下实体遥控器上的目标按键；
   - 在 Cardputer 键盘上输入按钮名称（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 为临时大写，按 **`Tab` / `Fn+Aa`** 切换大写锁定 `[CAPS]`），按 **`Enter`** 确认；
   - 按下你想绑定到该功能的 Cardputer 键盘按键（例如方向上 `;`、`Enter`、`Backspace` 等）；
   - 重复以上步骤录制所有需要的按键。
6. 全部录完后按 **`Fn + S`**，输入遥控器配置名称（如 `LivingRoomTV`）并按 **`Enter`** 保存。

### 2. 模拟遥控器并与电视配对（模式 2：Emulate Remote）
1. 在主菜单按 **`2`**（或选中 **2. Emulate Remote**）。
2. 选择刚刚保存的配置文件（或选择内置 **Standard HID Fallback**），按 **`Enter`** 启动模拟。
3. 在电视 / 机顶盒 / 手机 / 电脑的蓝牙设置中搜索并配对新设备。
4. 当屏幕状态栏显示 **`Bonded`** 和 **`Enc`** 后，即可在 **`[KEYS]`** 模式下直接按键遥控，或按 **`OPT`** 切换到 **`[LIST]`** 列表模式按回车触发任意按键。

> **小技巧：** 在配置文件列表界面直接按 **`Tab`**，无需启动蓝牙广播即可离线修改绑定键位、重命名或调整按钮顺序。

### 3. 编辑、排序与隔离多台设备
- 在模拟界面按 **`Tab`**（或 **`Fn + Tab`**）可打开 **Actions 菜单**：
  - **Remap Key：** 重新绑定按钮对应的 Cardputer 按键。
  - **Rename Button：** 修改按钮显示名称（支持大小写）。
  - **Move Button Up / Down / Sort A–Z / Sort Last Added：** 调整按钮排序。
  - **Unpair This Profile / New MAC & Unpair：** 仅清除当前配置的配对或生成全新随机 MAC（遇到电视端缓存异常时非常有用）。
  - **Clear ALL Bonds：** 清空 NVS 中保存的所有 SYBR 蓝牙配对记录。
- 在配置文件列表界面按 **`S`**，可在 **按字母 A–Z** 与 **按最近修改（Last Changed）** 之间切换排序。

---

## 快捷键速查表

| 适用界面 | 按键组合 | 功能说明 |
| :--- | :--- | :--- |
| **全局（任意页面）** | **`Fn + P`** | 截屏保存当前 `240×135` 画面至 `/sybr/screenshots/` |
| **主菜单** | **`1`** / **`2`** | 一键进入 学习模式 / 模拟模式 |
| **通用导航** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右 |
| **通用导航** | **`Enter`** / **`Esc (\`)`** | 确认 / 返回 |
| **文本输入框** | 按住 **`Aa`** | Shift（临时输入大写字母或符号） |
| **文本输入框** | **`Tab`** 或 **`Fn + Aa`** | 切换 **`[CAPS]`** 大写锁定 |
| **学习模式** | **`Fn + S`** | 保存当前录制的遥控器配置文件 |
| **学习模式** | **`Fn + Esc`** | 安全退出学习模式（彻底重置 BLE 状态） |
| **遥控器列表** | **`S`** | 切换排序方式（`A–Z` / `最近修改`） |
| **遥控器列表** | **`Tab`** | 离线编辑该配置文件的按键映射与顺序 |
| **模拟模式** | **`OPT`** | 切换 **`[KEYS]`（快捷键）** 与 **`[LIST]`（列表）** 模式 |
| **模拟模式** | **`Tab`** 或 **`Fn + Tab`** | 打开操作菜单（重映射、改名、排序、换 MAC、帮助） |
| **模拟模式** | 长按 **`Fn + Bksp`**（3 秒） | 仅解绑当前配置并重新进入配对状态 |
| **模拟模式** | **`Fn + Esc`** | 断开连接并返回遥控器列表 |

---

## 常见问题排查

- **电视盒子首次配对卡住（如部分 Android TV / Fire TV）：**
  SYBR 已内置主动安全请求、连接参数协商及初始全零 HID 报告，能直接完成绝大多数电视盒的首次配对。若个别设备首次仍卡在配对中，可按一次 **`Fn + Esc`** 退出并重新进入该配置，或在菜单中选择 **New MAC & Unpair** 更换新 MAC（同时记得先在电视蓝牙列表中移除旧配对项）。
- **电脑端无法上传固件：**
  请按步骤进入 **下载模式**：电源拨至 **OFF** -> 按住 **`G0`** -> 电源拨至 **ON** -> 松开 **`G0`**，然后再执行烧录。
- **如何查看串口调试日志：**
  通过 USB-C 连接电脑并打开串口监视器，波特率 **`115200`**（建议关闭 DTR/RTS），可实时查看 NimBLE 配对、加密、HID 报文与截屏日志。

---

## Cardputer-Adv Launcher 固件目录集成

关于发布二进制格式说明及提交至 bmorcelli Launcher 固件目录的步骤，请参阅 [Launcher Catalog 指南](LAUNCHER_CATALOG.md)。

## 开源协议

本项目基于 [MIT License](../LICENSE) 开源。Copyright (c) 2026 Te Meng.
