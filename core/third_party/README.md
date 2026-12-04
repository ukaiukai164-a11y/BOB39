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
