# Tab5 X20P / F9P RTK Dashboard v1.0.0 (native USB only)

## v1.0.0: V1 release
- GNSS dashboard and RTK guidance, SHP field selection, work coverage and height survey maps, BLE keypad, rain forecast, InfluxDB work history, and optional read-only browser display.
- GNSS CONFIG provides X20P control and F9P device identification over native USB, with 5/10 Hz presets and UART1/2 GGA/RMC output settings.
- `config.example.ini` leaves APN, NTRIP host/mountpoint, and InfluxDB host blank. Fill in the values for your own service locally before copying it to the SD card.
- PlatformIO `tab5_rtk` build and firmware write to the Tab5 ESP32-P4 completed successfully. Full field operation of GNSS, LTE/NTRIP, SD, BLE, and browser display still needs hardware confirmation.

## v0.8.20-dev: UART1 / UART2 NMEA出力
- GNSS CONFIGにUART1/2のNMEA出力許可、GGA、RMCの6項目を追加。USB経由で設定・読み戻し。5/10HzのAPPLY RAMで両ポートのNMEA出力を有効にし、GGA/RMCを各測位周期に1回出力する。
- UARTのボーレート・入力プロトコル・他のメッセージ設定は変更しない。ポート自体が有効であること、通信速度が出力量に足りることを確認する（5Hz推奨）。既存のNMEA/UBX/RTCM出力が多い場合は特に注意。
- 既存のRTK FIX後のBBR/Flash保存、ACK・全15項目読み戻しによる検証、FTDI非対応は維持。Tab5の接続先はネイティブUSBのまま。

## v0.8.19-dev: FTDI対応の取り消し
- v0.8.17-devのネイティブUSB接続へ戻す。USB 1546:01AB / 1546:01A9のみ。FTDI 0403:6015、UART1/2向け設定およびボーレート探索を削除。
- v0.8.18-devでSD config.iniに GNSS_FTDI_BAUD / GNSS_FTDI_UART を追加した場合は2行とも削除して再起動する。
- GNSS CONFIG、5/10Hz、RAM適用・読み戻し、RTK FIX後のBBR/Flash保存と既存ガイダンス機能は維持。

## v0.8.17-dev: GNSS CONFIG（試験版）
- USB 1546:01AB (X20P) / 1546:01A9 (F9P候補) ネイティブCDC対応。F9P候補はMON-VERのMODでF9Pと確定するまで測位・RTCM転送を禁止。他のu-blox製品とPIDが共通のため。X20Pの従来のデータ受信はMON-VER失敗でも維持。
- DASHBOARD/DIAGNOSTICSのGNSS CFGをタップ。接続時にMON-VERとVALGET（RAM）を自動読み出しするだけで、自動書込なし。READで再取得。5Hz（推奨）/10Hz、APPLY RAM（VALSET）、ACKとVALGETの一致でRAM verified。
- 受信機は停止中、作業・測量はSTOP/DISARMすること。作業または測量中は設定画面・変更不可。RTK FIXを再取得した後、SAVE BBR+FLASH→CONFIRM SAVEで明示保存し、両方のレイヤーをVALGETで検証。保存失敗や電源断時は再READして確認。
- 対象9項目: CFG-RATE-MEAS/NAV、USBのNAV-PVT/HPPOSLLH/GGA/GSV出力、RTCM3入力、UBX/NMEA出力許可。PVT/HP各測位、GSV約1Hz。既存の他の出力・衛星系・補正方式・アンテナ等の設定は変更しない。10Hzの実測対応は受信機と信号構成に依存。1Hz・衛星系・動的モデル・最低仰角の個別変更は未実装。
- RTCMとCFGのUSB OUTは同じ送信枠を順番に利用。CFGの送信をRTCM統計に数えない。Webは従来通り読み取り専用。
- F9PのUSB-UART変換器経由は未対応。F9PとX20Pの両方で実機確認が必要。

## v0.8.16-dev: 横画面で円形メーターを画面高さいっぱいに
- ガイダンス横画面はメーターを左側の全高に配置し、ヘッダー・画面切替・DAY/NIGHT・全画面ボタンを右側へ移動。
- 正方形キャンバス720×720に直径708pxの円を描画。偏差の数値と方向は円内下部に配置。±50cmの目盛・針の計算は従来通り。
- 画面幅が不足する場合は円が収まる範囲で拡大。地図モード、縦向き、Tab5本体は従来通り。

## v0.8.15-dev: タブレット横画面 / DAY・NIGHT
- 横向きでは画面の高さに合わせてアナログ横偏差メーターを最大化し、速度、PASS、圃場・作業情報を右側に配置。縦向きも使用可能。
- DAY（明るい白系）とNIGHT（暗色系）を独立切替し、ブラウザ内に選択を保存。地図の色分けは維持。対応ブラウザでは全画面ボタンを表示。
- タブレットは端末側で横向きに回転。Web表示専用で、Tab5本体の配色・操作・通信処理は変更なし。

## v0.8.14-dev: SHP選択時のloopTaskスタック不足対策
- Arduino loopTaskのスタックを8KiBから24KiBへ拡張（内部RAM +16KiB）。SHPの読み取りタスクは変更なし。
- Web表示用の圃場名エスケープバッファ計1536バイトを既存PSRAMスナップショットへ移動。
- 起動時とMEM診断の周期で `[STACK] loopTask` の最低空き容量を出力。SHP選択後に実機で余裕を確認する。

## v0.8.13-dev: WiFiのNetwork.h依存関係
- Arduino-ESP32 3.xの既知のLDF問題を回避するため `lib_ldf_mode = deep` に変更し、同梱の `Network.h` をWiFiより前に明示include。ツールチェーンのバージョンを維持。
- `pio run -t clean` で旧ビルドを除いて再コンパイル。Network.hそのものがない場合はフレームワークの展開を確認（外部Registryの同名ライブラリは不要）。

## v0.8.12-dev: 外部画面 (Web表示・試験版)
- SDのconfig.iniに `WEB_AP_ENABLE=true`、`WEB_AP_PASSWORD=<自分で決めた8〜63文字のASCIIパスワード>` を追加して再起動。既定無効、空パスワードでは起動しない。
- スマホ/タブレットのWi-Fiで **Tab5-RTKNAVI** に接続し、ブラウザで `http://192.168.4.1/` を開く。インターネットなしの警告は接続維持を選択。
- ガイダンス（横偏差/速度/PASS/精度）、WORK MAP（進捗/重複/ETA）、HEIGHT MAP（相対標高/範囲）を読み取り専用で表示。ブラウザで3画面を独立切替。5Hz測位情報を最大約5Hzポーリング、マップは1Hzで最大128×128に縮小した表示用ラスタ（原本のデータ解像度は不変、PASS線/詳細境界の描画は未対応）。
- 外部画面はタッチ操作・AB登録・作業開始停止・設定変更不可。Tab5本体/BLEテンキーで従来操作。HTTPタスクはスナップショットのみを読むため通信切断で記録は停止しない。スナップショットが2.5秒以上停止した場合HTTP 503を返し、ブラウザは通信断を表示。外部CDN・クラウド不要。
- AP起動前にESP32-C6のTab5 SDIOピンを設定。既存CAT.M経路は変更なし。Wi-Fi/BLE同時動作はTab5実機で要検証。問題時はWEB_AP_ENABLE=falseに戻す。ビルド時にも `-DRTK_WEB_DISPLAY=0` で無効化可能。
- 外部ディスプレイの見やすさは走行中の注視を避け、安全な場所で確認する。

