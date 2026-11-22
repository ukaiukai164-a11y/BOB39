# BOB39 — Decisions and change control

**The approved documents are the source of truth.** An Issue/PR or an agent answer does not automatically revise user decisions.

## Decision states
- **APPROVED:** The owner explicitly accepted the change and related docs were updated.
- **PROPOSED:** Design hypothesis pending review.
- **OPEN:** Cannot implement safely without resolution or a documented provisional behavior.

## Current baseline (do not silently change)
- Three formats in initial MVP; hardware is non-wireless RP2350 / Pico 2 H target, 3 physical buttons LEFT/RIGHT/ENTER.
- Physical independent fair d6 rolls; current fixed-length uniform rejection-sampling proposal 102/99/60; requires G0 reference verification.
- One-roll dice UNDO; Polyseed initial selection 2026-12, year/month selectors with UNDO; birthday encoding per reference, not exact calendar month in wallet.
- Confirm user-requested secret destruction twice; 300s inactivity warning then 30s erase; any **new valid button press** clears the warning and is consumed, returning to another 300s window.
- Erase SRAM secret material and attempt SSD1306 GDDRAM full wipe; failed acknowledgement => BLOCKED for new session until verified retry/startup-clearing path. Do not claim electrical/physical erase guarantee.
- Develop unlocked hardware configuration A; separate board for risky irreversible B tests; B is recommended only if verified, without developer-owned signing-key lock-in.
- No password-based mnemonic encryption, wallet signing, secret persistence, network, or unapproved hardware entropy in MVP.
- Source and built firmware planned; releases must include auditable source-build relationships.

## Change procedure
1. Create Issue citing exact decision and affected spec IDs.
2. Ask the owner to explicitly approve the new user-observable/security behavior.
3. Record an ADR in `docs/adr/` with alternatives and tradeoffs.
4. Update source-of-truth docs and TEST_PLAN, then implement with an independent test oracle.
5. Review + owner merge only after CI and required manual checks.
