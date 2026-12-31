# BOB39 — Decisions and change control

**The approved documents are the source of truth.** An Issue/PR or an agent answer does not automatically revise user decisions.

## Decision states
- **APPROVED:** The owner explicitly accepted the change and related docs were updated.
- **PROPOSED:** Design hypothesis pending review.
- **OPEN:** Cannot implement safely without resolution or a documented provisional behavior.

## Current baseline (do not silently change)
- Three formats in initial MVP; hardware is non-wireless RP2350 / Pico 2 H target, 3 physical buttons LEFT/RIGHT/ENTER.
- Independent, fair physical d6 rolls are the entropy model. The Owner adopted the fixed-length 102/99/60 rejection sampler and its integer mappings in PR #4.
- One-roll dice UNDO; Polyseed initial selection 2026-12, year/month selectors with UNDO; birthday encoding per reference, not exact calendar month in wallet.
- Confirm user-requested secret destruction twice; 300s inactivity warning then 30s erase; any **new valid button press** clears the warning and is consumed, returning to another 300s window.
- Erase SRAM secret material and attempt SSD1306 GDDRAM full wipe; failed acknowledgement => BLOCKED for new session until verified retry/startup-clearing path. Do not claim electrical/physical erase guarantee.
- Users can choose configuration A or B at installation. A is the reflashable development configuration. Adoption of B requires successful verification on a separate test board and an Owner decision. The user controls the signing key.
- No password-based mnemonic encryption, wallet signing, secret persistence, network, or unapproved hardware entropy in MVP.
- Development source publication may precede G6 while verification continues. Formal MVP acceptance retains all existing requirements and gates. Published firmware must include auditable source-build relationships.

## Design decisions (updated 2027-01-01)

| Item | State | Evidence and decision |
|---|---|---|
| CD-01/02 | APPROVED by Owner (PR #4) | Use 102/99/60 rolls and a 33-byte accumulator. Accept exactly when `X < qM`, otherwise discard all rolls and start a fresh attempt. For accepted Legacy values compare and subtract 8M, 4M, 2M, M in four stages and add one to obtain a nonzero scalar. [Sampling decision and alternatives](adr/0001-dice-sampling.md) |
| CD-03 | APPROVED by Owner (PR #4) | Map all 150 bits bijectively to 19 little-endian bytes with the high two bits of the final byte clear. The pinned upstream codec specifies how those bytes become words. |
| CD-04/05 | Baseline | Manual month, cursor 2026-12, zero features, unencrypted. The month mapping rejects wraparound. |
| CD-06/07 | APPROVED by Owner (PR #4) | Adopt the current fixed-input SHA-256, CRC32 and GF(2048) encoders, the pinned reference revisions, English dictionaries, ordering and hashes. BIP-39 and Polyseed share one table after all 2048 entries matched in order. Preserve upstream licenses and notices. [Adoption rationale](adr/0001-dice-sampling.md#採用理由と比較結果) · [Dictionary inventory](../core/third_party/README.md) |
| TC-MATH-08 | PASS | The comparison covers rejection, expected rolls with full retries, bounded integer operations, test scope and residual risks. The Owner adopted the evaluated implementation. [Comparison and evidence](adr/0001-dice-sampling.md#採用理由と比較結果) |
| TC-POL-06 | APPROVED by Owner (PR #3) | Keep uniform sampling over all 150 bits and the current month rules. Retain arithmetic rejection only. The pinned v3.0.2 explicit-English decode checks the specification. For product recovery, the ordinary UI of Feather Wallet 2.9.1 on Linux x86-64 restores all six public fixtures, including both counterexamples, to the expected private spend key, private view key and primary address. Using the bundled Polyseed v2.0.0 English-first autodetection for this route lets BOB39 retain the full generator domain. The pinned Monero CLI still rejects two fixtures. Record that limitation and reverify each additional product, OS or version before claiming support. [Evidence](../tests/reference/README.md#english-restoration-and-language-detection) · [Rationale and alternatives](adr/0001-dice-sampling.md) |
| TC-UI-12 | APPROVED by Owner (PR #4) | Acceptance prioritizes correct input and legibility across all three formats. Require no unintended roll confirmation, no uncorrected input error, exact words/numbers/order without clipping or omissions, no unintended erasure, one-roll UNDO as specified, complete generation, browsing and exit using three buttons, and every word clearly readable. Elapsed time, button presses, errors and UNDO counts may be recorded to guide improvements. The former speed, press and UNDO limits were proposals. The revised criteria impose no such limits. [Hardware procedure](../firmware/README.md#差分実機確認) |
| Configuration B | Installation choice APPROVED by Owner (PR #4), B qualification OPEN | Users choose their installation configuration. The signed SRAM candidate has host evidence. Board identity, trusted key, debug and update policy, irreversible settings and recovery require a separate board and Owner decision. [G5 acceptance and candidate settings](ROADMAP.md#8-p4構成bの試験専用基板での検証) |
| Project license | APPROVED by Owner (PR #4) | MIT applies to BOB39's original work. Third-party code, dictionaries, test data and tools retain their respective licenses and notices. [MIT license](../LICENSE) · [Third-party inventory](../core/third_party/README.md) |
| Development publication | APPROVED by Owner (2027-01-01) | Publish development sources, specifications and public-input reproduction instructions while hardware verification continues. Mark the development version Experimental. Keep the 56 Must requirements and G4/G5/G6 acceptance conditions; publication does not turn incomplete tests into PASS. Development firmware, if distributed, includes the existing source/build/license bundle and a pre-release designation. Owner reviews and merges the preparation changes and controls repository visibility. [Decision and alternatives](adr/0002-development-publication.md) · [Verification status](VERIFICATION_STATUS.md) |

**G0 complete.** CD-01 through CD-07, the reference revisions, dictionary digests, metadata layout and acceptance conditions are recorded. The Owner's PR #4 approval rests on the sampling proof, independent BigInt and upstream comparisons, and implementation review. Assurance about physical side channels and memory or display remanence is evaluated under G4/G5. [Approved crypto specification](CRYPTO_SPEC.md) · [Gate definitions](TEST_PLAN.md#10-開発段階別の受入ゲート)

## Change procedure
1. Create Issue citing exact decision and affected spec IDs.
2. Ask the owner to explicitly approve the new user-observable/security behavior.
3. Record an ADR in `docs/adr/` with alternatives and tradeoffs.
4. Update source-of-truth docs and TEST_PLAN, then implement with an independent test oracle.
5. Review + owner merge only after CI and required manual checks.
