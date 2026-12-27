"""Run one independent Nomadic pair. No batch scheduling."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--run', type=int, required=True, help='BonnMotion seed and ns-3 substream')
parser.add_argument('--speed', nargs=2, type=int, metavar=('LOW', 'HIGH'), required=True)
parser.add_argument('--nodes', type=int, default=50)
parser.add_argument('--flows', type=int, default=5)
parser.add_argument('--seconds', type=int, default=30)
parser.add_argument('--side', type=int, default=2000)
parser.add_argument('--bps', type=int, default=2048)
parser.add_argument('--weight', type=int, default=8)
parser.add_argument('--diagnose', action='store_true')
a = parser.parse_args()
if not (0 < a.run < 2**31 and 0 < a.speed[0] < a.speed[1] and 0 < a.flows <= a.nodes//2
        and a.nodes < 65535 and a.seconds > 0 and a.side > 5 and a.bps > 0 and 0 < a.weight <= 255):
    parser.error('Invalid run, speed, endpoint, timing, rate, area or weight bounds')
if sys.version_info[:2] != (3, 10):
    parser.error('Use Python 3.10')
os.chdir(ROOT)
start = time.monotonic()
prefix = datetime.datetime.now().strftime('pair-%Y%m%d-%H%M%S-')
out = Path(tempfile.mkdtemp(dir=ROOT/'results', prefix=prefix))
print(out, flush=True)
(out/'config.json').write_text(json.dumps(vars(a), indent=2)+'\n')
(out/'command.txt').write_text(shlex.join(sys.argv)+'\n')
(out/'revision.txt').write_bytes(subprocess.check_output(['git', 'rev-parse', 'HEAD']))
(out/'changes.patch').write_bytes(subprocess.check_output(['git','diff','HEAD','--','ns3','scripts']))
with (out/'source.sha256').open('w') as hashes:
    for path in ['scripts/run-pair.py','scripts/check-pair.py','scripts/generate-nomadic.sh','ns3/scratch/multi-run-power.cc',
                 'ns3/scratch/plr-pilot-audit.h','ns3/src/aodv/model/aodv-routing-protocol.cc',
                 'ns3/src/aodv/model/aodv-neighbor-etx.cc']:
        print(hashlib.sha256(Path(path).read_bytes()).hexdigest(), path, file=hashes)


def execute(folder, cmd, cwd, env=None):
    before = time.monotonic()
    with (folder/'console.log').open('w') as log:
        print(shlex.join(cmd), file=log, flush=True)
        result = subprocess.run(cmd, cwd=cwd, env=env, stdout=log, stderr=subprocess.STDOUT)
    (folder/'exit-status.txt').write_text(str(result.returncode)+'\n')
    (folder/'elapsed.txt').write_text(f'{time.monotonic()-before:.3f}\n')
    result.check_returncode()


trace = out/'trace'
execute(out, ['bash','scripts/generate-nomadic.sh',str(trace),'-n',str(a.nodes),'-x',str(a.side),
              '-y',str(a.side),'-d',str(a.seconds+11),'-R',str(a.run),'-l',str(a.speed[0]),
              '-h',str(a.speed[1]),'-p','0','-c','0'], ROOT)
args = (f'multi-run-power --scenario=4 --nomadicTrace=../trace/pilot.ns_movements --pilotAudit=1 '
        f'--nNodes={a.nodes} --nSources={a.flows} --simTime={a.seconds} --width={a.side} --height={a.side} '
        f'--dataRate={a.bps}bps --packetSize=64 --lossModel=3 --fading=0 --routingProtocol=2 '
        f'--routingProtocolName=APLRE --a=0.005 --b=60 --RngSeed=1 --startRngRun={a.run} '
        f'--stopRngRun={a.run} --currentRngRun={a.run} --externalRngRunControl=1 --csvFileNamePrefix=pair')
env = os.environ.copy()
env.pop('NS_LOG', None)
if a.diagnose:
    env['NS_LOG'] = 'AodvNeighborEtx=info:AodvRoutingProtocol=info'
(out/'NS_LOG.txt').write_text(env.get('NS_LOG','')+'\n')
for name, weight in [('baseline',0), ('enhanced',a.weight)]:
    folder = out/name
    folder.mkdir()
    execute(folder, [sys.executable,'waf',f'--cwd={folder}','--run',
                     args+f' --ns3::aodv::RoutingProtocol::TrendWeight={weight}'],ROOT/'ns3',env)
(out/'wall-seconds.txt').write_text(f'{time.monotonic()-start:.3f}\n')
check = subprocess.run([sys.executable, 'scripts/check-pair.py', str(out)],
                       capture_output=True, text=True)
(out/'check.log').write_text(check.stderr)
(out/'check.exit-status').write_text(str(check.returncode)+'\n')
if check.returncode:
    sys.stderr.write(check.stderr)
    check.check_returncode()
(out/'metrics.json').write_text(check.stdout)
print(check.stdout)
