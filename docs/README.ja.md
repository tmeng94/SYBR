<div align="center">

<img src="../assets/cover.png" alt="SYBR — Save Your Bluetooth Remotes" width="720" />

# SYBR — Save Your Bluetooth Remotes

**M5Stack Cardputer-Adv 向けスタンドアロン Bluetooth リモコンクローン＆エミュレーター**

[English](../README.md) | [简体中文](README.zh-Hans.md) | [繁體中文](README.zh-Hant.md) | [日本語](README.ja.md)

</div>

---

**SYBR**（*Save Your Bluetooth Remotes*）は、**M5Stack Cardputer-Adv** をスタンドアロンの Bluetooth リモコンクローン＆マルチデバイス操作ツールに変えるファームウェアです。赤外線（IR）部品やスマートフォンアプリは不要です。

市販の Bluetooth テレビ／ストリーミング端末用リモコン（Android TV、Google TV / Chromecast、Fire TV、ONN、Bluetooth プレゼンター等）から直接ボタン信号を学習し、Cardputer-Adv の任意のキーに割り当てることができます。さらに、プロファイルごとに独立した Bluetooth アドレスを持つため、複数の機器を混信なく切り替えられます。

<p align="center">
  <img src="../assets/screenshots/home.png" alt="SYBR ホーム画面" width="320" />
</p>

---

## 主な機能

- **モード 1 — リモコン学習：**
  - 周囲の Bluetooth デバイスをスキャン中にリアルタイム表示し（スキャン完了待ちなし）、リモコン機器を一覧の上位にわかりやすく表示。
  - ペアリングが必要なリモコンとは自動ペアリング（古いリモコン向けの Legacy BLE フォールバック対応）し、ペアリング不要のリモコンともそのまま学習可能。ペアリング待機中でない場合も分かりやすい診断を表示します。
  - かんたん対話式学習：実機リモコンのボタンを押す → 名前を入力 → 割り当てる Cardputer-Adv のキーを押すだけで完了。
  - **あとからボタンを追加学習：** すでに作成したプロファイルにも、アクションメニューの **Learn More Buttons** から追加したり、同じ名前で保存して **Merge (Add Buttons)** を選ぶことで、既存ボタンを消さずに新しいボタンを追加できます。
- **モード 2 — リモコンエミュレート：**
  - 標準的な Bluetooth リモコンとして動作し、テレビ側でペアリングに失敗しやすい不要な独自サービスを省いた構成になっています。
  - **37 個の標準 Android TV / メディアボタン**（十字キー、再生/音量、チャンネル +/-、番組表、検索、情報、字幕、4色ボタン、数字 0–9）を備えた **Standard HID Fallback** を内蔵。さらに **Edit BLE Name**（18 文字以下はプライマリ ADV パケットに直接掲載）、**BLE Type**（`Keyboard` / `Remote` / `HID`）、**Save as Profile**（独立アドレス付きの `.json` として保存）に対応しています。
  - Android TV / Google TV / Fire TV / PC / スマホ等との安定したペアリングとスムーズな再接続に対応。
  - **`OPT`** キーで 2 つの操作スタイルを切り替え可能：
    - **`[KEYS]` モード：** 割り当てた Cardputer-Adv キーを押すと対応ボタンの押下を送信し、離すと自動でリリースを送信。
    - **`[LIST]` モード：** 学習済みボタン一覧を上下キーでループ選択し、**`Enter`** で送信（キー未割り当てのボタンも呼び出し可能）。
- **マルチデバイス分離（プロファイル別 Bluetooth アドレス）：**
  - リモコンプロファイルごとに固有の Bluetooth アドレスが本体側に保存されます。
  - リビングのテレビから寝室のストリーミング端末へプロファイルを切り替えるとアドレスも切り替わるため、別の端末が勝手に自動接続して操作を奪う問題を防げます。