## v0.8.11-dev: 作業終了予想時刻 (WORK MAP)
- LEFTに未作業面積(a)と残り時間、ETAに予想終了時刻(JST HH:MM、翌日以降は+日数)と実作業能率(a/h)を表示。
- START/ARM後の最初の新規作業面積から計測。60秒以上かつ新規面積10m²以上で予測。実作業能率は重複を除く新規作業面積の増加÷実経過時間（旋回・短時間停止を含む）。目標はマップ内セル100%。
- 3分間新規面積が増えない場合、RTK FIX消失時、停止/DISARM時は予測を保留。GNSS時刻未同期でも残り時間を表示、時刻は--:--。24時間超は>24h。
- 画面切替中も計測。再START/ARMで能率は計測し直すが既存作業済み面積はそのまま。InfluxDB集計、HEIGHT MAP、キー配置は変更なし。

## v0.8.10-dev: 全画面時計のちらつき修正
- 全画面メーターの時計（HH:MM）を既存700×700スプライト内に合成してから1回で転送。針の更新で時計が消えてから再描画される問題を解消。
- 針・状態・時分が同じなら転送なし。時分だけ変わった時は既存スプライトの時計部分を更新して転送。通常サイズのガイダンス・他画面の時計は維持。
- PSRAMの追加スプライト確保なし。スプライト確保失敗時は従来の直接描画を維持。メモリ診断も変更なし。

## v0.8.9-dev: 一時メモリ監視
- Diagnostics画面の最下部に内蔵8bitヒープとPSRAMヒープの使用（allocated）、空き（free）、起動後の最小空き（min）、最大連続空き（largest）をKiBで表示。1秒周期更新、既存診断項目は維持。
- 全画面共通で5秒ごとにシリアル `[MEM]` に同じ情報をバイト単位で出力。WORK MAP / HEIGHT MAP を開いたまま確認可能。
- ESP-IDFのheap_caps_get_infoを使用。物理RAM容量そのものではなく、対象用途に登録された動的ヒープの統計（静的領域を含むビルド時使用量とは別）。minはESP-IDF集計の低水位。
- 一時デバッグ機能：platformio.ini の `-DRTK_MEMORY_DIAG=1` を `=0` にして再ビルドすれば無効（レイアウトも12行に復帰）。SD設定変更不要。

## v0.8.8-dev: MAP画面の物理テンキー操作
| キー | WORK MAP | HEIGHT MAP |
| --- | --- | --- |
| `0` | HEIGHT MAPへ | WORK MAPへ |
| `5` | START/STOP または ARM/DISARM | START SURVEY / STOP + SAVE |
| `6` | 無効 | SAVE CSV（停止時の再保存） |
| `8` | 無効 | 色範囲 ±5/10/20/50cm 切替 |
| `9` | CLEAR MAP | CLEAR HEIGHT |
| `.` または Enter | 元画面へ戻る | 元画面へ戻る |
| `/` / `*` | Night / Day | Night / Day |

CLEARは従来どおり4秒以内に2回押す。マップ切替時は確認を解除。表示切替やRETURNでは両記録を継続。MAP表示中は裏のAB、SHP、Rain等のキー操作を実行しない。タッチも引き続き利用可能。ボタンに対応するキー番号を表示。

## v0.8.7-dev: WORK MAP / HEIGHT MAP 同時記録
- WORK MAP の START / ARM と HEIGHT MAP の START SURVEY は独立。WorkSwitch OFFや旋回中も標高測量は継続。
- MAP切替、RETURN、物理キー「.」でガイダンス等へ戻っても記録継続。画面上部に別マップの記録状態を表示。
- HEIGHT MAP は STOP + SAVE で停止・CSV保存。SAVE CSV は停止中の再試行用（測量中は無効）。CLEAR HEIGHT は高さだけを消去。
- SHP再検索開始時は既存仕様どおり作業を解除し、高低差測量も停止。異なる圃場が確定したら旧圃場の未保存データを自動保存し、成功後に新圃場を読み込む。失敗時は旧データを保持し、SAVE CSVで再試行。再検索結果が無効なら旧データを保持し再選択を待つ。
- 同一圃場の再選択は計測値を維持。新圃場ではSTART SURVEYを押し直す。保存完了前に電源を切らない。

## v0.8.6-dev: HEIGHT MAP (圃場高低差)
- SHPで圃場選択 → `.` / WORK MAP → 上部 HEIGHT MAP → START SURVEY。v0.8.7以降は作業記録と同時に測量可能。
- NAV-HPPOSLLHのMSL標高を同期済みRTK FIXの測位（5Hz）から採用。垂直精度推定値 vAcc は既定5cm以下（SD config.ini: `HEIGHT_MAX_VACC_CM=5`、1～30cm）。
- 最初の有効測点を基準0cmとし、1mメッシュに標高を平均集計。圃場ポリゴン内のみ。低い地点は青、高い地点は赤、未計測は灰。色範囲±5/10/20/50cmをタップで切替。最高、最低、差、計測セル数を表示。
- STOP + SAVEでSDの `/HEIGHT/height_<field_id>_<time>_<seq>.csv` へ保存。SAVE CSVで失敗時に再試行、CLEAR HEIGHTは2回タップで消去。SHPと同じSD専用タスクで一時ファイルへ書いてからリネーム。測量中の新規SHP選択時は未保存データを破棄しない。
- CSVは測定済みセルの中心WGS84緯度経度、相対標高cm、平均MSL標高、サンプル数、基準標高等。QGISでEPSG:4326の点として読み込み可能。
- 最大384×384の1mメッシュ。アンテナ高・傾斜補正、補間、保存済みマップの読み戻しは未実装。地表高ではなくアンテナの相対高さであり、測量時の装着高さを一定にすること。RAM表示は再起動で消えるがCSVはSDに残る。

## v0.8.5-dev: Unit HEX / hexcolorarw3

従来の15灯STRIPに加え、M5Stack Unit HEX（A045、SK6812 RGB 37灯）に対応。Python版 hexcolorarw3 の13段階LED配列 `15,22,16,23,17,24,18,25,19,26,20,27,21` をそのまま採用。偏差cmを±12に制限し、`int(cm/2)+6`（0方向へ切り捨て）。±2cm未満は18番青、2〜6cm未満は緑、6〜10cm未満は黄、10cm以上赤。18番は通常弱白、33/36番は進行方向の弱緑、6番は作業機DOWN/手動記録中の弱青。ユーザー指定の配置のまま最大4灯。表示偏差は既存メーターと同じerrorTravel、自動反転・Dに従う。LED_BAR_REVERSEで左右と方向マーカーを反転。

STRIPと同様に輝度上限48/255、既定32/255。弱点灯は最大5/255、作業機UP/手動STOP時は全表示25%（最低1段階へ切り上げ）。RTK FLOATは既存ガイダンスの許容条件で同じ偏差表示、位置無効時は偏差・中央・方向を消灯し、作業状態の6番のみ保持。HEXは37個分のGRBデータを送信し未使用LEDもクリア。SK6812用RMT波形（0:0.3/0.9us、1:0.6/0.6us）と300usラッチ、5Hz。STRIPのタイミング・15灯パターンは変更なし。

GPIO50をWorkSwitchに使っている場合のSD config.ini例（既存キーを上書き、重複不可）:

```ini
LED_BAR_ENABLE=true
LED_BAR_TYPE=HEX
LED_BAR_PIN=49
LED_BAR_BRIGHTNESS=32
LED_BAR_REVERSE=false
```

LED_BAR_TYPEを省略した従来設定はSTRIP。LED_BAR_ENABLEの既定false。HEXのGrove黄=DIN（74AHCT125等の5Vレベル変換＋330Ω推奨）、赤=安定化5V、黒=共通GND、白=未接続。**入力側**ポートを使用。外部5VとTab5の5Vを並列接続しない。37灯全点灯は行わないが、基板待機電流もあるため実測して電源容量を確認する。電源低下時は外部安定化5Vへ。

PCテストで全13段階、明度、方向、WorkSwitch、無効時、STRIP互換・設定競合を確認。実機のRMT/LED点灯は未検証。

## v0.8.4-dev: PASS番号・重複範囲・作業終了ログ・15灯ライトバー

