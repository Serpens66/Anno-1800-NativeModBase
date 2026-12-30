"""Builds the PC infotip grid with a working Columns field from the installed game.

Run in the anno-toolbox folder: .venv/Scripts/python.exe -B <this file> <folder with base.py>
base.py is part of ModDrafts/UiMerge/tools and reads the newest file from the RDA archives.
"""
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from base import S18, latest, phoenixread, phoenixwrite, pe
from annotoolbox.uiengine import bindings as B, innerrefs
import uuid

NAME = '742d65c8-c423-416d-a4cb-1076f0bf5022'   # container for the children of an infotip element
CHILDREN = (0x30000003, 0x2F471DC7)             # list of grid entries in the data object
COLUMNS = (0x30000003, 0x27FBBE19)              # Columns, only the console template reads it in Vanilla
LIST_COLUMNS = 0x331E7ED6                       # fixed to 2 in Vanilla

source = latest([NAME])[NAME][1]
doc = phoenixread.load(source, S18)
root = doc.m_root
grid = [b.targets[0] for b in B.read(root).bindings if b.sources[0].ids == list(CHILDREN)]
assert len(grid) == 1, 'grid binding not found'
added = B.CEditor(root, lambda t: pe.new_object(S18, t, versions=doc.m_guid_of)).add(
    [B.SEndSpec('path', None, COLUMNS)], [B.SEndSpec('path', str(uuid.UUID(grid[0].instance)), (LIST_COLUMNS,))])
# A new binding is static: the game reads it once, before the infotip has data. Take both fields from the
# binding of the grid entries, which has the same source object and target.
sibling = next(b.node for b in B.read(root).bindings if b.sources[0].ids == list(CHILDREN))
for name in ('IsStatic', 'GameObjectTemplate'):
    pe.get_entry(added, name)['raw'] = pe.get_entry(sibling, name)['raw']
assert pe.get_entry(added, 'IsStatic')['raw'] == b'\0', 'binding is static'
data = phoenixwrite.save(doc)
again = phoenixread.load(data, S18)
assert phoenixwrite.save(again) == data, 'not stable'
new = innerrefs.introduced(innerrefs.check(again.m_root), innerrefs.check(phoenixread.load(source, S18).m_root))
assert not new, new
out = Path(__file__).parent / 'mod/data/ui/studio/generated'
out.mkdir(parents=True, exist_ok=True)
(out / NAME).write_bytes(data)
last = B.read(again.m_root).bindings[-1]
print(len(source), '->', len(data), [(e.instance, [hex(i) for i in e.ids]) for e in (*last.sources, *last.targets)])
