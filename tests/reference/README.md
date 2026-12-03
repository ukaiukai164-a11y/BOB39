# Independent Host vectors

[The tracked TSV](vectors.tsv) gives a complete physical input and expected result per row. The faces are actual button selections 1 through 6, in entry order. Indices start at zero. English words retain upstream case. Each input is public test data. The board guide can identify cases by the first column. The three all-ones cases are `trezor-8`, `legacy-one` and `poly-zero-default`. Three cases using every die face are `trezor-14`, `legacy-check-scalar-1` and `poly-upstream-en1`.

The normal Host CTest `reference_vectors` feeds the listed faces to the production accumulator, samples, checks the entire integer as 32 little-endian bytes, converts the listed calendar month, and checks each index and each word. Non-Polyseed rows use zero for the unused date fields. Source checkouts and wallet tools are required only to regenerate the TSV.

## Where the answers come from

| Cases | Independent calculation and evidence |
| --- | --- |
| `trezor-*` | All eight 256-bit English rows in Trezor's vectors.json, numbered by zero-based index in the full English array. The pinned library encodes and decodes each entropy and reproduces its published PBKDF2 result with the test passphrase. The dictionary indices are read from BIP-39. [Trezor vectors](https://github.com/trezor/python-mnemonic/blob/d4b106cdec196202d44628026fcb8fedc8ea50c1/vectors.json) · [BIP-39 dictionary](https://github.com/bitcoin/bips/blob/13283d7a644ba8e98efe41b937e921aa25328352/bip-0039/english.txt) |
| `legacy-*` | Scalars 1, ℓ−1, and the first three positive check_scalar rows from Monero's public crypto corpus. Monero Core v0.18.4.0 encodes each scalar, then restores the same 32 bytes from all 25 words. Python zlib separately checks CRC32 over the 24 three-letter prefixes. Mutation tests require a bad word and bad checksum to fail and demonstrate both detected and undetected swaps of two three-word groups. [Monero corpus](https://github.com/monero-project/monero/blob/f1311d4237404ab7da76241dbf10e92a65132cc4/tests/crypto/tests.txt) · [Monero encode/decode](https://github.com/monero-project/monero/blob/f1311d4237404ab7da76241dbf10e92a65132cc4/src/mnemonics/electrum-words.cpp) |
| `poly-*` | A deterministic dependency supplies the 19 public bytes and UTC time to Polyseed v3.0.2. Generation, checksum, coin, flags, encode, explicit-English decode and binary storage use the actual library. The decoded payload must reproduce all 150 bits with zero flags. Wrong coin, a changed first word and an unsupported feature have distinct checked failure paths. Independently, Python checks the decoded birthday and PBKDF2-HMAC-SHA256 result. The Monero wallet mnemonic reader uses the same pinned Polyseed version with its own crypto callbacks. [Polyseed vectors and their dummy inputs](https://github.com/tevador/polyseed/blob/91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8/tests/tests.c) · [Monero wallet mnemonic reader](https://github.com/monero-project/monero/blob/4e838fba13ff4f0f279b072d9ab60c38af7a94b6/src/mnemonics/electrum-words.cpp) |

BOB39's candidate dice-to-Polyseed serialization takes the 19 low little-endian bytes of Y. Byte 18 has six valid bits. The reference uses this buffer as the source of the 150 secret bits. The two upstream rand_bytes fixtures cover an asymmetric payload and a set high bit that the reference masks. For `poly-upstream-en1`, January 2022 under BOB39's month rule gives the same birthday code 1 as the timestamp in Polyseed's original g_phrase_en1 test. That row also checks the published 16-word string. Public inputs for BIP-39 and Polyseed use X=Y, and for Legacy use X=s−1. The Python integer-to-faces conversion pads the most significant end with ones.

### English restoration and language detection

The explicit-English reference decoder restores all six Polyseed cases. In the pinned Monero wallet, the Polyseed path detects the language before checking the checksum. Prefix matches in another language can yield different indices and `POLYSEED_ERR_MULT_LANG`. The wallet's expected-language argument applies to the Legacy path. Two wallet failures are reproduced by ID and checked as compatibility exceptions.

- `poly-zero-epoch` has Y=0 and birthday=0. The repeated word has index 0 in English and 1 in French. Both November and December 2021 map to birthday 0.
- `poly-default-ambiguous` uses the default December 2026 selection and feature bits 0. Its public ten-bit secret shares are 4 for the first data word, 1 wherever a birthday bit is set, and 0 elsewhere. All 16 English words also match French prefix entries with different indices. The four unique English words are abandon, about, absurd and mandate. The French entries include abandon, aboutir, absurde and mandater.

For each of Y=0, Y=1 and Y=2¹⁵⁰−1, regeneration tries all 1024 birthdays in the reference library's automatic language detector. Of those 3072 combinations, only Y=0 at birthday=0 returns the ambiguity error. The second counterexample above demonstrates the limit of that sweep. The remaining four TSV Polyseed rows restore through the pinned wallet mnemonic path and match the independent birthday and key. These are Host compatibility checks. A real wallet file, daemon, chain synchronization, and device are unnecessary. The BOB39 firmware implements generation only. Accepting an English checksum does not establish universal restoration by automatic language detection.

## Regenerate on Linux

The command uses Python 3, Git, C/C++17, CMake, Ninja, Boost headers, OpenSSL development files and libsodium development files. Use fresh directories. The script checks clean worktrees and commit IDs before building upstream code. Only the manifest and sample words enter ordinary CI; upstream libraries never enter the firmware link.

```sh
refs=$(mktemp -d)
build=$(mktemp -d)
checkout() {
  git init -q "$refs/$1" &&
  git -C "$refs/$1" fetch -q --depth 1 "$2" "$3" &&
  git -C "$refs/$1" checkout -q --detach FETCH_HEAD
}
checkout bips https://github.com/bitcoin/bips 13283d7a644ba8e98efe41b937e921aa25328352
checkout mnemonic https://github.com/trezor/python-mnemonic d4b106cdec196202d44628026fcb8fedc8ea50c1
checkout monero https://github.com/monero-project/monero f1311d4237404ab7da76241dbf10e92a65132cc4
checkout polyseed https://github.com/tevador/polyseed 91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8
checkout monero-polyseed https://github.com/monero-project/monero 4e838fba13ff4f0f279b072d9ab60c38af7a94b6
git -C "$refs/monero-polyseed" submodule update --init --depth 1 external/utf8proc external/rapidjson
python3 tests/reference/regenerate.py "$refs" "$build"
```

The default invocation compares the regenerated TSV byte for byte. Use `--output /tmp/regenerated.tsv` to inspect an intentional change. The helper binaries exchange only the published dummy values over local pipes. Reproduction notices for Trezor, Polyseed and the dictionaries accompany the [word lists](../../core/third_party/README.md). The [Monero source distribution license](monero-LICENSE.txt) applies to the referenced Monero test inputs.
