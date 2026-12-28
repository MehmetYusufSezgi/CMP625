# Milestone 3 — approved comparative batch, 2026-12-27

The [frozen matrix](../results/batch-20261227-094247-2c06rb0g/matrix.csv) ran in order on the home computer. All 40 pairs passed on the first attempt. All 80 simulations and both arms of every block are included. No seeds, settings or outcomes were replaced. The preparation pilots remain separate. [Design and accounting](COMPARATIVE_PREPARATION.md) and [original identical-outcome pilot](NOMADIC_PILOT.md).

## Preliminary condition means

Each cell shows the baseline mean, enhanced mean and mean paired difference in parentheses, calculated before rounding. Each condition includes blocks 201–210. All use 50 nodes, five flows and a 41 s simulation. Speeds are Nomadic inputs in m/s and rates are per flow in bps. This is descriptive reporting only.

| Condition | Speed | Rate | PDR % (Δ pp) | Delay ms | Control sends | Payload B |
|---|---|---|---|---|---|---|
| C1 | 5–10 | 2048 | 99.546 → 99.261 (-0.286) | 4.999 → 6.996 (+1.997) | 2,379.3 → 2,435.4 (+56.1) | 28,307.3 → 29,644.8 (+1,337.5) |
| C2 | 5–10 | 8192 | 98.889 → 98.835 (-0.054) | 3.132 → 2.988 (-0.143) | 2,440.7 → 2,488.9 (+48.2) | 29,760.3 → 30,926.7 (+1,166.4) |
| C3 | 15–25 | 2048 | 97.496 → 98.034 (+0.538) | 7.157 → 7.738 (+0.581) | 2,771.9 → 2,628.6 (-143.3) | 37,613.9 → 34,194.7 (-3,419.2) |
| C4 | 15–25 | 8192 | 97.148 → 92.651 (-4.497) | 3.211 → 4.665 (+1.454) | 2,890.4 → 2,789.1 (-101.3) | 40,419.7 → 38,008.8 (-2,410.9) |

| Condition | Speed | Rate | Sends per delivery | Bytes per delivery |
|---|---|---|---|---|
| C1 | 5–10 | 2048 | 4.018 → 4.125 (+0.107) | 47.821 → 50.230 (+2.409) |
| C2 | 5–10 | 8192 | 1.031 → 1.052 (+0.021) | 12.573 → 13.076 (+0.503) |
| C3 | 15–25 | 2048 | 4.807 → 4.520 (-0.288) | 65.469 → 58.910 (-6.559) |
| C4 | 15–25 | 8192 | 1.252 → 1.314 (+0.062) | 17.592 → 18.256 (+0.664) |

PDR counts first deliveries at the intended sink divided by application send attempts. **Delay includes successfully delivered packets only**, measured from packet creation to first sink reception in ms. Interpret delay alongside loss. No duplicate receptions or zero-delivery runs occurred. Every run used 595 attempts at 2048 bps or 2395 at 8192 bps.

Control sends count outgoing non-loopback IPv4 transmissions to UDP port 654. Byte totals cover routing payload including type, excluding UDP, IP, MAC and PHY headers. Each rebroadcast counts, including returns to the source. Across both configurations there were 208243 sends (164000 probes, 40952 RREQ including 651 returning origin rebroadcasts, 2830 RREP, 461 RERR, 0 RREP-ACK) and 2688762 payload bytes. For each run, divide each raw total by unique delivered application packets before averaging or subtracting. A mean of ratios can differ from a ratio of totals.

C3 had higher mean PDR and lower overhead with weight 8, alongside longer delivered-packet delay. C4 had lower absolute control traffic but higher overhead per delivery. C4 deliveries in blocks 202 and 203 were 2362 → 1937 and 2071 → 1535 respectively out of 2395. Both passed the same input and output checks and remain in the results. No causal or statistical significance claims are made here.

## Verification and preservation

- [Attempts](../results/batch-20261227-094247-2c06rb0g/attempts.csv) maps every block and condition to its raw pair directory. [Input hashes](../results/batch-20261227-094247-2c06rb0g/inputs.json) were checked around every pair. [Production diff](../results/batch-20261227-094247-2c06rb0g/production.diff) covers only diagnostic logging and comments. Per-node runtime weights 0 and 8 and diagnostics were checked.
- The 40 generated inputs produced 20 distinct movement files. Each block and speed reused its trace across loads. No insertion warnings or out-of-range segments. Maximum native-to-simulator sampled error was 3.865e-7 m and maximum paired error 1.279e-10 m (rounded up). Offered packets, timestamps and endpoint schedules matched within each pair.
- [Individual observations](../results/batch-20261227-094247-2c06rb0g/verification-m2hwcq5j/individual.csv), [paired differences and trace checks](../results/batch-20261227-094247-2c06rb0g/verification-m2hwcq5j/differences.csv), [condition means](../results/batch-20261227-094247-2c06rb0g/verification-m2hwcq5j/condition-means.csv). The signed difference is weight 8 minus weight 0. The pair CSV carries common run metadata and mobility checks alongside the differences.
- Wall time from launch to last pair completion was 1508.377 s, including generation and per-pair checking. The later full recheck ran separately. The storage snapshot covers 332.98 MiB of results, 5.55 MiB of logs and 177.50 MiB of ignored generator caches. [Execution log](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/logs/comparative-yusuf-20261227-094247-mVVpxp.log) · [Independent recheck](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/logs/batch-verification-yusuf-20261227-100800-tVeqQU.log) · [Storage snapshot](../results/batch-20261227-094247-2c06rb0g/storage.txt)

Commit `3b14f02` preserves the complete pre-cleanup checkout, including terminal logs, pair directories and the original checksum manifest. Use Python 3.10 to reproduce the original verifier's floating-point results. Run these commands from the project checkout.

```bash
git worktree add --detach ../CMP625-evidence 3b14f027b6ceea808a602fba7a81b270a326f247
cd ../CMP625-evidence
sha256sum --quiet -c results/batch-20261227-094247-2c06rb0g/evidence.sha256
python3.10 scripts/summarize-batch.py results/batch-20261227-094247-2c06rb0g
```

The verifier creates a new directory with derived observations. The main checkout includes those verified observations and the inputs needed to regenerate the [final paired analysis](STATISTICAL_ANALYSIS.md#figures-and-reproducibility).