- MAP右上に現在PASS/圃場内総PASS数（A→Bの左側から1始まり、AB符号付きレーン番号も併記）。SHIFTと実効作業幅（Wの倍幅を含む）に連動し、境界・穴で切った線分が存在するPASSのみ集計。GNSS FIXがない場合は現在番号 --。描画の間引きは総数に影響しない。
- 作業済みは緑、二重作業と推定されたセルは赤（OVERLAP面積をaで表示）。物理作業幅は従来通りbaseWidth。連続GNSSサンプル間の境目で誤検出しないよう直近2つの約2m走行区間を除外し、明確な進行反転・作業停止で除外をリセットする。短距離の重複や不安定なGNSSでは誤差が生じるため概算。3回以上の重複も面積は1回だけ数える。MAPはRAMのみ、CLEARで緑・赤とも消去。
- MANUALのSTOP、GPIOのDISARMで、実際に作業セルを記録したセッションの終了サマリーを既存InfluxDB HTTPSキューへ送信（SHP再検索、CLEAR、機種変更等で終了した場合も送信）。一時的な作業機UPは送信しない。既存のSHP選択時の履歴はそのまま。計測値はMAPの累積面積と今回新規面積。終了時刻はGNSSで同期されたUTC。タグ: name=機械名、event=work_end。フィールド: 作業、圃場、field_m2、worked_m2、overlap_m2、new_m2、coverage_pct、elapsed_s（ARM/STARTから終了まで、旋回・一時UPも含む整数秒）。既存のmeasurement (gpslog等) を利用。LTE/NTRIP接続・既存InfluxDB設定が必要。MAPにEND queued/sent等を表示。失敗/オフライン時は30秒間隔で同一ポイントを再送。未送信の終了結果はRAM内最大4件、電源断では失われる。時刻なし/未設定/満杯による送信不能はEND LOSTに表示。電源切断前に送信完了を確認する。
- WS2812B互換GRB 15灯（内蔵RMT、5Hz更新）、中央白、2cm超から片側緑1～2灯、6cm超で黄色を追加、10cm超で赤を追加、最大7灯＋中央。RTK FLOATは中央橙、無効時は全消灯。車両横偏差と同じ側を点灯（操舵は反対側）。自動方向反転・Dに連動。作業機UP/手動STOP時は通常の25%輝度。LEDバー既定OFF。
- GPIO50をWorkSwitchに使用中ならLED DINはGPIO49（J9 pin9）。GPIO49使用中なら50（pin10）。SD config.iniで次のキーを設定（既存キーは重複させない）。未指定時はWorkSwitchの空き側を選択し、明示的な同一ピン設定は無効。GPIOは3.3Vロジック。5V給電のLEDには74AHCT125などの5V電源・3.3V入力対応レベル変換（OE=Low）、DIN直列330Ω、共通GND、LED近傍に電源平滑コンデンサ。車両の12/24Vを直接接続しない。外部安定化5Vを推奨（Tab5の5Vとは並列に接続しない）。最大輝度48/255制限、既定32/255。実際の消費電流はLED/電源で測定。過負荷や電圧低下時は外部給電へ。LED実装方向を反転したければLED_BAR_REVERSE=true。
  ```ini
  LED_BAR_ENABLE=true
  LED_BAR_PIN=49
  LED_BAR_BRIGHTNESS=32
  LED_BAR_REVERSE=false
  ```

PCテスト（模擬UI、重複マスク、PASS総数、終了ログのline protocol、設定競合、LED色/方向/輝度、既存SHP）合格。ESP32-P4実機のビルド、RMT波形、メモリ余裕・電源、実際のInfluxDB HTTP 204は未確認。

## v0.8.3-dev: 作業MAPのPASSライン

ABガイダンスと同じ実効作業幅（Wによる倍幅も含む）・SHIFT補正で平行な走行中心線を青色表示。RTK FIX時は現在選択中のPASSを水色で強調する。元のAB線は黄色、圃場内の作業済み範囲は緑のまま。圃場境界・穴で線を切り、狭い表示間隔では3px以上になるよう間引き（PASS 1/N表示、現在PASSは間引かない）。別圃場の再選択待ちはPASSを非表示にする。記録・作業スイッチ・全画面時計は変更なし。

## v0.8.2-dev: 全画面ガイダンスの時計

全画面メーターの時計は日本時間の時分 (HH:MM)、未同期時は --:--。従来と同じFont0サイズ4・中央下部、5文字分の幅120pxで中心x=640。通常画面と診断画面の秒表示、UTCのシステム時刻、MAPとSHPは変更なし。

## v0.8.1-dev: SHP AB外側判定不可時の処理

main v0.7.9と同様、SHPが1圃場に一致しAB座標が有効であれば、外側判定不可でも元のABを登録しSHIFTを0cmにする（以前のSHIFTは引き継がない）。外側判定可能なら従来通り外側へ15cm補正。座標不正・複数圃場・検索エラー時は前のABを保持する。SHPポップアップに「AB登録・外側不明（補正0cm）」と表示する。作業MAP、テンキー .、GPIO49/50作業スイッチ、180°反転を維持。Roller485機能は含まない。SHP合成データと模擬UI（MAPキー、作業スイッチ含む）のPCテスト合格。実機ビルド未確認。

## v0.8.0-dev: テンキー . で作業マップ

ELECOMの小数点キー（HID 0x63、通常のピリオド 0x37にも対応）で作業済み範囲マップを表示。Dashboard / Guidance / Guidance Fullscreen / Diagnostics のどの画面でも開き、もう一度 . または Enter / RETURN で元の画面に戻る。表示切替でARMや記録状態は変更しない。Rain・SHP・作業設定の表示中は . を無視し、保留中の処理を維持する。Tabの4画面切替は従来通り（マップ表示中は無効）。実機のHIDコード・SDKビルドは要確認。

## v0.8.0-dev: 画面180°回転 / Ext.Port1 作業機昇降スイッチ（GPIO49 / GPIO50）

従来の横画面を180°回転（rotation 1 → 3、fallback 0 → 2）。画面全体を回転させ、既存のM5Unifiedタッチ座標変換を使用する。個別の座標反転は加えない。AB線の左右判定・地図の北上固定は変更しない。

Tab5公式回路図 J9 (2×5 EXT) の pin 9 = GPIO49、pin 10 = GPIO50、pin 1/3/4 = GND、pin 6 = 3.3V。現物の表示・コネクタ向きを確認すること。HVIN/5Vは信号に接続しない。
GPIOとGND間の無電圧接点をINPUT_PULLUPで読む。以下のどちらか一方をSDのconfig.iniで選択する。

| Pin | 下降（記録ON） | 上昇（記録OFF） | 極性 |
|---|---|---|---|
| GPIO49 (pin 9) | 閉 / LOW | 開 / HIGH | true |
| GPIO50 (pin 10) | 開 / HIGH | 閉 / LOW | false |

GPIO50の場合（既存キーを置き換え、重複させない）:
```ini
WORK_SWITCH_MODE=GPIO
WORK_SWITCH_PIN=50
WORK_SWITCH_ACTIVE_LOW=false
WORK_SWITCH_DEBOUNCE_MS=100
```
GPIO49の場合は PIN=49、ACTIVE_LOW=true。極性キーを省略するとピンから自動決定する。明示した極性がピンと矛盾する場合はconfigを無効とする。再起動で反映。
GPIO49では開放・断線がOFFになるが、GPIO50の下降=開では断線もONと区別できないため注意（ARM前に接点を確認、不要時はDISARM）。長い農機配線は絶縁・サージ対策済み接点インターフェースを使う。12/24Vの直接入力不可。
旧config/既定のMANUALは従来START/STOP。GPIOモードでは SHPで圃場を選択し、WORK MAPのARMを押すと自動記録を許可。下降信号が100ms連続で開始、上昇信号を観測したら直ちに停止。500msを超えるポーリング間隔では再デバウンスする。DISARMで許可解除。CLEAR・別の機械/作業を選択・SHP再検索でも解除。
ARM中はマップ画面以外でも記録。RTK FIX・圃場内・速度等の既存条件は維持。画面にはSW DOWN/ON または SW UP/OFF。農機の駆動/昇降を制御する出力はない。
センサーの位置と記録タイミングは機種ごとに実機確認が必要。画面描画・USB処理等で入力の観測が遅れることがある。SDへのマップ保存は未実装。PCテストで両極性・デバウンスとARM/解除、既存画面動作を確認。実機の回転・タッチは要確認。

