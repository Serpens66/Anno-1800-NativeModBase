"""Run with python -B from the workspace. A prefix is never reported as a full match."""
from pathlib import Path
import runpy
import zipfile
import collections
import sys
root = Path(__file__).resolve().parents[1]/'out/coop'
decode = runpy.run_path('Native/ModDrafts/AnnoLos/tools/compare_pair.py')['decode']
read = runpy.run_path(str(Path(__file__).with_name('report.py')))['read']

def trace(label,side,pid):
    name = f'{label}/{side}/paired-{pid}.bin'
    if (root/name).exists():
        return decode((root/name).read_bytes())
    with zipfile.ZipFile(root/'records.zip') as archive:
        return decode(archive.read(name))

def check(label):
    a,b = [trace(label,*args) for args in peers]
    print(label,len(a),len(b))
    if a != b:
        raise ValueError('Different lengths or decisions')
    for earlier in ('return1','postbattle','newworld','beach'):
        for args in peers:
            events = trace(earlier,*args)
            if a[:len(events)] != events:
                raise ValueError((earlier,args))
    print(collections.Counter(e[3:] for e in a).most_common(10))
    for side,pid in peers:
        data = read(root/label/side/f'lab-{pid}.bin')
        print(side,'vetoes',data[1:16:2],'erase/parent/miss/plan',data[16:20])
peers = [('host',54992),('client',28804)]
for label in sys.argv[1:] or ['beach']:
    check(label)

for side,pid in peers:
    before = (root/'beforeLoad'/side/'host.log').read_text()
    after = (root/'afterLoad'/side/'host.log').read_text()
    digest = 'value=4994433364592694302 mode=mp'
    if ('ore snapshot_digest request=2 '+digest not in before or
        'ore read_digest request=3 '+digest not in after or
        'ore substitute request=3 value=1386 mode=mp' not in after):
        raise ValueError(side+' ore')
    phases = ('beforeLoad','reloaded','constructed','afterLoad')
    if [read(root/p/side/f'lab-{pid}.bin')[19] for p in phases] != [4,12,13,14]:
        raise ValueError(side+' plans')
    print(side,'ore and plans checked')
