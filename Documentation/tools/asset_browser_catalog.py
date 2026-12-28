"""Read the curated Native catalogue without transferring labels between builds."""
import re

import native_contracts

BASE = 0x140000000
VA = re.compile(r'\b0x1[0-9a-f]{8}\b', re.I)


def load():
    if native_contracts.DEFAULT_CONTRACTS.is_file():
        return native_contracts.load_contracts()
    return {}


def address(row):
    return BASE + int(row['rva'], 16)


def lookup(data, term):
    """Match exact VAs/RVAs or literal names and summaries, preferring exact names."""
    functions = data.get('functions', [])
    if re.fullmatch(r'0x[0-9a-f]+', term, re.I):
        value = int(term, 16)
        return [row for row in functions if value in (address(row), address(row) - BASE)]
    needle = term.casefold()
    rows = [row for row in functions if needle in row['name'].casefold()
            or needle in row.get('summary', '').casefold()]
    return sorted(rows, key=lambda row: (row['name'].casefold() != needle,
                                         needle not in row['name'].casefold()))


def named_va(data, term):
    matches = [row for row in data.get('functions', []) if row['name'].casefold() == term.casefold()]
    if len(matches) == 1:
        return hex(address(matches[0]))
    return None


def mentioned(data, values, output):
    # An address coincidence is only a catalogue lookup, never a new call edge.
    functions = {address(row): row for row in data.get('functions', [])}
    addresses = dict.fromkeys(int(item, 16) for item in VA.findall(' '.join(values) + '\n' + output))
    return [functions[va] for va in addresses if va in functions]


def reference_pairs(fixture, profile, values):
    """Report audited pairs separately from the matcher's current candidate ranking."""
    if not fixture.is_file():
        return []
    column = 0 if profile == 'ubisoft' else 1
    wanted = {value.lower() for value in values}
    lines = []
    for index, line in enumerate(fixture.read_text('utf-8').splitlines(), 1):
        pair = line.split()
        if len(pair) >= 2 and pair[column].lower() in wanted:
            lines.append(f'  row {index}: Ubisoft {pair[0]} <-> Steam {pair[1]}')
    return lines


def show(data, rows, limit):
    if not rows:
        return False
    print(f"[Native Ubisoft contracts | SHA-256 {data['binaryHash']} | {len(rows)} matches]")
    functions = {int(row['rva'], 16): row['name'] for row in data['functions']}
    for row in rows[:limit]:
        rva = int(row['rva'], 16)
        source = row['source']
        if source.startswith('../'):
            source = 'Documentation/reverse-engineering/' + source[3:]
        print(f"  {address(row):#x} {row['name']} [{row['confidence']}] {source}")
        print('    ' + row.get('summary', '')[:220])
        links = []
        for edge in data.get('edges', []):
            src, dst = int(edge['fromRva'], 16), int(edge['toRva'], 16)
            if rva in (src, dst):
                other, arrow = (dst, '->') if src == rva else (src, '<-')
                links.append(f"{arrow} {edge['kind']} {functions.get(other, hex(BASE + other))}")
        for link in links[:3]:
            print('    ' + link)
        if len(links) > 3:
            print(f"    ... {len(links) - 3} more via native_contracts.py edges {row['rva']}")
    return True
