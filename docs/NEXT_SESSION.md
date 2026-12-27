# Next session — CMP625

2026-12-27, home computer, branch `development/automated-evaluation`, base 8347d91 plus uncommitted Milestone 1 edits. Owner review pending. No commits or pushes. Start with [Steps 21–25](PROJECT_LOG.md#step-21--2026-12-27--home-computer-build-and-freshness-reproduction).

## Milestone 1 complete

- Python 3.10.12, G++ 11.4.0, tracked ns-3.29 built successfully.
- Reproduced stale RREP acceptance. Corrected RecvReply for both weight configurations. See [diagnostic and edge mode](RREP_FRESHNESS_CHECK.md) for sequence wrap, ACKs, IN_SEARCH, and the failed fixture run.
- Final build, both RREP modes, smoke, multihop and trend checks passed. Smoke delivered 595/595. Chain controls delivered 12, 0, 12. All 12 metric cases passed. Diamond weight 0 matched the pinned original trace and weight 8 retained the steady path. Both delivered 8/8.
- [Self-route observation](MULTIHOP_VALIDATION.md) traced to duplicate RREQ processing. No observed data impairment in the chain. Count rebroadcasts in control overhead. No RREQ fix.
- Keep this baseline correction distinct from the trend contribution. Untouched pre-trend reference at f73ca31. The 2019 implementation has no verified identity with the 2024 paper's code. No general loop-freedom or mobility performance claim.

## Awaiting approval for Milestone 2

Confirm proposal settings and BonnMotion 3.0.1 availability before preparing Nomadic traces. Ask before downloads or installation. Verify movement, trace timing and node mapping in ns-3, then run a small functional pilot. Check the existing driver's fixed 50-node source indexing before varying node counts. Do not substitute Random Waypoint.

Later milestones cover matched repeated trials, PDR, delay and control overhead, paired analysis and reporting. Present the matrix and pilot resource estimate before large batches.
