# P1-H 実機試験ガイド

非無線 Raspberry Pi Pico 2 H（Pico 2 with headers、RP2350、構成A）で、H1から順に公開ダミー値だけで入出力を試す。PR #2でmainに入ったPoCのH1〜H8はすべてPASS（Owner報告）。以下は同じPoCを追試する際の手順。書き込み用ファイルはリポジトリ直下の `out/p1h/` にある。そこには8個のUF2と `SHA256SUMS` が入る。すでに作成されたUF2を使う場合は、配線と書き込みから始められる。

## 配線と書き込み

USBを外した状態で配線する。GPIO番号（GP）とヘッダーの物理ピン番号を区別し、ピン番号は基板上面の配置図に合わせて数える。OLEDモジュールは基板のシルク印刷で信号名を確認する。[Pico 2公式資料・ピン配置図](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html#non-wireless-pico-2-boards)

| 接続先 | Pico側 | 物理ピン |
|---|---|---:|
| OLED VCC | 3V3(OUT) | 36 |
| OLED GND | GND | 38 |
| OLED SDA | GP4 / I2C0 SDA | 6 |
| OLED SCL | GP5 / I2C0 SCL | 7 |
| LEFTスイッチ | GP14 | 19 |
| ENTERスイッチ | GP15 | 20 |
| RIGHTスイッチ | GP16 | 21 |
| スイッチの共通側 | GND | 18 |

各ボタンはGPIOとGNDの間に接続する。内部プルアップで離すとHIGH、押すとLOW。4ピンタクトは**押したときだけ導通する2端子**を用いる。無通電で導通計を当て、離しても導通する端子対と、押したときだけ導通する端子対を区別する。実物の向きはOwner確認欄に記録する。OLED側のI²Cプルアップも3.3 V系に接続する。

1. PC側でリポジトリの `out/p1h/` を開く。Linuxでファイルを照合する場合はこのディレクトリ内で `sha256sum -c SHA256SUMS` を実行し、8件ともOKを確認する。
2. PicoのUSBを抜く。基板上の **BOOTSEL** を押したまま、データ通信可能なUSBケーブルでPCへ接続する。USB大容量ストレージ（通常 `RP2350`）が現れたらBOOTSELを離す。
3. 試すUF2を**一つだけ**そのドライブにコピーする。書き込み後はドライブが消え、自動再起動する。通常起動の確認はBOOTSELを押さずに給電し直す。H1はOLEDやボタンを外した状態でも試せる。
4. 下表の順で確認し、結果を記入する。次へ進むたびに手順2〜3を繰り返す。これは開発基板の現在のアプリケーションを書き換える操作。書き込み先が見えない場合は、データケーブル、USBポート、BOOTSELを押すタイミング、対象基板をH1で確認する。[Raspberry Pi公式 BOOTSEL手順](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html#reset-flash-memory)

## Ownerの実機記録

追試用の記録欄：実施日・担当 ______ ／ 基板型番・リビジョン（不明なら不明）______ ／ OLED型番・アドレス ______ ／ スイッチの接点方向 ______ ／ ソースの版・UF2のSHA-256（SHA256SUMS参照）______ ／ 使用電源 ______ 。

2026-12-03に、OwnerからPR #2マージ済みのP1-HについてH1〜H8全件合格の報告を受領した。共通UI抽出後の回帰試験はHostで実施した。3形式を生成する構成Aの結果は[統合版の実機記録](../firmware/README.md#統合版の実機結果)にある。P1-H/G1は完了。実施日、実測時間、使用UF2のハッシュ、基板リビジョン、波形、操作性の定量値は報告に含まれていない。

Ownerの旧版観察では長語と24番の番号配置が他と異なり、H7の正常消去と一度故障は似た表示だった。旧コードではどちらも `H7 ERASE READY` と表示され、相違は `ATTEMPTS 1` と `ATTEMPTS 2` だった。持続故障でLEDが連続点灯し、その後の押下で通常画面に戻った。旧ロック中は新規RIGHTだけが注入解除と消去再試行を開始し、画面に戻るには全域転送と表示ONの成功が必要だった。当時の押下キーとバス記録は未確認。改修後の解除・再試行の操作はH7の表に従う。

状態は `PASS`（期待どおり）、`FAIL`（実施して相違あり）、`BLOCKED`（実施を妨げる条件あり）、`NOT RUN`（未実施）から選ぶ。原因を切り分けた後は再試験の日付・結果を追記する。画面と記録には試験用の公開値だけを使う。

| 試験 | コピーするファイル | 主な判定 | 状態 | 実測・証拠・差異 |
|---|---|---|---|---|
| H1 起動 | `h1_blink.uf2` | 内蔵LEDが点滅し、再給電後も同じ | PASS（Owner報告） | |
| H2 OLED | `h2_oled.uf2` | アドレス、文字と数字、全画面消去 | PASS（Owner報告） | |
| H3 配線 | `h3_wiring.uf2` | 押した1本だけがLOW | PASS（Owner報告） | |
| H4 デバウンス | `h4_debounce.uf2` | 25 msの生入力判定、単押し・長押し・同時押しのイベント数 | PASS（Owner報告） | |
| H5 操作 | `h5_navigation.uf2` | 3形式、UNDO、年月、全語、二段階確認 | PASS（Owner報告） | |
| H6 時間 | `h6_timeout.uf2` | 実時間300秒＋30秒、解除操作を消費 | PASS（Owner報告） | |
| H7 消去・障害 | `h7_erase.uf2` | 全域消去、復旧、未確認時の操作禁止 | PASS（Owner報告） | |
| H8 統合 | `h8_demo.uf2` | 出目確定から全語表示、消去、初期画面まで | PASS（Owner報告） | |

## H1からH8の確認手順

各節で試す同名のUF2はすべて `out/p1h/` にある。H4は素の押下・解放の診断、H5は短い入力でUIを反復確認、H8は全長の入力での確認に使う。

### H1　起動と再起動

内蔵LEDを5周期観察する。0.5秒点灯、0.5秒消灯を繰り返す。通常の再給電でも再現すること。点灯・消灯のままなら、コピーしたファイル名、非無線Pico 2の型番、USB再認識を確認する。

### H2　OLED

`BOB39 P1-H`、`0123456789`、検出した7ビットアドレス（0x3Cまたは0x3D）を読む。約2.5秒の文字表示、約0.5秒の全面白、約1秒の全面黒を繰り返す。画面四隅、ページ境界の横線、反転や残像を確認する。文字欠け、常時黒、帯が残る場合は記録する。LEDが連続点灯したらUSBを抜いてVCC/GND、SDA/SCL、モジュールの型番・アドレスとプルアップを点検する。起動ゲートは両アドレスのうち一つの応答を要求する。

### H3　配線

1. 操作せずに3行すべてが `HIGH UP` と表示されることを確認する。
2. LEFT、ENTER、RIGHTを1個ずつ押して保持する。対応行だけが `LOW DOWN`、離すとすべてHIGHになる。2個を一緒に押し、該当2行と `MULTIPLE LOW` を確認する。
3. 常時LOWならUSBを外し、GPIOとGNDが常時共通の脚に挿さっていないか、ブレッドボードの同じ導通列で短絡していないかを確認する。常時HIGHなら接点対と共通GNDを導通計で確認する。別の行が切り替わる場合は19/20/21番ピンとボタン名を照合する。

### H4　デバウンス

すべて離してから各キーを1回ずつ押して離す。最後のキー名と `PRESS`／`RELEASE` を確認する。合計はそれぞれ3回になる。ENTERを数秒保持した場合は押下が1だけ増え、離すまで再カウントしない。次に2個を同時押しして順に離す。成立した同時押しから確定を出さず、全解放後の単押しで再開する。先に片方だけがデバウンス時間を超えていた場合、その単押しは既に成立している。起動前から押していたボタンも一度全解放してから操作する。意図しない増加または普段の速さでの取りこぼしがあれば、操作・回数と設定値を記録する。キー名が違う場合や常時押下なら、H3で各ピンのHIGH／LOWを確認し、配線の点検は電源を外して行う。

### H5　短い入力で全メニューを試す

1. **移動中の入力**　初期画面でENTER。形式選択でRIGHTを1回押すと、中央の項目が左へ滑り、右隣が中央で止まる。LEFTは逆向き。移動中にENTERを押し続けても形式は確定しない。着地後にすべて離し、改めてENTERで中央の形式へ進む。短い左右連打のあとも、離した後に項目が延々と流れたり、中央と異なる項目が確定したりすればFAIL。年、月、出目、出目メニューでも試す。
2. **出目入力保護**　このUF2では各形式の目標は3件。出目の並びは `1 … 6 / UNDO / MENU / SHOW`。0件でSHOWを選ぶと不足案内。2を中央にしてENTER。表示は `ROLL DICE`、1/3、直近2。約1秒間にENTERを連打する、またはENTERを次画面まで保持する。さらに別の回でRIGHTを待機終了まで保持する。いずれも自動で出目画面に戻り、件数は1のまま、選択も動かない。すべて離し、新しい押下で初めて次の移動・確定ができる。出目をもう1個確定し、待機終了後にUNDOを1回。件数と直近値が戻り、続けてUNDOしても減らない。
3. **消去確認**　MENUでBACK、RESTART、CANCELを試す。確認1の `ERASE SEED?`／`CONFIRM 1/2` と確認2の `CONFIRM ERASE`／`CONFIRM 2/2` はそれぞれNOで開く。各段階のNOで元の進捗に戻る。第1段階のYES確定からENTERを保持しても第2段階はNOのまま。両方で改めてYESを選んでENTERした場合、RESTARTは同じ形式の先頭、CANCELは初期画面へ進む。1回のYESやENTER連打だけで消去されたらFAIL。
4. **Polyseed年月**　年2026、月12から年→月→確認。確認画面のUNDOで月へ、月画面のUNDOで年へ戻って別の年月を選ぶ。2021年10月と2107年4月は拒否され、2021年11月と2107年3月は選択できる。
5. **番号・全文・末尾**　各形式で3件確定し、最後の待機後にSHOWをENTER。1番から左右で全ページを往復する。`3. MOCK-INTERCONTINENTAL` は改行をまたいで末尾のLまで確認する。BIP-39は23・24番、Legacyは24・25番、Polyseedは15・16番を確認する。各語の先頭に番号・ピリオド・空白が一度だけあり、短い語や最終語でも同じ位置から読めること。番号の重複・欠番、切り詰め、続きが次の語に見える場合はFAIL。FINISHにはMENUと同じ二段階確認がある。

公式の英語語表を表示幅の参考として数えた最長はBIP-39が8文字、Monero Legacyが12文字、Polyseedが8文字。3番の21文字のダミー語は4番と同じページに折り返して収める。9番は長い公開テスト文字列を単独で表示する。2桁番号には1行17文字分の語の幅があり、BIP-39の24番、Polyseedの16番は単独ページ、Legacyの24番と25番は同じページで確認できる。正式辞書はUF2へ組み込んでいない。[BIP-39英語表](https://github.com/bitcoin/bips/blob/master/bip-0039/english.txt)・[Legacy英語表](https://github.com/monero-project/monero/blob/v0.18.4.0/src/mnemonics/english.h)・[Polyseed英語表](https://github.com/tevador/polyseed/blob/master/src/lang_en.c)

**▼と反転の確認**　H5で `MONERO LEGACY` と `MONERO POLYSEED` を左右に往復する。選択中だけが白地に黒文字で、塗りつぶした▼の先端が項目の中央を指す。移動中も選択中の全文と▼が一緒に見え、着地すると新しい中央項目に切り替わる。次に出目1〜6、DICE MENU、Polyseedの年・月と年月確認、単語の後のFINISHで同じ表示を確認する。消去確認は両段階でまずNOに▼があり、左右を押すと移動先だけが反転する。黒文字の欠け、二重の反転、▼の残像、隣を指したままの確定があればFAIL。UF2名・画面・移動方向・項目名を記録する。

**表示速度の記録**　H5の形式選択と出目選択で各方向へ移動し、ちらつきや引っ掛かりを観察する。移動中から保持したENTERと、停止後に押し直したENTERを試す。撮影できる場合は公開ダミー画面で、最初の位置変化から着地までの時間と異なる位置が映ったコマ数を記録する。I²Cの計算値は下記のビルド検証欄を参照。計測していない数値は「未測定」と記入する。

### H6　実時間で警告を試す

1. 初期画面でENTERを押して模擬セッションを開始する。この押下を時刻0として外部のストップウォッチを使う。以後触らず、299秒は操作画面、300秒で警告、329秒は警告、330秒で消去して初期画面へ戻ることを観察する。観測精度と実時間を記録する。
2. もう一度開始し、警告中の300秒以上330秒未満にENTERを1回押す。直前の件数、選択位置を保って戻ることを確認する。そのまま押し続けても次の警告までの時間は延びない。LEFT、RIGHTでも同様に試し、選択位置とページが変わらないことを確認する。
3. MENU→CANCELで確認1のYESを選び、確認2でもYESにカーソルを合わせて止める。警告中のENTERで確認2へ戻るだけであること、再度放置すると消去に進むことを確認する。境界と押下が同時のときは、Hostの模擬時計で330秒の消去優先を判定する。

### H7　全画面消去と通信障害

**通常起動は全ボタンを離す。** OLEDが使えない間は内蔵LEDの短い点滅を数える。下表の回数を2秒周期で繰り返す。各操作の間はすべてのボタンを離す。この試験は通電中の配線変更を必要としない。

| 順番・押すボタン | OLED／LEDの期待結果 | FAILとする例 |
|---|---|---|
| ① 起動 → ENTER | 起動時は `BOOT CLEAR OK`。ENTERで縞模様→黒→`NORMAL CLEAR OK`、`GATE TRIES 1`、`BUS 11 SKIP 0` | 残像、1回故障と同じ結果表記 |
| ② 通常画面でLEFT | 5ページ目を一度失敗させる。全域を先頭から再送し `RETRY CLEAR OK`、`GATE TRIES 2`、`BUS 17 SKIP 1` | 1回目で成功扱い、元の縞が残る |
| ③ 通常画面でRIGHT | 毎回5ページ目で失敗。計3試行で消去未確認、LEDが1回ずつ点滅。再度RIGHTを押してもロックのまま | 通常画面が出る、勝手に再試行し続ける |
| ④ ロック中にENTER | 注入を維持したまま再試行して失敗。LEDが2回ずつ点滅。保持中や再度押しても通常操作は始まらない | 注入中にREADYや通常消去へ進む |
| ⑤ ロック中にLEFT | 故障注入だけを解除。LEDが3回ずつ点滅し、放置またはRIGHTでも通常画面に戻らない | 解除だけで画面が復帰する |
| ⑥ 全解放 → ENTERを押して保持 | 最初のENTERは復旧専用。全域転送後、黒を経て `RECOVERY CLEAR OK`、`GATE TRIES 1`、`BUS 11 SKIP 0`。保持を続けても新たな縞模様は出ない | 復旧押下が通常のENTERにも使われる、全域転送前に通常操作できる |
| ⑦ USBを抜き、LEFTだけ押したまま通常給電 | 起動時ゲート失敗でLEDが1回ずつ点滅。全解放後に④⑤⑥を再現できる | 起動だけで通常画面に入る |

LEDが4回ずつ点滅した場合は、縞または結果表示の書き込みが失敗し、その後の消去には成功した状態。通常操作はロックされる。新規ENTERでゲートを再試行する。実際の通信障害が残っていれば、注入を解除しても復旧できない。USBを外して配線とOLEDを点検し、再起動のゲート結果を記録する。実際の未接続を試す場合も、取り外しと再接続は毎回電源を切って行う。

**転送数の読み方**　`GATE TRIES` は全域消去の試行数。`BUS` は実I²Cアダプターに渡した書き込み回数（NACKも含む）、`SKIP` は注入でアダプターの手前で失敗させた回数。アドレス確定後の1成功は初期化1＋全域指定1＋データ8＋表示ON 1で11回。5ページ目の失敗試行は初期化1＋全域指定1＋データ4をバスに渡し、次の1回を抑止する。持続故障は計18回をバスに渡し3回抑止、起動時にはアドレス探索がさらに2回ある。縞と結果表示は各9回で、ゲートの数値とは別に数える。Hostでは物理バス相当の失敗を最後のページや表示ONにも注入し、解除後でも成功に繰り上げられないことを調べる。

GDDRAMは128列×8ページ。Hostではアドレス範囲と1024バイトのゼロ転送、本体側の画素バッファ、途中失敗後の再送を検査する。実機で転送を記録できる場合は、電源を外してからロジックアナライザを接続し、列0〜127・ページ0〜7の指定、各データ制御バイト `0x40` に続く128個のゼロ×8回と各ACK、その後の `DISPLAYON` を見る。黒画面だけで個々のGDDRAMセルの物理状態を証明することはできない。バス記録の有無も結果欄に書く。

### H8　統合デモ

1. `H8 DEMO` からENTERで形式を選ぶ。まずPolyseedを選ぶと60回で全フローを試せる。年→月→確認を通り、公開ダミー出目2を左右で選んでENTER。ROLL DICEで1/60かつ直近2を確認し、自動で出目画面へ戻るまで待つ。
2. UNDOで0/60に戻す。カーソルはUNDOにあるため、左右で1〜6の出目に戻してからENTERで確定する。各回でROLL DICEの終了を待ち、すべて離してから新規押下する。終了前の連打で件数が増えたらFAIL。以降は同じ公開出目を使ってよい。60件に達した後も1秒待ち、着地したSHOWを新しいENTERで開く。
3. 16語の番号と全文を前後に閲覧し、FINISHを選ぶ。確認1のYES後、確認2のNOで元の閲覧操作に戻れる。再度FINISHを選び、二段階ともYESで `SESSION CLEARED` と初期画面を確認する。次のセッションは件数0から始まり、前の語句に戻れないことを確認する。
4. BIP-39は102回・24語、Legacyは99回・25語で同じ経路を試せる。3形式の長語の可読性と訂正操作を確認する。操作時間・操作数・UNDO回数を測れた場合は参考値として記録する。TC-UI-12の承認済み定性条件と統合版の差分確認は[構成Aの手順](../firmware/README.md#差分実機確認)を参照。ここで表示するのは全形式とも固定の試験語。G1の実機結果は前表に記載した。

### G1の対象と追試時の観察項目

| 要件・試験 | PoCで扱う内容 | 追試時の観察項目 |
|---|---|---|
| FR-01/05〜07/09/12、AR-05、TC-UI-01〜04/06/11/12/15 | H3〜H5/H8で選択・確定・UNDO・進捗・番号付きの架空語 | 接点方向、入力負担、102/99/60回の操作記録、長語の視認性 |
| FR-08/10、TC-UI-05/07/13 | 不足時のSHOWを拒否。Polyseedの固定開始年月、有効範囲と訂正 | 実機で案内の読みやすさを確認。暗号棄却・birthdayへの変換はP1-C |
| FR-11/13/14、SE-09/15、TC-UI-08〜10/14/16 | 二段階確認、タイマーと同一押下の消費、異常時の破棄 | 実時間、押しっぱなし、確認画面での操作 |
| SE-07/08/16、QA-08/09、TC-SEC-07/08/15 | 共通消去、通信失敗時の禁止、起動ゲート | 実パネルの動作、I²C応答、可能ならバス波形 |

ピン配置、25 msのデバウンス、5×7の文字、番号付き折り返しと最大2語のレイアウト、400 kHz・1トランザクション20 ms・消去は初回を含め最大3回（再試行2回）はP1-Hでの選択。設定箇所は `firmware/config.hpp`（配線・入力・バス）、`common/display.hpp`（表示・消去試行上限）、`common/session_ui.hpp` の `UiTiming`（確定後1000 ms・移動180 ms・描画間隔16 ms）。300秒＋30秒は通常時間を使う。電源断時の消去、実秘密のSRAM・スタック・レジスタ全体の残留、暗号互換性は後続ゲートの検証事項。

## ビルド環境

Linux x86-64での手順。リポジトリのルートで実行する。Host側はC++17、CMake、Ninjaで動く。クロスビルドにはPython 3、Pico SDK、ArmのベアメタルC/C++ツールチェーン、UF2変換用のpicotoolを使う。このツリーの `build-tools/`、`build-host/`、`build-pico/`、`out/` はGit管理外。ビルド用PCに基板を接続する必要はない。

| 使用対象 | 版 |
|---|---|
| Pico SDK | 2.3.1、`079c6f39023649b154152db30f1d781e884879bc` |
| picotool | 2.3.1、`2041936441b48a3cc53ae3da9e805229fe8f4e18` |
| Arm GNU Toolchain | 14.3.Rel1、Linux x86-64 / arm-none-eabi |
| Host | GNU C++ 16.2.0、CMake 4.3.4、Ninja 1.13.2 |

新規環境は次の手順で揃える。Debian系で必要になるホストツールは `build-essential cmake ninja-build python3 git curl xz-utils`。SDKを既に用意している場合は `PICO_SDK_PATH` にそのディレクトリを指定し、取得手順を飛ばせる。

```sh
mkdir -p build-tools
git clone --depth 1 --branch 2.3.1 --recurse-submodules --shallow-submodules \
  https://github.com/raspberrypi/pico-sdk.git build-tools/pico-sdk
export PICO_SDK_PATH="$PWD/build-tools/pico-sdk"
git -C "$PICO_SDK_PATH" rev-parse HEAD

git clone --depth 1 --branch 2.3.1 \
  https://github.com/raspberrypi/picotool.git build-tools/picotool-src
git -C build-tools/picotool-src rev-parse HEAD
cmake -S build-tools/picotool-src -B build-tools/picotool-build -G Ninja \
  -DPICOTOOL_NO_LIBUSB=1 -DCMAKE_INSTALL_PREFIX="$PWD/build-tools/local"
cmake --build build-tools/picotool-build --parallel 3
cmake --install build-tools/picotool-build
build-tools/local/bin/picotool version
```

picotoolはPC上でELFからUF2を作成し、ファイル情報を読む用途でビルドする。使用したSDKとpicotoolのライセンスはともにBSD-3-Clause。OLEDのコマンド、ページ指定と配線はRaspberry PiのSSD1306サンプルを参照。文字グリフと描画・障害処理はこの試作用に実装した。[Pico SDK 2.3.1](https://github.com/raspberrypi/pico-sdk/tree/079c6f39023649b154152db30f1d781e884879bc) · [picotool 2.3.1](https://github.com/raspberrypi/picotool/tree/2041936441b48a3cc53ae3da9e805229fe8f4e18) · [SSD1306公式サンプルとライセンス](https://github.com/raspberrypi/pico-examples/blob/master/i2c/ssd1306_i2c/ssd1306_i2c.c)

Arm公式配布物は同じリリースのSHA-256を照合して展開する。この版はRaspberry Piのツールチェーン一覧にも掲載されている。C++の標準ヘッダー、newlib、ターゲット用ライブラリを含む構成を使う。[公式ツールチェーン一覧](https://github.com/raspberrypi/pico-vscode/blob/main/data/0.18.0/supportedToolchains.ini)

```sh
(
  cd build-tools || exit 1
  bundle=arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz
  source_url=https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu/14.3.rel1/binrel
  curl -fLO "$source_url/$bundle" &&
  curl -fLo toolchain.sha256asc "$source_url/$bundle.sha256asc" &&
  sha256sum -c --ignore-missing toolchain.sha256asc &&
  tar -xf "$bundle"
)
```

```sh
cmake -S p1h -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure

cmake -S p1h -B build-host-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host-debug
ctest --test-dir build-host-debug --output-on-failure

cmake -S p1h -B build-host-check -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-host-check
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build-host-check --output-on-failure

cmake -S p1h/firmware -B build-pico -G Ninja -DPICO_BOARD=pico2 \
  -DCMAKE_BUILD_TYPE=Release -DPICO_SDK_PATH="$PICO_SDK_PATH" \
  -DPICO_TOOLCHAIN_PATH="$PWD/build-tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi" \
  -Dpicotool_DIR="$PWD/build-tools/local/lib/cmake/picotool"
cmake --build build-pico --parallel 4
mkdir -p out/p1h
cp build-pico/h[1-8]_*.uf2 out/p1h/
cp LICENSE p1h/PICO-SDK-LICENSE.txt out/p1h/
cp build-tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi/license.txt out/p1h/arm-toolchain.txt
(cd out/p1h && sha256sum h[1-8]_*.uf2 > SHA256SUMS && sha256sum -c SHA256SUMS)
```

個別の再ビルド例は `cmake --build build-pico --target h4_debounce`。生成元は `build-pico/h4_debounce.uf2`。再試験前に対象UF2を再コピーし、ハッシュと試験記録を対応させる。

## このローカルビルドの検証記録

| 対象 | 実行結果（2026-11-26） |
|---|---|
| Host Release／Debug | それぞれクリーンビルドし、`buttons`、`navigation`、`timer`、`oled`、`ui`、`h7` の6スイートすべて合格、終了0 |
| Host Debug＋ASan／UBSan | 同じ6スイートが合格、終了0。LeakSanitizerはサンドボックスのptrace制限により無効 |
| クロスビルド | `cmake --build build-pico --clean-first --parallel 4` が終了0。Release、pico2、8個のUF2を生成 |
| 書き込み用ファイル | picotoolで全8個のプログラム名・RP2350 Armターゲット・SDK版・ボードを照合。UF2のアドレス・ブロック列を確認し、格納したプログラムが対応する.binとバイト単位で一致。コピー後のSHA-256照合は8件すべてOK |
| 実機 | 後日受領した実機結果は上部チェックリストを参照。H1〜H8は全件PASS（Owner報告）、G1完了 |

**表示転送の見積もり**　中間フレームは▼と選択項目のあるページ3〜4を更新する。窓指定とデータの3転送、アドレス込み268バイト。開始と着地はヒント欄を含むページ3〜6で5転送、528バイト。全画面の通常描画は9転送、1048バイト。400 kHz・各バイト9クロックではそれぞれ約6.03 ms、11.88 ms、23.58 ms。Hostで各窓とバイト数を検査する。180 msは単調時計上の移動時間で、最終フレームの転送時間、バスの待ち、ループの周期、OLEDの走査が実際の見え方に加わる。1枚の画素バッファを再利用し、中間位置を整数で計算する。実機の表示時間・コマ数・操作感はOwner記録欄に残す。

`common/` がボタンの生入力、ナビゲーション、セッションの状態遷移、描画、OLED転送を受け持つ。`demo/` はPoCのダミー進捗・試験語を提供する。両方ともHostで検査できる。`firmware/` にGPIO・I²C・単調時計と8個の起動点を置く。`diagnostics/` の故障注入は実機用ターゲットではH7だけがリンクする。`tests/` は模擬時計・模擬OLEDを含むHost試験。`firmware/CMakeLists.txt` はP1-H試験機専用で、暗号コアを接続した構成Aの統合版は[別のビルド・実機確認手順](../firmware/README.md)で扱う。
