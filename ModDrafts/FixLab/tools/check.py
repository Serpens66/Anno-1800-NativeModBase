"""Check recorded local evidence only. No defaults or live game paths."""
from collections import Counter
from pathlib import Path
import sys
import re
import zipfile
from report import read

out = Path(__file__).resolve().parents[1]/'out'
sys.path.insert(0,str(out.parents[1]/'AnnoLos/tools'))
from compare_pair import decode

runs = out/'runs'
def check(ok, text):
    if not ok:
        raise ValueError(text)
    print('OK', text)

def trace(pid):
    with zipfile.ZipFile(runs/'traces.zip') as archive:
        return decode(archive.read(f'paired-{pid}.bin'))

a = read(runs/'lab-37416.bin')
rows = trace(37416)
blocked = Counter(r[:3] for r in rows if r[3:]==(1,0))
released = Counter(r[:3] for r in rows if r[3:]==(4,1))
check(blocked == released and sum(released.values()) == a[9] > 0 and
      any(r[3:]==(1,1) for r in rows), 'LineOfSight, same step, owner and target for every blocked primary and release vote')
check(a[7] == a[16] > 0, 'StatusChains, erase count matches denials')
check(a[13] > 0, 'FlakTargeting, veto observed')
check(a[15] > 0, 'NotificationIdentity, veto observed')
check(a[17] > 0 and a[18] > 0, 'ModuleParentSelection, match and misses')
log = (runs/'37416.log').read_text()
check(re.search(r'ore snapshot_digest request=2 value=(\d+) mode=sp.*?ore read_digest request=3 value=\1 mode=sp.*?ore substitute request=3 value=1386 mode=sp',log,re.S),
      'DlcSlotOrePersistence, matching snapshot and read, iron substitution')
start, built, end = [read(runs/x/'lab-52992.bin') for x in ('load','built','.')]
check(start[19:21]==(2,0) and built[19:21]==(3,0) and end[19:21]==(4,0)
      and built[24]==end[24]==start[24]+1 and not end[5],
      'Blueprint, inactive on reload and cancellation, activation without blueprint bit on upgrade')
# Follow-up runs use separate profiles. Exact event IDs below refer to these recordings only.
case = out/'bug26'
def followup(pid):
    return read(case/'results'/f'lab-{pid}.bin')

check(followup(13972)[1] >= 600, 'Blueprint eligibility veto in the archived attack scenario')
with zipfile.ZipFile(case/'traces.zip') as archive:
    events = decode(archive.read('paired-56256.bin'))
probe = [e for e in events if e[1]==8589934796 and e[0]>=7704]
check([e[3:] for e in probe[:5]]==[(2,0),(3,1),(5,1),(1,1),(1,1)] and
      len({e[2] for e in probe[1:5]})==1 and probe[0][2]!=probe[1][2] and
      followup(56256)[11]>0,'Idle LOS, blocked winner replaced and new primary visible twice')
check(read(case/'passive/lab-62032.bin')[13] > read(case/'sent/lab-62032.bin')[13],
      'Flak veto during passive ammunition trial')
print('Inspect shot0..shot6 for mortar impact. Counts do not prove damage or MP sync.')
