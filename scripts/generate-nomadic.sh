#!/usr/bin/env bash
set -uo pipefail
source "$(dirname -- "${BASH_SOURCE[0]}")/common.sh"

generate() {
    cd "$CMP625_ROOT"
    local archive=dependencies/bonnmotion.zip build out
    echo "6cd7fe377525dc8a3287879bb17676c1eef5fa352f85768e8c0c92c69b696f0a  $archive" | sha256sum -c -
    java -version
    javac -version
    mkdir -p .cache results
    build=$(mktemp -d "$CMP625_ROOT/.cache/nomadic-XXXXXX")
    if (( $# )); then
        out=$1
        shift
        mkdir "$out"
        out=$(realpath "$out")
    else
        out=$(mktemp -d "$CMP625_ROOT/results/nomadic-$(date +%Y%m%d-%H%M%S)-XXXXXX")
        set -- -n 50 -x 2000 -y 2000 -d 41 -R 1
    fi
    sha256sum "$archive" > "$out/archive.sha256"
    unzip -q "$archive" 'bonnmotion-3.0.1/src/*' 'bonnmotion-3.0.1/lib/*' -d "$build"
    cd "$build/bonnmotion-3.0.1"
    mkdir classes
    find src -name '*.java' | sort > sources.txt
    javac -encoding UTF-8 -cp 'lib/*' -d classes @sources.txt
    local -a bm=(java -cp "$PWD/classes:$PWD/lib/*" edu.bonn.cs.iv.bonnmotion.run.BM)
    cd "$out"
    # Driver area and smoke timeline. All other model defaults are in .params.
    "${bm[@]}" -f pilot Nomadic "$@" > generation.log 2>&1
    head -8 generation.log
    "${bm[@]}" NSFile -f pilot -b
    cat pilot.params
    test -s pilot.ns_movements
    sha256sum pilot.params pilot.movements.gz pilot.ns_params pilot.ns_movements > trace.sha256
    echo "Trace directory: $out"
}
run_logged nomadic-generation generate "$@"
