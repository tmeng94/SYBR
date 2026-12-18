<div align="center">

# SYBR — Save Your Bluetooth Remotes

**专为 M5Stack Cardputer ADV 打造的独立蓝牙 BLE HID 遥控器克隆与模拟工具**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*，保存你的蓝牙遥控器）可以将 **M5Stack Cardputer ADV**（`ESP32-S3FN8`）变成一台独立的低功耗蓝牙（BLE）遥控器克隆与多设备模拟工具 —— 纯 **NimBLE 2.x** 实现（不含任何红外功能）。

你可以直接学习实体蓝牙电视/机顶盒遥控器（如 Android TV、Google TV / Chromecast、Fire TV、ONN 以及蓝牙翻页器/遥控器）的按键，将其绑定到 Cardputer ADV 键盘的任意按键上，并为每份遥控器配置独立的蓝牙身份地址，实现一机控制多台互不干扰的蓝牙设备。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR 主界面" width="320" />
</p>

---

## 核心功能

- **模式 1 — 学习遥控器（BLE Central 主机模式）：**
  - 扫描附近蓝牙设备（优先置顶显示遥控器/HID 设备，并按信号强度排序）。
  - 自动匹配需要配对的遥控器，对免配对遥控器也可平滑继续识别，无需手动设置。
  - 完整记录遥控器按键报文并支持交互式学习：按一下实体遥控器按键 -> 输入按钮名称 -> 按下你想绑定的 Cardputer 按键。
- **模式 2 — 模拟遥控器（BLE Peripheral 从机模式）：**
  - 仅提供标准的蓝牙遥控器服务（自动过滤容易导致电视配对异常的厂商私有额外服务）。
  - 内置 **Standard HID Fallback** 通用标准配置（键盘 + 多媒体控制），适合通过 Fire TV 等设备的“其他蓝牙设备”菜单配对。
  - 针对 Android TV / Google TV / Fire TV 等设备优化快速连接与回连体验。
  - 双操控视图（按 **`OPT`** 实时切换）：
    - **`[KEYS]` 快捷键模式：** 直接按绑定的 Cardputer 按键触发操作，松开自动释放。
    - **`[LIST]` 列表模式：** 用上下方向键循环浏览全部已学按钮并按 **`Enter`** 触发（未绑定快捷键的按钮也可随时使用）。
- **多设备隔离（每份配置独立蓝牙地址）：**
  - 每份遥控器配置都会在本地设备上分配并保存一个专属的**静态随机蓝牙 MAC 地址**。
  - 当你从“客厅电视”切换到“卧室机顶盒”配置时，Cardputer ADV 的蓝牙身份随之切换，已配对的电视盒不会在后台误连抢占当前会话。
- **分享配置文件不泄露隐私：**
  - 导出的 `/sybr/remotes/*.json` 配置文件中**不包含任何 MAC 地址和配对密钥**。
  - 将 `.json` 遥控器配置分享给他人后，对方的 Cardputer ADV 会在本地自动生成全新的私有蓝牙地址并独立配对。
- **在 microSD 卡与内置 Flash 之间自由迁移配置：**
  - 统一列表同时读取并展示 **microSD 卡（`[SD]`）** 与 **内置 Flash（`[FL]`）** 中保存的全部遥控器配置。
  - 在配置文件列表按 **`m`**（或在 **`Tab`** 操作菜单中选择 **Move to Flash / Move to microSD**），即可在两处存储间安全迁移，且保留原有配对状态。
  - 内置 Flash 空间保护校验：迁入内置 Flash 前会自动预留安全剩余空间，防止在 **Cardputer-Adv Launcher** 等内置空间较小的环境下写满存储。
- **机内全功能编辑与首尾循环菜单：**
  - **重新映射按键（Remap Key）：** 随时修改任意按钮绑定的 Cardputer 按键（支持在配置文件列表中按 `Tab` 离线编辑）。
  - **重命名按钮（Rename Button）：** 配合 **`Aa`**（Shift）与 **`Tab` / `Fn+Aa`**（**CAPS 大写锁定**）轻松输入大小写名称。
  - **自由调整顺序：** 支持按钮上移 / 下移、按字母 `A–Z` 排序、按添加顺序排序；遥控器列表按 **`S`** 可在 `A–Z` 与 `Last Changed（最近修改）` 间切换。
  - **菜单首尾循环导航：** 在所有菜单中，位于第一项按**上方向键**可直接跳转到最后一项，位于最后一项按**下方向键**可直接回到第一项。
  - **独立解绑：** 长按 **`Fn + Backspace`（3 秒）** 仅解绑当前配置，也可在操作菜单中选择更换新地址或 **Forget ALL Devices（忘掉全部已配对设备）**。

