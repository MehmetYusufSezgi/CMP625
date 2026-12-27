#!/usr/bin/env bash
set -uo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/common.sh"

main() {
    require_python310
    [[ -d "$CMP625_ROOT/ns3/build" ]]
    mkdir -p "$CMP625_ROOT/results"
    local machine stamp run_dir status
    machine=$(hostname | tr -d '\n' | tr -c '[:alnum:]_-' _)
    stamp=$(date +%Y%m%d-%H%M%S)
    run_dir=$(mktemp -d "$CMP625_ROOT/results/rrep-freshness-${machine}-${stamp}-XXXXXX")
    printf 'Results: %s\n' "$run_dir"
    git -C "$CMP625_ROOT" rev-parse HEAD > "$run_dir/project-commit.txt"
    cd "$CMP625_ROOT/ns3"
    cp NS3_COMMIT.txt UPSTREAM_COMMIT.txt "$run_dir/"
    local arguments=plr-rrep-freshness-check
    if [[ ${1:-} == --edges ]]; then
        arguments+=" --edges=1"
    fi
    printf '%s\n' "$arguments" > "$run_dir/arguments.txt"
    if NS_LOG='AodvRoutingProtocol=level_all|prefix_time|prefix_node' \
        "$CMP625_PYTHON" waf --cwd="$run_dir" --run "$arguments" \
        > "$run_dir/console.log" 2>&1; then
        status=0
    else
        status=$?
    fi
    printf '%s\n' "$status" > "$run_dir/exit-status.txt"
    if [[ -f "$run_dir/summary.csv" ]]; then
        cat "$run_dir/summary.csv"
    fi
    if [[ ${1:-} == --edges ]]; then
        tail -n 12 "$run_dir/console.log"
    elif [[ -f "$run_dir/outcome.txt" ]]; then
        printf 'RESULT: %s\n' "$(cat "$run_dir/outcome.txt")"
    else
        tail -n 60 "$run_dir/console.log"
    fi
    return "$status"
}

run_logged rrep-freshness main "$@"
