<div align="center">

# SYBR — Save Your Bluetooth Remotes

**專為 M5Stack Cardputer ADV 打造的獨立藍牙 BLE HID 遙控器複製與模擬工具**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）能將 **M5Stack Cardputer ADV**（`ESP32-S3FN8`）變身為獨立的低功耗藍牙（BLE）遙控器學習與多裝置模擬器 —— 完全採用 **NimBLE 2.x** 實現（不含任何紅外線功能）。

您可以直接擷取實體藍牙電視／串流盒遙控器（Android TV、Google TV / Chromecast、Fire TV、ONN 以及藍牙遙控器等）的按鍵訊號，綁定至 Cardputer ADV 鍵盤上的任意按鍵，並透過每份設定檔專屬的獨立藍牙身分位址，在一台 Cardputer 上同時管理並切換多台互不干擾的藍牙裝置。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR 主畫面" width="320" />
</p>

---

## 主要特色

- **模式 1 — 學習遙控器（BLE Central 主機模式）：**
  - 掃描周圍藍牙裝置（優先置頂遙控器／HID 裝置，並依訊號強度排序）。
  - 自動配對需要配對的遙控器，對於免配對裝置亦可平順繼續讀取，不須手動介入。
  - 互動式學習迴圈：按下實體遙控器按鍵 -> 輸入按鍵名稱 -> 按下要綁定的 Cardputer 鍵盤按鍵。
- **模式 2 — 模擬遙控器（BLE Peripheral 從機模式）：**
  - 僅提供標準藍牙遙控器服務（自動過濾容易導致電視盒配對失敗的廠商私有額外服務）。
  - 內建 **Standard HID Fallback** 標準通用配置（鍵盤 + 多媒體控制），適合於 Fire TV「其他藍牙裝置」選單或一般裝置快速配對。
  - 針對 Android TV / Google TV / Fire TV 強化配對與自動回連體驗。
  - 雙操作模式（按 **`OPT`** 隨時切換）：
    - **`[KEYS]` 快捷鍵模式：** 按下綁定的 Cardputer 按鍵立即發送指令，放開時自動釋放。
    - **`[LIST]` 列表模式：** 使用上下方向鍵循環瀏覽所有已學按鍵並按 **`Enter`** 觸發（未綁定快捷鍵的按鍵也能隨時使用）。
- **多裝置隔離（每份設定檔獨立藍牙位址）：**
  - 每份遙控器設定檔都會在本機儲存一組專屬的**靜態隨機藍牙 MAC 位址**。
  - 從「客廳電視」切換至「臥室電視棒」時，Cardputer ADV 的藍牙身分會同步切換，原本的電視盒不會在背景誤連搶佔連線。
- **分享設定檔不洩漏隱私：**
  - 匯出的 `/sybr/remotes/*.json` 設定檔**完全不包含 MAC 位址或配對金鑰**。
  - 當您將 `.json` 設定檔分享給其他使用者時，對方的 Cardputer ADV 會自動產生屬於自己的全新靜態隨機位址並獨立配對。
- **在 microSD 卡與內建 Flash 之間自由搬移設定檔：**
  - 單一清單同時顯示 **microSD 卡（`[SD]`）** 與 **內建 Flash（`[FL]`）** 中的所有設定檔。
  - 在設定檔清單按下 **`m`**（或於 **`Tab`** 操作選單點選 **Move to Flash / Move to microSD**），即可安全搬移設定檔並保留原本的配對紀錄。
  - 內建 Flash 空間保護檢查：寫入 Flash 前會自動檢查並保留安全餘裕（特別是在 **Cardputer-Adv Launcher** 環境中，內建可用 Flash 空間可能較小）。
