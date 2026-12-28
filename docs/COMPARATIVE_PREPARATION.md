# Milestone 3 preparation — 2026-12-27

This document records the preparation and pilot runs. See the [completed batch](MILESTONE3_BATCH.md) and [exact 40-pair plan](PROPOSED_PAIRS.csv).

## Design

Compare the shared freshness-corrected PLR at TrendWeight 0 and 8. Weight 8 comes from the original controlled demonstration. The untouched upstream reference remains separate. Retain the [original matched Nomadic result](NOMADIC_PILOT.md), including its identical outcome, outside the new matrix.

| Nomadic speed inputs | Equivalent km/h | Per-flow application rates | Blocks per rate |
|---|---|---|---|
| 5–10 m/s | 18–36 | 2048 and 8192 bps | 10 |
| 15–25 m/s | 54–90 | 2048 and 8192 bps | 10 |

These ranges represent slower and faster moving groups. They are provisional conditions, not road traffic reconstructions. Nomadic imposes no road lanes. Both node and reference pause maxima are zero to focus on moving groups and avoid the generator's pause-time reset. Other group defaults remain unchanged. The higher load quadruples packet frequency while holding flow count, endpoints and packet size fixed. Crossing both factors allows speed comparisons at fixed offered load. The two exploratory pilots below cannot separate these factors.

Use 50 nodes, 2 km square, five UDP sources 49–45 paired with sinks 0–4, 64-byte application packets, 30 s traffic per flow, 10 s startup plus matched 0–0.5 s jitter, 41 s total. Keep 802.11p, 20 dBm, 6 Mbps, TwoRayGround with no added fading, Alpha 0.005, Beta 60, LPP interval 1 s and original timers and buffers. Actual arguments are in each arm's console log. Use the same debug build and optional diagnostics in both arms.

Use blocks 201–210, distinct from preparation runs. Each block sets BonnMotion seed and ns-3 run number to its ID with ns-3 seed 1. Within a block reuse the ID across all cells. Repeating the same trace at another load does not add independent mobility repetitions. Within each pair both arms read one exported trace. Exact source, application, sequence, creation time, schedule and configured runtime weights are checked. Use independent simulator processes. Routing divergence can change subsequent random draws despite common initial streams.

Ten independent blocks per cell provide an initial estimate of between-run variation within the course budget. This is exploratory, with no power guarantee. Plan to retain all observations and summarize within-cell paired differences (enabled minus disabled), mean, SD, median and a 95% paired t interval on the run differences, with raw paired points to show skew. Use percentage points for PDR. Do not pool individual packets as independent repetitions. Keep failed validations and investigate before analysis. Retain zero-delivery runs, flag undefined delay and explicitly report available pair counts. No favorable-seed selection.

## Running and checking a single pair

Use Python 3.10, the existing debug build and the supplied BonnMotion 3.0.1 archive. Rebuild after instrumentation changes. The runner creates a unique results directory. It does not schedule a batch.

```bash
bash scripts/build-baseline.sh
python3 scripts/run-pair.py --speed 5 10 --run 101 --diagnose
```

