# BonnMotion Nomadic functional pilot — 2026-12-27

The supplied CMP625_V2X_Project_Proposal.pdf (p. 3) calls for matched group mobility, traffic and radio settings. Nomadic is not road constrained. The proposal leaves numerical settings provisional. The following values are functional pilot choices only. They do not reproduce a reference paper's experiment.

## Reproduce from the repository root

Use the existing ns-3.29 build, Python 3.10 and the supplied dependencies/bonnmotion.zip. The generation script checks its SHA-256, extracts just source and libraries into a unique ignored .cache directory and compiles locally with javac. Tested with OpenJDK 11.0.32.1 and unzip. No system installation.

```bash
bash scripts/generate-nomadic.sh
```

Pass the printed trace directory to the next command. Example using the retained second generation:

```bash
bash scripts/run-nomadic-pilot.sh results/nomadic-20261227-085607-tvTMt3
python3 scripts/check-nomadic-pilot.py results/pilot-20261227-085609-YxMsmf
```

The last command rechecks the saved pair. The runner automatically checks its own new directory. Both scripts save dated logs and status files. The archive is user supplied. Keep it available locally if moving to another computer.

## Inputs and checks

- BonnMotion 3.0.1, `-f pilot Nomadic -n 50 -x 2000 -y 2000 -d 41 -R 1`, then `NSFile -f pilot -b` to suppress the export margin. The 2 km square comes from the driver defaults. The [complete parameters](../results/nomadic-20261227-085607-tvTMt3/pilot.params) include generator defaults of 3600 s discarded before export, group size mean 3 and deviation 2, maxdist 2.5 m, node and reference pause maxima 60 s and configured speed inputs 0.5–1.5 m/s.
- The smoke fixture supplied node count, traffic and timing. Five UDP flows use nodes 49 through 45 to sinks 0 through 4 respectively, 64 bytes at 2048 bps. Each runs 30 s after 10 s startup plus its recorded 0–0.5 s jitter. The simulation stops at 41 s, including drain time. The discarded generator interval is separate from simulator startup.
- Same seed and run 1, 802.11p, 20 dBm, 6 Mbps, TwoRayGround, no added fading, corrected APLRE, alpha 0.005, beta 60, default one-second LPP interval. Only TrendWeight varies, using the existing demonstration values 0 and 8. See [weight 0](../results/pilot-20261227-085609-YxMsmf/w0/arguments.txt) and [weight 8](../results/pilot-20261227-085609-YxMsmf/w8/arguments.txt). The final runner reads back the configured attribute on all 50 nodes.
- Compare each integer-second sample including both endpoints to linear interpolation of the native .movements.gz waypoints, holding the last position during a final pause. Check node IDs, indices, flow pairs and schedules. Reject errors of 0.0001 m or more. The two runs must have byte-identical position and flow CSVs.
- Count IPv4 Tx events for AODV UDP port 654 on non-loopback interfaces. Sum UDP payload bytes including AODV type, excluding transport, IP, MAC and PHY headers. Count every send including duplicate rebroadcasts, probes and ACKs if present. This is IP-layer accounting, without link retries or evidence of reception. Only initial fragments are parsed. Pilot control messages fit one datagram. UDP port 80 data sends by nodes other than the source indicate relay activity.

## Findings and limits

[Verification log](https://github.com/MehmetYusufSezgi/CMP625/blob/3b14f027b6ceea808a602fba7a81b270a326f247/logs/nomadic-verify-yusuf-20261227-085645-vEDZaN.log). All 50 nodes moved. Maximum sampled discrepancy was 1.396e-9 m across 2100 samples per run. BonnMotion reported 399 past-insertion warnings per generation. Its MobileNode.add searches backward for the insertion point. The final native times increase strictly within each track, but 4 of 64 segments exceed the configured 1.5 m/s, reaching 3.436650921 m/s. Preserve these observations when interpreting speed settings. No generator or trajectory edits were made.

Both runs delivered 594/595 with 372 relay data sends across three flows. The control trace contains 2050 LPP, 316 RREQ, 31 RREP and 1 RERR, totaling 2398 sends and 28747 payload bytes per run. Eight distinct RREQ origin/ID pairs include seven transmissions by the origin with positive hop count. The two weights produced identical data and control traces and summary CSVs. No forwarding difference was observed. Internal candidate rankings were not instrumented. The earlier diamond remains separate controlled evidence of route choice. Replaying this seed verifies reproducibility and supplies no independent statistical repetition.
