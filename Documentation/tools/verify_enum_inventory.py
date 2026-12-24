"""Read-only comparison of the 12 candidate enum categories on both original PEs.

Run python -B tools/verify_enum_inventory.py [--json] from Native/Documentation.
Requires pefile and configured vanillaPath, gamePath and nativeReferences.steamExe.
Output goes to stdout. No original code is run. The same pinned extraction is
compared with both images, not presented as an independent Steam extraction.

A native ordinal here is an index in a completely matched pointer table.
A matching WORD sequence is a candidate only, never by itself proof of a save
codec. Absence means no such sequence in the scanned ranges. Other encodings,
references, count checks and actual runtime consumers need separate audits.
"""

import argparse
import hashlib
import json
import re
import struct
import sys
import xml.etree.ElementTree as ET

import pefile

from workspace_paths import DOC, configured_path

CATEGORIES = (
    "UniqueType", "Region", "ItemAllocation", "ParticipantID", "FreeAreaType",
    "SocketScopeRadiusOverlapCategory", "SocketExclusiveGroup", "AttackType",
    "AttackableType", "FestivalType", "DifficultyCategory", "GenericPopup",
)
PROFILES = {
    "ubisoft-34203": "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535",
    "steam-34201": "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7",
}
INVENTORY = DOC / "reference/enum-category-inventory-20261215.json"
# Pin the historical evidence independent of checkout line endings.
INVENTORY_DIGEST = "e4ccf441a4a0129630354048191d26dd7729b51a568120cbce578c9b2ed6b34a"
# Observed complete aligned sequences in both pinned images. No inference
# about aliases, byte/DWORD encodings or persistent IDs for the other six.
WORD_MATCHES = {"Region", "ParticipantID", "UniqueType", "AttackableType",
                "FestivalType", "GenericPopup"}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_hash(path, expected):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    require(digest.hexdigest() == expected, f"{path.name} SHA-256 mismatch; expected {expected}")


def bindings(schema):
    result = {name: [] for name in CATEGORIES}

    def visit(node, path):
        if node.tag in ("Property", "ValueDefinition"):
            path = (*path, node.findtext("Name"))
        for child in node:
            if child.tag in ("DataSet", "InnerDataSet") and child.text in result:
                result[child.text].append({"path": "/".join(path), "type": node.findtext("DataType"),
                                           "binding": child.tag})
            visit(child, path)

    visit(schema, ())
    return result


def compare_category(dataset, uses, reference):
    name = reference["name"]
    items = dataset.findall("Items/Item")
    names = [item.findtext("Name") for item in items]
    ids = [item.findtext("Id") for item in items]
    require(dataset.findtext("Name") == name and dataset.findtext("Id") == reference["datasetId"],
            f"{name}: dataset identity mismatch")
    require(len(items) == reference["entryCount"], f"{name}: unexpected count")
    require(all(names) and len(set(names)) == len(items), f"{name}: missing or duplicate name")
    require(all(value and value.isdecimal() for value in ids), f"{name}: invalid XML ID")
    values = list(map(int, ids))
    require(len(set(values)) == len(values) and 0 <= min(values) <= max(values) < 65535,
            f"{name}: duplicate, reserved or oversized XML ID")
    require(min(values) == reference["minEntryId"] and max(values) == reference["maxEntryId"]
            and (values == list(range(len(items)))) == reference["idEqualsPosition"],
            f"{name}: XML ID summary mismatch")
    reserved = [{"name": n, "id": v} for n, v in zip(names, ids) if re.fullmatch(r"Mod[0-9]+", n)]
    require(reserved == reference["reservedNameCandidates"], f"{name}: Mod slots changed")
    require(uses == reference["schemaUses"], f"{name}: schema bindings changed")
    return {"datasetId": int(reference["datasetId"]), "bindings": uses,
            "entries": [{"ordinal": i, "name": n, "xmlId": values[i]} for i, n in enumerate(names)]}


def read_inventory():
    inventory = json.loads(INVENTORY.read_text(encoding="utf-8-sig"))
    canonical = json.dumps(inventory, sort_keys=True, separators=(",", ":")).encode()
    require(hashlib.sha256(canonical).hexdigest() == INVENTORY_DIGEST, "historical inventory changed")
    folder = configured_path("vanillaPath") / "data/config/export/main/asset"
    # The receipt has summaries and reserved names only. Its full source hashes
    # cover the other names and interior IDs, including pure order changes.
    for filename, digest in inventory["sourceHashes"].items():
        verify_hash(folder / filename, digest)
    datasets = ET.parse(folder / "datasets.xml")
    uses = bindings(ET.parse(folder / "properties-toolone.xml").getroot())
    categories = {}
    for name in CATEGORIES:
        refs = [row for row in inventory["categories"] if row["name"] == name]
        matches = datasets.findall(f".//DataSet[Name='{name}']")
        require(len(refs) == len(matches) == 1, f"{name}: missing or ambiguous dataset")
        categories[name] = compare_category(matches[0], uses[name], refs[0])
    return categories, inventory["sourceHashes"]


