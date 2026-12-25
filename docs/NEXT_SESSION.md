# Next Session — CMP625

Last updated: 2026-12-25
Development branch: validation/rrep-freshness

## Completed
- Rebuilt ns-3 on the work computer.
- Passed smoke, multihop and trend validation tests.
- Confirmed zero-weight equivalence in the diamond scenario.
- Reproduced an upstream stale RREP acceptance defect.

## Outstanding upstream defect
File: ns3/src/aodv/model/aodv-routing-protocol.cc
Function: RoutingProtocol::RecvReply()

An older destination sequence number can be accepted when
the incoming route has a lower cost.

The diagnostic reproduced this behavior:
- Older sequence: incorrectly accepted.
- Equal sequence: correctly accepted.
- Newer sequence: correctly accepted.

The defect predates our trend extension.
No correction has been implemented yet.

Reproduce with:
    bash scripts/run-rrep-freshness-check.sh

Documentation: docs/RREP_FRESHNESS_CHECK.md

## Next actions
1. Correct RREP sequence-number freshness handling.
2. Repeat the freshness and existing validation tests.
3. Review the outstanding self-route observation.
4. Prepare BonnMotion Nomadic mobility scenarios.
5. Run repeated comparative performance experiments.
6. Analyze PDR, delay and routing overhead.
7. Complete the final report.

Keep upstream correctness fixes separate from the proposed
signal-trend enhancement in both commits and evaluations.

Estimated project completion: approximately 50-55%.
