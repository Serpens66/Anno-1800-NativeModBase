"""Read existing EnumLab Ubisoft fixtures. Requires the local FileDB reader and original lab saves."""
from collections import Counter
import hashlib
from pathlib import Path
import struct
import sys

if not __debug__:
    raise RuntimeError("Run without -O")
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "out"
sys.path.insert(0, str(ROOT.parents[1] / "Documentation/out/dlc-mine-followup-20261213"))
from inspect_save_slots import member, records

SESSION = ("MetaGameManager", "GameSessions", "tag1")
WORK = ("GameSessionManager", "WorkforceTransferManager", "ParticipantData", "tag1")
EMPTY = ("linkedAreas", "feedbackRoute", "feedbackShips", "pathEstimations")
OBJ = ("AreaObjectManager", "GameObject", "objects", "tag1")
TREES = ("GameSessionManager", "RegrowManager", "CreatedTreeMapSparse")
OLD, NEW, EXTRA = 180023, 180025, 1500009863

def word(v):
    return struct.unpack("<H", v)[0]

def snapshot(file):
    raw = (OUT / (file + ".a7s")).read_bytes()
    print(file, hashlib.sha256(raw).hexdigest())
    sessions, requirements = {}, Counter()
    groups = 0
    for k, v in records(member(raw, "data")):
        if k == SESSION:
            guid = ordinal = None
        elif k == SESSION + ("SessionDesc", "SessionGUID"):
            guid = struct.unpack("<I", v)[0]
        elif k == SESSION + ("SessionDesc", "MapGeneratorSettings", "region", "region"):
            ordinal = struct.unpack("<I", v)[0]
        elif k == SESSION + ("SessionData", "BinaryData"):
            assert guid and guid not in sessions
            sessions[guid] = ordinal, bytes(v)
        elif "ActiveRegions" in k:
            assert k[-2:] == ("tag1", "ActiveRegions") and v is None
            groups += 1
        elif k[-5:] == ("MetaConstructionAI", "UnlockHanlder", "Requirements", "tag1", "Region"):
            requirements[None] += 1
        elif k[-6:] == ("MetaConstructionAI", "UnlockHanlder", "Requirements", "tag1", "Region", "id"):
            requirements[None] -= 1
            requirements[word(v)] += 1
    print("  empty active lists", groups, "requirements", dict(requirements))
    return sessions, groups, requirements

def region(data, count, rid, ai):
    pairs, construction, rows = {}, [], []
    for k, v in records(data):
        if k == WORK:
            rows.append({})
        elif k[:4] == WORK:
            field = k[4:]
            assert field not in rows[-1]
            rows[-1][field] = bytes(v) if v is not None else None
        elif k[-2:] == ("ConstructionAI", "Region"):
            construction.append(None)
        elif k[-4:] == ("ConstructionAI", "Region", "value", "id"):
            assert construction[-1] is None
            construction[-1] = word(v)
    assert construction == ai, construction
    assert len(rows) == count * 2
    for key, body in zip(rows[::2], rows[1::2]):
        owner = word(key["value", "id"])
        assert owner == word(body["owner", "value", "id"]) and owner not in pairs
        for field in EMPTY:
            assert body[field,] == (b"" if field == "feedbackRoute" else None) and not any(k[0] == field and len(k)>1 for k in body)
        inner = ("AssociatedRegion", "value", "value")
        assert body[inner] is None
        actual = word(body[inner+("id",)]) if inner+("id",) in body else None
        assert actual == rid
        pairs[owner] = actual
    return pairs

def forest(data):
    # Decode the independent 16x16 pages directly in row order.
    cells, objects, seen = {}, {}, set()
    for k, v in records(data):
        if k == TREES + ("block",):
            x = y = 0
        elif k[:-1] == TREES + ("block",):
            if k[-1] == "x":
                x = word(v)
            elif k[-1] == "y":
                y = word(v)
            elif k[-1] == "values":
                assert len(v) == 256 and (x, y) not in seen and x%16 == y%16 == 0
                seen.add((x, y))
                for i, t in enumerate(v):
                    if t:
                        cells[x+i%16, y+i//16] = t
        elif k[3:7] == OBJ:
            tail = k[7:]
            if not tail:
                oid = guid = None
            elif tail == ("ID",):
                oid = struct.unpack("<Q", v)[0]
            elif tail == ("guid",):
                guid = struct.unpack("<I", v)[0]
            elif tail == ("Position",) and guid in (1010266, 1010298):
                a, _, b = struct.unpack("<fff", v)
                assert oid and oid not in objects
                objects[oid] = (k[2], guid, a, b)
    return cells, objects

def plots():
    before, buildings = forest(snapshot("fixed-live/cleared")[0][OLD][1])
    after, latter = forest(snapshot("fixed-live/absent")[0][OLD][1])
    assert buildings == latter and len(buildings) == 11
    final, _ = forest(snapshot("fixed-live/returned")[0][OLD][1])
    result = Counter()
    for (x, y), t in before.items():
        if t != 20:
            continue
        # These are geometric comparisons, not a reconstruction of placement logic.
        near = set()
        for area, guid, a, b in buildings.values():
            if (x + .5 - a)**2 + (y + .5 - b)**2 <= (9 if guid == 1010266 else 11)**2:
                near.add((area, guid))
        if after.get((x,y)) == 1:
            print("  changed", (x,y), sorted(near), "returned", final.get((x,y),0))
            result[tuple(sorted(near)), final.get((x,y),0)] += 1
    print("  plot transitions", result)
    assert result == {((("AreaManager_8578", 1010266),), 20): 11,
                      ((("AreaManager_8706", 1010266),), 1): 3}

def regions():
    groups = {}
    for folder, name, position, rid, twos in [
            ("fixed-b2-live", "assoc27", 31, 35, 0), ("fixed-b2-live", "again27", 31, 35, 0),
            ("fixed-b2-live", "hi6", 31, None, 1),
            ("accept-c1", "c1natural", 8, None, 3), ("accept-c1", "reload", 8, None, 3)]:
        sessions, active, req = snapshot(folder + "/" + name)
        assert sessions.keys() == {OLD, EXTRA} and sessions[EXTRA][0] == position
        print("  position",position,"explicit",rid)
        assert active == 4
        assert req[2] == twos and req[3] == req[4] == 3 and set(req) <= {None,2,3,4}
        groups[name] = (region(sessions[OLD][1], 34, 1, [1]*3),
                        region(sessions[EXTRA][1], 28, rid, []))
    assert groups["assoc27"] == groups["again27"]
    assert groups["c1natural"] == groups["reload"]
    assert groups["hi6"][1].keys() == groups["assoc27"][1].keys()

if __name__ == "__main__":
    plots()
    regions()
    print("B2 and B5 comparisons passed")
