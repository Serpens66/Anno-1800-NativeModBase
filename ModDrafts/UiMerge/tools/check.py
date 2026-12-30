"""Random check of uimerge.py on the game's own files: python check.py FILES.pkl SEED COUNT|PART/PARTS [DUMPFOLDER]
A and B are lists of edits. merge(A, B) must equal applying both lists to one tree. Same field in both must be reported."""
from uimerge import *
import pickle, random, copy
from concurrent.futures import ProcessPoolExecutor
from annotoolbox.uiengine import innerrefs
NUM = {'0x1000': 'f', '0x800': 'I', '0x1100': 'ff', '0x1200': 'fff'}
def write_case(folder, name, data, mods, out, rep):
    """For native/test.cpp: base, mods, result, conflict kinds."""
    kinds = rep if isinstance(rep, str) else ''.join(f'{i} {k}\n' for i, k, *_ in rep)
    Path(folder).mkdir(parents=True, exist_ok=True)
    (Path(folder) / (name + '.case')).write_bytes(b''.join(struct.pack('<I', len(x)) + x for x in (data, *mods, out, kinds.encode())))
def spots(root):
    out = []
    if not field(root, 'WidgetInstances'): return out
    for w in field(root, 'WidgetInstances')['objs']:
        for e in w['fields']:
            if e['field']['code'] in NUM and e['field']['name'] and 'raw' in e: out.append(('set', w['guid'], e['field']['name']))
    c = field(root, 'CustomProperties')
    for p in (c['objs'] if c else []):
        if field(p, 'DefaultValue') and 'raw' in field(p, 'DefaultValue') and field(p, 'DefaultValue')['raw'][:2] == b'\0\x08': out.append(('def', field(p, 'UniqueId')['raw'], ''))
    b = field(root, 'DataBinderInstances')
    out += [('unbind', i, '') for i in range(len(b['objs']) if b else 0) if is_binder(b['objs'][i]) and [enc(o) for o in b['objs']].count(enc(b['objs'][i])) == 1]   # equal copies cannot be told apart
    out += [('add', w['guid'], '') for w in field(root, 'WidgetInstances')['objs']]
    return out
def apply(root, edits, tag, orig, first):
    rng = random.Random(tag); b = field(root, 'DataBinderInstances')
    dead = [orig[i] for k, i, _ in edits if k == 'unbind']
    for kind, x, f in edits:
        if kind == 'set':
            e = field(next(w for w in field(root, 'WidgetInstances')['objs'] if w['guid'] == x), f)
            e['raw'] = struct.pack('<' + NUM[e['field']['code']], *[rng.randrange(1, 999) for _ in NUM[e['field']['code']]])
        elif kind == 'def': 
            p = next(p for p in field(root, 'CustomProperties')['objs'] if field(p, 'UniqueId')['raw'] == x); field(p, 'DefaultValue')['raw'] = b'\0\x08' + struct.pack('<I', rng.randrange(1, 9999))
        elif kind == 'add':                             # a copied element, and a binding that uses a new endpoint of its own
            l = field(root, 'WidgetInstances'); w = copy.deepcopy(first['w'][x])            # copied from the original, not from what A changed
            g = uuid.UUID(int=rng.getrandbits(128)).bytes_le; w['guid'] = g
            for n in pe.walk(w):
                if n is not w and n.get('guid'): n['guid'] = uuid.UUID(int=rng.getrandbits(128)).bytes_le
            setlist(l, l['objs'] + [w]); pool, src = field(root, POOL), field(root, SOURCES)
            if not orig or not is_binder(orig[0]) or not pool or not pool['objs']: continue
            s = next((s for s in first['s'] if len(field(s, 'DataProviderPath')['objs']) == 1 and len(field(field(s, 'DataProviderPath')['objs'][0], 'DataProviderObject')['raw']) == 21), None)
            if not s: continue
            s = copy.deepcopy(s); r = field(field(s, 'DataProviderPath')['objs'][0], 'DataProviderObject'); r['raw'] = r['raw'][:5] + g
            setlist(src, src['objs'] + [s]); p = copy.deepcopy(pool['objs'][0]); field(p, 'DataProviderIndex')['raw'] = struct.pack('<I', len(src['objs']) - 1)
            setlist(pool, pool['objs'] + [p]); n = copy.deepcopy(first['b']); field(n, DST)['raw'] = b'\1' + struct.pack('<I', len(pool['objs']) - 1); setlist(b, b['objs'] + [n])
    if dead: setlist(b, [o for o in b['objs'] if id(o) not in {id(q) for q in dead}])
