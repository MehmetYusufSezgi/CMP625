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