## v0.8.0-dev: SHPタスクのスタック対策

実機の stack overflow (shp_sd) に対し、スタックを16 KiBから24 KiBへ拡大。
SHP検索の結果・一時領域とGUI受信結果をタスク専用static領域へ移動し、大きなResultの値渡し・戻り値一時領域を排除。
検索のたびに結果の有効フラグ/件数をリセットし、既存のFreeRTOSキューによるコピーで受け渡す。
シリアルの stack min-free はタスクの過去最小空きスタックを確認するための表示（ESP-IDF: bytes）。
実機でのスタック余裕・繰り返しSHP動作は要確認。

## v0.8.0-dev: 作業済み範囲のマッピング（初期実験版）

1. Guidance で圃場内から SHP を押す。従来の圃場検索・AB登録・履歴送信は維持。
2. SHPを閉じ、通常 Guidance の右下 WORK MAP を押す（旧幅表示セル）、またはテンキーの . を押す。
3. START で手動記録開始。STOP で停止。RETURN / BLE Enter / . で元の画面へ戻る。
4. START中は通常のガイダンスや Dashboard に戻っても記録する。Tabの4画面切替は従来通り（マップ表示中は閉じてから）。
5. CLEAR MAP は4秒以内の2回タップで消去。別圃場へ切替時は記録を停止し、既存作業済み範囲がある場合は消去してから SHP を再実行する。作業種類・機械を変えた場合も消去後に新しいセッションを開始する。

地図は北上固定。SHP輪郭・穴・複数リング、現位置（FIXのみ）、AB元線（両端が地図内の場合）を表示。
圃場面積は CHISEKI ではなくポリゴンから算出した格子面積。作業幅は WIDTH の実幅（baseWidthCm）を使う。Wの倍幅はガイダンス用パス間隔であり作業実幅とはみなさない。
有効な最新のHP/PVT RTK FIX、速度0.3 km/h以上、圃場内の連続した異なる測位epochのみを記録。1秒超のGNSS時刻差、1.2秒超の受信間隔、ジャンプ、幅変更をまたいでは塗らない。作業幅の帯を格子中心で近似し、重複セルは加算しない。穴・圃場外は除外。
格子25cmを基本とし、圃場サイズに合わせ50cm/1mへ変更。最大384×384セル、256頂点・64リング。上限を超える圃場はマップ不可だが通常SHP検索は保持する。
マップはRAMのみ。電源断・再起動で消失し、SD保存/復元・クラウド面積送信は未実装。作業機昇降入力は上記のGPIO設定を参照。
旋回や後退を自動判定しないため実作業時だけSTARTにする。車体/作業機位置や傾斜の補正なし。面積は概算で、実機で低速・安全に確認すること。
PCテストとモックUIを実行。Tab5 SDKの実ビルドと実機描画・SD・GNSS同時動作は未確認。

## Git management

Initial Git baseline: v0.7.3 (PC tests passed; integrated target / hardware
still to be confirmed). Older ZIP releases are retained separately.
Only source, tests, documentation, and the blank config.example.ini template
are tracked. Actual config.ini, SHP data, and build outputs are ignored.
See GIT_MANAGEMENT.md for the Japanese workflow.

## Windows / VSCode pioarduino

Use an ASCII-only, short path (e.g. F:/PIO/Tab5RTK_v040).
Current SDK: pioarduino 55.03.37, Arduino Core 3.3.7 / ESP-IDF 5.5.2,
core_dir=C:/pio-tab5-ble, variant=m5stack_tab5 (same settings as the
successful standalone BLE test). M5GFX 0.2.30 / M5Unified 0.2.23,
TinyGSM 0.12.0 remain unchanged. Keep the fully user-verified v069 as rollback; retain v068/C:/pio-tab5 too.

IMPORTANT: v071 reads the single `config.ini` at the root of the FAT32
microSD card. Do NOT copy the previous firmware's config/RainConfig/
WorkHistoryConfig/BleKeyConfig headers into this version. Copy the tracked config.example.ini to your own PC as config.ini,
fill it locally, copy it to the SD card, keep it private (ignored by Git),
and insert the card before powering on. No secrets need to be compiled into the firmware.
Keep the old working firmware as a rollback.

    pio run -e tab5_rtk
    pio run -e tab5_rtk -t upload
    pio device monitor -b 115200

Use tab5_usb only for modem-free USB diagnostics.
USB CDC, RTCM queue/CRC and NTRIP protocol remain as before; v0.6.6 adds a second TCP socket and serialized HTTPS upload to the LTE task.
Connect Cat.M Unit to PORT.A, EVK-X20P to USB-A after startup.


## v0.7.3: center-bottom full-screen time

The full-screen meter displays the Japanese-time clock below the RTK status,
centered at x=640, y=634, Font0 size 4 (HH:MM:SS). The time zone is still
UTC+9, but the JST label is omitted from every screen, including the unset
placeholder (--:--:--). The clock overlays the dial face and its cache is
invalidated whenever the needle/dial redraws, so it remains visible even
when the deviation changes within the same second. Other positions,
all GNSS/SD/network/BLE features and config.ini are unchanged.
18 PC tests passed; actual target build and rendering still need confirmation.

## v0.7.2: Japanese standard time clock (JST)

The clock uses EVK-X20P NAV-PVT validDate, validTime and fullyResolved UTC
to sync the ESP32 system clock, re-synchronizing every 60 seconds when valid
data is available. Display format JST HH:MM:SS, UTC+09:00 (24-hour, no DST).
Before the first successful sync the display reads JST --:--:--.
After GNSS loss, the internal system clock continues until GNSS resynchronizes
or Tab5 is rebooted; this holdover may drift. No internet or additional RTC
required. The original UTC system clock and InfluxDB/TLS UTC timing are
preserved; only the displayed value has the JST offset. Negative NAV-PVT
nano offsets are normalized before settimeofday to avoid invalid timeval.
The clock is displayed on Dashboard, Guidance, Guidance Fullscreen,
Diagnostics, Rain and machine/work settings, and remains visible during SHP.
Existing cache redraws it only when the displayed second changes or the
screen is redrawn. Existing config.ini can be used unchanged.

18 PC tests passed including JST conversion at midnight/year boundary,
not-yet-synchronized display, nanosecond normalization, sync interval,
and UI cache across the four base screens. v072 target build/actual screen
rendering and GNSS clock sync remain untested on hardware.

## v0.7.1: unified SD config

Copy config.example.ini as config.ini to the microSD root, alongside the existing SHP
directory (not inside SHP). FAT32, UTF-8 (BOM optional), CRLF or LF.
Fill in the values from the old configuration headers locally:
- config.h: APN, NTRIP_HOST/PORT/MOUNT/REQUIRE_AUTH/USER/PASSWORD,
  CATM_RX_PIN=54 and CATM_TX_PIN=53 (fixed Tab5 PORT.A wiring),
  CATM_BAUD and LOG_NMEA.
- WorkHistoryConfig.h: influxdb_host, influxdb_database, influxdb_token,
  influxdb_org, influxdb_measurement.
- RainConfig.h: yahoo_api_appid and line_messageAPI_access_token (reserved).
- BleKeyConfig.h: BLEKEY_NAME and BLEKEY_ADDRESS (empty = auto search).
Existing machine/work selection and AB SAVE/LOAD still use their own NVS;
they are runtime selections, not cloud configuration.

