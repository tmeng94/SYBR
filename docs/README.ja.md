<div align="center">

# SYBR — Save Your Bluetooth Remotes

**M5Stack Cardputer ADV 向けスタンドアロン BLE HID リモコンクローン＆エミュレーター**

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）は、**M5Stack Cardputer ADV**（`ESP32-S3FN8`）をスタンドアロンの Bluetooth Low Energy（BLE）HID リモコンクローン＆マルチデバイスエミュレーターに変えるファームウェアです。**NimBLE 2.x** のみで動作し、赤外線（IR）は使用しません。

市販の Bluetooth テレビ／ストリーミング端末用リモコン（Android TV、Google TV / Chromecast、Fire TV、ONN、ペアリング不要の BLE リモコン等）から直接ボタン信号を学習し、Cardputer ADV の任意のキーに割り当てることができます。さらに、プロファイルごとに独立した BLE MAC アドレスを持つため、複数の機器を混信なく切り替えられます。

---

## スクリーンショット（本体スクリーンショット機能付き）

> SYBR には本体単体でのスクリーンショット撮影機能が内蔵されています！**どの画面でも `Fn + P`** を押すと、`240×135` の無劣化 `.bmp` 画像が microSD カードの `/sybr/screenshots/`（SD 未挿入時は内蔵 LittleFS）に保存されます。PC 上で付属スクリプトを実行すれば、ドキュメント用の鮮明な 3 倍拡大 PNG に変換できます：
> ```bash
> python scripts/upscale_screenshots.py E:\sybr\screenshots docs\images 3
> ```
> <!-- docs/images/ に変換後の画像を配置したら、以下のコメントを解除して表示できます：
> | メインメニュー | 学習モード | エミュレートモード |
> | :---: | :---: | :---: |
> | ![メインメニュー](images/sybr_001.png) | ![学習モード](images/sybr_002.png) | ![エミュレートモード](images/sybr_003.png) |
> -->

---

## 主な機能

- **モード 1 — リモコン学習（BLE Central モード）：**
  - 周囲の BLE デバイスをスキャン（HID サービス `0x1812` を広告する機器を上位に表示し、RSSI 順に並べ替え）。
  - **アダプティブ暗号化対応：** Chromecast / Fire TV / ONN リモコンなどが要求する `"Just Works"` ペアリング・ボンディング（`secureConnection()`）を自動試行し、非暗号化リモコンの場合は非暗号化のまま GATT 読み取り・通知購読へ自動フォールバックします。
  - デバイス名、Appearance、Manufacturer Specific Data、PnP ID（`0x2A50`）、完全な HID Report Map（`0x2A4B`）、すべての HID Input Report（`0x2A4D` + `0x2908` Report ID）を取得・保存。
  - 対話式学習ループ：実機リモコンのボタンを押す → 名前を入力 → 割り当てる Cardputer のキーを押す、を繰り返すだけで完了。
- **モード 2 — リモコンエミュレート（BLE Peripheral モード）：**
  - 標準的な BLE HID（`0x1812`）、Device Information（`0x180A`）、Battery（`0x180F`）サービスのみを公開し、ペアリング失敗の原因になりやすいメーカー独自の音声／OTA サービスを除外。
  - Fire TV の「その他の Bluetooth デバイス」メニューなどでも汎用的に使える **Standard HID Fallback**（標準キーボード＋コンシューマーコントロール）を内蔵。
  - Android TV / Fire TV 向けペアリング安定化（初期 Input レポート事前セット、Output/Feature レポート生成、積極的 Security Request・接続パラメータ交渉）。
  - **`OPT`** キーで 2 つの操作スタイルを切り替え可能：
    - **`[KEYS]` モード：** 割り当てた Cardputer キーを押すと対応ボタンの押下パケットを送信し、離すと自動で全ゼロのリリース（解放）パケットを送信。
    - **`[LIST]` モード：** 学習済みボタン一覧を上下キーで選択し、**`Enter`** で送信（キー未割り当てのボタンも呼び出し可能）。
- **マルチデバイス分離（プロファイル別 Static Random MAC）：**
  - リモコンプロファイルごとに固有の **Static Random BLE MAC アドレス** が生成され、ESP32 本体の NVS に保存されます。
  - リビングのテレビから寝室のストリーミング端末へプロファイルを切り替えると BLE MAC も切り替わるため、別の端末が勝手に自動接続して操作を奪う問題を防げます。
