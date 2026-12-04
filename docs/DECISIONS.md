# BOB39 — Decisions and change control

**The approved documents are the source of truth.** An Issue/PR or an agent answer does not automatically revise user decisions.

## Decision states
- **APPROVED:** The owner explicitly accepted the change and related docs were updated.
- **PROPOSED:** Design hypothesis pending review.
- **OPEN:** Cannot implement safely without resolution or a documented provisional behavior.

## Current baseline (do not silently change)
- Three formats in initial MVP; hardware is non-wireless RP2350 / Pico 2 H target, 3 physical buttons LEFT/RIGHT/ENTER.
- Physical independent fair d6 rolls. The fixed-length 102/99/60 rejection sampler is implemented and checked against independent calculations. G0 tracks formal adoption of the mapping.
- One-roll dice UNDO; Polyseed initial selection 2026-12, year/month selectors with UNDO; birthday encoding per reference, not exact calendar month in wallet.
- Confirm user-requested secret destruction twice; 300s inactivity warning then 30s erase; any **new valid button press** clears the warning and is consumed, returning to another 300s window.
- Erase SRAM secret material and attempt SSD1306 GDDRAM full wipe; failed acknowledgement => BLOCKED for new session until verified retry/startup-clearing path. Do not claim electrical/physical erase guarantee.
- Develop unlocked hardware configuration A; separate board for risky irreversible B tests; B is recommended only if verified, without developer-owned signing-key lock-in.
- No password-based mnemonic encryption, wallet signing, secret persistence, network, or unapproved hardware entropy in MVP.
- Source and built firmware planned; releases must include auditable source-build relationships.

## Design decisions (updated 2026-12-04)

| Item | State | Evidence and decision |
|---|---|---|
| CD-01/02 | PROPOSED | 102/99/60, strict rejection and fixed-width arithmetic. Owner to adopt the mapping after review. [Sampling decision and alternatives](adr/0001-dice-sampling.md) |
| CD-03 | PROPOSED | Little-endian extraction of the 19-byte Polyseed input. The upstream byte-to-word codec is pinned. The dice-to-byte convention requires adoption. |
| CD-04/05 | Baseline | Manual month, cursor 2026-12, zero features, unencrypted. The month mapping rejects wraparound. |
| CD-06/07 | Reference inputs fixed for testing | The fixed-block SHA-256, CRC32 and GF operations agree with the pinned public vectors. Keep these small encoders and retain upstream notices. Formal adoption is proposed in [ADR 0001](adr/0001-dice-sampling.md#g0で採用する候補と比較結果). Dictionary licenses and hashes are recorded [alongside the tables](../core/third_party/README.md). |
| TC-POL-06 | APPROVED by Owner (PR #3) | Keep uniform sampling over all 150 bits and the current month rules. Retain arithmetic rejection only. The pinned v3.0.2 explicit-English decode checks the specification. For product recovery, the ordinary UI of Feather Wallet 2.9.1 on Linux x86-64 restores all six public fixtures, including both counterexamples, to the expected private spend key, private view key and primary address. Using the bundled Polyseed v2.0.0 English-first autodetection for this route lets BOB39 retain the full generator domain. The pinned Monero CLI still rejects two fixtures. Record that limitation and reverify each additional product, OS or version before claiming support. [Evidence](../tests/reference/README.md#english-restoration-and-language-detection) · [Rationale and alternatives](adr/0001-dice-sampling.md) |
| TC-UI-12 | PROPOSED | Per-format budgets for the three public mixed-input cases and separate error/UNDO counts. Owner to accept before judging measured times. [Procedure and budgets](../firmware/README.md#操作給電を3回の計測にまとめる) |
| Configuration B | OPEN | The signed SRAM candidate was verified on host. Board identity, trusted key, debug and update policy, irreversible settings and recovery require a separate board and Owner decision. [G5 acceptance and candidate settings](ROADMAP.md#8-p4構成bの試験専用基板での検証) |
| Project license | OPEN | Owner chooses the project license before release. Apache-2.0 is proposed. [Comparison, patent terms and upstream obligations](../core/third_party/README.md) |

## Change procedure
1. Create Issue citing exact decision and affected spec IDs.
2. Ask the owner to explicitly approve the new user-observable/security behavior.
3. Record an ADR in `docs/adr/` with alternatives and tradeoffs.
4. Update source-of-truth docs and TEST_PLAN, then implement with an independent test oracle.
5. Review + owner merge only after CI and required manual checks.