---

## 硬件要求

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A，8 MB Flash）
- 可选：**FAT32 格式 microSD 卡**（推荐用于保存/分享更多配置文件；未插卡时自动使用内置 Flash，配置可在 SD 卡与内置 Flash 间互移）
- USB-C 数据线（仅在通过电脑直接烧录时使用；使用 Launcher 则可纯 SD 卡/OTA 安装）

---

## 普通用户快速上手（3 种安装方式）

### 方式一：通过 Cardputer-Adv Launcher / M5Launcher 安装（最简单，无需电脑线刷）
如果你的 Cardputer ADV 已经安装了 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 页面下载 **`SYBR-CardputerADV-Launcher.bin`**。
2. 将该 `.bin` 文件复制到 microSD 卡（如 `/apps/` 目录或根目录）。
3. 插入 microSD 卡开机进入 Launcher，选中 `SYBR-CardputerADV-Launcher.bin` 即可直接启动！主页左上角会显示 **SYBR v1.0.0**。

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
2. 在 SYBR 主页按 **`1`**（或选中 **1. Learn Remote** 按回车）。
3. 扫描完成后（遥控器/HID 设备会排在最前面），用 **`Up (;) / Down (.)`** 选中你的遥控器并按 **`Enter`**。
4. SYBR 会自动完成连接与配对并读取遥控器按键定义。
5. 出现提示 *"Press a button on the real remote..."* 时：
   - 按一下实体遥控器上的目标按键；
   - 在 Cardputer 键盘上输入按钮名称（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 为临时大写，按 **`Tab` / `Fn+Aa`** 切换大写锁定 `[CAPS]`），按 **`Enter`** 确认；
   - 按下你想绑定到该功能的 Cardputer 键盘按键（例如方向上 `;`、`Enter`、`Backspace` 等）；
   - 重复以上步骤录制所有需要的按键。
6. 全部录完后按 **`Fn + S`**，输入遥控器配置名称（如 `LivingRoomTV`）并按 **`Enter`** 保存。

| 1. 扫描并选择遥控器 | 2. 已连接，等待按键 | 3. 为按钮命名 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="学习模式 - 扫描设备" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="学习模式 - 已连接等待按键" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="学习模式 - 输入按钮名称" width="250" /> |

| 4. 绑定 Cardputer 按键 | 5. 学习完成（按 `Fn+S` 保存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="学习模式 - 绑定键盘按键" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="学习模式 - 学习成功" width="250" /> |

### 2. 模拟遥控器并与电视配对（模式 2：Emulate Remote）
1. 在主页按 **`2`**（或选中 **2. Emulate Remote**）。
2. 选择已保存的配置文件（`[SD]` 或 `[FL]`，或内置 **Standard HID Fallback**），按 **`Enter`** 启动模拟。
3. 在电视 / 机顶盒 / 手机 / 电脑的蓝牙设置中搜索并配对新设备。
4. 当屏幕状态栏显示 **`PAIRED`**（`Connected & Paired`）后，即可在 **`[KEYS]`** 模式下直接按键遥控，或按 **`OPT`** 切换到 **`[LIST]`** 列表模式按回车触发任意按键。

> **小提示：** 在配置文件列表界面直接按 **`Tab`**，无需启动蓝牙广播即可离线修改绑定键位、重命名或调整按钮顺序。

| 等待配对（`PAIRING`） | 已连接并正常遥控（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="模拟模式 - 等待配对" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="模拟模式 - 已连接并配对" width="250" /> |

### 3. 在 microSD 与内置 Flash 之间移动配置
- 插入 SD 卡时，新学习的配置默认保存到 **microSD 卡**；未插卡时默认保存到 **内置 Flash**。
- 如果想把常用配置放进内置 Flash（不插卡也能使用），或把不常用的配置挪回 SD 卡：
  - 在遥控器列表中选中目标配置后按 **`m`**，或者在 **`Tab`** 操作菜单中选择 **Move to Flash / Move to microSD**。
  - 迁入内置 Flash 前会自动检查并预留 24 KB 安全空间，保护运行环境（如 Cardputer-Adv Launcher）存储安全。

