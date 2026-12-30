"""Read local fixture copies only. Never infer labor flows from an ID or a ship."""
import sys
import struct
from collections import Counter
from pathlib import Path
from region_forest import OUT, SESSION, EXTRA, OLD, NEW, OBJ, WORK, EMPTY, member, records, word

def inspect(name):
    file = (OUT / name).resolve()
    if file.parent not in [OUT / s for s in ("RegionalPack14","accept-c1","fixed-b2-live","fixed-live")] or file.suffix != ".a7s":
        raise ValueError("Only direct fixture copies")
    archive = file.read_bytes()
    print(name, [bytes(v).decode("ascii") for k,v in records(member(archive,"header"))
                 if "ActiveLocalMods" in k and k[-1]=="ModId"])
    sessions, result = [], {}
    for k,v in records(member(archive,"data")):
        if k == SESSION:
            guid = None
        elif k == SESSION+("SessionDesc","SessionGUID"):
            guid = struct.unpack("<I",v)[0]
        elif k[-4:] == ("Requirements","tag1","Region","id") or k[-4:] == ("ActiveRegions","tag1","value","id"):
            print(k[-4],word(v))
        elif k == SESSION+("SessionData","BinaryData") and guid in (OLD,NEW,EXTRA):
            assert guid not in sessions
            sessions.append(guid)
            rows, buildings, festivals, ai, parts = [], Counter(), {}, [], Counter()
            for key, raw in records(bytes(v)):
                if key == WORK:
                    rows.append({})
                elif key[:4] == WORK:
                    field=key[4:]
                    if field[0] in EMPTY:
                        if len(field)>1 or raw:
                            parts[len(rows)//2,field[0]]+=1
                            print("workforce",guid,len(rows)//2,field,bytes(raw)[:32].hex() if raw else "-")
                    elif field in (("value","id"),("owner","value","id"),("AssociatedRegion","value","value","id")):
                        assert field not in rows[-1]
                        rows[-1][field]=word(raw)
                elif key[3:7]==OBJ and key[7:]==("guid",):
                    asset=struct.unpack("<I",raw)[0]
                    if asset in (1010517,101642,1010266,1010343,1010372,6121,101743):
                        buildings[key[2],asset]+=1
                elif key[-4:]==("ConstructionAI","Region","value","id"):
                    ai.append(word(raw))
                elif key[3:4]==("AreaFestivalManager",) and raw is not None:
                    field="/".join(key[4:])
                    if field in ("activeType/activeType","activeEffects/attr32768","isActive","EventStartTime","attractivenessBonus","poolVal","poolThreshold"):
                        row=festivals.setdefault(key[2],{})
                        val=struct.unpack("<f",raw)[0] if field.startswith("pool") else int.from_bytes(raw,"little")
                        if field=="activeEffects/attr32768":
                            row.setdefault(field,[]).append(val)
                        else:
                            assert field not in row
                            row[field]=val
            print("session",guid,"objects",dict(buildings),"construction IDs",ai)
            assert len(rows)%2==0
            pairs={}
            for n,(a,b) in enumerate(zip(rows[::2],rows[1::2]),1):
                owner=a["value","id"]
                assert owner==b["owner","value","id"] and owner not in pairs
                pairs[owner]=b.get(("AssociatedRegion","value","value","id"))
                if any(i==n for i,f in parts):
                    print("workforce row",n,"key",owner,"region",pairs[owner])
            print("workforce IDs",Counter(pairs.values()),"link fields",parts)
            for area,row in festivals.items():
                if row.get("isActive") or area=="AreaManager_10883" or (area,6121) in buildings:
                    print("festival",guid,area,row)
                    result[guid,area]=row
    assert sessions
    return result

if __name__=="__main__":
    if len(sys.argv)>1:
        for name in sys.argv[1:]:
            inspect("RegionalPack14/"+name)
    else:
        inspect("fixed-b2-live/again27.a7s")
        here=EXTRA,"AreaManager_10883"
        for name,position,bonus in [("c1natural",31,337),("reload",31,337),("c1quest",25,313),("c1stop",None,None)]:
            row=inspect("accept-c1/"+name+".a7s")[here]
            assert row.get("activeType/activeType")==position
            if position:
                assert row["isActive"] and row["attractivenessBonus"]==bonus and row["activeEffects/attr32768"]==[141896]
            else:
                assert not row.get("isActive") and not row.get("EventStartTime")
        print("Existing reader controls passed")
