<div align="center">

<img src="../assets/cover.png" alt="SYBR — Save Your Bluetooth Remotes" width="720" />

# SYBR — Save Your Bluetooth Remotes

**專為 M5Stack Cardputer-Adv 打造的獨立藍牙遙控器複製與模擬工具**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）能將您的 **M5Stack Cardputer-Adv** 變身為獨立的低功耗藍牙遙控器複製、管理與多裝置遙控工具 —— 不需任何紅外線硬體或手機 App。

您可以直接擷取實體藍牙電視／串流盒遙控器（Android TV、Google TV / Chromecast、Fire TV、ONN 以及藍牙遙控器等）的按鍵訊號，綁定至 Cardputer-Adv 鍵盤上的任意按鍵，並透過每份設定檔專屬的獨立藍牙身分，在一台 Cardputer-Adv 上同時管理並切換多台互不干擾的藍牙裝置。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR 主畫面" width="320" />
</p>

---

## 主要特色

- **模式 1 — 學習遙控器：**
  - 掃描周圍藍牙裝置時即時顯示探索結果（無須等待整個掃描完成），並將藍牙遙控器優先置頂顯示。
  - 自動完成需要配對的遙控器配對程序，對較舊款遙控器自動退回 Legacy BLE 配對，免配對遙控器亦可直接讀取；若遙控器未進入配對模式也會提供更清楚的提示。
  - 直覺互動式學習：按一下實體遙控器按鍵 -> 輸入按鍵名稱 -> 按下要綁定的 Cardputer-Adv 按鍵。
  - **隨時補充新按鍵：** 之後想再加學按鍵時，可直接在操作選單選擇 **Learn More Buttons** 追加至現有設定檔，或在存檔時輸入相同名稱並選擇 **Merge (Add Buttons)** 合併保留舊按鍵。
- **模式 2 — 模擬遙控器：**
  - 呈現乾淨標準的藍牙遙控器設定，減少廠牌私有額外服務造成的電視配對異常。
  - 內建通用標準設定 **Standard HID Fallback**，提供 **37 個統一 Android TV 與多媒體按鍵**（方向、播放／音量、頻道 +/-、節目表、搜尋、資訊、字幕、紅綠黃藍彩鍵及數字 0–9），並支援自訂廣播藍牙名稱 **Edit BLE Name**（≤18 字元直接寫入主廣播封包）、裝置類型 **BLE Type**（`Keyboard` / `Remote` / `HID`）及 **Save as Profile**（另存為獨立設定檔與專屬藍牙位址）。
  - 針對 Android TV、Google TV、Fire TV、電腦、手機與平板提供穩定的配對與快速自動回連體驗。
  - 雙操作模式（按 **`OPT`** 隨時切換）：
    - **`[KEYS]` 快捷鍵模式：** 按下綁定的 Cardputer-Adv 按鍵立即發送指令，放開時自動釋放。
    - **`[LIST]` 列表模式：** 使用上下方向鍵循環瀏覽所有已學按鍵並按 **`Enter`** 觸發（未綁定快捷鍵的按鍵也能隨時使用）。
- **多裝置隔離（每份設定檔獨立藍牙身分）：**
  - 每份遙控器設定檔都會在本機儲存一組專屬的藍牙位址。
  - 從「客廳電視」切換至「臥室電視棒」時，Cardputer-Adv 的藍牙身分會同步切換，原本的電視盒不會在背景誤連搶佔連線。
- **分享設定檔不洩漏隱私（歡迎至社群倉庫下載與投稿）：**
  - 匯出的 `/sybr/remotes/*.json` 設定檔**完全不包含裝置位址或配對金鑰**。
  - 當您將 `.json` 設定檔分享給其他使用者時，對方的 Cardputer-Adv 會自動產生屬於自己的全新私有藍牙位址並獨立配對。
  - 歡迎前往 **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** 下載現成遙控器設定檔，或分享您錄製的新遙控器！
- **在 microSD 卡與內建 Flash 之間自由搬移設定檔：**
  - 單一清單同時顯示 **microSD 卡（`[SD]`）** 與 **內建 Flash（`[FL]`）** 中的所有設定檔。
  - 在設定檔清單按下 **`m`**（或於 **`Tab`** 操作選單點選 **Move to Flash / Move to microSD**），即可安全搬移設定檔並保留原本的配對紀錄。
  - 自動偵測並安全掛載現有的 **LittleFS**、**SPIFFS** 或 **FAT** 資料分割區（不限標籤、不會覆寫 Launcher 中其他 App 的資料），並於搬移前檢查剩餘空間。
