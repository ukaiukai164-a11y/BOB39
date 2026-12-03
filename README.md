# BOB39

**Physical Dice-Based Verifiable Bare-Metal Trust-Minimized Offline BIP-39 and Monero Seed Generator**

**Status:** P1-H/G1完了。3形式のPortable Coreと構成Aの統合版はレビュー・実機照合段階です。

BOB39は、物理6面サイコロを秘密情報のエントロピー源とし、安価な非無線マイコンでオフラインのシードフレーズを生成するためのベアメタルC++ OSSプロジェクトです。

初回MVPの対象は、**BIP-39英語24語、Monero Legacy英語25語、Monero Polyseed英語16語**です。取引署名、ウォレットの常時運用、秘密鍵の永続保存は行いません。

2026-12-03に現行P1-HのH1〜H8全件合格（Owner報告）を受領しました。暗号コアと統合版の結果はそれぞれG2、G3で扱います。

**PoCの追試**　非無線Pico 2 H向けに、LED、OLED、3ボタン、消去と障害処理を順番に確認する8個の試験ファームウェアを用意しています。試作には公開ダミー値のみを使います。[P1-H 書き込み手順・Ownerチェックリスト](p1h/README.md)

**統合版の検証**　Hostで3形式を照合し、構成A用の `bob39.uf2` をビルドできます。Polyseed公開6件はFeather Wallet 2.9.1の通常画面で同じ鍵とアドレスに復元できました。固定Monero CLIはうち2件を言語自動判定で拒否します。G2の復元互換性はOwner判断待ち、G3の統合UF2はOwner実機確認中です。[ビルド・実機試験手順と期待語](firmware/README.md) · [参照ベクトル](tests/reference/README.md) · [方式案と復元条件](docs/adr/0001-dice-sampling.md)

## ドキュメント

| ファイル | 内容 |
|---|---|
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
- 物理サイコロだけを秘密の乱数源とする共通棄却サンプリング（102／99／60回の方式案）。
- Polyseedの作成時期は年月選択（初期カーソル2026年12月）で設定。RTCの自動時刻取得は用いない。
- 秘密保持中は最後の有効な新規押下から5分で警告、30秒後に自動消去。警告中は任意の3ボタンで解除し、新たに5分を計測。
- 本体SRAMとOLED GDDRAMの秘密情報を適切に消去し、消去未確認時は新規生成を禁止する。
- 開発時はOTPに不可逆設定を行わない構成A。本番の推奨第一候補として、**別基板で構成Bを検証**する。利用者所有の署名鍵、自己ビルド・更新可能性を重視。
- ソース・再ビルド方法・テストベクトル・ビルド済みファームウェアを、検証可能な形で公開する計画。

## 開発の進捗

`docs/ROADMAP.md` に従い、参照版と辞書を固定し、3形式のHost実装と照合を実施しました。残る判断はP0の方式採否、G2のPolyseed復元互換性、P2統合版の実機一致です。仕様が未確定の箇所は`PROPOSED`または`OPEN`として扱い、実装上の既定値を正式な決定に置き換えないでください。

---

*本READMEは設計書の索引です。個別仕様は該当文書を正本とします。*

## 検証とビルドの公開方針

実装済みのC++ソース、独立テスト、公開テストベクトル、再現可能ビルドに必要な設定・手順、および製品の安全性を理解するための設計資料を公開する。開発者固有のAIエージェント設定やローカル操作手順は製品仕様ではないため、配布対象から除く。

P1-HのHost試験と実機試験の記録は上記ガイドから確認できます。暗号コアの互換性試験はP1-C、製品の実機統合はP2で扱います。
