<div align="center">

<img src="../assets/cover.png" alt="SYBR — Save Your Bluetooth Remotes" width="720" />

# SYBR — Save Your Bluetooth Remotes

**专为 M5Stack Cardputer-Adv 打造的独立蓝牙遥控器克隆与模拟工具**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*，保存你的蓝牙遥控器）可以把你的 **M5Stack Cardputer-Adv** 变成一台独立的蓝牙遥控器克隆与多设备控制神器 —— 无需任何红外发射器、额外硬件或手机 App。

你可以直接学习手头的实体蓝牙电视/机顶盒遥控器（如 Android TV、Google TV / Chromecast、Fire TV、ONN 以及蓝牙翻页器/遥控器）的按键，将它们绑定到 Cardputer-Adv 键盘的任意按键上，并用一台设备轻松管理、控制多台互相独立、互不抢线的蓝牙电视或盒子。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR 主界面" width="320" />
</p>

---

## 核心功能

- **模式 1 — 学习遥控器：**
  - 扫描周围蓝牙设备时实时显示发现结果（无需等待整个扫描结束），并将蓝牙遥控器优先排在列表最前面。
  - 自动处理需要配对的遥控器，对较老的遥控器自动回退至 Legacy BLE 配对，免配对遥控器也能直接读取；当遥控器未处于配对模式时会给出更清晰的提示。
  - 简单直观的录制流程：按一下实体遥控器按键 -> 给按钮起名 -> 按一下你想绑定的 Cardputer-Adv 键盘按键。
  - **随时补充新按键：** 之后漏学了按键也没关系 —— 可直接在操作菜单里点击 **Learn More Buttons** 继续往原有配置里添加按键，或在保存同名配置时选择 **Merge (Add Buttons)** 合并保留旧按键。
- **模式 2 — 模拟遥控器：**
  - 为电视或机顶盒呈现干净、标准的蓝牙遥控器设备信息，配对更稳定可靠。
  - 内置通用标准遥控器 **Standard HID Fallback**，提供 **37 个统一 Android TV 与多媒体按键**（方向键、播放/音量、频道 +/-、节目单、搜索、信息、字幕、红绿黄蓝彩键及数字 0–9），并支持自定义广播蓝牙名称 **Edit BLE Name**（≤18 字符直接放入主广播包）、设备类型 **BLE Type**（`Keyboard` / `Remote` / `HID`）以及 **Save as Profile**（另存为独立配置与独立蓝牙地址）。
  - 与 Android TV、Google TV、Fire TV、电脑、手机和平板顺畅配对与自动回连。
  - 两种操作视图（按 **`OPT`** 随时切换）：
    - **`[KEYS]` 快捷键模式：** 直接按你绑定的 Cardputer-Adv 键盘快捷键，按下发送、松开自动释放。
    - **`[LIST]` 列表模式：** 用上下方向键浏览全部已学按键名称，按 **`Enter`** 触发（没有绑定快捷键的按钮也能随时调用）。
- **多设备隔离（每份配置独立蓝牙身份）：**
  - 每份遥控器配置都会在设备本地拥有一个专属的蓝牙地址。
  - 当你从“客厅电视”切换到“卧室盒子”配置时，Cardputer-Adv 的蓝牙身份会随之切换，之前配对过的电视盒不会在后台误连抢占当前操控。
- **分享配置文件不泄露隐私（欢迎前往社区仓库下载与投稿）：**
  - 保存的配置文件（`/sybr/remotes/*.json`）中**不包含任何设备地址和配对密钥**。
  - 把 `.json` 遥控器配置分享给朋友后，对方的 Cardputer-Adv 会自动生成属于自己的全新私有蓝牙地址并独立配对。
  - 欢迎前往 **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** 直接下载现成遥控器配置，或提交 PR 分享你录制的遥控器！
- **在 microSD 卡与内置 Flash 之间自由迁移配置：**
  - 统一列表会同时显示保存在 **microSD 卡（`[SD]`）** 与 **内置 Flash（`[FL]`）** 中的所有遥控器配置。
  - 在配置文件列表按 **`m`**（或在 **`Tab`** 操作菜单中选择 **Move to Flash / Move to microSD**），即可在两处存储之间移动配置，且完整保留原来的电视配对状态。
  - 自动识别并安全挂载现有的 **LittleFS**、**SPIFFS** 或 **FAT** 数据分区（不限制分区标签、不破坏 Launcher 中其他应用的数据），并在迁移前检查安全剩余空间。