- **機內完整管理與首尾循環選單：**
  - **重新對應按鍵（Remap Key）：** 隨時更換任一按鍵綁定的 Cardputer-Adv 實體鍵（亦可在設定檔列表按 `Tab` 離線編輯）。
  - **重新命名按鍵（Rename Button）：** 支援 **`Aa`**（Shift）與 **`Tab` / `Fn + Aa`**（**CAPS 大寫鎖定**），輕鬆輸入大小寫名稱。
  - **自訂排序：** 支援按鍵上移／下移、按 `A–Z` 排序、按加入順序排序；遙控器列表按 **`S`** 可切換 `A–Z` 與 `Last Changed（最近修改）`。
  - **首尾循環導覽：** 在所有選單中，位於第一項按**上鍵**可直接跳至最後一項，位於最後一項按**下鍵**可直接回到第一項。
  - **獨立解除配對：** 長按 **`Fn + Backspace`（3 秒）** 僅解除目前設定檔配對，亦可更換新藍牙位址或執行 **Forget ALL Devices（清除全部已配對裝置）**。

---

## 硬體需求

- **M5Stack Cardputer-Adv**（`ESP32-S3FN8` / `Stamp-S3A`，8 MB Flash）
- 選配：**FAT32 格式 microSD 卡**（建議用於儲存與分享 `.json` 設定檔；未插卡亦可直接使用內部 Flash，設定檔也可於 SD 與 Flash 間互移）
- USB-C 傳輸線（僅在透過電腦燒錄時需要；若使用 Launcher 可直接由 SD 卡或 OTA 啟動）

---

## 一般使用者快速開始（3 種安裝方式）

### 方式一：透過 Cardputer-Adv Launcher / M5Launcher 安裝（最簡單，免電腦燒錄）
若您的 Cardputer-Adv 已安裝 **bmorcelli 的 Launcher**：
1. 前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 頁面下載 **`SYBR-Cardputer-Adv-Launcher.bin`**。
2. 將 `.bin` 檔案複製到 microSD 卡（例如 `/apps/` 資料夾或根目錄）。
3. 插入 microSD 卡進入 Launcher，選擇 `SYBR-Cardputer-Adv-Launcher.bin` 即可立即啟動！首頁左上角會顯示 **SYBR v1.2.0**。