- **プライバシーに配慮したプロファイル共有＆コミュニティライブラリ：**
  - 保存される JSON ファイル（`/sybr/remotes/*.json`）には **デバイスアドレスもペアリング鍵も一切保存されません**。
  - `.json` ファイルを他のユーザーに共有しても、受け取った側の Cardputer-Adv で新しい固有のプライベートアドレスが自動生成されます。
  - **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** から作成済みリモコンをダウンロードしたり、自分のリモコン設定をコミュニティに提供できます！
- **microSD カード ⇔ 内蔵 Flash 間のプロファイル移動：**
  - **microSD（`[SD]`）** と **内蔵 Flash（`[FL]`）** の両方に保存されたプロファイルを一覧でまとめて表示。
  - プロファイル一覧で **`m`** を押す（または **`Tab`** アクションメニューから **Move to Flash / Move to microSD** を選ぶ）だけで、ペアリング情報を維持したまま保存先を移動可能。
  - 既存の **LittleFS** / **SPIFFS** / **FAT** データパーティションをラベルに依存せず自動検出して安全にマウントし（Launcher 上の他アプリのデータを誤消去しません）、移動前に空き容量をチェックします。
- **本体上での編集・ループ操作対応メニュー：**
  - **キー再割り当て（Remap Key）：** エミュレート中またはプロファイル一覧で **`Tab`** を押して、任意のボタンの割り当てキーを変更可能。
  - **ボタン名変更（Rename Button）：** **`Aa`**（Shift）や **`Tab` / `Fn + Aa`**（**CAPS ロック**）で大文字・小文字を自由に入力してリネーム。
  - **並び替え：** ボタンの上下移動、A–Z ソート、追加順ソートに対応。プロファイル一覧では **`S`** で `A–Z` と `Last Changed（更新順）` を切り替え可能。
  - **ループ移動対応メニュー：** すべてのメニューで、先頭項目から **上キー** を押すと末尾項目へ、末尾項目から **下キー** を押すと先頭項目へ直接ループ移動できます。
  - **個別ペアリング解除：** **`Fn + Backspace`（3 秒長押し）** やメニューから、現在のプロファイルのみの解除・アドレス再生成・**Forget ALL Devices（全ペアリング削除）**が可能。

---

## 必要なハードウェア

- **M5Stack Cardputer-Adv**（`ESP32-S3FN8` / `Stamp-S3A`、Flash 8 MB）
- 任意：**FAT32 フォーマット済み microSD カード**（プロファイルの保存・共有に推奨。未挿入でも内蔵 Flash で動作し、SD ⇔ Flash 間で自由に移行可能）
- USB-C ケーブル（PC から直接書き込む場合。Launcher 経由なら SD/OTA のみで導入可能）

---

## かんたん導入ガイド（3 つの方法）

