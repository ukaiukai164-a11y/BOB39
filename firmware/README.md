# 構成A統合版のビルドと実機照合

非無線Pico 2 Hで3形式の生成を検証するための開発用イメージ。実機には下記の公開入力を使用する。試験記録には使用コミット、UF2のSHA-256、基板・OLEDと観察結果を記入する。既存P1-HのOwner報告は別の試験結果。[P1-Hの配線図とBOOTSEL手順](../p1h/README.md) · [方式案とPolyseedの復元条件](../docs/adr/0001-dice-sampling.md)

## Host

リポジトリのルートで実行する。C++17、Python 3、CMake、Ninjaが必要。通常のHost試験は同梱の公開ベクトルを使用する。期待値の再生成には固定した上流ソースを使う。[参照の取得・照合手順](../tests/reference/README.md)

```sh
cmake -S . -B build-product-host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-product-host --parallel 4
ctest --test-dir build-product-host --output-on-failure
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

## 回帰試験の操作手順

- 秘密保持中、最後の有効な新規押下から300秒で警告。そこで新しく押すと、件数・ページ・YESの確定を進めず戻る。そこから再度300秒で警告し、さらに30秒で消去する。330秒の期限では消去を優先する。
- 出目入力中のMENUからRESTARTとCANCELをそれぞれ試す。両確認のYES後にだけ消去し、RESTARTは同じ形式で最初から、CANCELは初期画面へ戻る。
- OLEDを外す試験は電源を切ってから配線を変える。未接続で起動すると生成に進めない。再接続して再起動し、全域消去が成功してから再開する。通信途中の故障はHostで注入する。実機で波形を採れた場合のみ、全128列×8ページの転送・ACKを証拠に含める。
- TC-UI-12は3形式ごとの操作時間、誤入力、UNDO回数、視認性と合意した閾値を記録する。TC-REL-02は同じコミット・UF2・公開入力で全語の順序を確認する。電源断やリセットは消去処理を中断し得るため、再起動後に旧セッションへ戻れないことと、物理残留の限界を別々に記す。
