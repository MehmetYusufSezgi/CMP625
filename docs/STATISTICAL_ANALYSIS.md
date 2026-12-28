# Milestone 4 | Paired analysis of signal-trend-aware AODV-PLR

The 80 validated simulations provide no consistent evidence of improved delivery or lower routing overhead with TrendWeight 8. The strongest adverse observation is a 4.497 percentage point mean delivery deficit under faster, higher-load mobility, concentrated in two blocks. Uncertainty is substantial.

## Study design and estimands

Each condition contains ten matched blocks (201–210). C1 and C2 use 5–10 m/s Nomadic mobility, C3 and C4 use 15–25 m/s. C1 and C3 offer 2048 bps per flow, C2 and C4 offer 8192. Each run has five flows, 50 nodes and 30 seconds of offered traffic within 41 seconds. Both arms use the same freshness correction. Weight 0 disables the trend penalty. [Batch record](MILESTONE3_BATCH.md) and [frozen plan](../results/batch-20261227-094247-2c06rb0g/matrix.csv).

The unit of analysis is the matched run within condition. For each metric subtract weight 0 from weight 8 within block, then use the arithmetic mean of the ten differences. The two-sided 95% paired t interval is mean difference ± 2.262157 × sample SD of differences / √10 (9 degrees of freedom). This gives equal weight to runs. Reuse of blocks across conditions precludes treating all 40 differences as independent replicates of one effect.

PDR is unique first deliveries at the intended sink divided by application send attempts, expressed as a percentage. PDR differences are percentage points. **Delay includes only successfully delivered packets**, from creation to first sink arrival, including discovery and queueing. It can compare different packet subsets across arms. The overhead measures count IP-level control sends and routing payload bytes, including probes and repeated RREQs, excluding UDP, IP and lower-layer headers and MAC retries. Divide by successful deliveries within each run before averaging normalized values. Every run had deliveries.

## Estimates

Each arm shows mean ± sample SD. Δ is the paired mean difference. Positive Δ favors delivery and indicates higher cost for delay or overhead. Values rounded after calculation. [Descriptive statistics including medians and ranges](../results/milestone4/descriptive.csv) · [Full paired estimates and sign counts](../results/milestone4/paired.csv).

### Delivery (%)

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 99.546 ± 0.514 | 99.261 ± 0.649 | -0.286 | [-0.591, 0.020] | -0.168 |
| C2 | 98.889 ± 1.104 | 98.835 ± 0.874 | -0.054 | [-0.568, 0.460] | -0.209 |
| C3 | 97.496 ± 3.550 | 98.034 ± 2.561 | 0.538 | [-1.844, 2.919] | 0.084 |
| C4 | 97.148 ± 3.959 | 92.651 ± 11.590 | -4.497 | [-10.738, 1.745] | -0.397 |

### End-to-end delay (ms)

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 4.999 ± 4.224 | 6.996 ± 4.983 | 1.997 | [0.218, 3.777] | 1.905 |
| C2 | 3.132 ± 2.373 | 2.988 ± 1.887 | -0.143 | [-1.367, 1.080] | 0.020 |
| C3 | 7.157 ± 5.057 | 7.738 ± 6.055 | 0.581 | [-2.851, 4.013] | -0.00012 |
| C4 | 3.211 ± 1.389 | 4.665 ± 2.335 | 1.454 | [0.036, 2.872] | 1.342 |

### Control sends per run

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 2,379.3 ± 209.2 | 2,435.4 ± 228.3 | 56.1 | [-36.5, 148.7] | 12.5 |
| C2 | 2,440.7 ± 166.3 | 2,488.9 ± 272.0 | 48.2 | [-65.8, 162.2] | 36.5 |
| C3 | 2,771.9 ± 490.3 | 2,628.6 ± 591.3 | -143.3 | [-435.4, 148.8] | -45.0 |
| C4 | 2,890.4 ± 534.8 | 2,789.1 ± 568.1 | -101.3 | [-239.7, 37.1] | -42.5 |

### Control payload bytes per run

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 28,307.3 ± 4,960.3 | 29,644.8 ± 5,429.8 | 1,337.5 | [-881.0, 3,556.0] | 298.5 |
| C2 | 29,760.3 ± 3,945.0 | 30,926.7 ± 6,469.9 | 1,166.4 | [-1,551.6, 3,884.4] | 870.0 |
| C3 | 37,613.9 ± 11,616.7 | 34,194.7 ± 14,024.9 | -3,419.2 | [-10,356.4, 3,518.0] | -1,059.5 |
| C4 | 40,419.7 ± 12,654.7 | 38,008.8 ± 13,426.8 | -2,410.9 | [-5,684.4, 862.6] | -981.5 |

### Control sends per delivery

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 4.018 ± 0.369 | 4.125 ± 0.405 | 0.107 | [-0.056, 0.269] | 0.031 |
| C2 | 1.031 ± 0.075 | 1.052 ± 0.119 | 0.021 | [-0.029, 0.071] | 0.018 |
| C3 | 4.807 ± 1.027 | 4.520 ± 1.091 | -0.288 | [-0.743, 0.168] | -0.125 |
| C4 | 1.252 ± 0.295 | 1.314 ± 0.527 | 0.062 | [-0.134, 0.258] | -0.014 |