def occurrences(sections, pattern, alignment):
    for rva, data in sections:
        pos = data.find(pattern)
        while pos != -1:
            if (rva + pos) % alignment == 0:
                yield rva + pos
            pos = data.find(pattern, pos + 1)


def matches_at(sections, rva, pattern):
    return any(0 <= rva - start <= len(data) - len(pattern)
               and data.startswith(pattern, rva - start) for start, data in sections)


def find_tables(sections, image_base, entries):
    strings = [row["name"].encode("ascii") + b"\0" for row in entries]
    # An interior anchor is less common than None or Mod1. Validate every
    # pointed-to string, allowing pooled suffixes and repeated string copies.
    anchor = max(range(len(strings)), key=lambda index: len(strings[index]))
    hits = set()
    for string_rva in occurrences(sections, strings[anchor], 1):
        pointer = struct.pack("<Q", image_base + string_rva)
        for anchor_rva in occurrences(sections, pointer, 8):
            start = anchor_rva - anchor * 8
            for section, data in sections:
                offset = start - section
                if not 0 <= offset <= len(data) - 8 * len(entries):
                    continue
                addresses = struct.unpack_from(f"<{len(entries)}Q", data, offset)
                if all(matches_at(sections, ptr - image_base, expected)
                       for ptr, expected in zip(addresses, strings)):
                    hits.add(start)
    words = struct.pack(f"<{len(entries)}H", *(row["xmlId"] for row in entries))
    return sorted(hits), list(occurrences(sections, words, 2))


def verify_tables(profile, name, hits, words):
    label = f"{profile}/{name}"
    require(len(hits) == 1, f"{label}: expected one complete name table, got {list(map(hex, hits))}")
    require(len(words) == int(name in WORD_MATCHES),
            f"{label}: unexpected matching WORD sequences {list(map(hex, words))}")
    return {"namePointersRva": hex(hits[0]), "wordSequenceRvas": list(map(hex, words))}


def audit_image(profile, path, categories):
    digest = PROFILES[profile]
    verify_hash(path, digest)
    with pefile.PE(str(path), fast_load=True) as pe:
        require(pe.FILE_HEADER.Machine == 0x8664 and pe.OPTIONAL_HEADER.Magic == 0x20B,
                f"{profile}: expected x64 PE32+")
        # Section names differ across the two profiles. Search readable,
        # non-executable, file-backed section data, excluding raw alignment padding.
        sections = [(s.VirtualAddress, s.get_data()[:s.Misc_VirtualSize]) for s in pe.sections
                    if s.Characteristics & 0x60000000 == 0x40000000 and s.SizeOfRawData]
        image_base = pe.OPTIONAL_HEADER.ImageBase
        tables = {name: verify_tables(profile, name, *find_tables(sections, image_base, row["entries"]))
                  for name, row in categories.items()}
    return {"sha256": digest, "imageBase": hex(image_base), "tables": tables}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="include all XML rows, bindings and table RVAs")
    args = parser.parse_args()
    categories, sources = read_inventory()
    paths = {"ubisoft-34203": configured_path("gamePath") / "Bin/Win64/Anno1800.exe",
             "steam-34201": configured_path("nativeReferences.steamExe")}
    profiles = {key: audit_image(key, path, categories) for key, path in paths.items()}
    if args.json:
        print(json.dumps({"schemaVersion": 1, "evidence": "static XML and PE bytes only",
                          "scope": "readable non-executable sections; WORD matches do not establish codecs",
                          "sourceHashes": sources, "categories": categories, "profiles": profiles}, indent=2))
    else:
        print("Verified original XML sources and both EXE hashes. RVAs show name pointers / WORD candidates.")
        print(f"{'Category':34} rows uses  {'Ubisoft':22} Steam")
        for name, row in categories.items():
            cells = []
            for profile in profiles.values():
                t = profile["tables"][name]
                cells.append(f"{t['namePointersRva']} / {','.join(t['wordSequenceRvas']) or '-'}")
            print(f"{name:34} {len(row['entries']):4} {len(row['bindings']):4}  {cells[0]:22} {cells[1]}")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, ET.ParseError, pefile.PEFormatError) as error:
        sys.exit(f"Inventory rejected: {error}")
