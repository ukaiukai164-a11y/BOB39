# Independent Host vectors

[The tracked TSV](vectors.tsv) gives a complete physical input and expected result per row. The faces are actual button selections 1 through 6, in entry order. Indices start at zero. English words retain upstream case. Each input is public test data. The board guide can identify cases by the first column. The three all-ones cases are `trezor-8`, `legacy-one` and `poly-zero-default`. Three cases using every die face are `trezor-14`, `legacy-check-scalar-1` and `poly-upstream-en1`.

The normal Host CTest `reference_vectors` feeds the listed faces to the production accumulator, samples, checks the entire integer as 32 little-endian bytes, converts the listed calendar month, and checks each index and each word. Non-Polyseed rows use zero for the unused date fields. Upstream checkouts and wallet products are used in the additional Host tests below.

## Where the answers come from

| Cases | Independent calculation and evidence |
| --- | --- |
| `trezor-*` | All eight 256-bit English rows in Trezor's vectors.json, numbered by zero-based index in the full English array. The pinned library encodes and decodes each entropy and reproduces its published PBKDF2 result with the test passphrase. The dictionary indices are read from BIP-39. [Trezor vectors](https://github.com/trezor/python-mnemonic/blob/d4b106cdec196202d44628026fcb8fedc8ea50c1/vectors.json) · [BIP-39 dictionary](https://github.com/bitcoin/bips/blob/13283d7a644ba8e98efe41b937e921aa25328352/bip-0039/english.txt) |
| `legacy-*` | Scalars 1, ℓ−1, and the first three positive check_scalar rows from Monero's public crypto corpus. Monero Core v0.18.4.0 encodes each scalar, then restores the same 32 bytes from all 25 words. Python zlib separately checks CRC32 over the 24 three-letter prefixes. Mutation tests require a bad word and bad checksum to fail and demonstrate both detected and undetected swaps of two three-word groups. [Monero corpus](https://github.com/monero-project/monero/blob/f1311d4237404ab7da76241dbf10e92a65132cc4/tests/crypto/tests.txt) · [Monero encode/decode](https://github.com/monero-project/monero/blob/f1311d4237404ab7da76241dbf10e92a65132cc4/src/mnemonics/electrum-words.cpp) |
| `poly-*` | A deterministic dependency supplies the 19 public bytes and UTC time to Polyseed v3.0.2. Generation, checksum, coin, flags, encode, explicit-English decode and binary storage use the actual library. The decoded payload must reproduce all 150 bits with zero flags. Wrong coin, a changed first word and an unsupported feature have distinct checked failure paths. Independently, Python checks the decoded birthday and PBKDF2-HMAC-SHA256 result. The Monero wallet mnemonic reader uses the same pinned Polyseed version with its own crypto callbacks. [Polyseed vectors and their dummy inputs](https://github.com/tevador/polyseed/blob/91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8/tests/tests.c) · [Monero wallet mnemonic reader](https://github.com/monero-project/monero/blob/4e838fba13ff4f0f279b072d9ab60c38af7a94b6/src/mnemonics/electrum-words.cpp) |

BOB39's candidate dice-to-Polyseed serialization takes the 19 low little-endian bytes of Y. Byte 18 has six valid bits. The reference uses this buffer as the source of the 150 secret bits. The two upstream rand_bytes fixtures cover an asymmetric payload and a set high bit that the reference masks. For `poly-upstream-en1`, January 2022 under BOB39's month rule gives the same birthday code 1 as the timestamp in Polyseed's original g_phrase_en1 test. That row also checks the published 16-word string. Public inputs for BIP-39 and Polyseed use X=Y, and for Legacy use X=s−1. The Python integer-to-faces conversion pads the most significant end with ones.

### English restoration and language detection

All six English fixtures use coin Monero, features zero, an empty mnemonic passphrase, and the birthday encoded by their 16 words. Two rows exercise the pre-checksum rejection in Polyseed v3.0.2. The fixture selection has no statistical interpretation.

| Public row | Birthday | v3.0.2 auto | Explicit English | Explicit French | Monero CLI `4e838fba1` | Feather 2.9.1 Linux GUI |
|---|---:|---|---|---|---|---|
| `poly-zero-default` | 60 | OK | OK | ERR_LANG | Match | Match |
| `poly-zero-epoch` | 0 | MULT_LANG | OK | ERR_CHECKSUM | Rejected | Match |
| `poly-max-last` | 1023 | OK | OK | ERR_LANG | Match | Match |
| `poly-upstream-en1` | 1 | OK | OK | ERR_LANG | Match | Match |
| `poly-upstream-bytes2` | 0 | OK | OK | ERR_LANG | Match | Match |
| `poly-default-ambiguous` | 60 | MULT_LANG | OK | ERR_CHECKSUM | Rejected | Match |

**Library.** The repeated word in `poly-zero-epoch` has English index 0 and French index 1. The default-month counterexample uses four English words, each also matching a French entry under the French prefix rule. In both, the distinct French index sequence is enough for automatic detection to return `POLYSEED_ERR_MULT_LANG` before checking the polynomial. Explicit French reaches the checksum and fails. All eight other explicit languages return `POLYSEED_ERR_LANG` on all six rows. Explicit English reproduces every original payload, flags, birthday and PBKDF2 result. Among the separate 3 × 1024 birthday sweep for Y=0, 1 and 2¹⁵⁰−1, only (0, 0) is ambiguous. [Language matcher](https://github.com/tevador/polyseed/blob/91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8/src/lang.c#L239-L282) · [Decode and checksum order](https://github.com/tevador/polyseed/blob/91b0a954c98f0dbc9cadfcdcb2088ccf83b8ecb8/src/polyseed.c#L201-L214)

**Wallet internals.** The pinned Monero `words_to_bytes_ex` restores four rows and rejects the other two even with its Legacy-only language argument set to English. Calling `is_ambiguous(English)` also flags exactly those two rows. With two public draws at birthday 60 the generation overload `create(0, English)` discards `poly-default-ambiguous` and returns `poly-zero-default` on its second draw. Dependency injection for this test is confined to the Host adapter. [Monero mnemonic reader](https://github.com/monero-project/monero/blob/4e838fba13ff4f0f279b072d9ab60c38af7a94b6/src/mnemonics/electrum-words.cpp#L462-L506) · [Generation and ambiguity check](https://github.com/monero-project/monero/blob/4e838fba13ff4f0f279b072d9ab60c38af7a94b6/src/mnemonics/polyseed/polyseed.cpp#L164-L228)

**User-facing wallets.** “Match” means the wallet accepted the exact 16 words in its normal restore flow and its two private keys (spend and view) and primary standard address matched the independent expectation on mainnet, account 0, index 0. The oracle starts from the TSV's 32-byte, zero-padded input plus birthday, derives the Polyseed key with PBKDF2-HMAC-SHA256, reduces the spend scalar, derives the view scalar by Keccak-256 and reduction, and encodes network byte 18, both Edwards public keys and the checksum in Monero Base58. Tests use fresh temporary wallet profiles with no external network. The checks cover local account identity. Daemon synchronization, balance discovery and spending were outside the test. [Independent account calculation](account_oracle.py)

- **Feather Wallet 2.9.1, official Linux x86-64 binary.** In the wizard choose **Restore wallet from → Seed → 16 word mnemonic seed (Polyseed)**. Enter the complete 16 words in order. Continue through **Wallet file**, set the wallet-file password, and open the wallet. Under **Wallet → Keys**, enter the wallet-file password and compare the primary address and both secret keys. This worked for all six, including both counterexamples and the 2107 birthday. The 16-word page has no language selector. This Feather release calls automatic decode with its bundled Polyseed v2.0.0, which visits English first and returns the first fully matching dictionary. English is the known output language of BOB39. This behavior does not provide ambiguity resolution for arbitrary languages or establish compatibility for a later Feather version. [Feather 2.9.1](https://github.com/feather-wallet/feather/tree/ec3ae00e98ac05704a8450df063e3489ee94efdf) · [Feather restore source](https://github.com/feather-wallet/feather/blob/ec3ae00e98ac05704a8450df063e3489ee94efdf/src/utils/Seed.cpp#L84-L107) · [Pinned Feather dependency](https://github.com/feather-wallet/feather/blob/ec3ae00e98ac05704a8450df063e3489ee94efdf/contrib/depends/packages/polyseed.mk) · [Bundled language matcher](https://github.com/tevador/polyseed/blob/3ef366993258a6f1c837d4908e3e4afb2cfefff7/src/lang.c) · [Feather seed guide](https://docs.featherwallet.org/guides/seed-scheme)
- **Monero wallet CLI, unmodified development commit `4e838fba13ff4f0f279b072d9ab60c38af7a94b6`.** Run `monero-wallet-cli --offline --mnemonic-language English --restore-deterministic-wallet --generate-new-wallet <new-path>`. Enter the 16 words at the prompt, leave the mnemonic offset empty and retain the encoded birthday. For the March 2107 fixture confirm the future restore height with `y`. On success the primary address is shown. Reopen the wallet and use `spendkey` and `viewkey` to verify the two secret fields. For the two rejected rows the CLI exits 1 with `Mnemonic seed failed verification` before creating either wallet file. The wallet adapter reproduces the underlying ambiguity error. The direct CLI test always supplies the words at the prompt. [CLI test](monero_cli.py) · [Official CLI restoration guide](https://www.getmonero.org/resources/user-guides/restore_account.html)

**Additional product investigated.** Cake Wallet 6.4.4 for Linux (release SHA-256 `c24310b8f0a111580e59f38b48cfd40f66c6e4353d7629bee38b049e56b91025`) reached its Monero restore selection offline. The GUI automation timed out while locating the next controls. Key/address comparisons completed for 0 of 6, so support is unverified. In the pinned Dart source the first language with all words matching in full is chosen. Reading its ten dictionaries gives English and French for `poly-zero-epoch`, and only English for the other five rows, including `poly-default-ambiguous`. The source observation does not determine the end-to-end wallet result. [Official Cake release](https://github.com/cake-tech/cake_wallet/releases/tag/v6.4.4) · [Monero wallet service](https://github.com/cake-tech/cake_wallet/blob/93201806847ba5965a85ed9f44c45b69cd5257f0/cw_monero/lib/monero_wallet_service.dart#L450-L460) · [Pinned Dart language selection](https://github.com/cake-tech/polyseed_dart/blob/1a8280ac2b6f01d202d8bff71527fe1ce498c4ed/lib/src/mnemonics/polyseed_lang.dart#L43-L83)

A separate `--generate-from-spend-key` control on packaged Monero v0.18.5.3 matched the same account values on all six rows. Its input is the already-derived public-test spend key. That control checks view-key and address derivation from the supplied spend key. The direct mnemonic restore tests exercise the preceding steps from the 16 words to the spend key. Under the previous TC-POL-06 criterion the pinned Monero restoration failed on two rows. Those failures remain reproducible. Under the Owner-approved criterion recorded on 2026-12-04, TC-POL-06 passes both parts: explicit English with the normative v3.0.2 library, and all six account comparisons through the ordinary Feather 2.9.1 Linux x86-64 UI. Other products, versions and operating systems require their own results. [User recovery guide](../../docs/RECOVERY.md) [Decision options and exact counts](../../docs/adr/0001-dice-sampling.md)

## Regenerate on Linux

The command uses Python 3, Git, C/C++17, CMake, Ninja, Boost headers, OpenSSL development files and libsodium development files. Use fresh directories. The script checks clean worktrees and commit IDs before building upstream code. The upstream-reference CI job fetches the fixed commits and runs regeneration and the exact count. The user-facing wallet tests below run separately on Linux. The firmware link contains none of these Host tools.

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
python3 tests/reference/ambiguity_count.py "$build/poly_reference"
```

The default invocation compares the regenerated TSV byte for byte. Use `--output /tmp/regenerated.tsv` to inspect an intentional change. The helper binaries exchange only the published dummy values over local pipes. Reproduction notices for Trezor, Polyseed and the dictionaries accompany the [word lists](../../core/third_party/README.md). The [Monero source distribution license](monero-LICENSE.txt) applies to the referenced Monero test inputs.

The ambiguity count reconstructs the exact number excluded at each of 1024 birthdays using the reference dictionary lookups, inclusion–exclusion and integer XOR convolutions. A separate direct Horner recurrence checks birthdays 0 and 60. At birthday 60 a deliberately restricted subset of 12⁶ choices gives 203 strings for which both English and French checksums are valid. The script submits one deterministic witness to the fixed library and verifies that both interpretations have features 0 and birthday 60 but different secret bytes. This supplemental witness stays separate from the six wallet fixtures. [Counting test](ambiguity_count.py)

### Reproduce the wallet checks on Linux

The account oracle uses Python 3.11 or newer, PyNaCl (tested 1.6.2) and PyCryptodomex (`Cryptodome.Hash.keccak`, tested 3.20.0). The only wallet input dataset accepted by these tests is the tracked TSV with SHA-256 `bb2ca213208588a36682efa6f84a744beefba914edea1ac322c58680e014f50d`. The scripts report fixture IDs and verdicts.

**Feather.** Use the official signed Linux x86-64 zip for 2.9.1. The downloaded ZIP had SHA-256 `f1d40d619664d9e6318c086b9015ee72bc69741ec86148ce2ea2ef75ef47feed`. The detached signature verified with the official [Linux signing key](https://docs.featherwallet.org/guides/linux), fingerprint `8185E158A33330C7FD61BC0D1F76E155CEFBA71C`. The extracted executable had SHA-256 `f39b490eb309e2a3b6919d55cf32dd346f58fb51e039b1c09433801e7e5f20db`. On Linux with unprivileged user/network namespaces, install Xvfb, xauth, xdotool and xclip, then run the driver. It uses a private X11 clipboard and a fresh wallet per fixture. [Official binary](https://featherwallet.org/files/releases/linux/feather-2.9.1-linux.zip) · [Detached signature](https://featherwallet.org/files/releases/linux/feather-2.9.1-linux.zip.asc) · [GUI driver](feather_gui.py)

```sh
python3 tests/reference/feather_gui.py /path/to/feather-2.9.1
```

**Monero.** Use the same pinned Monero checkout as above. Install the upstream Linux build prerequisites, Clang, CMake, Cargo and Rust. The build tested here used Clang 21.1.8, CMake 4.3.4, Ninja 1.13.2 and Rust/Cargo 1.98.1. The unmodified binary identified itself as `v0.18.1.0-4e838fba1`; the suffix identifies this development build. Its local SHA-256 was `9208ba8bf9d204a8219955714b22d235661ecc6422d21f558f8f3191e7a1d5f0`. [Upstream build requirements](https://github.com/monero-project/monero/tree/4e838fba13ff4f0f279b072d9ab60c38af7a94b6#compiling-monero-from-source)

```sh
git -C "$refs/monero-polyseed" submodule update --init --depth 1 \
  external/rapidjson external/utf8proc external/mx25519 external/randomx external/supercop external/polyseed
cmake -S "$refs/monero-polyseed" -B build-pol06-monero -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=clang++-21 -DCMAKE_C_COMPILER=clang-21 -DUSE_DEVICE_TREZOR=OFF \
  -DBUILD_TESTS=OFF -DBUILD_SHARED_LIBS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.8
cargo fetch --locked --manifest-path "$refs/monero-polyseed/src/fcmp_pp/fcmp_pp_rust/Cargo.toml"
CARGO_NET_OFFLINE=true cmake --build build-pol06-monero --target simplewallet --parallel 3
unshare -Ucn python3 tests/reference/monero_cli.py build-pol06-monero/bin/monero-wallet-cli
# Separate control, using the installed v0.18.5.3 CLI and spend-key input
unshare -Ucn python3 tests/reference/monero_cli.py /usr/bin/monero-wallet-cli --key-import-control
```
