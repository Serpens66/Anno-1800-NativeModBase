"""Tiny game folder for module_test: python mini.py FOLDER. maindata/data27.rda holds three original UI files."""
from base import *
BAR = 'eff2372a-9b6d-44c8-8b18-fb143d7f338f'; f = Path(sys.argv[1]) / 'maindata'; f.mkdir(parents=True, exist_ok=True)
(f / 'data27.rda').write_bytes(rda.write_v22({'data/ui/studio/generated/' + n: x[1] for n, x in latest([BAR, '867c89f9-79d5-4175-993c-0842408ab613', 'pausemenuscene']).items()}, flags=3))   # packed and encrypted, to test both
print(len(rda.CRdaArchive(f / 'data27.rda').read('data/ui/studio/generated/' + BAR)), 'bytes')
