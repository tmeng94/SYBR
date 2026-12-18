<div align="center">

# SYBR — Save Your Bluetooth Remotes

**專為 M5Stack Cardputer ADV 打造的獨立藍牙 BLE HID 遙控器複製與模擬工具**

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）能將 **M5Stack Cardputer ADV**（`ESP32-S3FN8`）變身為獨立的低功耗藍牙（BLE）HID 遙控器學習與多裝置模擬器 —— 完全採用 **NimBLE 2.x** 實現（不含任何紅外線功能）。

您可以直接擷取實體藍牙電視／串流盒遙控器（Android TV、Google TV / Chromecast、Fire TV、ONN 以及免配對 BLE 遙控器等）的按鍵訊號，綁定至 Cardputer ADV 鍵盤上的任意按鍵，並透過每份設定檔專屬的獨立藍牙 MAC 位址，在一台 Cardputer 上同時管理並切換多台互不干擾的藍牙裝置。

---

## 畫面預覽（支援機內一鍵截圖）

> SYBR 內建像素級截圖功能！在**任何畫面**按下 **`Fn + P`**，即可將目前的 `240×135` 畫面無損儲存為 `.bmp` 檔案至 microSD 卡的 `/sybr/screenshots/` 目錄（未插卡時則存於內部 LittleFS）。接著可在電腦執行腳本無損放大 3 倍轉為高畫質 PNG：
> ```bash
> python scripts/upscale_screenshots.py E:\sybr\screenshots docs\images 3
> ```
> <!-- 將轉檔後的截圖放入 docs/images/ 後，即可取消下方註解顯示預覽：
> | 主選單 | 學習模式 | 模擬模式 |
> | :---: | :---: | :---: |
> | ![主選單](images/sybr_001.png) | ![學習模式](images/sybr_002.png) | ![模擬模式](images/sybr_003.png) |
> -->

---

## 主要特色

- **模式 1 — 學習遙控器（BLE Central 主機模式）：**
  - 掃描周圍 BLE 裝置（優先置頂廣播 HID 服務 `0x1812` 的裝置，並依訊號強度 RSSI 排序）。
  - **自適應加密相容：** 連線後自動嘗試 Chromecast、Fire TV、ONN 所需的 `"Just Works"` 配對加密（`secureConnection()`）；若目標遙控器不需加密，則自動改以未加密連線繼續讀取 GATT 特徵與訂閱通知。
  - 完整擷取裝置名稱、Appearance、廠商自訂資料、PnP ID（`0x2A50`）、完整 HID Report Map（`0x2A4B`）及所有 HID Input Report 特徵（`0x2A4D` + `0x2908` Report ID）。
  - 互動式學習迴圈：按下實體遙控器按鍵 -> 輸入按鍵名稱 -> 按下要綁定的 Cardputer 鍵盤按鍵。
- **模式 2 — 模擬遙控器（BLE Peripheral 從機模式）：**
  - 僅開放標準 HID（`0x1812`）、裝置資訊（`0x180A`）與電池（`0x180F`）服務，自動過濾容易導致電視盒配對失敗的廠商私有語音／OTA 服務。
  - 內建 **Standard HID Fallback** 標準通用配置（鍵盤 + 多媒體 Consumer Control），適合於 Fire TV「其他藍牙裝置」選單或一般裝置快速配對。
  - 針對 Android TV / Fire TV 強化配對穩定度（預先填入初始 Input 報告、建立 Output/Feature 報告、主動發起安全請求與連線參數協商）。
  - 雙操作模式（按 **`OPT`** 隨時切換）：
    - **`[KEYS]` 快捷鍵模式：** 按下綁定的 Cardputer 按鍵立即送出按下封包，放開時自動補送全零釋放封包。
    - **`[LIST]` 列表模式：** 使用上下方向鍵瀏覽所有已學按鍵並按 **`Enter`** 觸發（未綁定快捷鍵的按鍵也能隨時使用）。
- **多裝置隔離（每份設定檔獨立 Static Random MAC）：**
  - 每份遙控器設定檔都會在本機 ESP32 NVS 中分配並保存一組專屬的**靜態隨機藍牙 MAC 位址（Static Random MAC）**。
  - 從「客廳電視」切換至「臥室電視棒」時，Cardputer ADV 的藍牙身分會同步切換，原本的電視盒不會在背景誤連搶佔連線。
