<div align="center">

# SYBR — Save Your Bluetooth Remotes

**M5Stack Cardputer ADV 向けスタンドアロン BLE HID リモコンクローン＆エミュレーター**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）は、**M5Stack Cardputer ADV**（`ESP32-S3FN8`）をスタンドアロンの Bluetooth Low Energy（BLE）リモコンクローン＆マルチデバイスエミュレーターに変えるファームウェアです。**NimBLE 2.x** のみで動作し、赤外線（IR）は使用しません。

市販の Bluetooth テレビ／ストリーミング端末用リモコン（Android TV、Google TV / Chromecast、Fire TV、ONN、Bluetooth プレゼンター等）から直接ボタン信号を学習し、Cardputer ADV の任意のキーに割り当てることができます。さらに、プロファイルごとに独立した BLE アドレスを持つため、複数の機器を混信なく切り替えられます。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR ホーム画面" width="320" />
</p>

---

## 主な機能

- **モード 1 — リモコン学習（BLE Central モード）：**
  - 周囲の Bluetooth デバイスをスキャン（HID / リモコン機器を上位に表示し、電波強度順に並べ替え）。
  - ペアリングが必要なリモコンとは自動ペアリングし、ペアリング不要のリモコンともそのままシームレスに接続して学習できます。
  - 対話式学習ループ：実機リモコンのボタンを押す → 名前を入力 → 割り当てる Cardputer のキーを押す、を繰り返すだけで完了。
- **モード 2 — リモコンエミュレート（BLE Peripheral モード）：**
  - 標準的な Bluetooth HID サービスのみを公開し、ペアリング失敗の原因になりやすいメーカー独自の音声／OTA サービスを除外。
  - Fire TV の「その他の Bluetooth デバイス」メニューなどでも汎用的に使える **Standard HID Fallback**（標準キーボード＋メディアコントロール）を内蔵。
  - Android TV / Google TV / Fire TV 等との安定したペアリングとスムーズな再接続に対応。
  - **`OPT`** キーで 2 つの操作スタイルを切り替え可能：
    - **`[KEYS]` モード：** 割り当てた Cardputer キーを押すと対応ボタンの押下を送信し、離すと自動でリリース（解放）を送信。
    - **`[LIST]` モード：** 学習済みボタン一覧を上下キーでループ選択し、**`Enter`** で送信（キー未割り当てのボタンも呼び出し可能）。
- **マルチデバイス分離（プロファイル別 BLE アドレス）：**
  - リモコンプロファイルごとに固有の **Static Random BLE MAC アドレス** が生成され、本体側に保存されます。
  - リビングのテレビから寝室のストリーミング端末へプロファイルを切り替えると BLE アドレスも切り替わるため、別の端末が勝手に自動接続して操作を奪う問題を防げます。
- **プライバシーに配慮したプロファイル共有：**
  - 保存される JSON ファイル（`/sybr/remotes/*.json`）には **MAC アドレスもペアリング鍵も一切保存されません**。
  - `.json` ファイルを他のユーザーに共有しても、受け取った側の Cardputer ADV で新しい固有のプライベートアドレスが自動生成されます。
- **microSD カード ⇔ 内蔵 Flash 間のプロファイル移動：**
  - **microSD（`[SD]`）** と **内蔵 Flash（`[FL]`）** の両方に保存されたプロファイルを一覧でまとめて表示。
  - プロファイル一覧で **`m`** を押す（または **`Tab`** アクションメニューから **Move to Flash / Move to microSD** を選ぶ）だけで、ペアリング情報を維持したまま保存先を移動可能。
  - **Cardputer-Adv Launcher** 等で内蔵 Flash の空き容量が限られている場合でも安全に扱えるよう、安全マージン（24 KB 確保）チェックを内蔵。
