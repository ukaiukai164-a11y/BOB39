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

## BOB39のライセンスと再配布

OwnerはPR #4でBOB39独自のソースコード・文書にMITを採用した。著作権表示は、2026年からのGit履歴に基づくプロジェクトの寄稿者の総称「BOB39 contributors」とした。BOB39の著作権・許諾表示と以下の第三者の原表示を、それぞれの対象と共に再配布する。[本体のMIT License](../../LICENSE) · [決定記録](../../docs/DECISIONS.md)

組込み範囲を分けて点検する。製品は上表の辞書、BOB39の固定長コーデック、SDKの起動・GPIO・I²C・時間処理、Armランタイムを使用する。BIP-39/Polyseedの英語配列は同一で1部を共有する。Monero CoreやFeather全体を製品にはリンクしない。Trezorの例、Moneroの公開入力、Polyseedの試験値はHost検証資料に由来する。公開ソースの再配布にはこれらの原ライセンスも添える。[参照ベクトルと原典](../../tests/reference/README.md) · [Moneroの試験入力のライセンス](../../tests/reference/monero-LICENSE.txt)

Pico SDKのBSD-3-Clause表示、各辞書の通知とApache-2.0本文・NOTICEをバイナリに同梱する。Arm GNU 14.3.Rel1のリンクマップにはlibgccの算術補助とnewlibのメモリ・文字列処理が含まれる。GCC Runtime Library Exceptionの適用条件とnewlibの各原通知をツールチェーン付属のライセンス集で確認する。picotoolはHost上の変換ツール。参照ウォレット、SDK・ツールチェーン一式をミラー配布する場合は、その配布範囲で別途確認する。[SDKの通知](../../p1h/PICO-SDK-LICENSE.txt) · [newlibの原通知](https://sourceware.org/newlib/COPYING.NEWLIB)

構成Aのレビュー配布物では、トップレベルの `LICENSE` がBOB39独自部分のMIT本文、`licenses/` がMonero・BIP-39・Polyseed・Trezor・SDK・picotool・Armツールチェーンの原通知を含む。両方を `SHA256SUMS` で検証できる。[配布物を生成するスクリプト](../../tools/build-review.sh)
