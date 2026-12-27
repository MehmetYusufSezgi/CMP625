#!/usr/bin/env bash
set -uo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/common.sh"

pilot() {
    require_python310
    local trace out args weight folder
    trace=$(realpath "${1:?Pass the generated Nomadic directory}")
    (cd "$trace" && sha256sum -c trace.sha256)
    grep -qx 'model=Nomadic' "$trace/pilot.params"
    grep -qx 'nn=50' "$trace/pilot.params"
    grep -qx 'duration=41.0' "$trace/pilot.params"
    out=$(mktemp -d "$CMP625_ROOT/results/pilot-$(date +%Y%m%d-%H%M%S)-XXXXXX")
    cp "$trace"/{trace.sha256,pilot.params,pilot.ns_movements,pilot.movements.gz,pilot.ns_params,archive.sha256} "$out/"
    cd "$CMP625_ROOT/ns3"
    git rev-parse HEAD > "$out/project-commit.txt"
    sha256sum scratch/{multi-run-power.cc,plr-pilot-audit.h} src/aodv/model/{aodv-routing-protocol.cc,aodv-neighbor-etx.cc} > "$out/source.sha256"
    args='multi-run-power --scenario=4 --nomadicTrace=../pilot.ns_movements --pilotAudit=1 --nNodes=50 --nSources=5 --simTime=30 --width=2000 --height=2000 --dataRate=2048bps --packetSize=64 --lossModel=3 --fading=0 --routingProtocol=2 --routingProtocolName=APLRE --a=0.005 --b=60 --RngSeed=1 --startRngRun=1 --stopRngRun=1 --currentRngRun=1 --externalRngRunControl=1 --csvFileNamePrefix=pilot'
    for weight in 0 8; do
        folder="$out/w$weight"
        mkdir "$folder"
        printf '%s\n' "$args --ns3::aodv::RoutingProtocol::TrendWeight=$weight" > "$folder/arguments.txt"
        if "$CMP625_PYTHON" waf --cwd="$folder" --run "$(cat "$folder/arguments.txt")" > "$folder/console.log" 2>&1; then
            echo 0 > "$folder/exit-status.txt"
        else
            echo "$?" > "$folder/exit-status.txt"
            tail -30 "$folder/console.log"
            return 1
        fi
        head -3 "$folder/pilot-Summary.csv" | tail -1
        [[ $(grep -c "^Pilot node [0-9]* TrendWeight=$weight$" "$folder/console.log") == 50 ]]
    done
    cmp "$out/w0/positions.csv" "$out/w8/positions.csv"
    cmp "$out/w0/flows.csv" "$out/w8/flows.csv"
    "$CMP625_PYTHON" ../scripts/check-nomadic-pilot.py "$out" | tee "$out/check.txt"
}
run_logged nomadic-pilot pilot "$@"
