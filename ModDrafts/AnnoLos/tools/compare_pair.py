"""Compare complete local snapshots from one fresh battle per peer. Never resync by dropping records."""
from pathlib import Path
import struct
import sys
import collections

header = struct.Struct('<4sIII')
row = struct.Struct('<IIQQII')
limit = 262144

def decode(blob):
    magic, version, count, pid = header.unpack_from(blob)
    if magic != b'LOS2' or version != 1 or not pid or not 0 < count <= limit:
        raise ValueError('missing, empty, overflowed or incompatible trace')
    if len(blob) != header.size + limit * row.size:
        raise ValueError('incomplete file')
    result = []
    for i in range(count):
        published, step, owner, target, kind, value = row.unpack_from(blob, header.size+i*row.size)
        if published != i+1 or not owner or not target or not 1 <= kind <= 6:
            raise ValueError(f'uncommitted or invalid row {i}')
        if kind == 1 and ((13*owner+step) & 0xffffffff) % 12:
            raise ValueError(f'invalid primary scheduling index at {i}')
        result.append((step, owner, target, kind, value))
    return result

def compare(a, b):
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f'first mismatch at {i}, last shared {a[i-1] if i else None}, host {x}, client {y}'
    if len(a) != len(b):
        return f'common prefix only, lengths {len(a)}, {len(b)}'
    return None

if __name__ == '__main__':
    a,b = [decode(Path(p).read_bytes()) for p in sys.argv[1:]]
    print('host events', collections.Counter(r[3] for r in a))
    print('client events', collections.Counter(r[3] for r in b))
    diff = compare(a,b)
    if diff:
        sys.exit(diff)
    print('Equal observed sequence only. Verify common game, interval, step context and game sync logs separately.')