Format is flat, case-sensitive key=value, one per line. No INI sections or
quotes; whitespace around key and value is trimmed. # and ; start comments
only on their own lines; '=' and '#' inside a value are literal. Blank
credentials remain blank; do not type placeholder asterisks or quotes.
Boolean values true/false or 1/0. Entries missing from a nonempty valid file
use the built-in non-secret defaults. Duplicate, unknown or invalid entries
reject the complete file, with line number but no values in serial logs.
File max 8192 bytes, line max 1024 bytes; each field has a fixed bound.
Keep the supplied CATM pins for Tab5. HTTPS Influx host only.

Startup mounts SD using the established SDMMC slot0/LDO4 4-bit/1-bit fallback,
reads and closes config.ini, unmounts, then starts BLE/USB/SD worker/modem.
The SHP worker later uses the same mount routine and LDO, never concurrently.
No file writes, format, NVS credential storage, or automatic hot reload.
Reboot after edits/insertion. On unreadable, missing or malformed config,
GNSS/touch/BLE run on non-secret defaults, the SHP lookup is still available
if SD is readable, and modem/network jobs are not started.
If config is valid but required NTRIP login is blank, modem also does not start.
If optional InfluxDB/Yahoo credentials are blank those individual features
are not configured, no token or request is printed. Rain and InfluxDB
otherwise still depend on an active NTRIP stream as in v070.
Dashboard shows CONFIG: SD OK / NO SD / NO config.ini / INVALID / READ ERROR.
Serial [CONFIG] reports line/reason and NTRIP/InfluxDB/Yahoo readiness only,
not credentials. SD settings are plaintext, so keep the card and edited copy
secure. Never send the filled file to chat or public repositories.

17 PC tests passed: existing 15 checks plus configuration parser and mock
shared SD config/SHP mount tests. Actual v071 cross-build and Tab5 startup
SD reading remain to be tested. The previous sections' header-copy
instructions are historical only.

## v0.7.0: Tab screen cycle, direct Night/Day

- Physical Tab (HID usage 0x2B): Dashboard → Guidance → Guidance Fullscreen
  → Diagnostics → Dashboard. Cycles from the currently displayed base screen,
  including after a touchscreen navigation action.
- Physical / (keypad divide 0x54 or slash 0x38): select NightMode (brightness 45).
- Physical * (keypad multiply 0x55): select DayMode (brightness 255).
  These commands are explicit, not toggles. Holding a key triggers one command.
- Tab is ignored while the Rain, SHP, or work-profile modal is open; close the
  modal with its existing controls (Enter etc.) first. / and * work within
  these modals without losing selections or issuing another query.
- Diagnostics retains the established black layout; theme selections change
  its brightness and theme-aware buttons. Normal dashboard/guidance colors
  change as before.
- Existing digits, Enter, touch controls, BLE connection and all work/GNSS
  functions unchanged. Hardware/SDK configuration identical to verified v069.

15 PC tests passed, including the full cycle from each base screen, direct
mode selection and repeated input, modal preservation, AB/width checks,
and existing host/UI/SD tests. Integrated Tab5 build and physical new keys
not yet checked. If a physical key emits a nonstandard or modified HID
report, send the serial output or diagnose with the standalone HID test.

## v0.6.9: ELECOM TK-TBM023S BLE keypad

The standalone test proved encrypted bonding, reconnect and keyboard
notifications on Report ID 1 (8-byte keyboard input). The integration uses
only this characteristic (not consumer/system reports or boot duplicate).
No forced-authentication API call (unavailable in Arduino 3.3.7).
The real keypad reported encrypted=1, authenticated=0, bonded=1: encryption
and bond are required by this integration, but MITM authentication is not.
The remembered address in the test's keypadtest/peer NVS is reused if present.
If the unnamed device cannot be found, use the actual address from the test
(not an RSSI guess) in BleKeyConfig.h, or hold NumLock 3–4 s to re-advertise
with its name. Do not erase all NVS.

Physical mapping (touch layout and logical keys are not changed):

| Key | Action |
|---|---|
| 7 / 8 / 9 | Aset / Bset / Zero |
| 4 / 5 / 6 | S / W / D |
| 1 / 2 / 3 | Rain / -H / SHP |
| 0 | enter guidance from dashboard; toggle full-screen meter in guidance |
| Enter | close modal, cancel profile edits, return from full-screen meter |

Use NumLock numeric mode. Other keys are ignored. Avoid the 00 key: its
two zero reports may be interpreted as two presses, depending on device mode.
On dashboard, keys other than 0 are ignored. In Rain, 1 refreshes only
when not pending; Enter closes. In SHP, 3 or Enter closes. In the profile
selector only Enter cancels; touch is used to select and save. Other keys
are ignored during modal display. Standard fresh RTK FIX safeguards,
A replacement confirmation, and SHP work history behavior are unchanged.
BLE keys remain usable when showing debug position within guidance.

BLE scan/connect runs on an independent task. HID callback enqueues new
single-key presses; modifier/chord input, held keys, old session events,
events older than 500 ms and unencrypted/unbonded input are rejected.
Only main/UI loop calls keyAction. BLE OFF/WAIT/PAIR/ON/ERR and pairing PIN
are shown on the dashboard and guidance (outside full-screen modals;
PIN is also printed to serial). BLE ON means the encrypted bond and
keyboard subscription request were observed; verify actual key reception.
Automatic reconnect scans the same name/remembered address.

Hardware acceptance: test while stationary.
1. Boot Tab5 with X20P disconnected, observe SDK USB hub support and BLE.
2. Confirm BLE ON and number keys; turn keypad OFF/ON and confirm reconnect.
3. Plug X20P into USB-A; verify NMEA/UBX, satellites and RTK FIX.
4. Test Aset/Bset/Zero, width, manual direction and Rain/SHP using keypad.
5. Verify SD mount, InfluxDB (if configured), Cat.M/NTRIP and RTCM output.
6. Confirm touch still works when BLE is off; test power cycle.
   If USB fails, keep v068 as working rollback and send the log.
   Do not erase flash/NVS or update C6 firmware as part of this test.

Validation: 15 native PC tests (13 pure/host tests + mock UI + SD mock init/fallback) passed.
SDK target build and simultaneous BLE/USB/SD/LTE on Tab5 not verified here.
The following sections describe prior versions, not the current SDK.

## v0.6.8: Machine and operation profiles
Tap the machine label at the top left of the normal guidance screen or
the top right of the full-screen meter. Choose a machine and operation,
then press 適用・保存 (apply & save); 取消 cancels without changes.
The machine list and operation list are in Japanese. Tractor models:
トラクタ（ヤンマーホイール）, トラクタ（ヤンマーデルタ）, トラクタ（イセキセミクロ）.
The planter (田植機) automatically selects 田植, the combine (コンバイン)
automatically selects 収穫; incompatible operations are disabled.

Default widths:
- 田耕, 2回耕, 3回耕: 193 cm
- 荒代かき, 仕上げ代かき: 375 cm
- 田植: 180 cm
- 収穫: 150 cm

The initial selection on first installation is ヤンマーホイール / 田耕.
The selection persists in a separate NVS namespace (workprofile). Apply
resets width to the selected default, clears double width and pass lock,
preserves AB coordinates and current line offset. Manual width adjustment
and the previous AB SAVE/LOAD features remain (explicit LOAD restores its
saved width; Apply restores the operation default). On reboot, width
starts at the selected operation default.

SHP captures the confirmed selection at the instant of pressing it and
passes it with the asynchronous SD search and LTE job. Closing the popup
or changing selection later cannot change a queued history record.
InfluxDB bucket and measurement remain gpslog; name tag is the full
machine name and 作業 field is the selected operation. No credentials
changed. Existing Rain feature maintained.

