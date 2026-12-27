"""Compare ns-3 observations directly with the original BonnMotion 2D waypoints."""
import csv
import gzip
import math
import sys
from collections import Counter
from pathlib import Path

root = Path(sys.argv[1])


def rows(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def position(points, t):
    for (a, x, y), (b, u, v) in zip(points, points[1:]):
        if a <= t <= b:
            f = (t - a) / (b - a)
            return x + f * (u - x), y + f * (v - y), 0
    return *points[-1][1:], 0


tracks = []
with gzip.open(root / 'pilot.movements.gz', 'rt') as stream:
    for line in stream:
        values = list(map(float, line.split()))
        require(len(values) % 3 == 0, 'Expected 2D waypoint triples')
        points = list(zip(values[::3], values[1::3], values[2::3]))
        require(points and points[0][0] == 0 and points[-1][0] <= 41 and
                all(a[0] < b[0] for a, b in zip(points, points[1:])), 'Invalid timeline')
        tracks.append(points)
require(len(tracks) == 50, 'Wrong node count')
for name in ['positions.csv', 'flows.csv']:
    require((root/'w0'/name).read_bytes() == (root/'w8'/name).read_bytes(), name + ' differs')

samples = rows(root/'w0/positions.csv')
require(len(samples) == 42 * 50, 'Incomplete positions')
errors, moved = [], set()
for k, row in enumerate(samples):
    t, i = divmod(k, 50)
    require(int(row['time_ns']) == t * 10**9 and int(row['trace_index']) == int(row['node']) == i,
            'Node or time mismatch')
    actual = tuple(float(row[c]) for c in ('x_m', 'y_m', 'z_m'))
    errors.append(math.dist(actual, position(tracks[i], t)))
    if math.dist(actual, position(tracks[i], 0)) > 1e-5:
        moved.add(i)
print(f'Nodes moving: {len(moved)}/50. Samples: {len(errors)} per run. Max error (m): {max(errors)}')
require(moved and all(e < 1e-4 for e in errors), 'Position mismatch')

flows = rows(root/'w0/flows.csv')
require(len(flows) == 5, 'Expected five flows')
for i, flow in enumerate(flows):
    start = int(flow['start_ns'])
    require((int(flow['source']), int(flow['sink'])) == (49-i, i) and
            flow['source_ip'] == f'10.1.0.{50-i}' and flow['sink_ip'] == f'10.1.0.{i+1}' and
            10e9 <= start <= 10.5e9 and int(flow['stop_ns']) - start == 30e9 and
            flow['rate'] == '2048bps' and flow['packet_bytes'] == '64', 'Traffic mismatch')
print('Identical positions and flow schedules. Startup 10 s, jitter 0-0.5 s, stop 41 s.')
sources = {f['source_ip']: f['source'] for f in flows}
for weight in (0, 8):
    folder = root / f'w{weight}'
    with (folder/'pilot-Summary.csv').open() as stream:
        summary = list(csv.reader(stream))[2]
    sent, received, lost = (int(summary[i]) for i in (5, 7, 9))
    require(0 < received <= sent and sent - received == lost, 'Application counters')
    data = rows(folder/'data-ip.csv')
    forwards = Counter(r['source_ip'] for r in data if sources[r['source_ip']] != r['node'])
    require(forwards, 'No data relay observed')
    print(f'Weight {weight}: sent={sent} received={received} lost={lost} relay IP sends={sum(forwards.values())} by source={dict(forwards)}')
    control = rows(folder/'control-ip.csv')
    counts = Counter(r['type'] for r in control)
    sizes = Counter()
    for r in control:
        sizes[r['type']] += int(r['payload_bytes'])
    requests = [r for r in control if r['type'] == 'RREQ']
    keys = {(r['origin'], r['rreq_id']) for r in requests}
    repeats = sum(r['source_ip'] == r['origin'] and int(r['hops']) > 0 for r in requests)
    require(counts['LPP'] and requests and counts['RREP'], 'No probes or discovery')
    print(f'Control sends={len(control)} {dict(counts)} UDP payload bytes={sum(sizes.values())} {dict(sizes)}')
    print(f'Distinct origin/ID pairs={len(keys)} RREQ sends by origin with nonzero hop count={repeats}')
for filename in ('data-ip.csv', 'control-ip.csv', 'pilot-Summary.csv'):
    print(filename, 'identical:', (root/'w0'/filename).read_bytes() == (root/'w8'/filename).read_bytes())

# Nomadic may insert waypoints out of order internally. Report realized speeds
# separately from generator settings, without altering the supplied trajectories.
params = dict(line.split('=', 1) for line in (root/'pilot.params').read_text().splitlines())
limit = float(params['maxspeed'])
speeds = [math.dist(a[1:], b[1:]) / (b[0] - a[0])
          for track in tracks for a, b in zip(track, track[1:])]
print(f'{len(speeds)} segments, max {max(speeds):.9f} m/s, '
      f'{sum(v > limit + 1e-6 for v in speeds)} above configured {limit} m/s')
