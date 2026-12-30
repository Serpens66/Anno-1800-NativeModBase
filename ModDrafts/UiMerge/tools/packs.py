"""Collect the newest version of every Phoenix UI file of the installed game: python packs.py FILES.pkl PACK"""
from base import *
import pickle
seen = {}
for a in sorted(G18.glob('data*.rda'), key=num, reverse=True):
    if num(a) < 0: continue
    try: r = rda.CRdaArchive(a)
    except Exception: continue
    for k in r.entries:
        n = k.split('/')[-1]
        if k.startswith('data/ui/studio/generated/') and not k.endswith('.xml') and n not in seen: seen[n] = r.read(k)
pickle.dump(seen, open(sys.argv[1], 'wb'))
Path(sys.argv[2]).write_bytes(b''.join(len(x).to_bytes(4, 'little') + x for k in sorted(seen) for x in (k.encode(), seen[k])))
print(len(seen), 'files')