## v0.6.7: Rain (Yahoo! JAPAN Weather API)
The +H key is replaced by Rain in both guidance layouts; -H remains unchanged.
Press Rain to capture fresh current position (HP RTK if available, otherwise
valid recent PVT/GGA), open a full-screen display and request one observation
plus six forecasts spaced 10 minutes apart. Values are rainfall intensity
(mm/h), not accumulated rainfall. The displayed clock is the API's observation
and forecast timestamp (JST), not artificially offset from the button press.
REFRESH requests the latest current position; CLOSE returns to guidance.
No automatic polling or LINE notifications.

Edit include/RainConfig.h locally: yahoo_api_appid is Yahoo! JAPAN Client ID
(required), line_messageAPI_access_token is a reserved unused setting.
Never publish credentials. InfluxDB settings remain unchanged.
Official endpoint: https://map.yahooapis.jp/weather/V1/place (GET, XML).
Reference: https://developer.yahoo.co.jp/webapi/map/openlocalplatform/v1/weather.html
The display includes Yahoo! credit. The same LTE/TLS socket as work history
is reused serially. Requires active LTE/NTRIP stream, valid UTC clock and
verified TLS. No TLS bypass. Network delay can affect RTCM reception.
13 PC host and mocked UI tests passed; coverage includes XML response, date/order/missing data, encoding, HTTP framing
and UI integration. LIVE Yahoo API/ESP32-P4 build and LTE coexistence untested.

## v0.6.6: SHP press -> InfluxDB Cloud work history

Edit `include/WorkHistoryConfig.h` locally (not the NTRIP config.h).
The ZIP has blank token and org; fill both before building. Use a token
with write access to the gpslog bucket only. Credentials are not displayed
in serial logs. Keep the edited file and built firmware private.

Defaults:
- HTTPS: https://us-east-1-1.aws.cloud2.influxdata.com
- Bucket: gpslog; measurement: gpslog
- Tag name: selected machine (initially トラクタ（ヤンマーホイール）)
- String fields: 作業 = selected operation, 圃場 = CHIBANN (the full UTF-8 DBF value)
- Timestamp: UTC Unix milliseconds when SHP is pressed, using Tab5 clock
  synchronized from valid, fully resolved EVK NAV-PVT UTC. If time is not
  available, no write is made.
- Endpoint: POST /api/v2/write?org=...&bucket=gpslog&precision=ms
  Success is HTTP 204. Example (timestamp is illustrative):
  `gpslog,name=トラクタ（ヤンマーホイール） 作業="田耕",圃場="東浦1" 1798502400000`

Each accepted SHP search is one event. A unique named field is required
(SHP geometry/boundary logic unchanged); overlapping fields, outside,
missing name, stale/no RTK, SD error -> no write. AB can be absent/invalid:
history depends on field identification, not AB loading. Existing RTK FIX
and FLOAT SHP eligibility is unchanged. Closing the popup does not cancel
an accepted SD search or its upload. No periodic or continuous logging.

The same Cat.M Unit / SIM7080 LTE connection is used; a second plain TCP
socket carries ESP32-side mbedTLS HTTPS with ESP-IDF certificate bundle,
SNI/hostname and certificate verification required; never use unverified
TLS. If the bundle is not enabled, fail closed. All AT calls remain in the
LTE/NTRIP task, and available RTCM is pumped between TLS socket I/O calls.
It is possible for a slow modem TCP open, socket write/read or TLS handshake
to temporarily delay RTCM. Simultaneous socket and TLS behavior on the
actual SIM7080 firmware has not yet been verified.
Requires active LTE/NTRIP streaming; USB diagnostic build cannot send.
Four pending jobs max, in RAM only; no offline storage/automatic retry.
A failed or ambiguous response is not automatically retried. If unsure
whether the write was accepted, check InfluxDB before pressing again.
The popup shows success/failure/config/no time/offline; closing it does
not prevent status in serial logs. Credentials and requests are not logged.

Verification: all 12 host tests passed, including new work history
eligibility, UTF-8 line protocol, escaping, URL encoding and UTC; hardware
build and real HTTPS write still need validation. Use the same existing
Windows build/upload procedure. See the Japanese usage guide for Flux.

## v0.4 display
- Position state, lat/lon, MSL altitude, speed, used SV, H/V accuracy from
  NAV-PVT (GGA only: HDOP, not a meter estimate).
- Sky plot from checksum-valid NMEA GSV or UBX NAV-SAT. NAV-SAT has priority
  while fresh; uses raw SV IDs, and a white outline marks used SVs in NAV-SAT.
- C/N0: strongest observed signal per satellite, top 15 (dB-Hz). With GSV
  repeated multi-signal observations are combined in a 1.5-second window.
  No claimed individual band strengths; per-band analysis is a future task.
- Data expires after 10 seconds. If the sky view is blank while positioning
  works, enable GSV or NAV-SAT output on X20P's native USB using u-center 2.
  This firmware does not modify any GNSS configuration.
- FIX rate: time in RTK FIX divided by time with a fresh position message
  (including NO FIX), since last USB connection; stale/disconnected time
  excluded. This is an approximate time-weighted statistic.
- LTE/NTRIP state, RSSI, RTCM valid frames, last message type, completed USB
  OUT transfers, time since last USB OUT (not receiver correction age),
  CRC/dropped/TX counters. Sent USB data is not by itself proof of GNSS use.
- Text update 5 Hz, graph update 1 Hz. Reusable PSRAM sprite for the graphs;
  direct draw fallback. Tap DIAGNOSTICS in the top right for the old textual
  display; tap DASHBOARD to return. The text display is fallback for screens
  smaller than 1280 x 720.

## Validation
Host C++ tests for RTCM CRC/framing and GSV/NAV-SAT/FIX time passed.
Mock syntax check of new dashboard code passed. Actual ESP32-P4 build and
screen/USB scheduling on the device are not verified in this environment
(no pioarduino SDK available). Settings UI, persistent settings, SD logging,
per-band signal analysis are NOT included yet.

# v0.5.0 AB Guidance

This project includes the corrected v0.4 dashboard color names and the same
USB/NTRIP configuration. In the dashboard, tap GUIDANCE at top right.
Manual visual guidance only; no steering actuator or vehicle control.
Operate touch controls only when stopped safely.

1. Obtain fresh RTK FIX, mount antenna securely and centered on tractor.
2. At the start point tap SET A. Travel a straight reference segment (20–50 m
   recommended), stop safely at B and tap SET B. Min AB 10 m, max 5 km.
3. Work width starts at the selected operation default (1.93 m initially); adjust to actual effective width using
   +/-0.05 or +/-0.50 m (0.50–20.00 m). Width changes release a locked line.
4. AUTO selects nearest line to the antenna. PASS 0 is AB, + is the right side
   of A->B and - the left (unchanged when viewing BA).
5. Tap AUTO -> LOCK on the desired pass if you want to prevent the automatic
   selection from jumping at the midpoint. Unlock with LOCK -> AUTO when
   moving to the next pass.
6. Direction is automatically determined from NAV-PVT heading of motion
   (see v0.6.4 below). D/DIR remains a manual flip. Direction is travel
   direction, NOT measured vehicle body heading when backing up.
   Error signs and schematic follow the selected travel direction.
   The dot is the GNSS antenna; LEDs show antenna side, not steering commands.
7. SAVE persists AB + width in ESP32 NVS. No automatic restore: use LOAD when
   returning to that field, verify coordinates and width. NEW AB and LOAD
   require two taps when replacing a current AB pair. NEW AB clears RAM only.
8. If RTK FIX is lost, data age reaches 1.5 s, or position is more than 5 km
   from A, the error and lightbar are suppressed. A/B capture is allowed only
   with fresh FIX. Display text refresh 5 Hz, actual GNSS update as received.

