#!/usr/bin/env bash
set -uo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/common.sh"
analyze_batch() {
    cd "$CMP625_ROOT"
    export MPLCONFIGDIR="$PWD/.cache/mpl" PYTHONPATH=/usr/lib/python3/dist-packages
    mkdir -p "$MPLCONFIGDIR"
    sha256sum --quiet -c results/batch-20261227-094247-2c06rb0g/evidence.sha256
    python3 -s -c 'import matplotlib,numpy,scipy; print(matplotlib.__version__,numpy.__version__,scipy.__version__)'
    python3 -s scripts/analyze-batch.py
}
run_logged formal-analysis analyze_batch
