"""Test mod that adds tabs to the construction menu of every region: python gametest.py FOLDER
Old World 20, New World 8, Arctic 11, Enbesa 11 tabs in the tier view. The other views stay as they are."""
import json, sys
from pathlib import Path
EXTRA = {'Moderate': (500943, 500092, 500094, 500945, 500111, 500116,
                      500949, 500137, 500138, 500950, 500149, 116342, 116343),
         'Colony01': (500949, 500137, 500138, 500950, 500149),
         'Arctic': (116342, 116343, 116344, 116345, 500067, 500068, 500059, 10140),
         'Africa': (119011, 119012, 119024, 119014, 119015, 500067, 500068, 500059)}
out = Path(sys.argv[1]) / 'aa UI Test Tabs'
ops = ''.join(f'  <ModOp Type="add" GUID="25000035" Path="/Values/ConstructionMenu/RegionMenu/{r}/CategoryMode/Tier/Categories">'
              + ''.join(f'<Item><Category>{g}</Category></Item>' for g in ids) + '</ModOp>\n' for r, ids in EXTRA.items())
info = {'Version': '0.1', 'ModID': 'AA_UI_Test_Tabs', 'ModName': {'English': 'aa UI Test Tabs'}, 'Category': {'English': 'Test'},
        'Description': {'English': 'Temporary test mod'}, 'CreatorName': 'Serp'}
for p, t in {'data/config/export/main/asset/assets.xml': f'<ModOps>\n{ops}</ModOps>\n', 'modinfo.json': json.dumps(info, indent=2)}.items():
    f = out / p; f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(t.replace('\n', '\r\n').encode())