- **プライバシーに配慮したプロファイル共有：**
  - 保存される JSON ファイル（`/sybr/remotes/*.json`）には **MAC アドレスもボンディング鍵も一切保存されません**。
  - `.json` ファイルを他のユーザーに共有しても、受け取った側の Cardputer ADV で新しい固有の Static Random MAC が自動生成されます。
- **本体上での編集・並び替え機能（`Tab` アクションメニュー）：**
  - **キー再割り当て（Remap Key）：** エミュレート中またはプロファイル一覧で **`Tab`** を押して、任意のボタンの割り当てキーを変更可能。
  - **ボタン名変更（Rename Button）：** **`Aa`**（Shift）や **`Tab` / `Fn+Aa`**（**CAPS ロック**）で大文字・小文字を自由に入力してリネーム。
  - **並び替え：** ボタンの上下移動、A–Z ソート、追加順ソートに対応。プロファイル一覧では **`S`** で `A–Z` と `Last Changed（更新順）` を切り替え可能。
  - **個別ペアリング解除：** **`Fn + Backspace`（3 秒長押し）** またはメニューから、他のリモコンのペアリングを消さずに現在のプロファイルのみを解除・MAC 再生成可能。
- **ストレージと自動データ移行：**
  - **microSD カード優先**（`/sybr/remotes/*.json`、ピン `SCK=40, MISO=39, MOSI=14, CS=12`）、未挿入時は内蔵 **LittleFS** に自動フォールバック。
  - 初回起動時に旧 `/remotebox/remotes/*.json` および NVS の MAC・ボンド情報を `/sybr/` へ自動移行します。

---

## 必要なハードウェア

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A、Flash 8 MB）
- 任意：**FAT32 フォーマット済み microSD カード**（プロファイルのバックアップ・共有やスクリーンショット保存に推奨。未挿入でも内蔵 LittleFS で動作します）
- USB-C ケーブル（PC から直接書き込む場合。Launcher 経由なら SD/OTA のみで導入可能）

---

## かんたん導入ガイド（3 つの方法）