- **机内编辑与首尾循环菜单：**
  - **重新映射按键（Remap Key）：** 随时更换任意按钮绑定的 Cardputer-Adv 按键（支持在配置文件列表中按 `Tab` 离线编辑）。
  - **重命名按钮（Rename Button）：** 配合 **`Aa`**（Shift）与 **`Tab` / `Fn + Aa`**（**CAPS 大写锁定**）轻松输入大小写名称。
  - **自由调整顺序：** 支持按钮上移 / 下移、按字母 `A–Z` 排序、按添加顺序排序；遥控器列表按 **`S`** 可在 `A–Z` 与 `Last Changed（最近修改）` 间切换。
  - **菜单首尾循环导航：** 在所有菜单中，位于第一项按**上键**可直接跳转到最后一项，位于最后一项按**下键**可直接回到第一项。
  - **灵活解绑：** 长按 **`Fn + Backspace`（3 秒）** 仅解绑当前配置，也可在菜单中选择更换新地址或 **Forget ALL Devices（清除全部已配对设备）**。

---

## 硬件要求

- **M5Stack Cardputer-Adv**（`ESP32-S3FN8` / `Stamp-S3A`，8 MB Flash）
- 可选：**FAT32 格式 microSD 卡**（推荐用于保存和分享更多配置文件；未插卡时自动使用内置 Flash，配置也可在 SD 卡与内置 Flash 间互移）
- USB-C 数据线（仅在通过电脑线刷时使用；使用 Launcher 则可直接从 SD 卡或 OTA 启动）

---

## 普通用户快速上手（3 种安装方式）

### 方式一：通过 Cardputer-Adv Launcher / M5Launcher 安装（最简单，无需电脑线刷）
如果你的 Cardputer-Adv 已经安装了 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 页面下载 **`SYBR-Cardputer-Adv-Launcher.bin`**。
2. 将该 `.bin` 文件复制到 microSD 卡（如 `/apps/` 目录或根目录）。
3. 插入 microSD 卡开机进入 Launcher，选中 `SYBR-Cardputer-Adv-Launcher.bin` 即可启动！主页左上角会显示 **SYBR v1.2.0**。

### 方式二：M5Burner、网页刷机工具或 `esptool` 烧录（独立固件安装）
如果你没有使用 Launcher，希望直接把 SYBR 刷入设备：
1. 可直接在 **M5Burner** 中搜索 **SYBR** 一键烧录，**或者**前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 页面下载整包固件 **`SYBR-Cardputer-Adv-Merged-8MB.bin`**。
2. 让 Cardputer-Adv 进入 **下载模式（Download Mode）**：
   - 将电源开关拨到 **OFF** -> 按住机身 **`G0`** 按键不放 -> 将电源开关拨回 **ON** -> 松开 **`G0`** 按键。
