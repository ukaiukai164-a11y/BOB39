# 構成A統合版のビルドと実機照合

非無線Pico 2 Hで3形式の生成を検証するための開発用イメージ。実機には下記の公開入力を使用する。試験記録には使用コミット、UF2のSHA-256、基板・OLEDと観察結果を記入する。既存P1-HのOwner報告は別の試験結果。[P1-Hの配線図とBOOTSEL手順](../p1h/README.md) · [採用した方式とPolyseedの復元条件](../docs/adr/0001-dice-sampling.md)

**公開段階：Experimental / 開発・検証用。** 開発版のソース公開と正式MVPの受入G6は区別する。ビルド設定の `Release` はコンパイラの最適化構成を表し、正式MVPの受入完了を意味しない。[公開方針](../docs/ROADMAP.md#開発版の先行公開) · [最新の検証状況](../docs/VERIFICATION_STATUS.md)

## Host

リポジトリのルートで実行する。C++17、Python 3、CMake、Ninjaが必要。通常のHost試験は同梱の公開ベクトルを使用する。期待値の再生成には固定した上流ソースを使う。[参照の取得・照合手順](../tests/reference/README.md)

```sh
cmake -S . -B build-product-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-product-host --parallel 4
ctest --test-dir build-product-host --output-on-failure
```

CIと同じ固定Hostユーザーランドを再現する場合はLinux x86-64のDocker環境で、リポジトリのルートから次を実行する。Ubuntu Base 24.04.5のアーカイブのSHA-256と2026-12-01 UTCの署名済みパッケージスナップショットを固定する。コンテナ作成時に取得し、テスト時はネットワークを外して当該Gitコミットの追跡ソースを渡す。Hostの実行版はログで確認できる。

```sh
bash tools/test-host.sh gcc
bash tools/test-host.sh clang
```

## Pico用Release

CMake 3.18以上を使用する。SDK 2.3.1、picotool 2.3.1、Arm GNU 14.3.Rel1を[P1-Hの固定版取得手順](../p1h/README.md#ビルド環境)で用意する。以下は配布ツールチェーンを `build-tools/` に展開し、`PICO_SDK_PATH` を設定した場合。異なるディレクトリでクリーンビルドして比較できる。UF2の対応コミットと照合済みハッシュはDraft PR本文とローカル成果物の `SOURCE_COMMIT`・`SHA256SUMS` に記録する。

```sh
cmake -S firmware -B build-product-pico -G Ninja -DPICO_BOARD=pico2 \
  -DCMAKE_BUILD_TYPE=Release -DPICO_SDK_PATH="$PICO_SDK_PATH" \
  -DPICO_TOOLCHAIN_PATH="$PWD/build-tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi" \
  -Dpicotool_DIR="$PWD/build-tools/local/lib/cmake/picotool"
cmake --build build-product-pico --target bob39 --parallel 4
build-tools/local/bin/picotool info -a build-product-pico/bob39.uf2
sha256sum build-product-pico/bob39.uf2
```

成果物は `build-product-pico/bob39.uf2`。GitHub Actionsの `Verify generator` もPRのソース先端をビルドし、`bob39-pico2-review` にUF2・コミット・SHA-256・依存ライセンスを格納する。P1-HのH1〜H8は各診断専用のビルドで引き続き使用できる。統合版は通常回数の出目入力と実辞書を使用する。表示される `ARM Secure` はイメージのアーキテクチャ表示であり、構成Bの検証状態はG5で管理する。

### レビュー用配布物の照合

GitHubの該当PRの先端コミットと成功したPicoジョブを開き、Artifactsの `bob39-pico2-review` を展開する。リポジトリの固定ツールを用意したLinux x86-64で、そのPRのコミットをcheckoutして再ビルドする。パスは作業環境に合わせる。

```sh
# 展開先をartifactとした例。sha256sumとcmpが両方成功すること。
(cd artifact && sha256sum --check --strict SHA256SUMS)
test "$(cat artifact/SOURCE_COMMIT)" = "$(git rev-parse HEAD)"
bash tools/build-review.sh out/my-rebuild "$PICO_SDK_PATH" build-tools/picotool-src \
  build-tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz
cmp artifact/bob39.uf2 out/my-rebuild/bob39.uf2
```

この手順は空の2か所で同一ソースをビルドし、UF2をバイト比較して機械語も検査する。新規の出力先を指定する。書込みに使うのは構成A用の `bob39.uf2`。添付の `source.tar.gz` は対応Gitツリー、配布ルートの `LICENSE` はBOB39独自部分のMIT本文、`inspection/` は同じリンクのELF/map、`BUILD_INFO` は版、`licenses/` は第三者資料。検査用ELF/mapのパスやCI環境情報にはビルド環境による差がある。照合の基準は信頼するソースコミットと再生成UF2で、同梱のハッシュ単独では発行者の真正性は決まらない。構成Bの資格・鍵・配布条件は[別基板の手順](../docs/ROADMAP.md#8-p4構成bの試験専用基板での検証)を参照。

## 統合版の実機結果

構成Aの統合版で、先にOwnerが全1入力の語列一致を報告した。BIP-39は `trezor-8`（24語）、Legacyは `legacy-one`（25語）、Polyseedは `poly-zero-default`（2026年12月、16語）。各行の入力と期待語は下記の追試手順にある。

**2026-12-03の追加確認**　Owner申告では前回と同じ統合版 `bob39.uf2` を使用した。以下の10項目はすべてOwner報告によるPASS。

| 確認した項目 | 実機での観察 |
|---|---|
| OLED未接続で起動 | Pico内蔵LEDが連続点灯した |
| OLED未接続中にボタンを押す | LEDは連続点灯を続けた |
| 電源を切りOLEDを再接続して起動 | BOB39初期画面から正常に起動した |
| 単語表示中に電源を切り再起動 | 初期画面に戻り、新しいセッションは0件から始まった |
| BIP-39の混合入力 | `trezor-14` の24語・語順・番号・ページ移動が一致した |
| Legacyの混合入力 | `legacy-check-scalar-1` の25語・語順・番号・ページ移動が一致した |
| Polyseedの混合入力 | `poly-upstream-en1`（2022年1月）の16語・語順・番号・ページ移動が一致した |
| BIP-39で出目6を102回 | REJECTEDを表示し、再選択後は0件だった |
| Legacyで出目6を99回 | REJECTEDを表示し、再選択後は0件だった |
| Polyseedで出目6を60回 | REJECTEDを表示し、再選択後は0件だった |

**使用イメージの対応**　配布時の `SOURCE_COMMIT` は `5ef83f8b7322c75b94f991ccb0a32153de7dd708`、開発側で照合したUF2のSHA-256は `6e2f86e893afe0db5bbdc16ad8a6f1a65f09eb1c665f98788c0163cbd5a8b67e`。そのUF2と追試コミット `621eedd32ed7d2b16fb680beb74e48a0e41dc9ac` のCI成果物はバイト単位で一致した。実機との対応はOwnerの使用ファイルの申告に基づく。[初回CI成果物](https://github.com/ukaiukai164-a11y/BOB39/actions/runs/47062546593/artifacts/15697855856) · [追試CI成果物](https://github.com/ukaiukai164-a11y/BOB39/actions/runs/47078472364/artifacts/15705151604)

**判定範囲**　3形式のHost期待語と実機表示の一致はTC-REL-02に対応する。全6の棄却はTC-UI-05、番号とページ操作はTC-UI-06/15の該当操作を確認した。OLED未接続・再接続はTC-SEC-08/15の起動時の外部挙動で、ロック時の連続点灯は期待どおり。`board::locked()` はLEDを点灯して通常操作を停止する。電源断はTC-SEC-09/10の旧セッションがUIに戻らない観察に対応する。I²C転送内容と消去処理はHost故障注入・実装検査に別の証拠がある。操作時間、誤入力・UNDOの回数、定量閾値、基板リビジョン、波形、物理メモリ残留は今回の報告に含まれない。[ロック実装](../p1h/firmware/board.cpp) · [試験計画](../docs/TEST_PLAN.md)

### 今回受領した旧統合版の追加報告

Ownerは、以前の統合版で次の結果を確認した。A〜Dは試験の呼称。使用コミット、UF2のハッシュ、各試験の実施日と計測値は未記録。

| 試験 | Ownerの報告 | 証拠の範囲 |
|---|---|---|
| A | PASS。USB ACアダプターとモバイルバッテリーの両方でPCをつながずに運用できた。 | TC-SEC-14。USB・UARTの信号は未測定。 |
| B | PASS。出目UNDO、RESTART、CANCEL、二段階確認、Polyseedの年月訂正。 | TC-UI-04/07/08/13/14の該当操作。 |
| C | PASS。300秒警告、各ボタンでの警告解除、再計測、330秒での自動消去。 | TC-UI-09/16、TC-SEC-12の報告された動作。時刻境界の精度・競合はHost模擬時計の証拠。 |
| D | 以前の混合入力・全語表示を基にした定性的な報告。ヘッダーと語が近く、小文字gなどが読み取りづらい。 | 語順・全ページの既存記録を維持。操作時間・押下数・誤入力数・UNDO回数は未測定。この指摘を受けて表示を改善した。[改修後の実機結果](#差分実機確認) |

## 公開入力で確認する

1. 構成Aの非無線Pico 2 HにP1-Hと同じOLED・3ボタンを配線する。電源を切ってから配線し、BOOTSEL手順で照合済みの `bob39.uf2` を転送する。再起動するとOLED全域消去後に `BOB39` が表示される。
2. ENTERで形式を選び、左右で移動してENTERで確定する。Polyseedは年→月→確認を通る。下表の全1例では2026年12月、混合例では参照行の年月を選ぶ。UNDOで月、次に年へ戻れる。
3. 最初に出目2を確定し、1000 msの `ROLL DICE` 表示後にUNDOを選ぶ。0件に戻り、続けてUNDOしても件数が変わらないことを確認する。出目1に移動して下表の回数だけ確定する。各回、着地後に全ボタンを離して新しいENTERを押す。
4. 最後の着地でSHOWをENTER。左右で前後し、各ページの番号と全文を下表と照合する。最終ページはBIP-39が23・24番、Legacyが25番のみ、Polyseedが15・16番。
5. FINISHで確認1・2がそれぞれNOから始まることを確認する。確認2でNOを選ぶと同じ閲覧位置に戻る。両方YESで消去後の初期画面へ戻る。

| 形式 | 入力 | 全語の期待値（番号は1始まり） | 参照行 |
|---|---|---|---|
| BIP-39 | 出目1を102回 | 1〜23 `abandon`、24 `art` | `trezor-8` |
| Legacy | 出目1を99回 | 1〜3 `abducts`、4〜25 `abbey` | `legacy-one` |
| Polyseed | 出目1を60回、2026-12 | 1 `lock`、2〜10 `abandon`、11〜14 `ability`、15〜16 `abandon` | `poly-zero-default` |

各形式で異なる出目と語順を試すには、TSVの `trezor-14`、`legacy-check-scalar-1`、`poly-upstream-en1` 行を使う。年・月（Polyseedのみ）と `faces` の各文字を左から入力し、最後の `words` 列と表示を照合する。全6では3形式とも棄却され、全入力を消去して再試行を案内する。[公開入力・期待語列](../tests/reference/vectors.tsv)

## 表示改善版の実機結果

### 差分実機確認

**全項目PASS（Owner実機報告）。** Ownerの使用ファイルの申告に基づき、対象を構成A用 `out/display-review/bob39.uf2` に対応付けた。配布物の `SOURCE_COMMIT` は `5b37d02808a294137132b65dae1864cdec55687b`、サイズは128,512バイト、開発側で照合したSHA-256は `37ec95367ee57e2bdbdf54d9125a491bbd984bea6c03db0351a0f63b2aceb477`。試験の実施日は未共有。Ownerからはハッシュの実測値を受領していない。[案内したCI配布物](https://github.com/ukaiukai164-a11y/BOB39/actions/runs/47282152578/artifacts/15815413154)

| Legacy公開例 `legacy-check-scalar-1` | Ownerが確認した結果 |
|---|---|
| 入力と訂正 | UNDOで件数が0に戻り、混合入力99回から期待どおりの25語を表示した。意図しない出目確定はなかった。 |
| 閲覧と可読性 | 語順・番号・ページ移動が一致した。上下の罫線と余白を判別でき、ディセンダーを含む文字も明確に読めた。最終ページの表示は正しく、目視で残像はなかった。 |
| 終了と再選択 | FINISHの二段階確認とNOによる復帰が働いた。確定して消去すると初期状態に戻った。意図しない消去やその他の問題は報告されていない。 |

所要時間・押下数は未測定。誤入力数・UNDO回数の定量値も未共有。今回の実機結果はこのLegacyセッションに対応し、3形式の既存の実機記録とHost画素検査を合わせてG3を判定した。目視で確認した消去は画面と操作状態の範囲で、SRAMの物理残留、GDDRAMの物理セル、I²C波形、USB/UART信号は未検証。[G3の判定根拠](../docs/TEST_PLAN.md#43-構成a統合版の到達点)

**128×64画素のプレビュー**　公開ベクトル `poly-upstream-en1` の最終ページ。製品と同じ描画・転送を通し、Hostの模擬OLEDに届いた画素を画像にした。このプレビューはHostでの画素記録であり、上表の実機観察はLegacyの画面で行った。

![Polyseed公開例の最終ページ。形式名と総数、15番と16番の語、ページ案内を水平線で区切った画面](previews/polyseed-page.png)

上記Hostビルド後に、リポジトリのルートで次を実行すると元の白黒画素を再生成できる。出力対象は、既知の公開例の2語と全画素を照合したこの1ページ。

```sh
build-product-host/test_app tests/reference/vectors.tsv --public-preview > polyseed-page.pbm
```

**追試用の手順**　用意するものは配線済みの構成A、どちらかの5 V電源と[公開入力TSV](../tests/reference/vectors.tsv)。一度の生成で通常の2語ページ・ディセンダー・1語の最終ページ・終了時の表示を確認できるLegacyの混合入力を使う。旧版A〜Cの全手順、全1・全6入力はこの表示差分の対象外。

1. `legacy-check-scalar-1` の先頭の目を一度確定し、UNDOで0件に戻ることを確認する。次は同じ行の `faces` を先頭から99回、画面の進捗を見ながら入力する。意図しない確定や訂正できなかった入力を記録する。
2. SHOWを選び、左右で前後しながら25語すべてを同じ行の `words` と照合する。形式名・総語数と、本文の番号・原語・順序を区別できること、上下の罫線・余白・操作案内が文字に重ならないことを確認する。7番 `luxury`、10番 `hydrogen`、20番 `january`、最終25番 `huge` などで下端の形と読みやすさを見る。1語だけの最終ページに前ページの語が残らないことも見る。辞書より長い折り返し用語やqを含む字形の検査はHostの画素試験で行う。
3. FINISHから確認2で一度NOを選んで戻り、もう一度FINISH、確認1・2でYESを選ぶ。意図した時点でのみ消去され、初期画面に戻り、再選択時は0件で以前の語が表示されないことを確認する。意図しない消去、欠字、番号違い、操作不能があれば、形式・語番号・ページと試験結果を記録する。
4. TC-UI-12は、意図しない出目確定と未訂正の入力誤りがなく、全文・番号・順序が正確で、どの語も明確に読めること、意図しない消去を生じず、UNDOが仕様どおり働き、生成・閲覧・終了が3ボタンで完結することを判定する。時間・押下数・UNDO回数は測れた場合の参考値で、上限は設けない。今回の結果は対象UF2・対象入力に対応づける。
5. この確認で分かる消去は画面と状態の変化まで。測定器がある場合は同じFINISHで次表のI²C全域ゼロ転送を捕捉する。SWDによる本体画素の検査は対応ELFを使う別セッションで行う。測れなかった項目はNOT RUNとして残す。

## 残る実機試験（構成A）

以下は測定手順と判定範囲の一覧。2026-12-31〜2027-01-01（JST）に受領した写真・中間記録・ローカル検証報告の内容は、[追加実測報告](../docs/VERIFICATION_STATUS.md#構成aの追加実測報告)で管理する。先の試験記録の未測定表記は各報告時点に対応し、追加報告の受領と元ログの突合完了、G4全体の受入は区別する。

### 測定器を使う項目

| 対応 | 機材・操作・期待値 | 記録・判定範囲 |
|---|---|---|
| TC-SEC-03、SE-02/12 | 公開入力専用A、データ対応USBケーブル・PCでUSB列挙を監視。別起動のBOOTSELでケーブルを陽性対照にし、通常UF2の起動・入力・表示・終了区間を観測する。UARTは3.3 V対応の受信専用プローブと共通GNDでSDK既定UART0 TX（GP0）を同区間観測。機材は既知の送信元で事前に確認する。 | 時間、端子、捕捉条件、列挙と送信の有無。通常アプリで列挙・UART送信なしが期待値。PCなし給電の目視でこの判定はできない。他の端子や観測外の時間はELF／ソースの点検範囲。 |
| TC-SEC-07/08/13/15、QA-09 | 電源OFFで3.3 V対応ロジックアナライザーをGND・GP4(SDA)・GP5(SCL)に並列接続。通常UF2の起動と、上記のFINISHまたは短いCANCELを捕捉。選択した同じアドレスに列0..127・頁0..7を指定（00 21 00 7f 22 00 07）、続いて制御40＋ゼロ128バイト×8、最後に00 afをACKし、その後メニューへ進む。 | アドレス・窓・各頁長・ゼロ数1024・ACK・再試行数・時刻。途中から再開した列や不足はFAIL。通信障害の部分転送はHost注入、診断用H7は別記録。機材がなければ消去ゲートの外部挙動のみ観測可。I²Cは物理セルを読戻せない。 |
| TC-SEC-01/04/05/09/11、SE-03/08/13 | 過去に秘密を扱っていない専用のA、3.3 V対応SWDプローブ、同一ビルドのELF/mapを使用。最適化でソース行が動くので逆アセンブルからハードウェアブレークポイントを選ぶ。CRTのBSSゼロループ直後・静的コンストラクタ前にセッションとフレームのBSS範囲を確認。公開混合入力で累積値・語索引に非ゼロの対照を作り、通常消去後・次画面描画前の管理領域を比較。出目／語ページは転送成功後、次の描画前にフレームの8×128画素がゼロ、8個の制御バイトは40であることを調べる。 | コミット、ELFシンボル／命令位置、対象名・長さ、前後の非ゼロ／ゼロ判定だけを記録。未使用スロット・オブジェクト全体の仮想関数表・ポインタまでゼロと比較しない。スタックは監査した通常復帰範囲と時点に限定。停止でタイマーが乱れるため計時と別セッション。機材なしはHost検査＋機械語検査まで、実測NOT RUN。 |
| TC-SEC-09/10/13、SE-17 | 同じ専用A・公開1出目でRUNリセットを行い、再起動時ゲート・新規0件と前行の初期化範囲を確認。単語表示中の電源断の外部挙動は上のOwner記録。ウォッチドッグは別の診断用ビルドで公開パターンとreset reasonを使い、通常起動との違いを記録。 | UF2、リセット原因、停止位置、観測できた領域と再起動後の状態を区別する。通常製品での故障・電源断時は命令が実行されず、消去完了を判定できない。SWDなしは再起動画面まで。診断ビルドでしか起こしていない異常は製品の実測に数えない。 |

### ウォッチドッグ診断のビルドと観察

専用AでTC-SEC-09/10を実施する際は、製品の測定を終えて電源を切り、次の独立ターゲットを使う。診断はOLED、シード、Coreを必要としない。使用する定数は公開マーカーのみ。[診断ソース](../p1h/diagnostics/reset/reset_probe.cpp)

```sh
cmake -S p1h/diagnostics/reset -B build-reset-probe -G Ninja -DPICO_BOARD=pico2 \
  -DCMAKE_BUILD_TYPE=Release -DPICO_SDK_PATH="$PICO_SDK_PATH" \
  -DPICO_TOOLCHAIN_PATH="$PWD/build-tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi" \
  -Dpicotool_DIR="$PWD/build-tools/local/lib/cmake/picotool"
cmake --build build-reset-probe --target reset_probe
sha256sum build-reset-probe/reset_probe.uf2
```

診断UF2のSHA-256は `767fd0a061d212298ef14390d50a90769498fe47f24478453fc03a8cbee7adf6`。この診断だけを書き込んだ試験用Aを電源OFFから起動して1閃の繰返しを確認。RUNを短くGNDに接続して離し、再度1閃を観察する。ENTERを連続点灯まで保持して離す。約2秒後、watchdogのタイマー原因、SDKの有効化印、scratchの公開マーカーと、CRT後の公開BSS変数4バイトがゼロであることがそろえば2閃、診断異常は3閃。給電元・操作と時刻・閃数を記録し、期待と違えばFAIL。専用イメージの既知4バイトを確認できる。製品の異常時の消去と全SRAM残留は引き続き未確認。試験後に通常候補で作業を続ける場合は、ハッシュを照合した構成A用UF2を書き戻す。