def build(data, *lists):
    d = phoenixread.load(data, S18); b = field(d.m_root, 'DataBinderInstances'); orig = list(b['objs']) if b else []
    first = {'w': {w['guid']: copy.deepcopy(w) for w in field(d.m_root, 'WidgetInstances')['objs']}, 'b': copy.deepcopy(orig[0]) if orig else None,
             's': list(field(d.m_root, SOURCES)['objs']) if field(d.m_root, SOURCES) else []}
    for tag, edits in lists: apply(d.m_root, edits, tag, orig, first)
    return phoenixwrite.save(d)
def content(data):
    """The file with indices resolved and unused endpoints ignored."""
    d = Doc(data); return [fbytes(e) for e in d.root['fields'] if e['field']['hash'] not in (POOL, SOURCES)]
def one(job):
    name, data, seed, dump = job; rng = random.Random(f'{name}{seed}'); C = collections.Counter(); bad = []
    s = spots(phoenixread.load(data, S18).m_root); rng.shuffle(s); n = min(6, len(s) // 2)
    if not n: return C, bad
    A, B = s[:n], s[n:2 * n]; a, b = build(data, ('A', A)), build(data, ('B', B)); C['files'] += 1
    out, rep = merge(data, [a, b]); out = out or b; want = build(data, ('A', A), ('B', B))
    if rep: bad.append((name, 'false conflict', rep[:2]))
    if content(out) != content(want): bad.append((name, 'differs'))
    back, rep = merge(data, [b, a])
    if rep or collections.Counter(map(len, content(back or a))) != collections.Counter(map(len, content(want))): bad.append((name, 'other order'))
    new = innerrefs.introduced(innerrefs.check(phoenixread.load(out, S18).m_root), innerrefs.check(phoenixread.load(want, S18).m_root))
    if new: bad.append((name, 'broken references', str(new)[:200]))
    v = [x for x in A if x[0] == 'set']
    if v:                                               # both change the same value
        c = build(data, ('C', [v[0]])); out2, rep = merge(data, [a, c]); C['conflicts'] += 1
        if a != c and [x[1] for x in rep] != ['value']: bad.append((name, 'conflict not reported', rep))
    m = min(4, len(s) // 3)
    if m:                                               # three mods, the later ones meet endpoints that the earlier ones brought
        lists = [(t, s[i * m:(i + 1) * m]) for i, t in enumerate('ABD')]; three = [build(data, l) for l in lists]; C['three'] += 1
        out3, rep3 = merge(data, three); out3 = out3 or three[-1]
        if rep3: bad.append((name, 'false conflict of three', rep3[:2]))
        if content(out3) != content(build(data, *lists)): bad.append((name, 'three differ'))
        if dump: write_case(dump, name + '_t', data, three, out3, [])
    if dump:
        write_case(dump, name, data, [a, b], out, [])
        if v: write_case(dump, name + '_c', data, [a, c], out2 or c, rep)
    return C, bad
if __name__ == '__main__':
    U = pickle.load(open(sys.argv[1], 'rb')); seed, part = sys.argv[2], sys.argv[3].split('/'); dump = sys.argv[4] if len(sys.argv) > 4 else None
    U = {k: v for k, v in U.items() if v[:5] in (b'PHXWI', b'PHXSC')}; names = random.Random(seed).sample(sorted(U), len(U))
    names = names[int(part[0])::int(part[1])] if len(part) > 1 else names[:int(part[0])]
    C, bad = collections.Counter(), []
    with ProcessPoolExecutor(6) as ex:
        for c, b in ex.map(one, [(n, U[n], seed, dump) for n in names], chunksize=8): C += c; bad += b
    print(dict(C), 'problems', len(bad), collections.Counter(x[1] for x in bad)); [print(x) for x in bad[:8]]