- **本体上での編集・ループ操作対応メニュー：**
  - **キー再割り当て（Remap Key）：** エミュレート中またはプロファイル一覧で **`Tab`** を押して、任意のボタンの割り当てキーを変更可能。
  - **ボタン名変更（Rename Button）：** **`Aa`**（Shift）や **`Tab` / `Fn+Aa`**（**CAPS ロック**）で大文字・小文字を自由に入力してリネーム。
  - **並び替え：** ボタンの上下移動、A–Z ソート、追加順ソートに対応。プロファイル一覧では **`S`** で `A–Z` と `Last Changed（更新順）` を切り替え可能。
  - **ループ移動対応メニュー：** すべてのメニューで、先頭項目から **上キー** を押すと末尾項目へ、末尾項目から **下キー** を押すと先頭項目へ直接ループ移動できます。
  - **個別ペアリング解除：** **`Fn + Backspace`（3 秒長押し）** やメニューから、現在のプロファイルのみの解除・アドレス再生成・**Forget ALL Devices（全ペアリング削除）**が可能。

---

## 必要なハードウェア

- **M5Stack Cardputer ADV**（`ESP32-S3FN8` / StampS3A、Flash 8 MB）
- 任意：**FAT32 フォーマット済み microSD カード**（プロファイルの保存・共有に推奨。未挿入でも内蔵 Flash で動作し、SD ⇔ Flash 間で自由に移行可能）
- USB-C ケーブル（PC から直接書き込む場合。Launcher 経由なら SD/OTA のみで導入可能）

---

## かんたん導入ガイド（3 つの方法）

