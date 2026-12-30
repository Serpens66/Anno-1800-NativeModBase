"""Read only archived EnumLab fixtures. No profile discovery, extraction or installation."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess
import sys

if not __debug__:
    raise RuntimeError("Run without -O")
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1] / "out"
sys.path.insert(0, str(ROOT / "D123/fixtures"))
from tracker import member, records, unwrap, read_record, parse_header

FIXED = ("fixed-live", "fixed-b2-live", "accept-c1", "C23/live", "C45/core", "D123/core")
EARLY = ("b1-live", "b3-live", "b5-live", "b6-live", "b7-live")
SESSION = ("MetaGameManager", "GameSessions", "tag1")
SETUP = ("CorporationProfile", "GameSetup")
FIELD = ("MetaGameManager", "NativeModBase")


def inspect(raw, early, codecs):
    header = member(raw, "header")
    flags, tracked = parse_header(records(header))
    dlc, mods, setup = [], [], []
    count = None
    for key, value in records(header):
        if value is None:
            continue
        if key == SETUP + ("ActiveDLCs", "DLC"):
            dlc.append(int.from_bytes(value, "little"))
        elif key == SETUP + ("ActiveDLCs", "count"):
            count = int.from_bytes(value, "little")
        elif key == SETUP + ("ActiveLocalMods", "ModId"):
            mods.append(bytes(value))
        elif key[:2] == ("CorporationProfile", "Difficulty") and key[2].startswith("Setup"):
            setup.append((key, bytes(value)))
    assert count in (None, len(dlc)) and len(set(dlc)) == len(dlc)
    fields, regions, unique, trees, festivals, quests = [], [], set(), Counter(), set(), set()
    sessions = sockets = attacks = hp = stadium = 0
    popups = []
    for key, value in records(member(raw, "data")):
        if value is None:
            continue
        if key == FIELD:
            fields.append(bytes(value))
        elif key[-3:] == ("Type", "value", "id") and "MetaUniqueBuildingHandler" in key:
            assert len(value) == 2
            unique.add(int.from_bytes(value, "little"))
        elif key[-2:] == ("PopupType", "id") and "ActionByID" in key:
            assert len(value) == 2
            popups.append(int.from_bytes(value, "little"))
        elif key[-1] == "questGUID" and "QuestManager" in key:
            quests.add(int.from_bytes(value, "little"))
        elif key == SESSION + ("SessionDesc", "MapGeneratorSettings", "region", "region"):
            regions.append(int.from_bytes(value, "little"))
        elif key == SESSION + ("SessionData", "BinaryData"):
            sessions += 1
            for path, data in records(bytes(value)):
                if data is None:
                    continue
                if path[-3:] == ("objects", "tag1", "guid") and int.from_bytes(data, "little") == 6121:
                    stadium += 1
                elif path[-3:] == ("CreatedTreeMapSparse", "block", "values"):
                    assert len(data) == 256
                    trees.update(data)
                elif path[-2:] == ("activeType", "activeType") and "AreaFestivalManager" in path:
                    festivals.add(int.from_bytes(data, "little"))
                elif path[-2:] == ("Attacker", "AutoAttackID"):
                    attacks += 1
                elif path[-2:] == ("Attackable", "HitPoints"):
                    hp += 1
                elif path[-1] == "GUID" and "SocketContainer" in path and "ItemReference" in path:
                    sockets += 1
    assert len(fields) <= 1 and sessions
    body = unwrap(fields[0]) if fields else None
    kind = body[:4].hex() if body else "other" if fields else "absent"
    if body and body[:4] in (b"NEET", b"NEEM", b"NEEC"):
        bits, choices, menus = read_record(body)
        kind = body[:4].decode()
        assert len(choices) <= 66 and len(menus) <= 384
    elif body:
        if not early or body[:4] != b"NEE\x00":
            raise ValueError(f"unrecognized record {kind}")
        kind = "historical"
    for codec in codecs:
        if not body:
            continue
        def replay(data, expected):
            proc = subprocess.run([codec], input=data, capture_output=True)
            assert proc.returncode == expected and proc.stdout == (data if not expected else b"")
        replay(body, 4 if kind == "historical" else 0)
        if kind != "historical":
            replay(body[:-1] + bytes([body[-1] ^ 1]), 4)
    return dict(stadium=stadium, dlc=sorted(dlc), local_mod_count=len(mods), difficulty_fields=len(setup),
                vanilla_flags=sum(map(len, flags)), tracked=sum(bool(x) for x in tracked),
                popups=popups, attacks=attacks, hp=hp, sessions=sessions, regions=regions, unique=sorted(unique), festivals=sorted(festivals),
                tree_types=sorted(trees), sockets=sockets, quests=len(quests), kind=kind,
                record_hash=hashlib.sha256(body).hexdigest() if body else None)


def main():
    from argparse import ArgumentParser
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--controls", action="store_true", help="Use additional offline SP reference archives only")
    parser.add_argument("--codec", action="append", type=Path, default=[], help="Path to EnumLabRecord.exe")
    args = parser.parse_args()
    seen, errors = set(), 0
    folders = {name: ROOT / name for name in FIXED + EARLY}
    if args.controls:
        folders = {"pirate": ROOT.parents[2] / "Documentation/out/pirate-bug-followup-20261213",
                   "chain": ROOT.parents[1] / "FixLab/out/bug26"}
    for folder, source in folders.items():
        base = source.resolve(strict=True)
        assert base.is_relative_to(ROOT.parents[2].resolve())
        scanned = 0
        for path in sorted(base.glob("*.a7s")):
            if folder == "chain" and path.stem not in ("Off", "On", "Passive", "Plans", "Vanilla AI attacks",
                                                         "Bugreport ChainBuff 2", "Bugreport-ChainBuff"):
                continue
            assert path.resolve().parent == base
            scanned += 1
            raw = path.read_bytes()
            digest = hashlib.sha256(raw).hexdigest()
            if digest in seen:
                continue
            seen.add(digest)
            try:
                row = inspect(raw, folder in EARLY, args.codec)
                print(json.dumps(dict(source=folder, file=path.name, digest=digest, **row)), flush=True)
            except Exception as exc:
                errors += 1
                print(folder, path.name, type(exc).__name__, str(exc)[:100], file=sys.stderr, flush=True)
        if not scanned:
            raise RuntimeError(f"No fixtures in {folder}")
    if errors or not seen:
        raise SystemExit(f"{errors} failed out of {len(seen)} distinct fixtures")


if __name__ == "__main__":
    main()
