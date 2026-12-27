"""Audit a saved pair without filtering by delivery or trend outcome."""
import csv
import gzip
import json
import math
import sys
from collections import Counter
from pathlib import Path

root = Path(sys.argv[1])
cfg = json.loads((root/'config.json').read_text())
trace = root/'trace'
n, stop = cfg['nodes'], cfg['seconds']+11


def check(ok, message):
    if not ok:
        raise ValueError(message)


def rows(file):
    with file.open() as stream:
        return list(csv.DictReader(stream))


def mobility():
    params = dict(line.split('=', 1) for line in (trace/'pilot.params').read_text().splitlines())
    check(params['model'] == 'Nomadic', 'Wrong model')
    for key, expected in dict(nn=n, duration=stop, randomSeed=cfg['run'], x=cfg['side'], y=cfg['side'],
                              minspeed=cfg['speed'][0], maxspeed=cfg['speed'][1], maxpause=0, refmaxpause=0).items():
        check(float(params[key]) == expected, key)
    tracks, speeds = [], []
    distance = 0
    with gzip.open(trace/'pilot.movements.gz', 'rt') as f:
        for line in f:
            v = list(map(float, line.split()))
            points = list(zip(v[::3], v[1::3], v[2::3]))
            check(len(v)%3 == 0 and points[0][0] == 0 and points[-1][0] <= stop, 'Timeline')
            for (a,x,y),(b,u,w) in zip(points, points[1:]):
                check(b > a, 'Unordered waypoint')
                d = math.hypot(x-u, y-w)
                speeds.append(d/(b-a))
                distance += d
            tracks.append(points)
    check(len(tracks) == n, 'Track count')
    samples = rows(root/'baseline/positions.csv')
    check(len(samples) == n*(stop+1), 'Position count')
    paired = rows(root/'enhanced/positions.csv')
    check(len(paired) == len(samples), 'Second position count')
    errors, differences = [], []
    for k, row in enumerate(samples):
        t, i = divmod(k, n)
        check(int(row['time_ns']) == t*10**9 and int(row['node']) == int(row['trace_index']) == i, 'Mapping')
        expected = tracks[i][-1][1:]
        for (a,x,y),(b,u,w) in zip(tracks[i], tracks[i][1:]):
            if a <= t <= b:
                f = (t-a)/(b-a)
                expected = x+f*(u-x), y+f*(w-y)
                break
        other = paired[k]
        for field in ['time_ns', 'node', 'trace_index', 'z_m']:
            check(row[field] == other[field], 'Paired sample mismatch')
        x0, x1 = [(float(r['x_m']), float(r['y_m'])) for r in (row, other)]
        errors.extend([math.dist(expected, x0), math.dist(expected, x1)])
        differences.append(math.dist(x0, x1))
    check(max(differences) < 1e-6, 'Paired positions differ by a micrometre or more')
    check(all(e < 1e-4 for e in errors), f'Mobility mismatch {max(errors)}')
    return dict(warnings=(trace/'generation.log').read_text().count('trying to insert waypoint'),
                segments=len(speeds), minimum=min(speeds), maximum=max(speeds),
                mean_mps=distance/(stop*n), above_max=sum(s > cfg['speed'][1]+1e-6 for s in speeds),
                below_min=sum(s < cfg['speed'][0]-1e-6 for s in speeds), max_error_m=max(errors), pair_error_m=max(differences))


def diagnostics(log, weight):
    # Each PLR_PATH immediately precedes its last-link lookup. Other link
    # evaluations (including probe updates) are a separate population.
    pending = base = None
    counts = Counter()
    nodes = set()
    with log.open() as stream:
        for line in stream:
            if line.startswith('Pilot node '):
                check(float(line.split('=')[1]) == weight, 'Weight')
                nodes.add(int(line.split()[2]))
            if 'PLR_PATH,' in line:
                check(pending is None, 'Nested path')
                _, pending, incoming = line.strip().split(',')
            elif line.startswith('PLR_BASE,'):
                _, base, positive = line.strip().split(',')
                base = min(255, int(base))
            elif line.startswith('PLR_LINK,'):
                actual = int(line.split(',')[1])
                for scope in ['all'] + ([pending] if pending else []):
                    counts[scope+'_lookups'] += 1
                    if base is not None:
                        counts[scope+'_eligible'] += 1
                        counts[scope+'_positive'] += int(positive)
                        counts[scope+'_changed'] += actual != base
                        if pending == scope:
                            counts[scope+'_path_changed'] += (min(255, int(incoming)+base) !=
                                                               min(255, int(incoming)+actual))
                pending = base = None
    check(nodes == set(range(n)) and pending is None and base is None, 'Incomplete runtime audit')
    check(bool(counts) == cfg['diagnose'], 'Unexpected diagnostic logging')
    return dict(counts)