### 4. 编辑、排序与隔离多台设备
- 在模拟界面（或离线编辑界面）按 **`Tab`**（或 **`Fn + Tab`**）可打开 **Actions 菜单**：
  - **Remap Key：** 重新绑定按钮对应的 Cardputer 按键。
  - **Rename Button：** 修改按钮显示名称（支持大小写）。
  - **Move Button Up / Down / Sort A–Z / Sort Last Added：** 调整按钮排序。
  - **Unpair This Profile / New MAC & Unpair：** 仅解除当前配置的配对或更换新蓝牙地址。
  - **Forget ALL Devices：** 清除所有保存的 SYBR 蓝牙配对记录。
  - **Move to Flash / Move to microSD：** 在内置 Flash 与 SD 卡间移动当前配置。
- 在配置文件列表界面按 **`S`**，可在 **按字母 A–Z** 与 **按最近修改（Last Changed）** 之间切换排序。

| 操作菜单：重映射、重命名、排序 | 操作菜单：解绑、新 MAC、迁移存储 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="操作菜单 - 重映射、改名与排序" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="操作菜单 - 解绑、更换 MAC 与迁移" width="250" /> |

---

## 快捷键速查表

| 适用界面 | 按键组合 | 功能说明 |
| :--- | :--- | :--- |
| **主菜单** | **`1`** / **`2`** | 一键进入 学习模式 / 模拟模式 |
| **通用导航** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（全部菜单支持首尾循环） |
| **通用导航** | **`Enter`** / **`Esc (\`)`** | 确认 / 返回 |
| **文本输入框** | 按住 **`Aa`** | Shift（临时输入大写字母或符号） |
| **文本输入框** | **`Tab`** 或 **`Fn + Aa`** | 切换 **`[CAPS]`** 大写锁定 |
| **学习模式** | **`Fn + S`** | 保存当前录制的遥控器配置文件 |
| **学习模式** | **`Fn + Esc`** | 安全退出学习模式 |
| **遥控器列表** | **`m`** | 在 microSD 与内置 Flash 之间移动选中配置 |
| **遥控器列表** | **`S`** | 切换排序方式（`A–Z` / `最近修改`） |
| **遥控器列表** | **`Tab`** | 离线编辑该配置文件的按键映射与顺序 |
| **模拟模式** | **`OPT`** | 切换 **`[KEYS]`（快捷键）** 与 **`[LIST]`（列表）** 模式 |
| **模拟模式** | **`Tab`** 或 **`Fn + Tab`** | 打开操作菜单（重映射、改名、排序、迁移、解绑、帮助） |
| **模拟模式** | 长按 **`Fn + Bksp`**（3 秒） | 仅解绑当前配置并重新进入配对状态 |
| **模拟模式** | **`Fn + Esc`** | 断开连接并返回遥控器列表 |

---

## 常见问题排查

- **电视盒子首次配对卡住（如部分 Android TV / Fire TV）：**
  如果个别设备首次配对停滞，可按一次 **`Fn + Esc`** 退出并重新进入该配置，或在菜单中选择 **New MAC & Unpair** 更换新蓝牙地址（同时先在电视蓝牙列表中移除旧配对项）。
- **无法将配置移动到内置 Flash：**
  为避免写满内置存储（尤其在 Cardputer-Adv Launcher 环境下），SYBR 会自动预留安全可用空间。如提示内置 Flash 空间不足，请将该配置留在 microSD 卡中使用。
- **电脑端无法上传固件：**
  请按步骤进入 **下载模式**：电源拨至 **OFF** -> 按住 **`G0`** -> 电源拨至 **ON** -> 松开 **`G0`**，然后再执行烧录。
- **如何查看串口调试日志：**
  通过 USB-C 连接电脑并打开串口监视器，波特率 **`115200`**（建议关闭 DTR/RTS），可实时查看运行日志。

---

## 开源协议

本项目基于 [MIT License](../LICENSE) 开源。Copyright (c) 2026 Te Meng.