- **分享設定檔不洩漏隱私：**
  - 匯出的 `/sybr/remotes/*.json` 設定檔**完全不包含 MAC 位址或配對金鑰（Bond Keys）**。
  - 當您將 `.json` 設定檔分享給其他使用者時，對方的 Cardputer ADV 會自動產生屬於自己的全新靜態隨機 MAC 並獨立配對。
- **機內完整管理與排序（`Tab` 操作選單）：**
  - **重新對應按鍵（Remap Key）：** 隨時更換任一按鍵綁定的 Cardputer 實體鍵（亦可在設定檔列表按 `Tab` 離線編輯）。
  - **重新命名按鍵（Rename Button）：** 支援 **`Aa`**（Shift）與 **`Tab` / `Fn+Aa`**（**CAPS 大寫鎖定**），輕鬆輸入大小寫名稱。
  - **自訂排序：** 支援按鍵上移／下移、按 `A–Z` 排序、按加入順序排序；遙控器列表按 **`S`** 可切換 `A–Z` 與 `Last Changed（最近修改）`。
  - **獨立解除配對：** 長按 **`Fn + Backspace`（3 秒）** 或於選單執行「解除此設定檔配對／產生新 MAC 並解除配對」，不影響其他設定檔。
- **儲存空間與自動遷移：**
  - 優先使用 **microSD 卡**（`/sybr/remotes/*.json`，腳位 `SCK=40, MISO=39, MOSI=14, CS=12`），未插卡時自動切換至內建 **LittleFS**。
  - 首次開機自動遷移舊版 `/remotebox/remotes/*.json` 與 NVS 中的 MAC／配對資料至 `/sybr/`，無縫升級免重配對。

---

## 硬體需求

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A，8 MB Flash）
- 選配：**FAT32 格式 microSD 卡**（建議用於備份、分享 `.json` 設定檔與儲存螢幕截圖；未插卡亦可直接使用內部 LittleFS）
- USB-C 傳輸線（僅在透過電腦燒錄時需要；若使用 Launcher 可直接由 SD 卡或 OTA 啟動）

---

## 一般使用者快速開始（3 種安裝方式）

### 方式一：透過 Cardputer-Adv Launcher / M5Launcher 安裝（最簡單，免電腦燒錄）
若您的 Cardputer ADV 已安裝 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 頁面下載 **`SYBR-CardputerADV-Launcher.bin`**。
2. 將 `.bin` 檔案複製到 microSD 卡（例如 `/apps/` 資料夾或根目錄），或待 Catalog 上架後直接透過 Launcher OTA 下載。
3. 插入 microSD 卡進入 Launcher，選擇 `SYBR-CardputerADV-Launcher.bin` 即可立即啟動！

### 方式二：網頁燒錄工具 / `esptool` 完整刷寫（獨立安裝）
若您想直接透過 USB-C 單獨燒錄 SYBR：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 下載 **`SYBR-CardputerADV-Merged-8MB.bin`**。
2. 讓 Cardputer ADV 進入 **下載模式（Download Mode）**：
   - 電源開關切至 **OFF** -> 按住 **`G0`** 按鈕不放 -> 電源開關切回 **ON** -> 放開 **`G0`**。