def measure(folder, weight):
    flows = rows(folder/'flows.csv')
    check(len(flows) == cfg['flows'], 'Flow count')
    targets = {}
    for i, f in enumerate(flows):
        check(int(f['source']) == n-1-i and int(f['sink']) == i and f['rate'] == str(cfg['bps'])+'bps'
              and int(f['packet_bytes']) == 64 and 10e9 <= int(f['start_ns']) <= 10.5e9
              and int(f['stop_ns'])-int(f['start_ns']) == cfg['seconds']*10**9, 'Flow schedule')
        targets[f['source']] = f['sink']
    sent, first, raw = {}, {}, []
    for e in rows(folder/'application.csv'):
        key = e['source'], e['app'], e['seq']
        now = int(e['time_ns'])
        if e['sink'] == '-1':
            check(key not in sent and now == int(e['created_ns']), 'Tx key/time')
            sent[key] = now
        else:
            check(e['sink'] == targets[key[0]] and sent[key] == int(e['created_ns']) <= now, 'Rx key/time')
            delay = (now-sent[key])/1e6
            raw.append(delay)
            first.setdefault(key, delay)
    with (folder/'pair-Summary.csv').open() as stream:
        s = list(csv.reader(stream))[2]
    check(sent and int(s[0]) == cfg['run'] and int(s[5]) == len(sent) and int(s[7]) == len(raw)
          and int(s[9]) == len(sent)-len(raw), 'Driver counts')
    check(math.isclose(float(s[13]),100*len(raw)/len(sent),abs_tol=0.0001), 'Driver PDR')
    if raw:
        check(math.isclose(float(s[23]),sum(raw)/len(raw),rel_tol=6e-6), 'Driver delay')
    control = rows(folder/'control-ip.csv')
    counts, sizes = Counter(), Counter()
    repeats = 0
    for r in control:
        kind, size = r['type'], int(r['payload_bytes'])
        # Type byte plus serialized PLR message, RERR has a variable destination list.
        check((kind == 'RERR' and size >= 12 and (size-4)%8 == 0) or
              size == {'LPP':10, 'RREQ':24, 'RREP':21, 'RREP_ACK':2}.get(kind), 'Control length')
        counts[kind] += 1
        sizes[kind] += size
        repeats += kind == 'RREQ' and r['origin'] == r['source_ip'] and int(r['hops']) > 0
    check(counts['LPP'] > 0, 'Missing probes')
    return sent, dict(tx=len(sent), rx=len(first), duplicates=len(raw)-len(first),
                      pdr_pct=100*len(first)/len(sent), delay_ms=sum(first.values())/len(first) if first else None,
                      control=len(control), payload_bytes=sum(sizes.values()), types=dict(counts),
                      bytes_by_type=dict(sizes), origin_rebroadcasts=repeats,
                      diagnostics=diagnostics(folder/'console.log', weight),
                      seconds=float((folder/'elapsed.txt').read_text()))


for file in ['flows.csv']:
    check((root/'baseline'/file).read_bytes() == (root/'enhanced'/file).read_bytes(), file)
result = {'mobility':mobility()}
tx, result['baseline'] = measure(root/'baseline', 0)
other, result['enhanced'] = measure(root/'enhanced', cfg['weight'])
check(tx == other, 'Offered packets differ')
result['wall_seconds'] = float((root/'wall-seconds.txt').read_text())
result['pair_bytes'] = sum(p.stat().st_size for p in root.rglob('*') if p.is_file() and p.name not in {'metrics.json', 'check.log', 'check.exit-status'})
print(json.dumps(result, indent=2))