### Control bytes per delivery

| Condition | Weight 0 | Weight 8 | Δ | 95% CI for Δ | Median Δ |
|---|---:|---:|---:|---:|---:|
| C1 | 47.821 ± 8.580 | 50.230 ± 9.443 | 2.409 | [-1.423, 6.240] | 0.616 |
| C2 | 12.573 ± 1.712 | 13.076 ± 2.789 | 0.503 | [-0.670, 1.676] | 0.392 |
| C3 | 65.469 ± 22.721 | 58.910 ± 25.225 | -6.559 | [-17.659, 4.542] | -2.451 |
| C4 | 17.592 ± 6.490 | 18.256 ± 10.445 | 0.664 | [-2.852, 4.179] | -0.388 |

## Interpretation

- **Delivery.** All four intervals include zero. C3's mean gain of 0.538 pp has an interval from −1.844 to +2.919 pp. The data remain compatible with adverse and beneficial effects. C1 and C2 start near 99% delivery, limiting possible absolute gains.
- **Delay.** Only C1 and C4 have nominal intervals above zero, with mean increases of 1.997 and 1.454 ms. The C4 lower bound is just 0.036 ms. C2's small mean reduction and C3's increase are uncertain. No condition establishes a delay improvement.
- **Overhead.** All 16 control intervals include zero. In C3 both raw and normalized means decrease. C4 averages 101.3 fewer sends but 0.062 more sends per delivered packet. Fewer deliveries change the denominator. The C4 median paired change in sends per delivery is negative, so the mean direction is not typical of every pair. Lower normalized overhead across load levels can also reflect amortizing 2050 probes over more offered traffic.

## C4 | Where delivery fell

All ten pairs remain in the estimates. Five blocks had lower delivery, four higher and one unchanged. The mean change was −4.497 pp, sample SD 8.725 pp, median −0.397 pp and range −22.380 to +2.171 pp. The 95% interval [−10.738, +1.745] pp includes substantial harm. The mean and median diverge because the decreases are much larger than the gains.

Of 23950 attempts per arm, weight 0 delivered 23267 and weight 8 delivered 22190. Blocks 202 and 203 account for 961 of the 1077 net fewer deliveries. Reconstructing all 50 flow pairs from application events located the largest shortfalls:

| Block | Flow | Attempts per arm | Weight 0 delivered | Weight 8 delivered | Change |
|---|---|---:|---:|---:|---:|
| 202 | 49 → 0 | 479 | 471 | 66 | −405 |
| 203 | 48 → 1 | 479 | 472 | 76 | −396 |
| 203 | 47 → 2 | 479 | 462 | 309 | −153 |
| 210 | 49 → 0 | 479 | 472 | 329 | −143 |

Block 203 also had a difficult flow in both arms (46 → 3 delivered 229 and 230). These are valid matched outcomes. The observations localize losses but cannot identify whether a particular route decision, contention or another event caused them. The [complete flow table](../results/milestone4/c4-flows.csv) retains improvements and ties.

## Limits on inference

These are 24 pointwise intervals without a familywise adjustment. The two positive delay intervals are exploratory signals. The paired t procedure assumes independent blocks within condition and approximately normal differences for exact small-sample coverage. Ten pairs, bounded PDR, skew and influential C4 blocks limit precision and can distort coverage. Intervals crossing zero do not establish equivalence. The design does not establish a mobility-by-load interaction. Common initial random inputs cannot force identical subsequent event histories.

The results concern this corrected 2019 implementation, a single positive weight, short runs, fixed traffic pairs and a specific radio configuration. Nomadic moving groups without pauses do not reconstruct road traffic. No inference about optimum weight, general VANET performance or exact reproduction of the later paper is justified.

## Figures and reproducibility

[Delivery](../results/milestone4/pdr.pdf) · [Delay](../results/milestone4/delay.pdf) · [Raw overhead](../results/milestone4/control-raw.pdf) · [Normalized overhead](../results/milestone4/control-normalized.pdf) · [C4 by flow](../results/milestone4/c4.pdf). Vector PDFs and 400 dpi PNGs are in results/milestone4. Lines connect matched arms. Right panels show ten differences per condition, vertically offset in block order, and the mean with its pointwise interval. The C4 figure uses signed delivered packet differences.

Run `bash scripts/analyze-batch.sh` from the checkout root with NumPy, SciPy and Matplotlib available. Set `CMP625_PYTHON` to the interpreter with those packages if needed. The script checks the included analysis input hashes, reconciles all individual observations against the saved pair metrics, reconstructs C4 flow counts from the saved application events and computes paired intervals. It writes tables and figures under `results/milestone4/`. For the full raw-data check, see the [batch record](MILESTONE3_BATCH.md#verification-and-preservation).
