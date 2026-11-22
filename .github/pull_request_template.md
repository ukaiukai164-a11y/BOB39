## Purpose / Issue
Closes #<!-- issue number -->
<!-- State the objective and the reviewed head commit SHA. -->

## Scope & affected specification IDs
<!-- UR / FR / CR / AR / SE / QA / TC IDs and exact docs -->

## Changes
<!-- List affected paths and summarize the change to each component. No secrets or full seed phrases. -->

## Verification
<!-- Give exact commands and exit codes for runs. Identify local, CI and on-board A/B evidence separately.
Use PASS / FAIL / BLOCKED / NOT RUN, or NOT APPLICABLE with a reason.
For crypto, cite the pinned independent reference and public vector IDs, comparison and outcome. -->
| Test ID / command or manual check | Result | Evidence / limits |
| --- | --- | --- |
| | NOT RUN | |

## Required review
<!-- Name each specialist used, findings (including disagreements), resolution or outstanding action. -->
- [ ] Specs / decisions remain unchanged or owner-approved ADR attached
- [ ] Cryptographic logic independently cross-checked where applicable
- [ ] Secret lifecycle and error behavior reviewed where applicable
- [ ] Relevant TEST_PLAN cases covered (or explicitly BLOCKED)
- [ ] No actual seed, token, key, or credential in logs/fixtures/commits
- [ ] Reviewer findings from specialist subagents documented (not counted as human approval)
- [ ] CI status verified; hardware tests identified separately

## Known risks and decisions requested from owner
<!-- Identify open security issues, pending approvals, and the next action and responsible person. -->

## Merge gate
Keep the PR in draft during review. Only the owner gives final approval and merges.