- **機內完整管理與首尾循環選單：**
  - **重新對應按鍵（Remap Key）：** 隨時更換任一按鍵綁定的 Cardputer 實體鍵（亦可在設定檔列表按 `Tab` 離線編輯）。
  - **重新命名按鍵（Rename Button）：** 支援 **`Aa`**（Shift）與 **`Tab` / `Fn+Aa`**（**CAPS 大寫鎖定**），輕鬆輸入大小寫名稱。
  - **自訂排序：** 支援按鍵上移／下移、按 `A–Z` 排序、按加入順序排序；遙控器列表按 **`S`** 可切換 `A–Z` 與 `Last Changed（最近修改）`。
  - **首尾循環導覽：** 在所有選單中，位於第一項按**上鍵**可直接跳至最後一項，位於最後一項按**下鍵**可直接回到第一項。
  - **獨立解除配對：** 長按 **`Fn + Backspace`（3 秒）** 僅解除目前設定檔配對，亦可更換新藍牙位址或執行 **Forget ALL Devices（忘記全部裝置）**。

---

## 硬體需求

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A，8 MB Flash）
- 選配：**FAT32 格式 microSD 卡**（建議用於儲存、分享 `.json` 設定檔；未插卡亦可直接使用內部 Flash，設定檔也可於 SD 與 Flash 間互移）
- USB-C 傳輸線（僅在透過電腦燒錄時需要；若使用 Launcher 可直接由 SD 卡或 OTA 啟動）

---

## 一般使用者快速開始（3 種安裝方式）

### 方式一：透過 Cardputer-Adv Launcher / M5Launcher 安裝（最簡單，免電腦燒錄）
若您的 Cardputer ADV 已安裝 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 頁面下載 **`SYBR-CardputerADV-Launcher.bin`**。
2. 將 `.bin` 檔案複製到 microSD 卡（例如 `/apps/` 資料夾或根目錄）。
3. 插入 microSD 卡進入 Launcher，選擇 `SYBR-CardputerADV-Launcher.bin` 即可立即啟動！首頁左上角會顯示 **SYBR v1.0.0**。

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
2. 在 SYBR 首頁按下 **`1`**（或選擇 **1. Learn Remote** 後按 Enter）。
3. 掃描完成後（遙控器／HID 裝置會優先排列於最上方），以 **`Up (;) / Down (.)`** 選擇遙控器並按 **`Enter`**。
4. SYBR 會自動連線配對並讀取遙控器按鍵配置。
5. 畫面顯示 *"Press a button on the real remote..."* 時：
   - 按一下實體遙控器上的按鍵；
   - 使用 Cardputer 鍵盤輸入按鍵名稱（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 為 Shift 大寫，按 **`Tab` / `Fn+Aa`** 切換 **`[CAPS]`** 大寫鎖定），按 **`Enter`** 確認；
   - 按下欲綁定的 Cardputer 鍵盤按鍵（如方向上 `;`、`Enter`、`Backspace` 等）；
   - 重複以上步驟學習所有常用按鍵。
6. 按下 **`Fn + S`** 儲存設定檔，輸入名稱（如 `LivingRoomTV`）後按 **`Enter`**。

| 1. 掃描並選擇遙控器 | 2. 已連線，等待按鍵 | 3. 為按鍵命名 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="學習模式 - 掃描裝置" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="學習模式 - 已連線等待按鍵" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="學習模式 - 輸入按鍵名稱" width="250" /> |

| 4. 綁定 Cardputer 按鍵 | 5. 學習完成（按 `Fn+S` 儲存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="學習模式 - 綁定鍵盤按鍵" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="學習模式 - 學習成功" width="250" /> |

### 2. 模擬遙控器並與電視配對（模式 2：Emulate Remote）
1. 在首頁按下 **`2`**（或選擇 **2. Emulate Remote**）。
2. 選擇已儲存的設定檔（`[SD]` 或 `[FL]`，或 **Standard HID Fallback**）並按 **`Enter`**。
3. 在電視／電視棒／手機／電腦的藍牙設定中搜尋並配對該裝置。
4. 狀態列顯示 **`PAIRED`**（`Connected & Paired`）後，即可在 **`[KEYS]`** 模式直接按鍵控制，或按 **`OPT`** 切換至 **`[LIST]`** 列表模式按 **`Enter`** 發送任一按鍵。