### 方法 1：Cardputer-Adv Launcher / M5Launcher から起動（最も簡単・PC 不要）
すでに **bmorcelli 氏の Launcher** を導入済みの場合：
1. [GitHub Releases](https://github.com/tmeng94/SYBR/releases) から **`SYBR-CardputerADV-Launcher.bin`** をダウンロードします。
2. microSD カード（`/apps/` フォルダやルート直下）にコピーするか、Firmware Catalog 掲載後は Launcher の OTA 機能から直接導入します。
3. Launcher を起動して `SYBR-CardputerADV-Launcher.bin` を選択すればすぐに使えます。

### 方法 2：Web Flasher または `esptool` で単体書き込み
USB-C 経由で Cardputer ADV 本体に直接書き込む場合：
1. [GitHub Releases](https://github.com/tmeng94/SYBR/releases) から **`SYBR-CardputerADV-Merged-8MB.bin`** をダウンロードします。
2. Cardputer ADV を **ダウンロードモード（Download Mode）** にします：
   - 電源スイッチ **OFF** → **`G0`** ボタンを押し続ける → 電源スイッチ **ON** → **`G0`** を離す。
3. [ESPTool-JS](https://espressif.github.io/esptool-js/)（接続後、書き込みオフセット **`0x0`** に `SYBR-CardputerADV-Merged-8MB.bin` を指定）または以下のコマンドで書き込みます：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-CardputerADV-Merged-8MB.bin
   ```
4. 書き込み完了後、電源を入れ直します。

### 方法 3：PlatformIO でソースからビルド
```bash
git clone https://github.com/tmeng94/SYBR.git
cd SYBR
pio run -t upload
pio device monitor -b 115200
```

---

## 基本的な使い方

### 1. 実機リモコンを学習する（モード 1：Learn Remote）
1. 実機の Bluetooth リモコンを**ペアリングモード**にします（一般的には `Home + Back` や `左 + メニュー` 長押しなど、リモコンの取扱説明書をご参照ください）。
2. SYBR のメインメニューで **`1`** を押します（または **1. Learn Remote** を選択して Enter）。
3. スキャン結果から目的のリモコン（HID `0x1812` 対応機器が上部に表示されます）を **`Up (;) / Down (.)`** で選び、**`Enter`** を押します。
4. 接続後、`"Just Works"` 暗号化を試行し（非対応の非暗号化リモコンでは自動継続）、HID Report Map を取得します。
5. *「Press a button on the real remote...」* と表示されたら：
   - 実機リモコンのボタンを 1 つ押します；
   - Cardputer のキーボードでボタン名を入力（例：`Power`、`OK`、`Vol+`。**`Aa`** ホールドで Shift、**`Tab` / `Fn+Aa`** で **`[CAPS]`** 切り替え）し、**`Enter`** を押します；
   - 割り当てたい Cardputer 側のキーを押します；
   - 必要なボタン数だけ繰り返します。
6. 最後に **`Fn + S`** を押し、プロファイル名（例：`LivingRoomTV`）を入力して **`Enter`** で保存します。

### 2. リモコンとして動作・ペアリングする（モード 2：Emulate Remote）
1. メインメニューで **`2`**（または **2. Emulate Remote**）を選択します。
2. 保存したプロファイル（または **Standard HID Fallback**）を選択し **`Enter`** を押します。
3. テレビ／ストリーミング端末／PC の Bluetooth 設定から新しいアクセサリとしてペアリングします。
4. 画面に **`Bonded`** と **`Enc`** が表示されたら、**`[KEYS]`** モードで割り当てキーを押すか、**`OPT`** で **`[LIST]`** モードに切り替えて一覧から **`Enter`** で操作できます。

> **ヒント：** プロファイル一覧画面で **`Tab`** を押すと、BLE アドバタイズを開始せずにオフラインでキー割り当てや名前・並び順を編集できます。

---

## キーボードショートカット一覧

| 画面 | キー操作 | 動作 |
| :--- | :--- | :--- |
| **全画面共通** | **`Fn + P`** | 現在の画面（`240×135`）を `/sybr/screenshots/` に `.bmp` 保存 |
| **メインメニュー** | **`1`** / **`2`** | 学習モード / エミュレートモードを即座に開く |
| **基本操作** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右 |
| **基本操作** | **`Enter`** / **`Esc (\`)`** | 決定 / 戻る |
| **文字入力画面** | **`Aa`** 長押し | Shift（大文字・記号の一時入力） |
| **文字入力画面** | **`Tab`** または **`Fn + Aa`** | **`[CAPS]`** 大文字ロック切り替え |
| **学習モード** | **`Fn + S`** | 学習したプロファイルを JSON として保存 |
| **学習モード** | **`Fn + Esc`** | 学習モードを終了（BLE スタックを安全にリセット） |
| **プロファイル一覧** | **`S`** | 並び順切り替え（`A–Z` / `Last Changed`） |
| **プロファイル一覧** | **`Tab`** | 選択中のプロファイルのボタンをオフライン編集 |
| **エミュレート中** | **`OPT`** | **`[KEYS]`** モードと **`[LIST]`** モードを切り替え |
| **エミュレート中** | **`Tab`** または **`Fn + Tab`** | アクションメニュー（再割り当て、名前変更、並び替え、MAC 更新、ヘルプ） |
| **エミュレート中** | **`Fn + Bksp`**（3 秒長押し） | 現在のプロファイルのみペアリング解除して再ペアリング待機 |
| **エミュレート中** | **`Fn + Esc`** | 切断してプロファイル一覧へ戻る |

---

## トラブルシューティング

- **一部の Android TV / Fire TV で初回ペアリングが進まない場合：**
  SYBR は初回ペアリング安定化のため Security Request 送信や初期 HID レポート設定を行っていますが、稀に初回のみ接続待機で止まる場合があります。その場合は **`Fn + Esc`** で一度抜けて入り直すか、メニューの **New MAC & Unpair** で新しい MAC を発行してください（テレビ側の Bluetooth 一覧に古い登録がある場合は先に削除してください）。
- **USB 書き込みが失敗する場合：**
  本体を **ダウンロードモード**（電源 **OFF** → **`G0`** を押したまま電源 **ON** → **`G0`** を離す）にしてから再度書き込んでください。
- **シリアルログの確認：**
  USB-C 経由でボーレート **`115200`**（DTR/RTS 無効推奨）に接続すると、NimBLE の GAP/GATT/SMP イベントやスクリーンショット保存ログをリアルタイムで確認できます。

---

## Cardputer-Adv Launcher カタログ連携

Launcher / M5Launcher 向けバイナリ仕様およびカタログ登録手順については [Launcher Catalog ガイド](LAUNCHER_CATALOG.md) をご覧ください。

## ライセンス

[MIT License](../LICENSE) の下で公開されています。Copyright (c) 2026 Te Meng.