Projection: WGS84 ECEF coordinates (zero ellipsoid height) projected into
local east/north tangent plane at A. Cross-track = E*unitNorth - N*unitEast.
Nearest line number = round(cross-track / effective width).
Cross-track to selected line = cross-track - line number * effective width.
Reverse direction changes sign of error only. The calculation extends the
AB segment into an infinite straight line, not a field boundary/obstacle map.
This is antenna position guidance, not implement center; antenna offset, roll,
pitch, tractor slip, mounted implement offset and obstacle avoidance are not
compensated. Green center tolerance is +/-2 cm and is a display threshold,
not a guarantee of accuracy. Validate at low speed in an unobstructed field.
The 15-segment lightbar shows lateral error; after 2 cm deadband each step
represents 5 cm, with saturation at the ends.

Build environment remains C:/pio-tab5, pioarduino 54.03.21-2.
Copy the working local include/config.h from v0.4 (credentials not supplied).
Host AB geometry test, existing satellite/RTCM tests, UI compile/mock tests
(including NVS stub and loss of FIX) passed. Actual MCU compile, NVS behavior,
display timing, and field use are not verified here.

# v0.5.1 High Precision Guidance

The v0.5.0 description above applies except that AB guidance now exclusively
uses UBX-NAV-HPPOSLLH for position and UBX-NAV-PVT for valid fixed carrier
solution status, with matching iTOW. GGA and ordinary NAV-PVT position are
never the AB guidance coordinates; the original dashboard still supports them.

Configure the **native USB output** in u-center 2 Advanced configuration:
- CFG-RATE-MEAS = 200 (ms)
- CFG-RATE-NAV = 1
- CFG-MSGOUT-UBX_NAV_HPPOSLLH_USB = 1
- CFG-MSGOUT-UBX_NAV_PVT_USB = 1
Keep the existing RTCM3 input enabled. Output both messages each 200 ms.
No GNSS configuration is sent by this firmware.

Guidance accepts a matching high precision position + PVT fixed solution only.
HP invalidLlh, bad HP fragment, latest non-fixed PVT, mismatched iTOW without
a recent complete fixed pair, or data age >=600 ms pauses guidance. A previous
complete pair can be used briefly while the next pair arrives, never mixing
different iTOWs. GGA is never substituted. New iTOW is required to refresh
a pair; the last matched period dt is shown in ms (200 ms expected).
P, A, B use 9 decimal degree digits. AB offset is signed relative to A->B;
PASS offset is signed relative to selected AB/BA travel direction. H is
HPPOSLLH hAcc, not a guarantee. Coordinates are double precision.

IMPORTANT: re-register A and B. SAVE/LOAD now use NVS key linehp separate
from previous low-precision AB record (old record is not erased). Width
starts at the selected operation default unless an HP line is loaded. This prevents old AB truncation
affecting the comparison. Copy your working include/config.h locally.
The corrected ABGeometry.h (AB_PI macro collision fix) is included.

Reference: u-blox X20 HPG 2.10 interface description,
UBXDOC-304424225-21263 R02, sections 3.14.7 and NAV-PVT.

Host HP parser / matching / signed fragments / stale / non-FIX / rollover
/ millimeter displacement tests and mock guidance UI passed. AB geometry
(including artificial Arduino PI macro), RTCM and satellite regressions passed.
ESP32-P4 full compile and actual USB/field performance remain unverified.

# v0.5.2 Analog guidance meter

Replaces the horizontal lightbar with a large circular analog dial,
without changing AB geometry, HP/PVT synchronization, NVS storage, USB
or NTRIP. Negative (left of selected pass, in selected direction) is blue,
positive (right) is red. Center is zero; green needle, signed actual
distance in cm to 0.1 cm (m above 10 m). The display precision is not
a guarantee of GNSS accuracy. Full scale ±50 cm, 2 cm minor and 10 cm
major ticks. Beyond full scale the needle clips and OVER RANGE is shown
while the actual numeric distance remains visible. Within ±2 cm, ON LINE.
No needle without valid fresh matched RTK FIX and a usable AB line.

Meter redraws on changes at up to 5 Hz using a reusable RGB565 PSRAM sprite
(580 x 418 pixels), with direct draw fallback on allocation failure.
v0.5.1 saved HP AB lines remain compatible; tap LOAD after upload.
Copy your existing working v0.5.1 include/config.h locally, retain 5 Hz
X20P output settings, and use an ASCII-only path (e.g. F:/PIO/Tab5Guidance_v052).
Host tests for geometry, HP epochs, analog meter scale and invalid input,
RTCM and satellites passed. Guidance drawing mock passed. The actual
ESP32-P4 build, screen appearance and refresh performance remain unverified.

# v0.5.3 Fullscreen meter
Tap the central meter panel in normal guidance to expand the dial
from 406 px to approximately 678 px diameter. Tap anywhere in fullscreen
to return. Fullscreen displays work width, pass, direction, speed and
GNSS state/accuracy alongside the dial, without editable controls.
A tap to exit fullscreen never dispatches a hidden control. AB, width,
direction and lock state are preserved. A single meter sprite is
reallocated on mode transitions (700 x 700 RGB565 in fullscreen,
approximately 980 kB); direct drawing is the fallback if allocation fails.
Meter range, HP/PVT validity rules and maximum 5 Hz UI update are unchanged.
Fixed Arduino DEG_TO_RAD macro collision by using METER_DEG_TO_RAD.
All existing host tests passed with Arduino PI and DEG_TO_RAD macros
defined. Mock touch/render tests passed for both modes, cached redraw,
invalid fix, state retention and sprite allocation failure.
Actual ESP32-P4 firmware build and display timing remain unverified.

# v0.5.7 Touch keypad (historical)
Replaces the experimental USB numeric keyboard in v0.5.4–0.5.6.
The standard v0.5.3 USB host/CDC/NTRIP implementation and
C:/pio-tab5 Arduino-only environment are restored. No custom sdkconfig
or IDF rebuild. Connect EVK-X20P directly to Tab5 USB-A.
The X20P's internal USB hub still needs the original hub support.

A 3x3 touchscreen keypad is displayed in the right panel of both normal
guidance and expanded meter views. DEBUG/KEYPAD switches between the
normal keypad and the previous detailed coordinate view. Touch the
central dial or TAP TO RETURN to leave fullscreen; key taps do not exit.
One action per new touch (no automatic repeat).

7: register A; if A exists, tap again within 4 s to replace it and clear B.
8: register B; 10 m–5 km from A, only when not already registered.
9: shift all parallel lines so current pass deviation is zero.
4: restore original work width; 5: twice original width (max 20 m).
6: reverse displayed direction, equivalent to DIR.
1/2: shift all parallel lines left/right by half the current active width,
relative to the selected direction. 3: unassigned and inactive.
7/8/9 require fresh matched HP RTK FIX, and 9 requires AB.
1/2 require AB. Offset is right-positive in the fixed A->B frame.
Width changes release LOCK as before; offset changes retain LOCK.
SAVE stores A/B coordinates and original width only. Offset, double width,
direction and lock are temporary; NEW AB and LOAD reset offset.
Operate while safely stopped. No automatic steering.

Validation: seven native host logic tests and a mock UI test passed.
Run the mock on a PC with:
    g++ -std=c++17 -Iinclude -Itest/mock test/mock/host_guidance_ui.cpp -o ui_test
    ./ui_test
Actual ESP32-P4 firmware compilation, physical touchscreen and GNSS
operation are not verified in this environment.

# v0.5.8 Field controls and Day/Night modes

- Touch keypad: Aset / Bset / Zero, S / W / D, Rain / -H / SHP.
  S restores original width; W doubles original width; D reverses displayed
  direction; Rain opens the weather forecast;
  -H shifts left. SHP searches the field. Both normal and fullscreen.
- Fresh matching NAV-PVT + HPPOSLLH RTK FIX or FLOAT permits guidance
  (including LOCK). FLOAT is amber on the status and needle; FIX green.
  A/B registration and Zero remain FIX-only to avoid capturing a low-accuracy
  baseline/shift. Loss of RTK, invalid HP or stale data still pauses guidance.
  On FIX/FLOAT transition wait for the matching pair, never promote an old pair.
