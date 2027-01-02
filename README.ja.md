# MiraiPanel

[English](README.md) | [開発ロードマップ](doc/ROADMAP.md) | [リリース前の確認項目](doc/RELEASE_CHECKLIST.md)

ESP32-S3と電子ペーパーを使用した、日本国内向けの自作天気予報端末です。気象庁の予報データを取得し、モノクロ画面に表示します。

> **v1.1.0-preview.1 · ソースコード先行公開**
> CrowPanelの実機で、スマートフォンからの設定、予報の表示、Web設定を確認しました。iPhoneでの設定と24時間の連続動作は未確認です。写真はv1.0.0-preview.2で撮影したもので、発表時刻の表示はまだありません。書き込み用のバイナリは配布していません。

![MiraiPanelの実機](doc/png/screenphoto.jpg)

## 主な機能

- 3日間の天気予報表示
- 画面のQRコードを使った、スマートフォンからのWi-Fiと地域の設定
- 予報の発表時刻と、予報が古いときのお知らせ
- 日本の都市名による予報地域の設定
- 電子ペーパーの全画面更新・部分更新
- ブラウザからの設定変更、画面確認、ログ表示
- OTAによるファームウェア更新（任意）
- PNG/SVG画像からの表示用ビットマップ生成

現在は開発中のプレビュー版です。Web機能を優先して連続動作する構成になっており、バッテリー駆動時間やディープスリープは未検証です。

## 開発環境・ハードウェア

| 項目 | 内容 |
| --- | --- |
| ボード | Elecrow CrowPanel ESP32-S3 5.79インチ E-Paper HMI |
| 解像度 | 792 × 272 |
| フレームワーク | Arduino |
| 開発環境 | PlatformIO |
| フラッシュ | 8 MB |
| ファイルシステム | LittleFS |

[N8R8のボード定義](boards/esp32-s3-devkitc1-n8r8.json)を同梱しています。PlatformIOではプロジェクトのルートフォルダーを開いてください。使用するプラットフォームとライブラリのバージョンは [platformio.ini](platformio.ini) で指定しています。

他のボードを使用する場合は、[ピン設定](lib/Board/Board.h)と実機の仕様を確認してください。

## セットアップ

1. VS CodeとPlatformIOをインストールします。
2. リポジトリをクローンし、プロジェクトのルートを開きます。
3. スマートフォンで設定する場合は、設定ファイルは不要です。手順5へ進んでください。
4. あらかじめ設定を書き込む場合や、OTAを使用する場合は、`data/config.json.example` を `data/config.json` にコピーし、Wi-FiのSSIDとパスワード、都市名を設定します。Web機能とOTAを使用する場合は、`security.web_password` と `security.ota_password` にそれぞれ異なるパスワードを設定してください。半角英数字や記号で12文字以上を推奨します。ファームウェアはバイト数で判定し、12バイト未満の場合は該当機能を無効にします。
5. 既存の設定をバックアップしてからUSBで接続し、以下のコマンドを順に実行します。

```bash
pio run
pio run -t upload
pio run -t uploadfs
pio device monitor -b 115200
```

**書き込み前に設定をバックアップしてください。** 旧版ではブラウザから設定ファイル全体を読み取れるため、必ず先に新しいファームウェアを書き込んでください。その後、`uploadfs` で設定とWebファイルを書き込みます。既存のファイルはすべて上書きされます。書き込み後にボードをリセットします。Wi-Fiに接続できる設定がない場合は、画面に次の設定方法が表示されます。

実機を接続せずにビルドを確認する場合は、`pio run` と `pio run -t buildfs` を実行します。`data/config.json` や個人設定を含むLittleFSイメージは公開しないでください。

## スマートフォンでのWi-Fi設定

Wi-Fiが未設定のとき、または起動から30秒以内に接続できないときは、画面に設定方法を表示します。

1. 画面のQRコードをスマートフォンで読み取り、`MiraiPanel-Setup` に接続します。
2. 設定画面が自動で開かない場合は、ブラウザで `http://192.168.4.1/` を開きます。
3. 自宅のWi-Fiと市区町村を保存すると、端末が再起動して接続します。

設定画面では、Web画面用のパスワードも決められます。保存済みのWi-Fiがある場合は、設定画面を使っていない間、1分ごとに再接続を試みます。接続用のパスワードとBluetoothの番号は起動のたびに変わり、端末の画面だけに表示されます。

### Bluetooth LE

専用アプリはありません。nRF ConnectなどのBLEアプリから、画面の6桁の番号でペアリングし、次の形式のJSONを書き込みます。番号を5回間違えると、再起動するまでBluetoothを停止します。

| | |
| --- | --- |
| デバイス名 | `MiraiPanel` |
| サービス | `7e57a000-4f9b-4b85-9b25-2c3f8f2d7001` |
| 設定（書き込み） | `7e57a001-4f9b-4b85-9b25-2c3f8f2d7001` |
| 状態（読み取り・通知） | `7e57a002-4f9b-4b85-9b25-2c3f8f2d7001` |

```json
{"wifi_ssid": "YourWiFi", "wifi_password": "YourPassword", "weather_city": "川崎市"}
```

`refresh_interval`、`full_refresh_every_n`、`timezone_offset`、`web_password` も指定できます。

## Webインターフェース

同じWi-Fiにつないだブラウザで、端末の画面の下に表示されるアドレス（例：`http://192.168.1.12/`）を開きます。`http://miraipanel.local/` でも開けますが、パソコンやスマートフォンによっては見つからないことがあります。ユーザー名は `admin`、パスワードは設定したWeb用パスワードです。

| ページ | 内容 |
| --- | --- |
| `/` | 電子ペーパーの画面 |
| `/settings` | Wi-Fi・天気・表示設定 |
| `/logs` | 動作ログ |

![画面確認ページ](doc/png/screenshot.png)

![設定ページ](doc/png/settings.png)

Wi-Fiパスワード欄を空欄のまま保存すると、既存のパスワードを維持します。Wi-Fi名を変えて空欄にした場合は、パスワードなしのWi-Fiとして扱います。Wi-Fi設定を変更すると、端末は自動で再起動します。

Web通信は暗号化されていないHTTPを使用します。信頼できる家庭内LANに限定し、インターネットへ公開しないでください。OTA更新も家庭内LANだけで使用してください。

## データについて

天気予報データは[気象庁](https://www.jma.go.jp/)から取得しています。本プロジェクトは気象庁の公式サービスではありません。市町村によっては同じ予報地域の情報が表示されます。

天気アイコンは [ciscorn/jma-weather-images](https://github.com/ciscorn/jma-weather-images)（CC0）、℃と湿度のアイコンは [Meteocons](https://github.com/basmilius/meteocons)（MIT）を使用しています。

MiraiPanelは、cuneytozseker氏の [AeroDashboard](https://github.com/cuneytozseker/AeroDashboard-Public) を出発点に開発しました。preview.3までは同プロジェクトのコードを含んでいましたが、preview.4で置き換えました。

ライセンス全文と使用ライブラリは [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照してください。MiraiPanel本体のコードは [MIT License](LICENSE) で公開しています。ビルドしたファームウェアにはGPL-3.0のライブラリが含まれるため、配布する場合はGPL-3.0にも従ってください。

## 今後について

温湿度センサー、カレンダー、Home Assistant連携などを検討しています。追加してほしい機能や改善点があれば、GitHub Issuesでお知らせください。ログを共有する際は個人情報やパスワードを削除してください。
