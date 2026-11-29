#!/usr/bin/env bash
set -uo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/common.sh"

mkdir -p "$CMP625_ROOT/results" || exit 1
output=$(mktemp -d "$CMP625_ROOT/results/trend-$(hostname)-$(date +%Y%m%d-%H%M%S)-XXXXXX") || exit 1

main() {
    require_python310
    printf 'Results: %s\n' "$output"
    git -C "$CMP625_ROOT" rev-parse HEAD > "$output/project-commit.txt"
    cd "$CMP625_ROOT/ns3"
    cp NS3_COMMIT.txt UPSTREAM_COMMIT.txt "$output/"
    # The full build also refreshes exported ns3/ headers on an existing checkout.
    "$CMP625_PYTHON" waf build -j "${JOBS:-4}" > "$output/build.log" 2>&1 || {
        tail -30 "$output/build.log"
        return 1
    }
    "$CMP625_PYTHON" waf --cwd="$output" --run plr-trend-metric-check > "$output/metric.log" 2>&1 || {
        tail -30 "$output/metric.log"
        return 1
    }
    sed -n '/^case,base,observed,expected$/,$p' "$output/metric.log"
    local name weight folder
    for name in zero enabled; do
        weight=0
        if [[ $name == enabled ]]; then weight=8; fi
        folder="$output/$name"
        mkdir "$folder"
        local arguments="plr-diamond-check --ns3::aodv::RoutingProtocol::TrendWeight=$weight"
        printf '%s\n' "$arguments" > "$folder/arguments.txt"
        "$CMP625_PYTHON" waf --cwd="$folder" --run "$arguments" > "$folder/console.log" 2>&1 || {
            tail -30 "$folder/console.log"
            return 1
        }
        tail -2 "$folder/console.log"
    done
    "$CMP625_PYTHON" - "$output" "$CMP625_ROOT/results/trend-checkpoint/upstream/forwarding.csv" <<'PY'
import csv
import pathlib
import sys

root, reference = map(pathlib.Path, sys.argv[1:])
def rows(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))

reference_rows = rows(reference)
for case, relay in [('zero', '1'), ('enabled', '2')]:
    observed = rows(root / case / 'forwarding.csv')
    if [r['udp_sequence'] for r in observed] != [str(i) for i in range(8)]:
        sys.exit(f'{case}: unexpected packet sequence')
    if any(r['relay_node'] != relay for r in observed):
        sys.exit(f'{case}: unexpected forwarding path')
    if case == 'zero' and observed != reference_rows:
        sys.exit('Zero-weight trace differs from the pinned original in sequence, relay or time')
print('PASS: zero weight matches the original trace; enabling the penalty selects the steady relay.')
PY
}

run_logged trend-check main
status=$?
printf '%s\n' "$status" > "$output/exit-status.txt"
{
    printf '\n### Trend validation run on %s\n\n' "$(date -Is)"
    printf 'Host `%s`, source `%s`. Command `bash scripts/run-trend-check.sh`.\n\n'         "$(hostname)" "$(git -C "$CMP625_ROOT" rev-parse --short HEAD)"
    printf 'Exit status `%s`. [Run evidence](../%s).\n' "$status" "${output#"$CMP625_ROOT/"}"
    for name in zero enabled; do
        if [[ -f "$output/$name/console.log" ]]; then
            awk -v name="$name" '/^sent,received,fading_forwards,steady_forwards$/ {
                if (getline > 0) print "\n" name " (sent, received, fading forwards, steady forwards) `" $0 "`."
            }' "$output/$name/console.log"
        fi
    done
} >> "$CMP625_ROOT/docs/PROJECT_LOG.md" || exit 1
exit "$status"
