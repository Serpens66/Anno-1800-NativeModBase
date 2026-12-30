"""Check the regular fixed-slot contract in a Native source checkout (Python 3.10+)."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[3]
HOST = ROOT / "NativeModBase"
MODULE = ROOT / "NativeEnumExtensions"

# Host Range -> public category, SDK count stem, capability stem.
# Keep the actual numbers in the SDK and the independent expectations in the tests.
FIELDS = {
    "unique": ("UniqueType and ModuleParentType", "UNIQUE", "UNIQUE_TYPES"),
    "exclusive": ("SocketExclusiveGroup", "EXCLUSIVE", "SOCKETS"),
    "overlap": ("SocketScopeRadiusOverlapCategory", "OVERLAP", "SOCKETS"),
    "trees": ("FreeAreaType", "TREE", "TREES"),
    "items": ("ItemAllocation", "ITEM", "ITEMS"),
    "regions": ("Region", "REGION", "REGION_MENUS"),
    "festivals": ("FestivalType", "FESTIVAL", "FESTIVALS"),
    "popups": ("GenericPopup", "POPUP", "POPUPS"),
    "difficulty": ("DifficultyCategory", "DIFFICULTY", "DIFFICULTY"),
    "attacks": ("AttackType", "ATTACK", "BATTLE"),
    "attackables": ("AttackableType", "ATTACKABLE", "BATTLE"),
    "questCategories": ("QuestCategory", "QUEST_CATEGORY", "QUESTS"),
    "trackerCategories": ("QuestTrackerCategory", "TRACKER_CATEGORY", "QUESTS"),
    "bookCategories": ("QuestBookCategory", "BOOK_CATEGORY", "QUESTS"),
}


def read(path):
    return path.read_text(encoding="utf-8-sig")


def one(pattern, text, label):
    matches = re.findall(pattern, text, re.M)
    if len(matches) != 1:
        raise ValueError(f"{label}: expected one match, found {len(matches)}")
    return matches[0]


def check(actual, expected, label):
    if actual != expected:
        raise ValueError(f"{label}: got {actual!a}, expected {expected!a}")


def table(filename, header):
    lines = read(MODULE / filename).splitlines()
    start = lines.index(one(r"^\| " + re.escape(header) + r" \|.*", "\n".join(lines), filename))
    rows = []
    for line in lines[start + 2:]:
        if not line.startswith("|"):
            break
        rows.append([s.strip() for s in line.strip("|").split("|")])
    check(len(rows), len(FIELDS), filename)
    return rows


def indexed(rows, column):
    result = {row[column].replace(" / ", " and "): row for row in rows}
    check(sorted(result), sorted(f[0] for f in FIELDS.values()), "category names")
    return result


def verify():
    slots = read(HOST / "fixed_enum_slots.h")
    sdk = "\n".join(read(HOST / name) for name in
                    ("unique_types_api.h", "enum_archive_api.h", "module_parent_api.h"))
    consumer = read(MODULE / "NativeEnumExtensions.cpp")
    cmake = read(MODULE / "CMakeLists.txt")
    check(one(r"add_library\(\s*NativeEnumExtensions\s+MODULE\s+([^)]+)\)", cmake, "module").strip(),
          "NativeEnumExtensions.cpp", "module translation unit")
    if re.search(r"(?:target_link_libraries|target_sources)\(\s*NativeEnumExtensions\s+"
                 r"[^)]*(?:EnumRegistration|registration\.cpp|directory\.cpp)", cmake, re.I):
        raise ValueError("historical test sources linked to module")

    guide = indexed(table("modding.md", "Goal"), 1)
    overview = indexed(table("README.md", "Category"), 0)
    acceptance = []
    for row in table("acceptance.md", "Package and fixed XML range"):
        _, label = row[0].split(" ", 1)
        name, span = label.rsplit(" ", 1)
        acceptance.append([name, span, row[1]])
    matrix = indexed(acceptance, 0)
    check(sorted(re.findall(r"^inline constexpr Range (\w+)", slots, re.M)), sorted(FIELDS),
          "fixed slot catalogue")
    count_names = [field[1] for field in FIELDS.values()]
    check(sorted(re.findall(r"^#define NMB_FIXED_(\w+)_COUNT\b", sdk, re.M)), sorted(count_names),
          "SDK counts")

    unique = read(HOST / "unique_types.h")
    stock = one(r"uint16_t ids\[\]\{([\d,\s]+)\}", unique, "stock Unique IDs")
    ids = list(map(int, stock.split(",")))
    # The array includes two old demo entries beyond baseCount. The fixed path
    # numbers from the end of stock, while the historical path skipped the demo.
    base = int(one(r"uint16_t baseCount\s*=\s*(\d+)", unique, "stock count"))
    starts = {"unique": ids[base - 1] + 1}
    fixture = read(MODULE / "descriptor_test.cpp")
    for key in ("Region", "Festival", "Popup"):
        starts[key.lower() + "s"] = int(one(rf"first{key}Id\s*=\s*(\d+);", slots, key))
        check(int(one(rf"first{key}Id\s*==\s*(\d+)", fixture, key)), starts[key.lower() + "s"], key + " ID fixture")
    for key, (name, stem, group) in FIELDS.items():
        macro = f"NMB_FIXED_{stem}_COUNT"
        count = int(one(rf"^#define {macro}\s+(\d+)u$", sdk, name))
        low, ordinal = map(int, one(rf"Range {key}\s*\{{\s*(\d+),\s*(\d+),\s*{macro}\s*\}};", slots, name))
        high = low + count - 1
        if min(low, count) < 1:
            raise ValueError(f"{name}: empty or unnumbered range")
        sample = one(rf"check\(\s*{key},\s*(\d+),\s*(\d+),\s*(\d+)\)", fixture, name + " fixture")
        check(list(map(int, sample)), [low, high, ordinal], name + " descriptor_test.cpp")
        if key == "difficulty":
            width = one(r"using DifficultyChoices=.*>,\s*(\d+)>;", read(MODULE / "fixed_region_menus.h"), name)
        else:
            width = one(rf"{macro}\s*==\s*(\d+)", consumer, name)
        check(int(width), count, name + " consumer")
        capability = one(rf'^#define NMB_CAP_FIXED_{group}\s+"([^"]+)"', sdk, group)
        expected = [capability]
        if key == "unique":
            check(ordinal, base, "UniqueType stock count")
            expected.append(one(r'^#define NMB_CAP_MODULE_PARENT\s+"([^"]+)"', sdk, name))
        check(re.findall(r"`([^`]+)`", guide[name][4]), expected, name + " capabilities")
        span = f"Mod{low}–Mod{high}"
        check(guide[name][2:4], [span, f"{count:,}"], name + " modding.md")
        check(overview[name][1], span, name + " README.md")
        positions = [f"{ordinal}–{ordinal + count - 1}"]
        if key in starts:
            positions.append(f"{starts[key]}–{starts[key] + count - 1}")
        check(re.findall(r"\d+–\d+", overview[name][2]), positions, name + " positions and IDs")
        check(matrix[name][1:3], [f"Mod{low}–{high}", f"Mod{high + 1}"], name + " acceptance.md")


if __name__ == "__main__":
    try:
        verify()
    except (OSError, ValueError, IndexError) as error:
        sys.exit(f"fixed-slot check failed: {error}")
    print(f"PASS: {len(FIELDS)} regular fixed ranges, SDK, consumer, public tables and descriptor fixtures")