- Central deviation is rounded to nearest whole cm (always cm, no decimals).
  Geometry and needle retain full precision, so numeric 0 is not proof of
  exact position or centimeter accuracy, especially with FLOAT.
- WIDTH buttons change original width -10/-1/+1/+10 cm (W active width
  changes by twice that amount). Existing width clamp/lock behavior retained.
- Tap DayMode/NightMode to switch. Day = light panels/dial, brightness 255;
  Night = dark panels/dial and brightness 45 (on 0–255 scale).
  Toggle available in dashboard, normal guidance and fullscreen. The legacy
  diagnostic text screen remains black, but follows brightness.
  Default at reboot: DayMode. Theme change does not modify AB or width.
- No physical USB or Bluetooth keyboard support in this version. Same
  Arduino-only PlatformIO settings, copy local config.h as before.

Validation: seven host tests plus mock guidance UI passed; actual Tab5
firmware compilation, screen, brightness and GNSS operation unverified.


# v0.6.4 microSD field and AB-line loading (current)

Insert a FAT32 microSD card in the Tab5 built-in slot.
Connect the EVK-X20P directly to Tab5 USB-A after the USB host is ready.
The external hub and USB MSC client are no longer needed. X20P internal
USB hub support remains enabled in the existing Arduino SDK.

Required on microSD:
  /SHP/fields_AB.shp
  /SHP/fields_AB.dbf
Optional companion files:
  /SHP/fields_AB.shx (not used; sequential scan)
  /SHP/fields_AB.epsg (optional, 4326 / 4612 / 6668 geographic only)

Tap SHP in the guidance view or fullscreen with a current RTK FIX/FLOAT
position. Search uses the antenna coordinates at the tap. Polygon type 5,
multipart, holes and boundary points are supported. The supplied SHP has
geographic longitude/latitude coordinates in degrees (x=longitude,
y=latitude), so no plane rectangular projection is used. Without CRS
metadata, geographic coordinates are assumed GNSS-compatible; actual
datum is not confirmed, and no datum/epoch correction is performed.

The UTF-8 DBF supplies CHIBANN (field name), CHISEKI (area in square
meters), ALAT/ALON and BLAT/BLON (decimal geographic degrees). On a unique
match with valid A/B coordinates and AB length 10 m to 5 km, replace the
active AB line, preserving base and effective widths (including x2).
Set SHIFT to 15 cm outward (+right / -left relative to A->B), lock=AUTO
and reset the direction tracker (initial A->B, then automatic). The original A/B coordinates are unchanged. Determine
the exterior from SHP polygon area on both sides of the AB line in the
same local metre-based frame as the guidance engine. Each ring must have
at least 80% of its area on the same interior side; if the side cannot be
determined, v0.8.1-dev loads the original valid AB line with SHIFT 0 cm and displays a warning (older versions kept the previous line). This is a
15 cm translation relative to the stored straight AB line, not a 15 cm
buffer around every point of the irregular polygon. Repeated SHP presses
reset the shift to 15 cm rather than accumulating. Manual A/B registration
does not receive this shift. No automatic NVS SAVE; the existing SAVE
stores original A/B coordinates and width, not the runtime SHIFT. Reload
via SHP to restore the automatic 15 cm shift when exterior is known, or zero otherwise.
Close the popup to return to the meter. If no match, invalid/missing AB,
multiple matches, missing/corrupt files or SD error, retain the previous
AB line. Multiple matches show first nondeleted field and count, no AB load.
Closing while a query is pending cancels application of that result.
Manually registering A/B and Zero still requires FIX.

No data from supplied fields is embedded in firmware. SD files are opened
read-only; no automatic formatting or changes to the data. Verify the selected field and AB direction while stopped;
FLOAT and uncertain geodetic datum may misidentify fields near boundaries.
Not a legal cadastral positioning tool.

SD: native ESP-IDF SDMMC slot 0 (not SPI), following M5Stack Tab5 BSP:
CLK=43, CMD=44, D0=39, D1=40, D2=41, D3=42, on-chip IO LDO channel 4.
First attempt: 4-bit, 20 MHz. If SD initialization fails, retry 1-bit at
5 MHz. ESP_FAIL (FAT mount failure per IDF API) is reported separately.
Use esp_vfs_fat_sdmmc_mount and read-only stdio files, then unmount.
SD card power-control handle is retained across attempts.
Serial logs show LDO result, SDMMC width/frequency, ESP-IDF error name
and code, and card information on success. A failed unmount requires restart.
No format-on-failure, no SD file write. FAT32 recommended; exFAT not tested.
No card required at boot. Insert/reinsert when idle, then press SHP to retry.
No extra SDK installation; use the previous pioarduino 54.03.21-2.
Reference: M5Tab5-UserDemo/platforms/tab5/components/m5stack_tab5/m5stack_tab5.c.
The USB MSC/BOT and SPI SD driver are not used.
Independent FreeRTOS worker; SD reads are not in the GNSS/UI loop.

Host validation: 257 DBF records, including 254 polygon and 3 null shape
records. All 254 polygon interior samples matched their own record.
185 polygon records have AB lines accepted by the existing geometry;
184 have a clear exterior and receive the shift, 1 is ambiguous.
69 have unavailable/invalid coordinates or invalid AB length. UTF-8,
hole/boundary/deletion, mock UI AB replacement and preservation,
mock native SDMMC LDO, 4-bit/1-bit retry, FAT mount error, VFS read-only search, remount, missing files and unmount errors passed.

Build field test: g++ -std=c++17 -Iinclude test/host_fields.cpp -o field_test
Optional real regression: ./field_test path/to/SHP
SD host test: g++ -std=c++17 -Iinclude -Itest/mock_sd test/mock_sd/host_sd_fields.cpp -o sd_test
Run ./sd_test temporary_card_root latitude longitude (use a temporary copy
of the SHP folder; the test creates and removes an EPSG file).
Actual ESP32-P4 Arduino firmware build and simultaneous USB GNSS/microSD
on hardware are not verified here.


# v0.6.4 Automatic travel-direction switching (current)
Use the RTK FIX or FLOAT matched NAV-PVT/HPPOSLLH epoch; parse NAV-PVT
gSpeed, headMot, and headAcc. An observation is accepted at speed >=1 km/h,
heading accuracy estimate >0 and <=30 degrees, and within 45 degrees of
either A->B or B->A. Three consecutive distinct iTOW epochs of the opposite
direction are required (normally 0.4 seconds from first to third at 5 Hz).
Intermediate turn angles, stopped/slow motion, poor accuracy, and stale data
retain the previous indicated direction; interrupted evidence is discarded.
An iTOW gap >1000 ms resets the pending evidence. Repeated UI draws cannot
count as new observations. Initial direction is A->B pending observation.
D and the existing DIR control immediately flip left/right; if this disagrees
with the last confirmed automatic direction, MAN persists until the next
confirmed physical reversal (or first reliable direction if unknown).
A second manual flip back to the last confirmed direction resumes AUTO.
New A/B, LOAD, and successful SHP load reset the direction tracker.
Direction status in normal/fullscreen: WAIT (not acquired), AUTO, MAN.
The pass LOCK/AUTO selection is separate. Direction switching only changes
displayed sign and left/right pass numbering; width, lock, AB coordinates,
and SHIFT (including SHP 15 cm shift) remain unchanged.
Single-antenna course is movement direction, not tractor body heading;
when reversing/backing up or turning, use discretion. Not auto steering.
Host tests cover course accuracy decode, turn, stopped/poor heading, duplicate
epochs, manual flip/resume, GPS-week rollover, normal/fullscreen mock UI,
RTK FLOAT, and preservation of shifted geometry. Hardware build/test not done.