### 方法 1：Cardputer-Adv Launcher / M5Launcher から起動（最も簡単・PC 不要）
すでに **bmorcelli 氏の Launcher** を導入済みの場合：
1. [GitHub Releases](https://github.com/tmeng94/SYBR/releases) から **`SYBR-CardputerADV-Launcher.bin`** をダウンロードします。
2. microSD カード（`/apps/` フォルダやルート直下）にコピーします。
3. Launcher を起動して `SYBR-CardputerADV-Launcher.bin` を選択すればすぐに使えます。ホーム画面上部に **SYBR v1.0.0** と表示されます。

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
2. SYBR のホーム画面で **`1`** を押します（または **1. Learn Remote** を選択して Enter）。
3. スキャン結果から目的のリモコン（HID 対応機器が上部に表示されます）を **`Up (;) / Down (.)`** で選び、**`Enter`** を押します。
4. 接続とペアリングが自動で完了し、リモコンのボタン構成を読み込みます。
5. *「Press a button on the real remote...」* と表示されたら：
   - 実機リモコンのボタンを 1 つ押します；
   - Cardputer のキーボードでボタン名を入力（例：`Power`、`OK`、`Vol+`。**`Aa`** ホールドで Shift、**`Tab` / `Fn+Aa`** で **`[CAPS]`** 切り替え）し、**`Enter`** を押します；
   - 割り当てたい Cardputer 側のキーを押します；
   - 必要なボタン数だけ繰り返します。
6. 最後に **`Fn + S`** を押し、プロファイル名（例：`LivingRoomTV`）を入力して **`Enter`** で保存します。

| 1. スキャン＆リモコン選択 | 2. 接続完了・入力待機 | 3. ボタン名を入力 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="学習モード - デバイススキャン" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="学習モード - 接続済み待機画面" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="学習モード - ボタン名入力" width="250" /> |

| 4. Cardputer キー割り当て | 5. 学習完了（`Fn+S` で保存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="学習モード - キー割り当て" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="学習モード - 学習完了" width="250" /> |

### 2. リモコンとして動作・ペアリングする（モード 2：Emulate Remote）
1. ホーム画面で **`2`**（または **2. Emulate Remote**）を選択します。
2. 保存したプロファイル（`[SD]` / `[FL]`、または **Standard HID Fallback**）を選択し **`Enter`** を押します。
3. テレビ／ストリーミング端末／PC の Bluetooth 設定から新しいアクセサリとしてペアリングします。
4. 画面に **`PAIRED`**（`Connected & Paired`）と表示されたら、**`[KEYS]`** モードで割り当てキーを押すか、**`OPT`** で **`[LIST]`** モードに切り替えて一覧から **`Enter`** で操作できます。

> **ヒント：** プロファイル一覧画面で **`Tab`** を押すと、Bluetooth を開始せずにオフラインでキー割り当てや名前・並び順を編集できます。

| ペアリング待機中（`PAIRING`） | 接続・ペアリング済み（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="エミュレートモード - ペアリング待機" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="エミュレートモード - ペアリング済み" width="250" /> |

### 3. microSD と内蔵 Flash 間でプロファイルを移動する
- microSD カード挿入時は新しいプロファイルが **SD カード** に、未挿入時は **内蔵 Flash** に保存されます。
- 一覧画面でプロファイルを選んで **`m`** を押すか、**`Tab`** メニューから **Move to Flash / Move to microSD** を選ぶと、保存先を相互に移動できます（内蔵 Flash 側は 24 KB の安全空き容量を確保した上で移動するため、Cardputer-Adv Launcher 環境でも安心です）。

| アクションメニュー：再割り当て・名前・並び替え | アクションメニュー：解除・MAC 更新・移動 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="アクションメニュー - キー再割り当て・名前変更・並び替え" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="アクションメニュー - ペアリング解除・MAC 更新・Flash 移動" width="250" /> |

---

## キーボードショートカット一覧

| 画面 | キー操作 | 動作 |
| :--- | :--- | :--- |
| **メインメニュー** | **`1`** / **`2`** | 学習モード / エミュレートモードを即座に開く |
| **基本操作** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（全メニューでループ移動対応） |
| **基本操作** | **`Enter`** / **`Esc (\`)`** | 決定 / 戻る |
| **文字入力画面** | **`Aa`** 長押し | Shift（大文字・記号の一時入力） |
| **文字入力画面** | **`Tab`** または **`Fn + Aa`** | **`[CAPS]`** 大文字ロック切り替え |
| **学習モード** | **`Fn + S`** | 学習したプロファイルを JSON として保存 |
| **学習モード** | **`Fn + Esc`** | 学習モードを終了 |
| **プロファイル一覧** | **`m`** | 選択中のプロファイルを microSD ⇔ 内蔵 Flash 間で移動 |
| **プロファイル一覧** | **`S`** | 並び順切り替え（`A–Z` / `Last Changed`） |
| **プロファイル一覧** | **`Tab`** | 選択中のプロファイルのボタンをオフライン編集 |
| **エミュレート中** | **`OPT`** | **`[KEYS]`** モードと **`[LIST]`** モードを切り替え |
| **エミュレート中** | **`Tab`** または **`Fn + Tab`** | アクションメニュー（再割り当て、名前変更、並び替え、移動、解除、ヘルプ） |
| **エミュレート中** | **`Fn + Bksp`**（3 秒長押し） | 現在のプロファイルのみペアリング解除して再ペアリング待機 |
| **エミュレート中** | **`Fn + Esc`** | 切断してプロファイル一覧へ戻る |

---

## トラブルシューティング

- **一部の Android TV / Fire TV で初回ペアリングが進まない場合：**
  初回のみ接続待機で止まる場合は、**`Fn + Esc`** で一度抜けて入り直すか、メニューの **New MAC & Unpair** で新しいアドレスを発行してください（テレビ側の Bluetooth 一覧に古い登録がある場合は先に削除してください）。
- **内蔵 Flash へプロファイルを移動できない場合：**
  特に Cardputer-Adv Launcher 環境で空き容量不足による不具合を防ぐため、SYBR は内蔵 Flash に一定の安全空き容量を確保します。空き容量が足りない場合は microSD カード側でそのままご利用ください。
- **USB 書き込みが失敗する場合：**
  本体を **ダウンロードモード**（電源 **OFF** → **`G0`** を押したまま電源 **ON** → **`G0`** を離す）にしてから再度書き込んでください。
- **シリアルログの確認：**
  USB-C 経由でボーレート **`115200`**（DTR/RTS 無効推奨）に接続すると、詳細ログをリアルタイムで確認できます。

---

## ライセンス

[MIT License](../LICENSE) の下で公開されています。Copyright (c) 2026 Te Meng.
