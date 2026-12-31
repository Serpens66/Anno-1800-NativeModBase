"""Test mod that adds tabs to the construction menu of every region: python gametest.py FOLDER
The game hides a category while all its buildings are locked. The added tabs start with a street and a warehouse,
which are never locked, so they show in every save. Both sort modes get tabs of their own kind, numbered from 2 on:
18 in the Old World, 5 in the New World, 8 in the Arctic, 11 in Enbesa. The tabs of the game come on top."""
import json, sys
from pathlib import Path
GUID = 1500009200                                  # up to 1500009283, from Serp's range
W, I = 'data/ui/2kimages/main/icons/workforce/icon_workforce_2d_', 'data/ui/2kimages/main/icons/'
TYPES = [('Material', 'Materials', I + 'icon_build_menu.png'), ('Stadt', 'City', I + 'icon_stance_flee.png'),
         ('Öffentliche Dienste', 'Public Services', I + 'icon_marketplace_2d.png'), ('Verbrauchsgüter', 'Consumables', I + 'icon_itemsockets_01.png'),
         ('Hafen', 'Harbour', I + 'icon_pier_2d.png'), ('Kultur', 'Culture', I + 'achievement/icon_achievement_category_culture.png')]
tiers = lambda *t: [(de, en, W + icon + '.png') for de, en, icon in t]
REGIONS = {  # number of added tabs, street and warehouse, tiers
    'Moderate': (18, (1000178, 1010371), tiers(('Bauern', 'Farmers', 'farmer'), ('Arbeiter', 'Workers', 'worker'), ('Handwerker', 'Artisans', 'artisan'),
                 ('Ingenieure', 'Engineers', 'engineer'), ('Investoren', 'Investors', 'investor'), ('Gelehrte', 'Scholars', 'scholar'))),
    'Colony01': (5, (101308, 101323), tiers(('Jornaleros', 'Jornaleros', 'jornalero'), ('Obreros', 'Obreros', 'obrero'), ('Artistas', 'Artistas', 'artista'))),
    'Arctic': (8, (112113, 112656), tiers(('Entdecker', 'Explorers', 'explorer'), ('Techniker', 'Technicians', 'technician'))),
    'Africa': (11, (114523, 114509), tiers(('Hirten', 'Shepherds', 'shepherd'), ('Älteste', 'Elders', 'elder')))}
guid, assets, menus, texts = GUID, '', '', {'german': '', 'english': ''}
for region, (count, buildings, names) in REGIONS.items():
    for mode, kinds in (('Tier', names), ('BuildingCategory', TYPES)):
        items = ''
        for n in range(count):
            de, en, icon = kinds[n % len(kinds)]; number = n // len(kinds) + 2
            assets += (f'    <Asset><Template>ConstructionCategory</Template><Values><Standard><GUID>{guid}</GUID><Name>test tab {region} {mode} {n + 1}</Name>'
                       f'<IconFilename>{icon}</IconFilename></Standard><ConstructionCategory><BuildingList>'
                       + ''.join(f'<Item><Building>{b}</Building></Item>' for b in buildings) + '</BuildingList></ConstructionCategory><Text /><Locked /></Values></Asset>\n')
            for lang, t in (('german', de), ('english', en)): texts[lang] += f'    <Text><GUID>{guid}</GUID><Text>{t} {number}</Text></Text>\n'
            items += f'<Item><Category>{guid}</Category></Item>'; guid += 1
        menus += f'  <ModOp Type="add" GUID="25000035" Path="/Values/ConstructionMenu/RegionMenu/{region}/CategoryMode/{mode}/Categories">{items}</ModOp>\n'
assert guid == GUID + 84
info = {'Version': '0.2', 'ModID': 'AA_UI_Test_Tabs', 'ModName': {'English': 'aa UI Test Tabs'}, 'Category': {'English': 'Test'},
        'Description': {'English': 'Temporary test mod'}, 'CreatorName': 'Serp'}
files = {'data/config/export/main/asset/assets.xml': f'<ModOps>\n  <ModOp Type="addNextSibling" GUID="25000189">\n{assets}  </ModOp>\n{menus}</ModOps>\n', 'modinfo.json': json.dumps(info, indent=2)}
for lang, t in texts.items(): files[f'data/config/gui/texts_{lang}.xml'] = f'<ModOps>\n  <ModOp Type="add" Path="/TextExport/Texts">\n{t}  </ModOp>\n</ModOps>\n'
for p, t in files.items():
    f = Path(sys.argv[1]) / 'aa UI Test Tabs' / p; f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(t.replace('\n', '\r\n').encode('utf-8'))
