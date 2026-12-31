# BOB39

**Physical Dice-Based Verifiable Bare-Metal Trust-Minimized Offline BIP-39 and Monero Seed Generator**

**Status: Experimental / 開発・検証用。** BIP-39・Monero Legacy・Monero Polyseedの3形式を実装し、構成Aの統合ゲートG3まで完了しています。実機検証を続けながら、ソース・仕様・追試手順を開発版として先行公開する方針です。

現在は公開テスト入力による評価・学習・追試を対象としています。G4の総合判定、構成Bの実機評価、正式MVPの受入G6は未完了です。実資産用の正式MVPとしての受入完了は宣言していません。[確認済みの範囲と残る検証](docs/VERIFICATION_STATUS.md) · [開発版の公開方針](docs/ROADMAP.md#開発版の先行公開)

BOB39は、物理6面サイコロを秘密情報のエントロピー源とし、安価な非無線マイコンでオフラインのシードフレーズを生成するためのベアメタルC++ OSSプロジェクトです。

初回MVPの対象は、**BIP-39英語24語、Monero Legacy英語25語、Monero Polyseed英語16語**です。取引署名、ウォレットの常時運用、秘密鍵の永続保存は行いません。

2026-12-03に現行P1-HのH1〜H8全件合格（Owner報告）を受領しました。暗号コアと統合版の結果はそれぞれG2、G3で扱います。

**PoCの追試**　非無線Pico 2 H向けに、LED、OLED、3ボタン、消去と障害処理を順番に確認する8個の試験ファームウェアを用意しています。試作には公開ダミー値のみを使います。[P1-H 書き込み手順・Ownerチェックリスト](p1h/README.md)

**シードの復元**　形式ごとの復元手順と検証範囲をまとめました。英語16語のPolyseedはFeather Wallet 2.9.1 Linux x86-64版の通常画面で公開6例の口座が一致し、固定Monero CLIはうち2例を拒否しました。[形式・ウォレットの選び方と復元手順](docs/RECOVERY.md)

**統合版の実機結果**　先行の全1入力による語列一致に続き、2026-12-03にOwnerが混合入力の全ページ、全6入力の棄却、OLED未接続時のロックと再接続、電源断後の初期状態を確認しました。[構成Aの実機記録・ビルド手順](firmware/README.md#統合版の実機結果) · [Hostの参照試験](tests/reference/README.md)

## 構成Aを組み立てて試す

1. 非無線のRaspberry Pi Pico 2（ヘッダ実装済み）1枚、3.3 V対応の4端子I²C SSD1306 OLED（128×64、アドレス0x3cまたは0x3d）1枚、常開モーメンタリスイッチ3個、ブレッドボード、ジャンパ線、書込み用のUSB Micro-Bデータケーブルを用意します。OLEDの端子順とプルアップ電圧は実物の表示で確認します。無線モデルには別のLED回路があります。[公式ボード識別](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html#non-wireless-pico-2-boards)
2. 電源を外し、OLEDの電源を3V3(OUT)、SDAをGP4、SCLをGP5、GNDを共通にします。各ボタンはLEFTをGP14、ENTERをGP15、RIGHTをGP16とGNDの間につなぎます。書込み前に3V3とGND、スイッチの接点を点検します。[物理ピン番号と配線・BOOTSEL手順](p1h/README.md)
3. レビュー用の構成A成果物でコミットとSHA-256を照合し、BOOTSELで書き込みます。PCを外し、5 VのUSB ACアダプターかモバイルバッテリーで起動します。開発機の動作確認には公開入力を使います。[ビルド・照合・3形式の操作](firmware/README.md)
4. 形式を選び、Polyseedでは作成年月を確認します。左右で1〜6を選び、ENTERで出目を1回確定、ROLL DICEが消えてから次を入力します。正しい生成には各面が等確率で各投が独立な物理サイコロを仮定します。出目を選別せず、直前の入力違いはUNDOで訂正します。棄却なら全出目を新しく振り直します。SHOWで英語の各語を番号順に確認し、秘密の記録はオフラインで扱い、FINISHの2回の確認で終了します。
5. 発行元、復元形式・言語、ウォレットの版・OSを確認し、公開例で復元手順を試します。ウォレットの選択・保管・取引は利用者が判断します。構成Aでは書換え・デバッグが可能です。見られた画面や控え、故障・突然の電源断、物理的な読出しへの保護には限界があります。[ウォレット別復元手順](docs/RECOVERY.md) · [脅威モデル](docs/THREAT_MODEL.md) · [構成Bの検証状況](docs/ROADMAP.md#8-p4構成bの試験専用基板での検証)

## ドキュメント

| ファイル | 内容 |
|---|---|
| [`docs/VERIFICATION_STATUS.md`](docs/VERIFICATION_STATUS.md) | 確認済みの範囲、追加の実機観測報告、未完了項目と追試の入口 |
| [`docs/VISION.md`](docs/VISION.md) | プロジェクトの使命・理念・適用範囲（ユーザー提示のv0.2） |
| [`docs/USER_REQUIREMENTS.md`](docs/USER_REQUIREMENTS.md) | 利用者要求（21件） |
| [`docs/SYSTEM_REQUIREMENTS.md`](docs/SYSTEM_REQUIREMENTS.md) | MVPの検証可能なMust要件（56件） |
| [`docs/CRYPTO_SPEC.md`](docs/CRYPTO_SPEC.md) | サイコロの数学的変換と3形式の符号化仕様 |
| [`docs/THREAT_MODEL.md`](docs/THREAT_MODEL.md) | 攻撃者・信頼境界・保護と限界 |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | Portable Core、UI、RP2350、秘密管理の構成 |
| [`docs/TEST_PLAN.md`](docs/TEST_PLAN.md) | テスト75件・G0〜G6受入ゲート |
| [`docs/ROADMAP.md`](docs/ROADMAP.md) | 実装順序と並行開発計画 |
| [`docs/FUTURE_IMPROVEMENTS.md`](docs/FUTURE_IMPROVEMENTS.md) | 初回MVP外の改善候補 |

## 現在の設計方針

- Raspberry Pi Pico 2 H / RP2350、SSD1306系OLED、**LEFT／RIGHT／ENTERの3ボタン**。
- BIP-39は102回、Legacyは99回、Polyseedは60回。物理サイコロの出目だけから、承認済みの棄却サンプリングで各形式の秘密値を一様に抽出。
- Polyseedの作成時期は年月選択（初期カーソル2026年12月）で設定。RTCの自動時刻取得は用いない。
- 秘密保持中は最後の有効な新規押下から5分で警告、30秒後に自動消去。警告中は任意の3ボタンで解除し、新たに5分を計測。
- 本体SRAMとOLED GDDRAMの秘密情報を適切に消去し、消去未確認時は新規生成を禁止する。
- 構成AとBは利用者が選ぶ導入方式。構成Aは開発・再書込みが可能。構成Bは利用者所有の鍵、自己ビルド・更新・復旧を別の専用基板で検証してから採用を判断する。
- ソース・再ビルド方法・公開テストベクトルを開発版として先行公開し、実機検証を継続する。開発用ファームウェアを配布するときも、対応ソース・SHA-256・ライセンス・検証範囲を添付する。

## 開発の進捗

参照版・辞書を固定し、3形式のHost照合、構成Aでの既知入力の一致（TC-REL-02）、承認済み経路でのPolyseed復元（TC-POL-06）を確認しました。以前の統合版では、OwnerがAC・バッテリー給電、UNDO・破棄確認・年月訂正、警告・自動消去も確認しました。表示改善後の実機では、OwnerがLegacyの公開混合入力99回と25語の一致、罫線・余白と小文字の読みやすさ、UNDO、FINISH後の初期状態を確認しました。TC-UI-12は承認済みの定性基準でPASSです。[差分実機結果と対象UF2](firmware/README.md#差分実機確認)

2026-12-31〜2027-01-01（JST）の追加実測について、OLED消去のI²C転送、限定したUSB・UART監視、Flash照合、Polyseed通常FINISH後の管理SRAMなどの観測報告を受領しました。元ログとの突合と未確認の終了・リセット経路の検証を継続し、G4全体の判定は保留しています。[追加実測の証拠と限界](docs/VERIFICATION_STATUS.md#構成aの追加実測報告) · [受入状況](docs/ROADMAP.md#10-初期バックログと現在の受入状況)

---

*本READMEは設計書の索引です。個別仕様は該当文書を正本とします。*

## 検証とビルドの公開方針

実装済みのC++ソース、独立テスト、公開テストベクトル、再現可能ビルドに必要な設定・手順、および製品の安全性を理解するための設計資料を公開する。開発者固有のAIエージェント設定やローカル操作手順は製品仕様ではないため、配布対象から除く。

開発版の先行公開は、正式MVPの受入G6と区別する。公開後も未完了のMust要件・試験を追跡し、観測報告と受入判定を区別して更新する。構成Bは別基板での検証・採否が未確定のため、検証済みの導入構成として案内しない。[方針の決定記録](docs/adr/0002-development-publication.md)

UF2を開発版として配布する場合は、GitHub ReleasesのPre-releaseなどで開発用と明示し、既存の[レビュー用配布物](firmware/README.md#レビュー用配布物の照合)の構成を使う。リポジトリの公開だけでは、新しいバイナリの配布やG6の完了を意味しない。

P1-HのHost試験と実機試験の記録は上記ガイドから確認できます。暗号コアの互換性試験はP1-C、製品の実機統合はP2で扱います。

## 追試・フィードバック

[検証状況](docs/VERIFICATION_STATUS.md)から確認したい項目を選び、公開テスト入力で追試してください。IssueやPRには、ソースコミットまたはUF2のSHA-256、使用機材・ツールの版、操作、期待した結果と実際の結果を記載します。秘密の出目・実資産用のシード・鍵・資格情報や、それらを含む画面・メモリ取得物は投稿しません。公開例も全語列を転載する代わりにベクトルIDで指定できます。

## ライセンス

BOB39独自のソースコード・文書にはMIT Licenseを適用します。再配布時は著作権表示と許諾表示を同梱してください。辞書・公開テストデータ・SDK・ランタイムなど、第三者由来の部分には各出典のライセンスとNOTICEが適用されます。構成Aのレビュー配布物には本体の `LICENSE` と第三者の `licenses/` を収録します。[MIT License](LICENSE) · [辞書・依存物別のライセンスと通知](core/third_party/README.md)
