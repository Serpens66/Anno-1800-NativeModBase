"""Assemble and exercise ModOps on exact local vanilla asset slices, not template-expanded assets."""
from pathlib import Path
import json,mmap,re,subprocess
from lxml import etree as ET
out=Path(__file__).resolve().parents[1]/'out'
src=out.parent/'src'
root=out.parents[3]
mod=out.parent/'Serp_FixLab'
cfg=json.loads((root/'SharedMods/Documentation/local.json').read_text(encoding='utf-8-sig'))
rel=Path('data/config/export/main/asset/assets.xml')
def write(p,s):
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(s.replace('\r\n','\n').replace('\n','\r\n').encode())
xml='<ModOps>\n'+''.join((src/(x+'.xml')).read_text(encoding='utf-8-sig').strip('\n')+'\n' for x in ('fleet','parent','effects','ore','items2'))+'</ModOps>\n'
import sys
if '--siege' in sys.argv:
    mod=out/'siege'/mod.name
    import shutil
    mod.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(out.parent/mod.name/'modinfo.json',mod/'modinfo.json')
    xml=xml.replace('</ModOps>',(src/'siege.xml').read_text()+'</ModOps>')
ops=ET.fromstring(xml.encode())
ids={g for op in ops.findall('ModOp') for g in op.get('GUID').split(',')}
def extract(m,g):
    i=re.search(rb'<Standard>\s*<GUID>'+g.encode()+rb'</GUID>',m).start()
    a=m.rfind(b'<Asset>',0,i)
    depth=0
    for hit in re.compile(rb'</?Asset>').finditer(m,a):
        depth+=1 if hit[0]==b'<Asset>' else -1
        if not depth:return m[a:hit.end()]
    raise ValueError(g)
with (Path(cfg['vanillaPath'])/rel).open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as m:
    source={g:extract(m,g) for g in sorted(ids)}
for op in ops.findall('ModOp'):
    for guid in op.get('GUID').split(','):
        tree=ET.fromstring(source[guid])
        path=op.get('Path')
        matches=tree.xpath('.'+path)
        assert len(matches)==(3 if guid=='126888' else 1),(guid,path,len(matches))
write(mod/rel,xml)
original=out/'original.xml'
original.write_bytes(b'<Assets>'+b''.join(source.values())+b'</Assets>')
patched=out/'patched.xml'
patched.unlink(missing_ok=True)
r=subprocess.run([cfg['tools']['xmltest'],'-c','patch','-m',str(mod),'-o',str(patched),str(original),str(mod/rel)],capture_output=True)
log=(r.stdout+r.stderr).decode(errors='replace')
write(out/'xmltest.log',log)
assert r.returncode==0 and '[error]' not in log and '[warning]' not in log, log[-1200:]
doc=ET.parse(str(patched))
def values(g,path):
    return doc.xpath(f'/Assets/Asset[Values/Standard/GUID={g}]/Values/{path}/text()')
for fleet in ['OneShip','WarFleet']:
    assert values(2002450,'DifficultySettings/StartShips/'+fleet+'/Ships/Item/Ship')==['101121','100437','100437','720']
for g in [190162,190163,190164,190165,190166,192069,190167,190168,190304,190305,190306,190774]:
    assert values(g,'RewardPool/ItemsPool/Item/ItemLink')==['111126','192164']
assert values(964,'Building/ModuleParentType')==['Mod9']
assert values(962,'BuildingUnique/Uniques/Item/UniqueType')==['AirshipPlatform','Mod9']
for g in [1010522,962,964,966,118940]:
    assert values(25000189,'ConstructionCategory/BuildingList/Item/Building').count(str(g))==1
    assert values(g,'Locked/DefaultLockedState')==['0']
for g in [102277,11478]:
    assert values(g,'Projectile/StatusEffects/Item/StatusEffectExclusiveGroup')==['1290']
assert values(126888,'ProgressBalancing/Progress/Item/Value')==['1']*3
assert '1372' in values(5000001,'Region/AllowedMineSlots/Item/MineSlot')
if '--siege' in sys.argv:
    for key in ('AttackRange','LineOfSightRange'):
        assert values(102449,'Attacker/'+key)==['555']
print('xmltest PASS:',len(ids),'vanilla assets,',len(ops.findall('ModOp')),'operations')