### 方法 1：Cardputer-Adv Launcher / M5Launcher から起動（最も簡単・PC 不要）
すでに **bmorcelli 氏の Launcher** を導入済みの場合：
1. [GitHub Releases](https://github.com/tmeng94/SYBR/releases) から **`SYBR-Cardputer-Adv-Launcher.bin`** をダウンロードします。
2. microSD カード（`/apps/` フォルダやルート直下）にコピーします。
3. Launcher を起動して `SYBR-Cardputer-Adv-Launcher.bin` を選択すればすぐに使えます。ホーム画面上部に **SYBR v1.2.0** と表示されます。

### 方法 2：M5Burner、Web Flasher、または `esptool` で単体書き込み
USB-C 経由で Cardputer-Adv 本体に直接書き込む場合：
1. **M5Burner** で **SYBR** を検索して直接書き込むか、[GitHub Releases](https://github.com/tmeng94/SYBR/releases) から **`SYBR-Cardputer-Adv-Merged-8MB.bin`** をダウンロードします。
2. Cardputer-Adv を **ダウンロードモード（Download Mode）** にします：
   - 電源スイッチ **OFF** → **`G0`** ボタンを押し続ける → 電源スイッチ **ON** → **`G0`** を離す。
3. 統合 `.bin` を手動で書き込む場合は、[ESPTool-JS](https://espressif.github.io/esptool-js/)（接続後、書き込みオフセット **`0x0`** に `SYBR-Cardputer-Adv-Merged-8MB.bin` を指定）または以下のコマンドで書き込みます：
   ```bash
   esptool --chip esp32s3 --baud 921600 write-flash 0x0 SYBR-Cardputer-Adv-Merged-8MB.bin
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
3. スキャン結果から目的のリモコン（リモコン機器が上部に表示されます）を **`Up (;) / Down (.)`** で選び、**`Enter`** を押します。
4. 接続とペアリングが自動で完了し、リモコンのボタン構成を読み込みます。
5. *「Press a button on the real remote...」* と表示されたら：
   - 実機リモコンのボタンを 1 つ押します；
   - Cardputer-Adv のキーボードでボタン名を入力（例：`Power`、`OK`、`Vol+`。**`Aa`** ホールドで Shift、**`Tab` / `Fn+Aa`** で **`[CAPS]`** 切り替え）し、**`Enter`** を押します；
   - 割り当てたい Cardputer-Adv 側のキーを押します（未割り当てで `[LIST]` 専用にする場合は **`OPT`**）；
   - 必要なボタン数だけ繰り返します。
6. 最後に **`Fn + S`** を押し、プロファイル名（例：`LivingRoomTV`）を入力して **`Enter`** で保存します。既存の名前と重複した場合は **Merge (Add Buttons)**（既存＋新規を統合）または **Overwrite (Replace)**（上書き）を選べます。

| 1. スキャン＆リモコン選択 | 2. 接続完了・入力待機 | 3. ボタン名を入力 |
| :---: | :---: | :---: |
| <img src="../assets/screenshots/learn-1-scan.png" alt="学習モード - デバイススキャン" width="250" /> | <img src="../assets/screenshots/learn-2-paired.png" alt="学習モード - 接続済み待機画面" width="250" /> | <img src="../assets/screenshots/learn-3-rename.png" alt="学習モード - ボタン名入力" width="250" /> |

| 4. Cardputer-Adv キー割り当て | 5. 学習完了（`Fn+S` で保存） |
| :---: | :---: |
| <img src="../assets/screenshots/learn-4-mapping.png" alt="学習モード - キー割り当て" width="250" /> | <img src="../assets/screenshots/learn-5-learned.png" alt="学習モード - 学習完了" width="250" /> |

### 2. リモコンとして動作・ペアリングする（モード 2：Emulate Remote）
1. ホーム画面で **`2`**（または **2. Emulate Remote**）を選択します。
2. 保存したプロファイル（`[SD]` / `[FL]`、または **Standard HID Fallback**）を選択し **`Enter`** を押します。
3. テレビ／ストリーミング端末／PC の Bluetooth 設定から新しいアクセサリとしてペアリングします。
4. 画面に **`PAIRED`**（`Connected & Paired`）と表示されたら、**`[KEYS]`** モードで割り当てキーを押すか、**`OPT`** で **`[LIST]`** モードに切り替えて一覧から **`Enter`** で操作できます。

> **ヒント：** プロファイル一覧画面で **`Tab`** を押すと、Bluetooth を開始せずに保存済みプロファイルや **Standard HID Fallback** をオフライン編集（BLE 名・種別変更、プロファイルとして保存、キー割り当て、名前変更、並び替え、ボタン追加学習、SD/Flash 移動）できます。

| ペアリング待機中（`PAIRING`） | 接続・ペアリング済み（`PAIRED`） |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-1-not-paired.png" alt="エミュレートモード - ペアリング待機" width="250" /> | <img src="../assets/screenshots/emulate-2-paired.png" alt="エミュレートモード - ペアリング済み" width="250" /> |

### 3. 作成済みリモコンに新しいボタンを追加する
最初に学習し忘れたボタンがあっても、既存ボタンやテレビとのペアリングを維持したまま後から追加できます：
- **保存済みプロファイルから追加（推奨）：** モード 2 でプロファイルを開く（または一覧で **`Tab`** を押してオフライン編集する）状態で **`Tab`** アクションメニューを開き、**`Learn More Buttons`** を選択して実機リモコンから追加ボタンを学習し、**`Fn + S`** で更新保存します。
- **学習モードから統合：** モード 1 で追加したいボタンを学習し、**`Fn + S`** で同じプロファイル名を入力して **`1. Merge (Add Buttons)`** を選びます。

### 4. microSD と内蔵 Flash 間でプロファイルを移動する
- microSD カード挿入時は新しいプロファイルが **SD カード** に、未挿入時は **内蔵 Flash** に保存されます。
- 一覧画面でプロファイルを選んで **`m`** を押すか、**`Tab`** メニューから **Move to Flash / Move to microSD** を選ぶと、保存先を相互に移動できます（内蔵 Flash 側は安全空き容量を確保した上で移動するため、Cardputer-Adv Launcher 環境でも安心です）。

### 5. ボタン編集・並び替え・デバイス切り替え
- エミュレート中（またはオフライン編集中）に **`Tab`**（または **`Fn + Tab`**）を押すと **Actions メニュー** が開きます：
  - **Remap Key：** 選択中のボタンに対応する Cardputer-Adv キーを変更。
  - **Rename Button：** ボタン表示名を変更（Shift / CAPS ロック対応）。
  - **Move Button Up / Down / Sort A–Z / Sort Last Added：** ボタンの表示順を変更。
  - **Edit BLE Name：** 広告する Bluetooth 名を変更（保存済みプロファイル・**Standard HID Fallback** 両対応。18 文字以下はプライマリ ADV パケットに直接格納）。
  - **BLE Type：** 広告するデバイス種別を **`Keyboard`** / **`Remote`** / **`HID`** で切り替え。
  - **Save as Profile：** カスタマイズした **Standard HID Fallback** を独立した Bluetooth アドレス付きの `.json` プロファイルとして保存。
  - **Learn More Buttons：** 実機リモコンに再接続してこのプロファイルにボタンを追加。
  - **Unpair This Profile / New MAC & Unpair：** 現在のプロファイルのみペアリング解除またはアドレス再発行。
  - **Forget ALL Devices：** SYBR に保存された全デバイスのペアリング情報を消去。
  - **Move to Flash / Move to microSD：** 内蔵 Flash と SD カード間でプロファイルを移動。
- プロファイル一覧画面で **`S`** を押すと、**A–Z 順** と **Last Changed（更新順）** を切り替えられます。

| アクションメニュー：再割り当て・名前・並び替え | アクションメニュー：解除・MAC 更新・移動 |
| :---: | :---: |
| <img src="../assets/screenshots/emulate-3-menu-1.png" alt="アクションメニュー - キー再割り当て・名前変更・並び替え" width="250" /> | <img src="../assets/screenshots/emulate-4-menu-2.png" alt="アクションメニュー - ペアリング解除・MAC 更新・Flash 移動" width="250" /> |

### 6. コミュニティプロファイルのダウンロード・提供＆安全な共有
- **作成済みプロファイルをダウンロード：** **[SYBR-Profiles](https://github.com/tmeng94/SYBR-Profiles)** でコミュニティ作成済みのリモコン `.json`（Amazon Fire TV、onn. Android TV、TiVo Stream 4K、LEONET Life Stick 等）を入手できます。ダウンロードした `.json` を microSD カードの `/sybr/remotes/` にコピーするだけで、実機リモコンが手元になくてもすぐモード 2 で使えます。
- **自分のリモコンをコミュニティへ提供（Contribute）：** まだ登録されていないリモコンを学習したり、不足していたボタンを追加した場合は、ぜひ **[SYBR-Profiles コントリビュートガイド](https://github.com/tmeng94/SYBR-Profiles/blob/main/CONTRIBUTING.md)** に沿って Pull Request をお送りください（ブラウザから直接アップロードでき、プログラミング知識は不要です）。
- **プライバシー保護：** 保存される JSON ファイルにはボタン構成のみが記録され、**本体アドレスやペアリング鍵は一切含まれない**ため安心して共有できます。使用する各 Cardputer-Adv で自動的に固有の Bluetooth アドレスが生成されます。

---

## キーボードショートカット一覧

| 画面 | キー操作 | 動作 |
| :--- | :--- | :--- |
| **メインメニュー** | **`1`** / **`2`** | 学習モード / エミュレートモードを即座に開く |
| **基本操作** | **`;` `.` `,` `/`** | 上 / 下 / 左 / 右（全メニューでループ移動対応） |
| **基本操作** | **`Enter`** / **`Esc (\`)`** | 決定 / 戻る |
| **文字入力画面** | **`Aa`** 長押し | Shift（大文字・記号の一時入力） |
| **文字入力画面** | **`Tab`** または **`Fn + Aa`** | **`[CAPS]`** 大文字ロック切り替え |
| **学習モード** | **`Fn + S`** | 学習したプロファイルを保存（または統合更新） |
| **学習モード** | **`Fn + Esc`** | 学習モードを終了 |
| **プロファイル一覧** | **`m`** | 選択中のプロファイルを microSD ⇔ 内蔵 Flash 間で移動 |
| **プロファイル一覧** | **`S`** | 並び順切り替え（`A–Z` / `Last Changed`） |
| **プロファイル一覧** | **`Tab`** | 保存済みプロファイルまたは **Standard HID Fallback** をオフライン編集 |
| **エミュレート中** | **`OPT`** | **`[KEYS]`** モードと **`[LIST]`** モードを切り替え |
| **エミュレート中** | **`Tab`** または **`Fn + Tab`** | アクションメニュー（再割り当て、名前変更、ボタン追加、移動、解除、ヘルプ） |
| **エミュレート中** | **`Fn + Bksp`**（3 秒長押し） | 現在のプロファイルのみペアリング解除して再ペアリング待機 |
| **エミュレート中** | **`Fn + Esc`** | 切断してプロファイル一覧へ戻る |

---

## トラブルシューティング

- **一部の Android TV / Fire TV で初回ペアリングが進まない場合：**
  初回のみ接続待機で止まる場合は、**`Fn + Esc`** で一度抜けて入り直すか、メニューの **New MAC & Unpair** で新しいアドレスを発行してください（テレビ側の Bluetooth 一覧に古い登録がある場合は先に削除してください）。
- **内蔵 Flash へプロファイルを移動できない場合（`NoFS` / `Flash FS unsupported`）：**
  SYBR は書き込み可能な **LittleFS** / **SPIFFS** / **FAT** データパーティションを自動マウントし、安全空き容量を確保します。**bmorcelli 氏の Launcher** 環境でデータパーティションが存在しない場合や未フォーマットの旧データが残っている場合は、他アプリのデータ保護のため自動初期化せず `NoFS` / `Flash: None` または `Flash FS unsupported (kept safe)` と表示します。Launcher の **PMan**（パーティション管理）で小さめの `SPIFFS`/`LittleFS`/`FAT` パーティション（例：256 KB〜1 MB）を作成・フォーマットすれば内蔵 Flash が使えるようになります。
- **USB 書き込みが失敗する場合：**
  本体を **ダウンロードモード**（電源 **OFF** → **`G0`** を押したまま電源 **ON** → **`G0`** を離す）にしてから再度書き込んでください。
- **シリアルログの確認：**
  USB-C 経由でボーレート **`115200`**（DTR/RTS 無効推奨）に接続すると、詳細ログをリアルタイムで確認できます。

---

## ライセンス

[MIT License](../LICENSE) の下で公開されています。Copyright (c) 2026 Te Meng.
