"""Throwaway mods for the game test: python gametest.py FOLDER, run in the anno-toolbox folder.
"aa UI Test Shift" moves the tab list 60 up in the same file that the scroll draft replaces.
"zy UI Test Third" loads after the scroll mod and moves the same list 30 up: a conflict of the third mod, which wins.
"aa UI Test Tabs" adds six more categories twice to the Old World menu: 19 tabs, 11 in a new game.
"zy UI Test Move" moves the whole bar up and left, because captures of the second computer show only that corner.
"aa UI Test Scene 1" and "2" shrink and lift the start screen in titlescene, visible without a save.
"aa UI Test Copy" holds an unused copy of a game file with its GUIDs: a warning, but no harm.
"zy UI Test Hang" uses such a copy in the construction menu: THE GAME HANGS BEFORE THE TITLE SCREEN."""
from base import *
import json, struct, uimerge
BAR = 'eff2372a-9b6d-44c8-8b18-fb143d7f338f'; out = Path(sys.argv[1]); drafts = Path(__file__).resolve().parents[2]
def mod(name, mid, files):
    for p, b in {**files, 'modinfo.json': json.dumps({'Version': '0.1', 'ModID': mid, 'ModName': {'English': name}, 'Category': {'English': 'Test'},
            'Description': {'English': 'Temporary test mod'}, 'CreatorName': 'Serp'}, indent=2).replace('\n', '\r\n').encode()}.items():
        f = out / name / p; f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(b)
base = latest([BAR])[BAR][1]; doc = phoenixread.load(base, S18)
tabs = pe.find_named(doc.m_root, 'ConstrBarTabList')[0]
x, y, z = struct.unpack('<3f', pe.raw_of(tabs, 'Position')); pe.set_raw(tabs, 'Position', struct.pack('<3f', x, y - 60, z))
moved = phoenixwrite.save(doc); path = 'data/ui/studio/generated/' + BAR
mod('aa UI Test Shift', 'AA_UI_Test_Shift', {path: moved})
doc = phoenixread.load(base, S18); pe.set_raw(pe.find_named(doc.m_root, 'ConstrBarTabList')[0], 'Position', struct.pack('<3f', x, y - 30, z)); third = phoenixwrite.save(doc)
mod('zy UI Test Third', 'ZY_UI_Test_Third', {path: third})
items = ''.join(f'<Item><Category>{g}</Category></Item>' for g in (500943, 500092, 500094, 500945, 500111, 500116) * 2)   # twice: a new game hides empty tabs
xml = f'<ModOps>\n  <ModOp Type="add" GUID="25000035" Path="/Values/ConstructionMenu/RegionMenu/Moderate/CategoryMode/Tier/Categories">{items}</ModOp>\n</ModOps>\n'
mod('aa UI Test Tabs', 'AA_UI_Test_Tabs', {'data/config/export/main/asset/assets.xml': xml.replace('\n', '\r\n').encode()})
scroll = (drafts / 'ScrollableBuildTabs/Scrollable Construction Tabs (Serp)' / path).read_bytes(); result, conflicts = uimerge.merge(base, [moved, scroll])
(out / 'expected-merge.bin').write_bytes(result or scroll)
three, clash = uimerge.merge(base, [moved, scroll, third]); (out / 'expected-three.bin').write_bytes(three); print('three mods:', clash)
PAGE, ARROW, gen = '867c89f9-79d5-4175-993c-0842408ab613', 'e43adeb6-1ff5-5f83-8832-3ec135af72c3', 'data/ui/studio/generated/'
old = latest([PAGE, 'titlescene'])
for k, (field, value) in enumerate((('Scale', (0.6, 0.6, 1)), ('Position', (0, -150, 0))), 1):
    doc = phoenixread.load(old['titlescene'][1], S18)
    pe.set_raw(pe.find_named(doc.m_root, 'TitleScreenWidget')[0], field, struct.pack('<3f', *value))
    mod(f'aa UI Test Scene {k}', f'AA_UI_Test_Scene_{k}', {gen + 'titlescene': phoenixwrite.save(doc)})
doc = phoenixread.load(latest(['constructionbarscene'])['constructionbarscene'][1], S18)
pe.set_raw(pe.find_named(doc.m_root, 'ConstrBarWrapper')[0], 'Position', struct.pack('<3f', -300, -400, 0))
mod('zy UI Test Move', 'ZY_UI_Test_Move', {gen + 'constructionbarscene': phoenixwrite.save(doc)})
def renamed(guid):
    doc = phoenixread.load(old[PAGE][1], S18); doc.m_root['guid'] = uuid.UUID(guid).bytes_le; return phoenixwrite.save(doc)
COPY = '33333333-2222-4333-8444-555555555555'
mod('aa UI Test Copy', 'AA_UI_Test_Copy', {gen + COPY: renamed(COPY)})
mod('zy UI Test Hang', 'ZY_UI_Test_Hang', {path: scroll, gen + ARROW: renamed(ARROW)})
print('tab list y', y, '->', y - 60, '| conflicts', conflicts, '| expected size', len(result or scroll))
