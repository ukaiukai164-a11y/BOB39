# English dictionaries

The lookup tables preserve upstream order, case and spelling. Each line in an
`.inc` file is one quoted word followed by a comma. The BIP-39 and Polyseed
English lists agree at every position, so both encoders use the same table.

| Source file at pinned commit | Words | Longest (letters) | SHA-256 of source file | SHA-256 of ordered words, ASCII with LF after every word |
| --- | ---: | ---: | --- | --- |
| [bitcoin/bips bip-0039/english.txt](https://github.com/bitcoin/bips/blob/13283d7a644ba8e98efe41b937e921aa25328352/bip-0039/english.txt) | 2048 | 8 | `2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda` | `2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda` |
| [monero-project/monero src/mnemonics/english.h](https://github.com/monero-project/monero/blob/f1311d4237404ab7da76241dbf10e92a65132cc4/src/mnemonics/english.h) | 1626 | 12 | `abe7f377f2443b156ec195dbaedb9fe0effdaae0476d4d1e8c1f583468b822bf` | `eaa6bce7dd92f4d6dd74f224264e0ef4ad21095d68ec77616b26ceb599baf4f7` |
| [tevador/polyseed src/lang_en.c](https://github.com/tevador/polyseed/blob/91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8/src/lang_en.c) | 2048 | 8 | `6e32fb9d56d5c8a304d173937deec9dc9d64e52d15a9104f1c63dc45b7911f47` | `2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda` |

The Legacy entries are taken from the `words[NWORDS]` initializer. For Polyseed
the comparison uses the `.words` initializer. Run `python3 tests/codec_words.py`
from the checkout to compare every bundled entry with the pinned digests.

Retain the relevant notices when distributing binaries. The Monero English
list carries the [Monero BSD 3-clause license](monero-english-LICENSE.txt).
The BIP-39 authors' MIT license is reproduced in the [Polyseed NOTICE](polyseed-NOTICE.txt).
The upstream Polyseed files carry an [Apache 2.0 license](polyseed-LICENSE.txt).
Public BIP-39 test vectors are distributed under the
[python-mnemonic MIT license](python-mnemonic-LICENSE.txt).

## 初回公開時のライセンス判断（Owner未決定）

組込み範囲を分けて点検する。製品は上表の辞書、BOB39の固定長コーデック、SDKの起動・GPIO・I²C・時間処理、Armランタイムを使用する。BIP-39/Polyseedの英語配列は同一で1部を共有する。Monero CoreやFeather全体を製品にはリンクしない。Trezorの例、Moneroの公開入力、Polyseedの試験値はHost検証資料に由来する。公開ソースの再配布にはこれらの原ライセンスも添える。[参照ベクトルと原典](../../tests/reference/README.md) · [Moneroの試験入力のライセンス](../../tests/reference/monero-LICENSE.txt)

Pico SDKのBSD-3-Clause表示、各辞書の通知とApache-2.0本文・NOTICEをバイナリに同梱する。Arm GNU 14.3.Rel1のリンクマップにはlibgccの算術補助とnewlibのメモリ・文字列処理が含まれる。GCC Runtime Library Exceptionの適用条件とnewlibの各原通知をツールチェーン付属のライセンス集で確認する。picotoolはHost上の変換ツール。参照ウォレット、SDK・ツールチェーン一式をミラー配布する場合は、その配布範囲で別途確認する。[SDKの通知](../../p1h/PICO-SDK-LICENSE.txt) · [newlibの原通知](https://sourceware.org/newlib/COPYING.NEWLIB)

| BOB39独自部分の候補 | 商用利用・改変・再配布 | 改変ソースの提供 | 特許と上流との関係 |
|---|---|---|---|
| MIT | 可。著作権・許諾表示を保持 | 配布時も義務なし | 明文の特許許諾条項なし。BSD/MITの各表示、Apache由来部分の条件は別途保持。[MIT本文](https://opensource.org/license/mit) |
| Apache-2.0 | 可。ライセンス・該当通知を保持し、改変したファイルにはその旨を表示 | 配布時も義務なし | 貢献者に由来する対象特許の明示許諾と特許訴訟時の終了条項。既存のBSD/MIT表示・Apache NOTICEを保存。[Apache本文 §§3–4](https://www.apache.org/licenses/LICENSE-2.0) |
| GPL-3.0-only | 可。結合した対象著作物の配布にGPLv3の条件が及ぶ | バイナリ提供時は対応ソースを提供する等の義務。有形の利用者製品では該当時にインストール情報も必要 | 明文の特許条項。Apache-2.0コードをGPLv3作品に取り込める方向。構成Bの鍵所有・更新手順と再配布者の義務の確認が増える。[GPLv3 §§5–6,11](https://opensource.org/license/gpl-3.0) · [ASFの互換性説明](https://www.apache.org/licenses/GPL-compatibility.html) |

**推奨案はApache-2.0**。個人・商用利用者が自分のビルドを作って配布でき、特許許諾と出典の条件を明示できる。派生版のソース提供を優先するならGPLv3が適する。いずれも既存の上流ライセンスを置き換えない。初回公開前にOwnerが本体・文書の適用範囲と表示名を決定し、正式なライセンス本文を添える。
