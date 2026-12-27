# RREP sequence-number freshness diagnostic

Purpose: check the inherited AODV-PLR RREP update behavior independently of the trend extension. No routing implementation files are changed.

Run from a configured and built CMP625 repository:

    bash scripts/run-rrep-freshness-check.sh

The scenario uses three fixed nodes and a simulation-only UDP socket at each outer node. The central node receives a first RREP with sequence 10 via the left node for each of three synthetic destinations, then an alternative RREP via the right node. The three alternatives are an older cheaper offer (8), an equal cheaper offer (10), and a newer more expensive offer (12). The advertised costs are integers (100 initially; 0, 0, 180 respectively); the real RREP handler adds its local neighbor link cost. Probe history is warmed up and trend weight explicitly set to zero. These synthetic destinations are not hosts that actually send traffic.

An IPv4 Rx trace verifies that both RREPs for each case reached the receiving node. The actual AODV RouteOutput next-hop selection is observed before and after the alternative RREP, and routing table snapshots and the debug log are kept. The equal and newer case must switch to the right node to qualify as positive controls. If all controls pass, the stale case indicates whether the recipient accepts the stale reply.

Outcomes:

- STALE_RREP_ACCEPTED: positive controls pass and the stale route becomes the selected next hop. This reproduces the suspected upstream behavior under this controlled input.
- STALE_RREP_REJECTED: positive controls pass and the old next hop is retained.
- INCONCLUSIVE: a prerequisite or control failed. Investigate before interpreting the stale case.

Process status 0 means a determinate diagnostic, not a routing correctness pass. Nonzero means inconclusive or execution/build failure.

The run produces a timestamped results directory, the actual console log, routing table snapshots, summary CSV, outcome and exit status. It does not modify the existing PROJECT_LOG.md automatically; record the real result after execution. This diagnostic is not evidence of loop freedom or a performance improvement. The original implementation is not proven identical to the reference paper's implementation.

## Milestone 1 correction, 2026-12-27

The [pre-correction run](../results/rrep-freshness-yusuf-20261227-083652-eEBM2a/summary.csv) reproduced stale acceptance on 8347d91. The [corrected run](../results/rrep-freshness-yusuf-20261227-083751-s3lTld/summary.csv) retained the left gateway only for the older offer. The untouched pre-trend code remains at f73ca31. This inherited behavior cannot be attributed to the later paper.

RecvReply now uses the unsigned 32-bit difference incoming minus stored for a valid stored sequence. Values 1 through 2^31−1 are newer, zero permits the existing tie rules, and the remaining range including the ambiguous half-range is rejected. Missing entries and unknown sequence numbers retain their original handling. Requested ACKs precede stale rejection. The return prevents onward propagation, timer cancellation and premature queue release. The accepted update already replaces an IN_SEARCH entry, so the second write was removed. Both weight configurations use this code.

### Additional regression

Run `bash scripts/run-rrep-freshness-check.sh --edges`. This mode returns 0 on success and prints counters in console.log. It checks that 0 supersedes 4294967295 despite higher cost and that a cheaper reverse offer cannot undo it. Separately, a one-second route expires, a queued UDP datagram triggers discovery with known sequence 10, stale 8 arrives, then fresh 12. Both stale offers request ACKs. The outer nodes have IP forwarding disabled in this mode to prevent a subsequent RERR for the synthetic destination. See Step 23 for the preserved failed fixture run.

[Final tables](../results/rrep-freshness-yusuf-20261227-083753-YI8PGK/routing-tables.txt) show .93 IN_SEARCH before and after 8, then UP via .1. [Console](../results/rrep-freshness-yusuf-20261227-083753-YI8PGK/console.log) shows two ACK transmissions and one queued data send after 12. This checks the originator case and both directions of wrap. Intermediate stale forwarding and all possible sequence differences were not separately exercised.
