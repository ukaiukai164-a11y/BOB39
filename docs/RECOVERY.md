# 3形式の選び方と復元手順

生成前に、使う予定のウォレットが受け付ける形式と言語を確かめる。BOB39で形式を選び、Polyseedの場合は実際の作成年月を確認する。出目を入力してSHOWを開き、番号どおりに英単語の全文をオフラインで記録する。形式名も一緒に残す。BOB39は正しい語列の生成、生成中の秘密の取り扱い、検証済みの復元経路と既知の制限の案内を担う。復元先の選択、その後の保管・取引・運用は利用者が判断する。[本体の操作手順](../firmware/README.md)

| 形式（すべて英語） | 復元時に選ぶもの | BOB39で確認した範囲 |
|---|---|---|
| BIP-39・24語 | 対象通貨のウォレットで既存のBIP-39ニーモニックからの復元を選ぶ | Trezor python-mnemonic v0.21の公開8例で語列・復号・規定のテスト用パスフレーズによるseed導出が一致 |
| Monero Legacy・25語 | Moneroの既存ウォレットからの復元でLegacyの25語を選ぶ | Monero Core v0.18.4.0で公開5例を25語から元の秘密spendスカラーに復号 |
| Monero Polyseed・16語 | 下記のFeather Walletで16語のPolyseedを選ぶ | Feather Wallet 2.9.1公式Linux x86-64版で公開6例の口座が一致 |

BIP-39は24語を順に入力する。復元する口座は通貨・ネットワーク、BIP-39パスフレーズの有無と内容、派生パスやアカウントなどに依存する。以前使った口座へ戻すときは同じ設定を使う。Legacyはチェックサム語を含む25語すべてを順に入力し、seed offsetは空にする。スキャン開始高・日付を求められたら最初の入金より前の既知の高さ・日付を選ぶ。この2形式で上表が示す証拠はHostの参照試験であり、特定のウォレット製品・OSでの通常画面の試験は未記録。[公開ベクトルと照合方法](../tests/reference/README.md)

## PolyseedをFeather Wallet 2.9.1で復元する

1. 検証に使ったのは署名を確認した公式Linux x86-64配布版。入手元と署名を確認する。[公式配布物と署名の検証記録](../tests/reference/README.md#reproduce-the-wallet-checks-on-linux)
2. ウィザードで **Restore wallet from → Seed → 16 word mnemonic seed (Polyseed)** を選び、完全な英語16語を順に入力する。BOB39のPolyseedは非暗号化で、作成時期の近似値は語列に含まれる。
3. **Wallet file** でファイル名を決め、ウォレットファイル用のパスワードを設定して開く。このパスワードは保存ファイルを保護する。
4. 公開例での検証では **Wallet → Keys** を開き、mainnetの主アドレスと秘密spend鍵・秘密view鍵を独立計算と照合した（account 0、index 0）。反例を含む6例すべてで一致したため、この版・環境を案内する。照合範囲はローカルで開いた口座までで、同期・残高・送金は試験対象外。[製品別の試験結果](../tests/reference/README.md#english-restoration-and-language-detection)

**言語判定の違い**　この16語の画面に言語選択はない。同梱のPolyseed v2.0.0が最初に英語辞書を調べる。固定Monero CLI（Linux、`4e838fba1`）は公開6例中4例が一致し、`poly-zero-epoch` と `poly-default-ambiguous` はチェックサムの前に言語競合で拒否した。そのCLIの `--mnemonic-language English` もPolyseedの復号言語を指定できない。BOB39ではこの理由で出目を振り直したり、日付や単語を変更したりする必要はない。Cake Wallet 6.4.4 Linuxは鍵と主アドレスの照合が完了していない。[言語判定と採用理由](adr/0001-dice-sampling.md#復元時の言語判定)

## 別のウォレット・OS・版を使う場合

公式資料で形式・語数・言語・ネットワーク・追加パスフレーズの扱いを調べる。選んだ製品のその版とOSで、まず公開ダミー例を通常の復元画面に入力し、独立に求めた同じ口座を開けるか確かめる。Polyseedでは上記の反例2件も含める。入力を受け付けただけでは、期待する主アドレスへの復元を確認できない。公開例は試験専用で、資産を入れない。別OS・将来版も同じ基準で確認する。[試験入力](../tests/reference/vectors.tsv) · [Polyseedの公開例から口座を算出する手順](../tests/reference/README.md#english-restoration-and-language-detection)