3. 開啟 [ESPTool-JS](https://espressif.github.io/esptool-js/)（連線後填入位址 **`0x0`**，選擇 `SYBR-CardputerADV-Merged-8MB.bin` 並燒錄），或使用指令列：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-CardputerADV-Merged-8MB.bin
   ```
4. 燒錄完成後重開電源即可開始使用。

### 方式三：使用 PlatformIO 從原始碼編譯
```bash
git clone https://github.com/tmeng94/SYBR.git
cd SYBR
pio run -t upload
pio device monitor -b 115200
```

---

## 操作教學指南

### 1. 學習實體藍牙遙控器（模式 1：Learn Remote）
1. 先將實體電視遙控器切換至**藍牙配對模式**（依各廠牌說明，通常為同時長按 `Home + Back` 或 `左鍵 + 選單鍵` 數秒至 LED 閃爍）。
2. 在 SYBR 主選單按下 **`1`**（或選擇 **1. Learn Remote** 後按 Enter）。
3. 掃描完成後（支援 HID `0x1812` 的裝置會優先排列於最上方），以 **`Up (;) / Down (.)`** 選擇遙控器並按 **`Enter`**。
4. SYBR 會自動連線、嘗試 `"Just Works"` 配對加密（若為免加密裝置則自動跳過），並讀取 HID Report Map。
5. 畫面顯示 *"Press a button on the real remote..."* 時：
   - 按一下實體遙控器上的按鍵；
   - 使用 Cardputer 鍵盤輸入按鍵名稱（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 為 Shift 大寫，按 **`Tab` / `Fn+Aa`** 切換 **`[CAPS]`** 大寫鎖定），按 **`Enter`** 確認；
   - 按下欲綁定的 Cardputer 鍵盤按鍵（如方向上 `;`、`Enter`、`Backspace` 等）；
   - 重複以上步驟學習所有常用按鍵。
6. 按下 **`Fn + S`** 儲存設定檔，輸入名稱（如 `LivingRoomTV`）後按 **`Enter`**。

### 2. 模擬遙控器並與電視配對（模式 2：Emulate Remote）
1. 在主選單按下 **`2`**（或選擇 **2. Emulate Remote**）。
2. 選擇已儲存的設定檔（或 **Standard HID Fallback**）並按 **`Enter`**。
3. 在電視／電視棒／手機／電腦的藍牙設定中搜尋並配對該裝置。
4. 狀態列顯示 **`Bonded`** 與 **`Enc`** 後，即可在 **`[KEYS]`** 模式直接按鍵控制，或按 **`OPT`** 切換至 **`[LIST]`** 列表模式按 **`Enter`** 發送任一按鍵。

> **小提示：** 在設定檔列表畫面按下 **`Tab`**，不須開啟藍牙廣播即可離線調整鍵位綁定、重新命名或移動按鍵順序。

---

## 快捷鍵一覽表

| 畫面環境 | 按鍵組合 | 功能說明 |
| :--- | :--- | :--- |
| **全域（任何畫面）** | **`Fn + P`** | 擷取目前 `240×135` 畫面並存為 `.bmp` 至 `/sybr/screenshots/` |
| **主選單** | **`1`** / **`2`** | 快速進入 學習模式 / 模擬模式 |
| **游標導覽** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右 |
| **游標導覽** | **`Enter`** / **`Esc (\`)`** | 確認 / 返回 |
| **文字輸入框** | 按住 **`Aa`** | Shift（暫時輸入大寫或符號） |
| **文字輸入框** | **`Tab`** 或 **`Fn + Aa`** | 切換 **`[CAPS]`** 大寫鎖定 |
| **學習模式** | **`Fn + S`** | 儲存目前錄製的遙控器設定檔 |
| **學習模式** | **`Fn + Esc`** | 安全離開學習模式（完整重置 BLE） |
| **設定檔列表** | **`S`** | 切換排序方式（`A–Z` / `Last Changed`） |
| **設定檔列表** | **`Tab`** | 離線編輯該設定檔的按鍵與順序 |
| **模擬模式** | **`OPT`** | 切換 **`[KEYS]`（快捷鍵）** 與 **`[LIST]`（列表）** 模式 |
| **模擬模式** | **`Tab`** 或 **`Fn + Tab`** | 開啟操作選單（重新對應、改名、排序、更換 MAC、說明） |
| **模擬模式** | 長按 **`Fn + Bksp`**（3 秒） | 僅解除目前設定檔配對並重新進入配對模式 |
| **模擬模式** | **`Fn + Esc`** | 斷開連線並返回設定檔列表 |

---

## 疑難排解

- **電視盒首次配對卡住（例如部分 Android TV / Fire TV）：**
  SYBR 已主動發送安全請求並預填 HID 報告以提升相容性。若極少數電視盒在第一次配對時仍停住，請按一次 **`Fn + Esc`** 返回列表再重新進入，或在選單中使用 **New MAC & Unpair** 產生全新 MAC（同時先於電視藍牙設定中刪除舊裝置紀錄）。
- **USB-C 無法燒錄：**
  請進入 **下載模式**：關閉電源 **OFF** -> 按住 **`G0`** -> 開啟電源 **ON** -> 放開 **`G0`** 後重新嘗試。
- **查看詳細除錯紀錄：**
  透過 USB-C 連接序列埠監視器（鮑率 **`115200`**，建議關閉 DTR/RTS），即可即時觀察 NimBLE 配對、安全連線、HID 封包與截圖紀錄。

---

## Cardputer-Adv Launcher 韌體目錄

欲了解 Launcher 打包格式與目錄提交方式，請參閱 [Launcher Catalog 指南](LAUNCHER_CATALOG.md)。

## 授權條款

本專案採用 [MIT License](../LICENSE) 授權。Copyright (c) 2026 Te Meng.