Use `--help` for node count, side length, duration, flow count, bit rate and enabled weight overrides. The generator retains its original no-argument pilot settings. The runner calls it with a new destination and explicit model arguments. Raw application, IP, position, schedule and control CSVs, generator output, checksums, source revision, commands and elapsed times accompany metrics.json. The root console and exit status cover generation. Each arm has separate logs and status. The runner checks both arms automatically. To recheck saved pilot A, use `python3.10 scripts/check-pair.py results/pair-20261227-092542-p5k55lvn` from the [evidence checkout](MILESTONE3_BATCH.md#verification-and-preservation).

## Measurement rules

- Tx is an application send attempt observed by StatsPacketSource after Socket::Send, with creation time in StatsHeader. The upstream source does not test the socket return value. Match by source node, application ID and sequence number. Count only the first matching reception at the intended sink for PDR and delay. Track later duplicate receptions separately. PDR is 100 times unique deliveries divided by attempts. Delay is the arithmetic mean of sink arrival minus creation in ns, divided by 1,000,000 for ms. Include discovery and queue waiting. No delay value when nothing arrives. The driver's all-packets summary counts all receptions, so check its counts, loss, PDR and mean against raw events before removing duplicates. The four diagnostic arms had no duplicate receipts.
- Count every non-loopback IPv4 Tx carrying UDP destination 654. Sum serialized UDP payload bytes including AODV type. Exclude IP, transport and lower-layer headers. A probe sent to many listeners counts once at the sender. Include forwarded requests, duplicates, replies, errors, ACKs and probes. Do not infer control sends from unique discoveries. RREQ source equal to origin and hop count above zero identifies a returning origin rebroadcast. Verify sizes against aodv-packet.cc (LPP 10, RREQ 24, RREP 21, ACK 2, RERR 4 + 8 per destination). No HELLO by default. This measures IP sends, not reception or MAC retries. The observer parses first fragments only. With 50 addresses the control messages fit the MTU. Primary overhead is raw sends and bytes per fixed run.
- Optional NS_LOG info observations record the unpenalized rounded cost, whether the existing normalized penalty is positive, and the returned integer cost. At weight zero the trend is disabled. Denominators labeled eligible cover evaluations with a computable baseline, including insufficient or stale histories returning zero. All lookups additionally include unavailable links. Repeated evaluations are separate events. For RREQ/RREP processing compare min(255, incoming + actual link) with min(255, incoming + baseline link) on the same event. This isolates local cost effects, holding the incoming advertised path fixed. Counts include candidates later discarded. They do not count selected-route changes or prove a ranking reversal.

## Observations and limits

[Pair A](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/results/pair-20261227-092542-p5k55lvn/metrics.json) used block 101, slower groups and 2048 bps. [Pair B](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/results/pair-20261227-092601-ctgx16zs/metrics.json) used block 102, faster groups and 8192 bps. [A replay](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/results/pair-20261227-092727-90_lqzci/metrics.json) disabled cost logging. [Checks](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/logs/pair-validation-yusuf-20261227-092813-vF1jvR.log) confirmed identical per-arm application, control, forwarding, position, schedule and summary files across A and its replay.

| Pair, weight | Delivered / sent | PDR % | Mean ms | Control sends | Payload B | Origin rebroadcasts |
|---|---:|---:|---:|---:|---:|---:|
| A, 0 | 594/595 | 99.832 | 2.548 | 2236 | 24916 | 2 |
| A, 8 | 594/595 | 99.832 | 3.818 | 2313 | 26770 | 5 |
| B, 0 | 2326/2395 | 97.119 | 6.452 | 2705 | 36093 | 8 |
| B, 8 | 2330/2395 | 97.286 | 7.746 | 2890 | 40502 | 8 |

Each arm includes 2050 LPP sends. A had 64518 positive penalties and 22097 represented changes among 133280 enhanced evaluations. B had 78555 and 54081 among 154007. During route processing A changed 824/4808 RREQ and 4/10 RREP cumulative costs. B changed 5641/15472 RREQ and 18/45 RREP costs. One local increment in B was masked by path saturation. Neither baseline changed a cost. Delay and control traffic rose in both pilots. No population-level inference follows.

The original generator warned 399 times per generation and four segments exceeded the configured upper speed. Nomadic.java can reset time to the next group transition in the pause branch after adding a later waypoint. MobileNode.add walks backward to insert earlier times. Neither generator nor traces were altered. The new zero-pause inputs produced zero insertion warnings, strictly ordered native times and no out-of-range segments. A had 898 segments at 5.008–9.994 m/s, mean distance per node-second 7.552 m/s. B had 1763 at 15.006–24.992, mean 19.257. Recheck every seed. Different routing events can trigger position queries at different times. ConstantVelocityHelper updates incrementally. Paired differences stayed below 4.3e-11 m. Require identical indices and times, paired distance below 1e-6 m and agreement with native waypoint interpolation below 1e-4 m at each integer second.

## Resource estimate

A and B took 29.625 and 48.772 wall seconds including fresh Java compilation, generation and both simulations, before checking. There was brief overlap between A and B. The disabled replay took 26.638 s. Diagnostic artifacts used 7.78 and 9.97 MB plus about 4.5 MiB ignored Java cache per pair. For 40 serial pairs this projects to 20–33 minutes before validation, roughly 311–399 MB results and 180 MiB cache. Reserve 45 minutes and 1 GiB free beyond the existing simulator build for checks and variability. Run one ns-3 process at a time. Extrapolation from two settings is approximate.
