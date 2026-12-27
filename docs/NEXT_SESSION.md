# Next session — CMP625

2026-12-27, home computer, branch `development/automated-evaluation`, Milestone 1 approved and committed at 21e8cc0. Milestone 2 complete, local changes uncommitted. See [project log](PROJECT_LOG.md), Steps 26–30.

## Milestone 1 complete

- Python 3.10.12, G++ 11.4.0, tracked ns-3.29 built successfully.
- Reproduced stale RREP acceptance. Corrected RecvReply for both weight configurations. See [diagnostic and edge mode](RREP_FRESHNESS_CHECK.md) for sequence wrap, ACKs, IN_SEARCH, and the failed fixture run.
- Final build, both RREP modes, smoke, multihop and trend checks passed. Smoke delivered 595/595. Chain controls delivered 12, 0, 12. All 12 metric cases passed. Diamond weight 0 matched the pinned original trace and weight 8 retained the steady path. Both delivered 8/8.
- [Self-route observation](MULTIHOP_VALIDATION.md) traced to duplicate RREQ processing. No observed data impairment in the chain. Count rebroadcasts in control overhead. No RREQ fix.
- Keep this baseline correction distinct from the trend contribution. Untouched pre-trend reference at f73ca31. The 2019 implementation has no verified identity with the 2024 paper's code. No general loop-freedom or mobility performance claim.

## Milestone 2 complete — await review before Milestone 3

The supplied proposal and dependencies/bonnmotion.zip were recovered. See [Nomadic pilot](NOMADIC_PILOT.md) for commands, settings, results and limitations. Two generations and a same-seed replay matched. All 50 nodes moved, both weights delivered 594/595 with 372 data relay sends and identical control and forwarding observations. Count actual transmissions including returning duplicate RREQs. There was no observable path change in this pilot. Do not infer general equivalence or performance from it.

Review generator insertion warnings and realized speed overshoot before treating configured speeds as bounds. Distinguish the controlled diamond from mobile results. After approval, propose a matched experiment matrix and measurement definitions, address whether candidate ranking changes can be observed, and estimate resources before any larger batch. No Milestone 3 work has started.

## 2026-12-27 — Milestone 3 preparation complete, batch approval pending

Home computer, branch development/automated-evaluation at ccdb4b3 with local preparation edits. The earlier Milestone 2 checkpoint is historical. Read [preparation report](COMPARATIVE_PREPARATION.md), [proposed rows](PROPOSED_PAIRS.csv) and Steps 31–33. Two exploratory pairs and one same-input replay completed. No proposed batch rows executed. Optional NS_LOG observations only in AODV. Run one pair at a time after owner approval. Recheck realized speeds, warnings, endpoint matching, application counters and costs per run. Preserve all results including poor outcomes. Do not count pilots or the replay as batch repetitions.

## 2026-12-27 — Milestone 3 completed, awaiting Milestone 4 approval

This supersedes the earlier pending batch checkpoint. No rerun needed. Home computer, ccdb4b3 plus local changes, no automatic commit or push. Read [Milestone 3 results](MILESTONE3_BATCH.md) and Steps 34–35 in PROJECT_LOG.md. The authoritative batch is results/batch-20261227-094247-2c06rb0g with verification-m2hwcq5j. Its attempts.csv indexes 40 sibling pair directories, all validated on first execution. Preserve those directories, logs, frozen scripts and checksums. Preparation runs 101/102 and the Milestone 2 pilot are separate.

No formal analysis yet. After approval retain the paired run as the unit within each condition, with ten blocks shared across conditions. Delay is conditional on delivery. Preserve both absolute and per-delivery overhead and all results, including C4 blocks 202 and 203. See the approved preparation document for the planned analysis.

## 2026-12-27 — Milestone 4 complete, awaiting review

Supersedes the Milestone 3 handoff. Home computer, committed input 07d4ba2, local analysis outputs uncommitted. Read [formal analysis](STATISTICAL_ANALYSIS.md), Step 36 and results/milestone4/. Reproduce with `bash scripts/analyze-batch.sh`. Use only the verified 80 simulations. Keep both adverse C4 blocks and all other observations. Intervals are pointwise and delay covers successful deliveries only. No simulator or routing changes. Await owner approval before Milestone 5 reporting.
