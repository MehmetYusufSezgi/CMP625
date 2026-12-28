# CMP625

Course project evaluating a bounded signal-trend penalty in AODV-PLR routing using ns-3. The controlled evaluation covered 80 simulations. The paired analysis found no consistent improvement in delivery or routing overhead with the tested penalty.

- [Final analysis and figures](docs/STATISTICAL_ANALYSIS.md)
- [Batch design, verification and raw evidence](docs/MILESTONE3_BATCH.md)
- [Setup and simulator checks](docs/SETUP.md)
- [Project log](docs/PROJECT_LOG.md)
- [Ara sunum için Türkçe çalışma notları](docs/PRESENTATION_RECAP_TR.md)

On Ubuntu 22.04 with Python 3.10 and the dependencies listed in the setup guide, run these separately from the repository root:

```bash
bash scripts/setup-baseline.sh
bash scripts/build-baseline.sh
bash scripts/run-smoke.sh
```

The simulator source is under `ns3/`. Build files, new run directories and dated logs stay local. After building, run `bash scripts/run-trend-check.sh` to check the metric and compare forwarding on two available paths.

Run `bash scripts/analyze-batch.sh` to regenerate the final tables and figures from the included inputs. The [full evaluation evidence](https://github.com/MehmetYusufSezgi/CMP625/tree/3b14f027b6ceea808a602fba7a81b270a326f247) includes the original run logs and packet-level outputs.