3. 若使用整包 `.bin` 手动烧录，请打开 [ESPTool-JS](https://espressif.github.io/esptool-js/)（选择串口，写入地址填 **`0x0`**，刷入 `SYBR-Cardputer-Adv-Merged-8MB.bin`），或使用命令行：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-Cardputer-Adv-Merged-8MB.bin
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
3. 扫描完成后（遥控器设备会排在最前面），用 **`Up (;) / Down (.)`** 选中你的遥控器并按 **`Enter`**。
4. SYBR 会自动完成连接、配对并读取遥控器按键定义。
5. 出现提示 *"Press a button on the real remote..."* 时：
   - 按一下实体遥控器上的目标按键；
   - 在 Cardputer-Adv 键盘上输入按钮名称（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 为临时大写，按 **`Tab` / `Fn+Aa`** 切换大写锁定 `[CAPS]`），按 **`Enter`** 确认；
   - 按下你想绑定到该功能的 Cardputer-Adv 键盘按键（例如方向上 `;`、`Enter`、`Backspace` 等），或按 **`OPT`** 暂不绑定快捷键（可在 `[LIST]` 列表模式中触发）；
   - 重复以上步骤录制所有需要的按键。
6. 全部录完后按 **`Fn + S`**，输入遥控器配置名称（如 `LivingRoomTV`）并按 **`Enter`** 保存。如果该名字已经存在，可选择 **Merge (Add Buttons)** 将新按键合并进旧配置，或选择 **Overwrite (Replace)** 覆盖保存。

| 1. 扫描并选择遥控器 | 2. 已连接，等待按键 | 3. 为按钮命名 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="学习模式 - 扫描设备" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="学习模式 - 已连接等待按键" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="学习模式 - 输入按钮名称" width="250" /> |

| 4. 绑定 Cardputer-Adv 按键 | 5. 学习完成（按 `Fn+S` 保存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="学习模式 - 绑定键盘按键" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="学习模式 - 学习成功" width="250" /> |

### 2. 模拟遥控器并与电视配对（模式 2：Emulate Remote）
1. 在主页按 **`2`**（或选中 **2. Emulate Remote**）。
2. 选择已保存的配置文件（`[SD]` 或 `[FL]`，或内置 **Standard HID Fallback**），按 **`Enter`** 启动模拟。
3. 在电视 / 机顶盒 / 手机 / 电脑的蓝牙设置中搜索并配对新设备。
4. 当屏幕状态栏显示 **`PAIRED`**（`Connected & Paired`）后，即可在 **`[KEYS]`** 模式下直接按键遥控，或按 **`OPT`** 切换到 **`[LIST]`** 列表模式按回车触发任意按键。

> **小提示：** 在配置文件列表界面直接按 **`Tab`**，无需开启蓝牙广播即可离线修改已保存配置或 **Standard HID Fallback**（修改蓝牙名称、设备类型、另存为独立配置、重映射键位、重命名、调整顺序、补充新按键或迁移存储）。

| 等待配对（`PAIRING`） | 已连接并正常遥控（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="模拟模式 - 等待配对" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="模拟模式 - 已连接并配对" width="250" /> |

### 3. 为已有遥控器继续添加新按键
以前保存过配置但漏录了几个按键？你随时可以补充新按键，不会丢失已有按键，也不会影响电视端已建立的配对：
- **从已有配置补充（推荐）：** 在模式 2 打开该配置（或在配置文件列表按 **`Tab`** 离线编辑），打开 **`Tab`** 操作菜单，选择 **`Learn More Buttons`**，重新连接实体遥控器录制新按键后按 **`Fn + S`** 保存更新即可。
- **从学习模式合并：** 直接在模式 1 录制新按键，按 **`Fn + S`** 后输入相同的配置名称，选择 **`1. Merge (Add Buttons)`**。

### 4. 在 microSD 与内置 Flash 之间移动配置
- 插入 SD 卡时，新学习的配置默认保存到 **microSD 卡**；未插卡时默认保存到 **内置 Flash**。
- 如果想把常用配置放进内置 Flash（不插卡也能使用），或把多余的配置挪回 SD 卡：
  - 在遥控器列表中选中目标配置后按 **`m`**，或者在 **`Tab`** 操作菜单中选择 **Move to Flash / Move to microSD**。
  - 迁入内置 Flash 前会自动检查剩余空间并保留安全余量，保护运行环境（如 Cardputer-Adv Launcher）存储安全。

### 5. 编辑、排序与隔离多台设备
- 在模拟界面（或离线编辑界面）按 **`Tab`**（或 **`Fn + Tab`**）可打开 **Actions 菜单**：
  - **Remap Key：** 重新绑定按钮对应的 Cardputer-Adv 按键。
  - **Rename Button：** 修改按钮显示名称（支持大小写）。
  - **Move Button Up / Down / Sort A–Z / Sort Last Added：** 调整按钮排序。
  - **Edit BLE Name：** 修改对外广播的蓝牙名称（支持已保存配置与 **Standard HID Fallback**；≤18 字符直接写入主广播包）。
  - **BLE Type：** 在 **`Keyboard`**、**`Remote`** 与 **`HID`** 之间切换广播设备类型。
  - **Save as Profile：** 将自定义的 **Standard HID Fallback** 另存为独立 `.json` 配置（拥有专属蓝牙地址）。
  - **Learn More Buttons：** 重新连接实体遥控器为当前配置补充新按键。
  - **Unpair This Profile / New MAC & Unpair：** 仅解除当前配置的配对或更换新蓝牙地址。
  - **Forget ALL Devices：** 清除所有保存的 SYBR 蓝牙配对记录。
  - **Move to Flash / Move to microSD：** 在内置 Flash 与 SD 卡间移动当前配置。
- 在配置文件列表界面按 **`S`**，可在 **按字母 A–Z** 与 **按最近修改（Last Changed）** 之间切换排序。

| 操作菜单：重映射、重命名、排序 | 操作菜单：解绑、新 MAC、迁移存储 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="操作菜单 - 重映射、改名与排序" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="操作菜单 - 解绑、更换 MAC 与迁移" width="250" /> |

### 6. 下载社区配置、安全分享与贡献遥控器
- **直接下载现成遥控器配置：** 前往社区配置仓库 **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** 即可下载已录好的遥控器 `.json` 文件（包含 Amazon Fire TV、onn. Android TV、TiVo Stream 4K、LEONET Life Stick 等）。只需将 `.json` 复制到 microSD 卡的 `/sybr/remotes/` 目录，即可直接在模式 2 中使用，甚至不需要实体遥控器！
- **分享并贡献你的遥控器：** 如果你录制了仓库里还没有的新遥控器，或者补充了遗漏按键，欢迎按照 **[SYBR-Profiles 贡献指南](https://github.com/tmeng94/SYBR-Profiles/blob/main/CONTRIBUTING.md)** 提交 Pull Request（支持直接在 GitHub 网页上传文件，无需编程基础）。
- **隐私安全保障：** 所有 `.json` 文件仅记录按键布局 —— **不含任何本机蓝牙地址和配对密钥**，可放心分享；每台 Cardputer-Adv 都会自动生成各自独立的蓝牙身份。

---

## 快捷键速查表

| 适用界面 | 按键组合 | 功能说明 |
| :--- | :--- | :--- |
| **主菜单** | **`1`** / **`2`** | 一键进入 学习模式 / 模拟模式 |
| **通用导航** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（全部菜单支持首尾循环） |
| **通用导航** | **`Enter`** / **`Esc (\`)`** | 确认 / 返回 |
| **文本输入框** | 按住 **`Aa`** | Shift（临时输入大写字母或符号） |
| **文本输入框** | **`Tab`** 或 **`Fn + Aa`** | 切换 **`[CAPS]`** 大写锁定 |
| **学习模式** | **`Fn + S`** | 保存（或合并更新）当前录制的遥控器配置 |
| **学习模式** | **`Fn + Esc`** | 安全退出学习模式 |
| **遥控器列表** | **`m`** | 在 microSD 与内置 Flash 之间移动选中配置 |
| **遥控器列表** | **`S`** | 切换排序方式（`A–Z` / `最近修改`） |
| **遥控器列表** | **`Tab`** | 离线编辑选中配置或 **Standard HID Fallback** |
| **模拟模式** | **`OPT`** | 切换 **`[KEYS]`（快捷键）** 与 **`[LIST]`（列表）** 模式 |
| **模拟模式** | **`Tab`** 或 **`Fn + Tab`** | 打开操作菜单（重映射、改名、加按键、迁移、解绑、帮助） |
| **模拟模式** | 长按 **`Fn + Bksp`**（3 秒） | 仅解绑当前配置并重新进入配对状态 |
| **模拟模式** | **`Fn + Esc`** | 断开连接并返回遥控器列表 |

---

## 常见问题排查

- **电视盒子首次配对卡住（例如部分 Android TV / Fire TV）：**
  如果个别设备首次配对停滞，可按一次 **`Fn + Esc`** 退出并重新进入该配置，或在菜单中选择 **New MAC & Unpair** 更换新蓝牙地址（同时先在电视蓝牙列表中移除旧配对项）。
- **无法将配置移动到内置 Flash（`NoFS` / `Flash FS unsupported`）：**
  SYBR 会自动挂载可写的 **LittleFS**、**SPIFFS** 或 **FAT** 数据分区，并保留安全可用空间。在 **bmorcelli 的 Launcher** 下，如果分区表中还没有数据分区，或分区中残留旧数据导致无法直接挂载，SYBR 会显示 `NoFS` / `Flash: None` 或 `Flash FS unsupported (kept safe)`，避免误删其他应用的数据。只需在 Launcher 的 **PMan**（分区管理器）中创建并格式化一个小容量 `SPIFFS`/`LittleFS`/`FAT` 分区（如 256 KB–1 MB），即可正常使用内置 Flash。
- **电脑端无法上传固件：**
  请按步骤进入 **下载模式**：电源拨至 **OFF** -> 按住 **`G0`** -> 电源拨至 **ON** -> 松开 **`G0`**，然后再执行烧录。
- **如何查看串口调试日志：**
  通过 USB-C 连接电脑并打开串口监视器，波特率 **`115200`**（建议关闭 DTR/RTS），可实时查看运行日志。

---

## 开源协议

本项目基于 [MIT License](../LICENSE) 开源。Copyright (c) 2026 Te Meng.
