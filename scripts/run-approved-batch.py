"""Execute the approved matrix once, sequentially, retaining every attempt."""
import csv
import datetime
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

os.chdir(Path(__file__).resolve().parents[1])
plan = Path('docs/PROPOSED_PAIRS.csv')
with plan.open() as f:
    rows = list(csv.reader(f))[1:]
expected = []
for run in range(201, 211):
    for lo, hi in [(5, 10), (15, 25)]:
        for rate in (2048, 8192):
            command = f'python3 scripts/run-pair.py --speed {lo} {hi} --run {run} --bps {rate} --diagnose'
            expected.append([str(run), str(lo), str(hi), str(rate), '0', '8', command])
if rows != expected:
    raise SystemExit('Matrix differs from approval')
free = shutil.disk_usage('.').free
if free < 2**30:
    raise SystemExit('Insufficient free space')
diff = subprocess.check_output(['git','diff','ccdb4b3','--','ns3/src'], text=True)
for line in diff.splitlines():
    if line.startswith(('+','-')) and not line.startswith(('+++','---')):
        if not line[1:].strip().startswith(('//','NS_LOG_INFO (')):
            raise SystemExit('Non-diagnostic routing diff')
paths = [plan,Path(__file__),Path('dependencies/bonnmotion.zip')]
paths += [Path('scripts')/s for s in ('run-pair.py','check-pair.py','common.sh','generate-nomadic.sh')]
paths += [Path('ns3/scratch')/s for s in ('multi-run-power.cc','plr-pilot-audit.h')]
paths += [Path('ns3/src/aodv/model')/s for s in ('aodv-routing-protocol.cc','aodv-neighbor-etx.cc')]


def hashes():
    return {str(p.relative_to(Path.cwd()) if p.is_absolute() else p):hashlib.sha256(p.read_bytes()).hexdigest()
            for p in paths}


frozen = hashes()
batch = Path(tempfile.mkdtemp(prefix=datetime.datetime.now().strftime('batch-%Y%m%d-%H%M%S-'),dir='results'))
print(batch, flush=True)
shutil.copyfile(plan, batch/'matrix.csv')
(batch/'production.diff').write_text(diff)
(batch/'inputs.json').write_text(json.dumps(frozen,indent=2))
(batch/'cache-before.txt').write_text('\n'.join(sorted(map(str,Path('.cache').glob('nomadic-*')))))
start = time.monotonic()
stamp = lambda: datetime.datetime.now().astimezone().isoformat(timespec='seconds')
(batch/'preflight.txt').write_text(f'{stamp()} free_bytes={free} rows={len(rows)} diagnostic_only=yes\n')
with (batch/'attempts.csv').open('x') as f:
    w = csv.writer(f,lineterminator='\n')
    w.writerow(['index','run','condition','started','ended','seconds','status','directory'])
    for i,row in enumerate(rows,1):
        if frozen != hashes():
            raise SystemExit('Frozen inputs changed')
        t, began = time.monotonic(), stamp()
        log = batch/f'{i:02}.log'
        print(began,i,row[-1],flush=True)
        with log.open('x') as output:
            rc = subprocess.run(row[-1].split(),stdout=output,stderr=subprocess.STDOUT).returncode
        directory = Path(log.read_text().splitlines()[0])
        directory = directory.relative_to(Path.cwd()) if directory.is_absolute() else directory
        w.writerow([i,row[0],f'C{(i-1)%4+1}',began,stamp(),round(time.monotonic()-t,3),rc,directory])
        f.flush()
        print(stamp(),i,rc,directory,flush=True)
        if frozen != hashes():
            raise SystemExit('Frozen inputs changed during run')
(batch/'elapsed.txt').write_text(f'{time.monotonic()-start:.3f}\n')