> **小提示：** 在設定檔列表畫面按下 **`Tab`**，不須開啟藍牙廣播即可離線調整鍵位綁定、重新命名或移動按鍵順序。

| 等待配對（`PAIRING`） | 已連線並遙控中（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="模擬模式 - 等待配對" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="模擬模式 - 已連線並配對" width="250" /> |

### 3. 在 microSD 與內建 Flash 之間搬移設定檔
- 有插入 microSD 卡時，新增的設定檔預設存於 **microSD**；未插卡時則存於 **內建 Flash**。
- 在設定檔列表選中任意設定檔按下 **`m`**（或在 **`Tab`** 操作選單選擇 **Move to Flash / Move to microSD**），即可在兩個儲存區之間安全搬移。搬入內建 Flash 時會自動保留 24 KB 安全餘裕，確保在 Cardputer-Adv Launcher 下也能安全運作。

| 操作選單：重對應、改名、排序 | 操作選單：解配、新 MAC、搬移儲存 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="操作選單 - 重新對應、改名與排序" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="操作選單 - 解除配對、更換 MAC 與搬移" width="250" /> |

---

## 快捷鍵一覽表

| 畫面環境 | 按鍵組合 | 功能說明 |
| :--- | :--- | :--- |
| **主選單** | **`1`** / **`2`** | 快速進入 學習模式 / 模擬模式 |
| **游標導覽** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（所有選單皆支援首尾循環） |
| **游標導覽** | **`Enter`** / **`Esc (\`)`** | 確認 / 返回 |
| **文字輸入框** | 按住 **`Aa`** | Shift（暫時輸入大寫或符號） |
| **文字輸入框** | **`Tab`** 或 **`Fn + Aa`** | 切換 **`[CAPS]`** 大寫鎖定 |
| **學習模式** | **`Fn + S`** | 儲存目前錄製的遙控器設定檔 |
| **學習模式** | **`Fn + Esc`** | 安全離開學習模式 |
| **設定檔列表** | **`m`** | 在 microSD 與內建 Flash 間搬移選中的設定檔 |
| **設定檔列表** | **`S`** | 切換排序方式（`A–Z` / `Last Changed`） |
| **設定檔列表** | **`Tab`** | 離線編輯該設定檔的按鍵與順序 |
| **模擬模式** | **`OPT`** | 切換 **`[KEYS]`（快捷鍵）** 與 **`[LIST]`（列表）** 模式 |
| **模擬模式** | **`Tab`** 或 **`Fn + Tab`** | 開啟操作選單（重新對應、改名、排序、搬移、解配、說明） |
| **模擬模式** | 長按 **`Fn + Bksp`**（3 秒） | 僅解除目前設定檔配對並重新進入配對模式 |
| **模擬模式** | **`Fn + Esc`** | 斷開連線並返回設定檔列表 |

---

## 疑難排解

- **電視盒首次配對卡住（例如部分 Android TV / Fire TV）：**
  若個別電視盒在第一次配對時停住，請按一次 **`Fn + Esc`** 返回列表再重新進入，或在選單中使用 **New MAC & Unpair** 產生全新位址（同時先於電視藍牙設定中刪除舊裝置紀錄）。
- **無法將設定檔搬移至內建 Flash：**
  為保護內部儲存空間（特別是在 Cardputer-Adv Launcher 環境下），SYBR 會保留安全可用容量。若內建 Flash 空間不足，建議將該設定檔保留於 microSD 卡中。
- **USB-C 無法燒錄：**
  請進入 **下載模式**：關閉電源 **OFF** -> 按住 **`G0`** -> 開啟電源 **ON** -> 放開 **`G0`** 後重新嘗試。
- **查看詳細紀錄：**
  透過 USB-C 連接序列埠監視器（鮑率 **`115200`**，建議關閉 DTR/RTS），即可即時觀察執行紀錄。

---

## 授權條款

本專案採用 [MIT License](../LICENSE) 授權。Copyright (c) 2026 Te Meng.
