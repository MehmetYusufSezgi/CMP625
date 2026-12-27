"""Verify the approved batch and tabulate descriptive paired differences only."""
import csv
import hashlib
import json
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile

batch = Path(sys.argv[1])
dest = Path(tempfile.mkdtemp(dir=batch, prefix="verification-"))
print(dest, flush=True)


def require(test, message):
    if not test:
        raise ValueError(message)


def records(file):
    with file.open() as stream:
        return list(csv.DictReader(stream))


def export(name, data):
    with (dest/name).open('x', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=data[0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(data)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


frozen = json.loads((batch/'inputs.json').read_text())
for path, value in frozen.items():
    require(digest(Path(path)) == value, f'Input drift: {path}')
require(digest(batch/'matrix.csv') == frozen['docs/PROPOSED_PAIRS.csv'], 'Matrix changed')
matrix = records(batch/'matrix.csv')
runs = records(batch/'attempts.csv')
require(len(matrix) == len(runs) == len(set(r['directory'] for r in runs)) == 40, 'Incomplete attempt list')
require(len(set((r['run'], r['condition']) for r in runs)) == 40, 'Duplicate block/condition')
require(all(a['ended'] <= b['started'] for a, b in zip(runs, runs[1:])), 'Overlapping attempts')
arms, pairs, traces, totals = [], [], {}, []
fields = ['tx','rx','pdr_pct','delay_ms','control','payload_bytes','sends_per_delivery',
          'bytes_per_delivery','origin_rebroadcasts','LPP','RREQ','RREP','RERR','RREP_ACK']
for i, (row, attempt) in enumerate(zip(matrix, runs),1):
    folder = Path(attempt['directory'])
    print(i, folder, flush=True)
    require(attempt['status'] == '0', f'Failed attempt: {folder}')
    require(str(i) == attempt['index'] and row['run'] == attempt['run']
            and attempt['condition'] == f'C{(i-1)%4+1}', 'Plan mismatch')
    cfg = json.loads((folder/'config.json').read_text())
    run = int(row['run'])
    require(cfg == dict(run=run, speed=[int(row['low_mps']), int(row['high_mps'])], nodes=50,
                        flows=5, seconds=30, side=2000, bps=int(row['bps_per_flow']), weight=8,
                        diagnose=True), 'Unexpected configuration')
    require((folder/'command.txt').read_text().strip() == row['command_after_approval'][8:], 'Wrong command')
    require((folder/'NS_LOG.txt').read_text().strip() == 'AodvNeighborEtx=info:AodvRoutingProtocol=info',
            'Diagnostics setting')
    for file in ['exit-status.txt','baseline/exit-status.txt','enhanced/exit-status.txt','check.exit-status']:
        require((folder/file).read_text().strip() == '0', f'Nonzero status {folder/file}')
    for line in (folder/'source.sha256').read_text().splitlines():
        value, name = line.split()
        require(value == frozen[name], name)
    for line in (folder/'trace/trace.sha256').read_text().splitlines():
        value, name = line.split()
        require(value == digest(folder/'trace'/name), name)
    trace = digest(folder/'trace/pilot.ns_movements')
    key = (run, row['low_mps'])
    require(traces.setdefault(key, trace) == trace, 'Different trace across loads')
    # Recompute from the original per-packet observations, including both position files.
    result = json.loads(subprocess.check_output([sys.executable,'scripts/check-pair.py',str(folder)]))
    require(result == json.loads((folder/'metrics.json').read_text()), 'Metrics mismatch')
    common = dict(condition=attempt['condition'],run=run,directory=str(folder))
    for arm, weight in [('baseline',0),('enhanced',8)]:
        m = result[arm]
        values = {k:m[k] for k in fields if k in m}
        values.update({k:m['types'].get(k,0) for k in fields[-5:]})
        require(sum(values[k] for k in fields[-5:]) == m['control'], 'Missing control type')
        require(sum(m['bytes_by_type'].values()) == m['payload_bytes'], 'Byte mismatch')
        values['sends_per_delivery'] = m['control']/m['rx'] if m['rx'] else None
        values['bytes_per_delivery'] = m['payload_bytes']/m['rx'] if m['rx'] else None
        arms.append(dict(**common,weight=weight,**values,duplicates=m['duplicates'],seconds=m['seconds']))
    b,e = arms[-2:]
    diff = {k:e[k]-b[k] if e[k] is not None and b[k] is not None else None for k in fields}
    pairs.append(dict(**common,**diff,pair_seconds=attempt['seconds'],trace=trace,**result['mobility']))
require(len(set(traces.values())) == 20, 'Expected 20 unique mobility traces')
export('individual.csv', arms)
export('differences.csv', pairs)
for condition in ('C1','C2','C3','C4'):
    group = [r for r in pairs if r['condition'] == condition]
    require(sorted(r['run'] for r in group) == list(range(201,211)), 'Missing block')
    for field in fields:
        valid = {r['run'] for r in group if r[field] is not None}
        def mean(rows):
            return statistics.mean(r[field] for r in rows if r['run'] in valid) if valid else None
        means = [mean([a for a in arms if a['condition'] == condition and a['weight'] == w]) for w in (0,8)]
        totals.append(dict(condition=condition,metric=field,paired_n=len(valid),baseline=means[0],
                           enhanced=means[1],difference=mean(group)))
export('condition-means.csv', totals)
print('Verified 40 pairs, 80 arms, 20 traces. Elapsed seconds:', (batch/'elapsed.txt').read_text().strip())