### 方式二：M5Burner、網頁燒錄工具或 `esptool` 完整刷寫（獨立安裝）
若您想直接透過 USB-C 單獨燒錄 SYBR：
1. 可直接在 **M5Burner** 中搜尋 **SYBR** 燒錄，**或**前往 [GitHub Releases](https://github.com/tmeng94/SYBR/releases) 下載整包檔案 **`SYBR-Cardputer-Adv-Merged-8MB.bin`**。
2. 讓 Cardputer-Adv 進入 **下載模式（Download Mode）**：
   - 電源開關切至 **OFF** -> 按住 **`G0`** 按鈕不放 -> 電源開關切回 **ON** -> 放開 **`G0`**。
3. 若使用整包 `.bin` 手動燒錄，請開啟 [ESPTool-JS](https://espressif.github.io/esptool-js/)（連線後填入位址 **`0x0`**，選擇 `SYBR-Cardputer-Adv-Merged-8MB.bin` 並燒錄），或使用指令列：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-Cardputer-Adv-Merged-8MB.bin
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
3. 掃描完成後（遙控器裝置會優先排列於最上方），以 **`Up (;) / Down (.)`** 選擇遙控器並按 **`Enter`**。
4. SYBR 會自動連線配對並讀取遙控器按鍵配置。
5. 畫面顯示 *"Press a button on the real remote..."* 時：
   - 按一下實體遙控器上的按鍵；
   - 使用 Cardputer-Adv 鍵盤輸入按鍵名稱（如 `Power`、`OK`、`Vol+`；按住 **`Aa`** 為 Shift 大寫，按 **`Tab` / `Fn+Aa`** 切換 **`[CAPS]`** 大寫鎖定），按 **`Enter`** 確認；
   - 按下欲綁定的 Cardputer-Adv 鍵盤按鍵（如方向上 `;`、`Enter`、`Backspace` 等），或按 **`OPT`** 暫不綁定快捷鍵（留於 `[LIST]` 列表使用）；
   - 重複以上步驟學習所有常用按鍵。
6. 按下 **`Fn + S`** 儲存設定檔，輸入名稱（如 `LivingRoomTV`）後按 **`Enter`**。若該名稱已存在，可選擇 **Merge (Add Buttons)** 將新按鍵合併至舊設定檔，或 **Overwrite (Replace)** 覆蓋舊檔。

| 1. 掃描並選擇遙控器 | 2. 已連線，等待按鍵 | 3. 為按鍵命名 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="學習模式 - 掃描裝置" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="學習模式 - 已連線等待按鍵" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="學習模式 - 輸入按鍵名稱" width="250" /> |

| 4. 綁定 Cardputer-Adv 按鍵 | 5. 學習完成（按 `Fn+S` 儲存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="學習模式 - 綁定鍵盤按鍵" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="學習模式 - 學習成功" width="250" /> |

### 2. 模擬遙控器並與電視配對（模式 2：Emulate Remote）
1. 在首頁按下 **`2`**（或選擇 **2. Emulate Remote**）。
2. 選擇已儲存的設定檔（`[SD]` 或 `[FL]`，或 **Standard HID Fallback**）並按 **`Enter`**。
3. 在電視／電視棒／手機／電腦的藍牙設定中搜尋並配對該裝置。
4. 狀態列顯示 **`PAIRED`**（`Connected & Paired`）後，即可在 **`[KEYS]`** 模式直接按鍵控制，或按 **`OPT`** 切換至 **`[LIST]`** 列表模式按 **`Enter`** 發送任一按鍵。

> **小提示：** 在設定檔列表畫面按下 **`Tab`**，不須開啟藍牙廣播即可離線編輯已儲存設定檔或 **Standard HID Fallback**（編輯藍牙名稱、裝置類型、另存為獨立設定檔、調整鍵位綁定、重新命名、排序、補充新按鍵或搬移儲存位置）。

| 等待配對（`PAIRING`） | 已連線並遙控中（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="模擬模式 - 等待配對" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="模擬模式 - 已連線並配對" width="250" /> |

### 3. 為現有遙控器追加學習新按鍵
當初複製遙控器時漏錄了幾個按鍵？您隨時可以追加新按鍵，既不會覆蓋原有按鍵，也不會破壞電視端已配對狀態：
- **從現有設定檔追加（推薦）：** 在模式 2 開啟設定檔（或在設定檔列表按 **`Tab`** 離線編輯），打開 **`Tab`** 操作選單，選擇 **`Learn More Buttons`**，再次連線實體遙控器錄製新按鍵後按 **`Fn + S`** 儲存更新。
- **從學習模式合併：** 直接在模式 1 錄製新按鍵，按 **`Fn + S`** 後輸入相同設定檔名稱，再選擇 **`1. Merge (Add Buttons)`**。

### 4. 在 microSD 與內建 Flash 之間搬移設定檔
- 有插入 microSD 卡時，新增的設定檔預設存於 **microSD**；未插卡時則存於 **內建 Flash**。
- 在設定檔列表選中任意設定檔按下 **`m`**（或在 **`Tab`** 操作選單選擇 **Move to Flash / Move to microSD**），即可在兩個儲存區之間安全搬移。搬入內建 Flash 時會自動檢查並保留安全餘裕，確保在 Cardputer-Adv Launcher 下也能安全運作。

### 5. 編輯、排序與隔離多台裝置
- 在模擬畫面（或離線編輯畫面）按下 **`Tab`**（或 **`Fn + Tab`**）即可開啟 **Actions 選單**：
  - **Remap Key：** 重新對應按鍵所綁定的 Cardputer-Adv 實體鍵。
  - **Rename Button：** 修改按鍵顯示名稱（支援大小寫）。
  - **Move Button Up / Down / Sort A–Z / Sort Last Added：** 調整按鍵排列順序。
  - **Edit BLE Name：** 變更對外廣播的藍牙名稱（支援已儲存設定檔與 **Standard HID Fallback**；≤18 字元直接置於主廣播封包）。
  - **BLE Type：** 在 **`Keyboard`**、**`Remote`** 與 **`HID`** 之間切換廣播裝置類型。
  - **Save as Profile：** 將自訂的 **Standard HID Fallback** 另存為獨立 `.json` 設定檔（具備專屬藍牙位址）。
  - **Learn More Buttons：** 再次連線實體遙控器為目前設定檔追加新按鍵。
  - **Unpair This Profile / New MAC & Unpair：** 僅解除目前設定檔配對或產生全新藍牙位址。
  - **Forget ALL Devices：** 清除所有已儲存的 SYBR 藍牙配對紀錄。
  - **Move to Flash / Move to microSD：** 於內建 Flash 與 SD 卡之間搬移設定檔。
- 在設定檔列表畫面按下 **`S`**，可在 **按字母 A–Z** 與 **按最近修改（Last Changed）** 之間切換排序。

| 操作選單：重對應、改名、排序 | 操作選單：解配、新 MAC、搬移儲存 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="操作選單 - 重新對應、改名與排序" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="操作選單 - 解除配對、更換 MAC 與搬移" width="250" /> |

### 6. 下載社群設定檔、安全分享與貢獻遙控器
- **下載現成遙控器設定檔：** 前往社群倉庫 **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** 瀏覽並下載已錄製好的 `.json` 檔案（涵蓋 Amazon Fire TV、onn. Android TV、TiVo Stream 4K、LEONET Life Stick 等）。只需將 `.json` 複製到 microSD 卡的 `/sybr/remotes/` 目錄，即可直接在模式 2 使用，不需手邊有實體遙控器！
- **貢獻您的遙控器設定檔：** 擷取到尚未收錄的新遙控器，或為現有遙控器補齊按鍵了嗎？歡迎參閱 **[SYBR-Profiles 貢獻指南](https://github.com/tmeng94/SYBR-Profiles/blob/main/CONTRIBUTING.md)** 提交 Pull Request（支援直接在瀏覽器上傳檔案，無須撰寫程式）。
- **隱私安全保證：** 所有 `.json` 檔案僅記錄按鍵設定 —— **不含任何裝置位址或配對金鑰**，可安心公開分享；每台 Cardputer-Adv 都會自動建立各自專屬的私有藍牙身分。

---

## 快捷鍵一覽表

| 畫面環境 | 按鍵組合 | 功能說明 |
| :--- | :--- | :--- |
| **主選單** | **`1`** / **`2`** | 快速進入 學習模式 / 模擬模式 |
| **游標導覽** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（所有選單皆支援首尾循環） |
| **游標導覽** | **`Enter`** / **`Esc (\`)`** | 確認 / 返回 |
| **文字輸入框** | 按住 **`Aa`** | Shift（暫時輸入大寫或符號） |
| **文字輸入框** | **`Tab`** 或 **`Fn + Aa`** | 切換 **`[CAPS]`** 大寫鎖定 |
| **學習模式** | **`Fn + S`** | 儲存（或合併更新）目前錄製的設定檔 |
| **學習模式** | **`Fn + Esc`** | 安全離開學習模式 |
| **設定檔列表** | **`m`** | 在 microSD 與內建 Flash 間搬移選中的設定檔 |
| **設定檔列表** | **`S`** | 切換排序方式（`A–Z` / `Last Changed`） |
| **設定檔列表** | **`Tab`** | 離線編輯選中設定檔或 **Standard HID Fallback** |
| **模擬模式** | **`OPT`** | 切換 **`[KEYS]`（快捷鍵）** 與 **`[LIST]`（列表）** 模式 |
| **模擬模式** | **`Tab`** 或 **`Fn + Tab`** | 開啟操作選單（重新對應、改名、追加按鍵、搬移、解配、說明） |
| **模擬模式** | 長按 **`Fn + Bksp`**（3 秒） | 僅解除目前設定檔配對並重新進入配對模式 |
| **模擬模式** | **`Fn + Esc`** | 斷開連線並返回設定檔列表 |

---

## 疑難排解

- **電視盒首次配對卡住（例如部分 Android TV / Fire TV）：**
  若個別電視盒在第一次配對時停住，請按一次 **`Fn + Esc`** 返回列表再重新進入，或在選單中使用 **New MAC & Unpair** 產生全新位址（同時先於電視藍牙設定中刪除舊裝置紀錄）。
- **無法將設定檔搬移至內建 Flash（`NoFS` / `Flash FS unsupported`）：**
  SYBR 會自動掛載可寫入的 **LittleFS**、**SPIFFS** 或 **FAT** 資料分割區並保留安全餘裕。在 **bmorcelli 的 Launcher** 下，若尚未建立資料分割區，或分割區內含未格式化的舊資料，SYBR 會顯示 `NoFS` / `Flash: None` 或 `Flash FS unsupported (kept safe)`，不會誤清其他 App 的資料。請在 Launcher 的 **PMan**（分割區管理器）建立並格式化一個小型 `SPIFFS`/`LittleFS`/`FAT` 分割區（例如 256 KB–1 MB）即可啟用內建 Flash。
- **USB-C 無法燒錄：**
  請進入 **下載模式**：關閉電源 **OFF** -> 按住 **`G0`** -> 開啟電源 **ON** -> 放開 **`G0`** 後重新嘗試。
- **查看詳細紀錄：**
  透過 USB-C 連接序列埠監視器（鮑率 **`115200`**，建議關閉 DTR/RTS），即可即時觀察執行紀錄。

---

## 授權條款

本專案採用 [MIT License](../LICENSE) 授權。Copyright (c) 2026 Te Meng.
