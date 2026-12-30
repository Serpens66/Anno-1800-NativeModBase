"""Merge rules for Phoenix UI files that several mods replace (reference for the native module).

merge(base, [mod1, mod2, ...]) works in load order. A later mod wins a real conflict. Every conflict is reported.
Runs inside the anno-toolbox folder, see base.py."""
from base import *
import collections, struct
enc = phoenixwrite.encode_object
POOL, SOURCES = 'ca35751c', '6ab6e607'              # endpoints of bindings and tracks, and the objects they start from
SRC, DST, TRACK = 'SourcePropertyIndices', 'DestinationPropertyIndices', 'AnimatedPropertyIndex'
IDS = ('UniqueId', 'PropertyIdPath')
PATHS = ('3c00b2e0', '15a30137')                    # a path is one value, never merged element by element
class Unmergeable(Exception): pass

def fbytes(e):
    if e is None: return None
    return e['raw'] if 'raw' in e else e['head'] + b''.join(enc(o) + g for o, g in zip(e['objs'], e.get('gaps') or [b''] * len(e['objs'])))
def field(n, name):
    for e in n['fields']:
        if e['field']['name'] == name or e['field']['hash'] == name: return e
def slots(n):
    """The fields by layout position, None where absent."""
    bits = [(n['mask'][i // 8] >> (7 - i % 8)) & 1 for i in range(n['n'])]
    bits += [1] * (len(n['layout']) - n['n'])         # trailing fields are always present
    it = iter(n['fields']); return [next(it) if b else None for b in bits]
def put(n, i, e):
    s = slots(n); s[i] = e; n['fields'] = [x for x in s if x is not None]
    m = bytearray(n['mask'])
    if i < n['n']: m[i // 8] = m[i // 8] & ~(128 >> i % 8) | (0 if e is None else 128 >> i % 8)
    n['mask'] = bytes(m)
def setlist(e, objs):
    e['objs'] = objs; e.pop('raw', None); e.pop('head', None); e.pop('gaps', None)
    if objs: e['head'] = pe.leb128.encode(len(objs))
    else: e['raw'] = b'\0'
def u32s(raw):
    n, at = pe.leb128.decode(raw); return struct.unpack(f'<{n}I', raw[at:])
def join(keys): return b''.join(struct.pack('<I', len(k)) + k for k in keys)

class Doc:
    """A decoded file whose binding indices are replaced by the content they point to."""
    def __init__(s, data):
        s.d = phoenixread.load(data, S18); s.root = s.d.m_root; s.guids = dict(s.d.m_guid_of)
        p, q = field(s.root, POOL), field(s.root, SOURCES)
        s.pool = p['objs'] if p else []; s.sources = q['objs'] if q else []
        s.skeys = [enc(o) for o in s.sources]; s.keys = []; seen = collections.Counter()
        for o in s.pool:
            i = struct.unpack('<I', field(o, 'DataProviderIndex')['raw'])[0]
            if i >= len(s.sources): raise Unmergeable('source index out of range')
            k = join([fbytes(field(o, 'PropertyPath')), s.skeys[i]]); s.keys.append(k + struct.pack('<I', seen[k])); seen[k] += 1
        s.at = {k: i for i, k in enumerate(s.keys)}
        for n in pe.walk(s.root):
            for e in n['fields']:
                f = e['field']['name']
                if f in (SRC, DST): ix = u32s(e['raw'])
                elif f == TRACK: ix = struct.unpack('<I', e['raw'])
                else: continue
                if any(i >= len(s.keys) for i in ix): raise Unmergeable('endpoint index out of range')
                e['keys'] = [s.keys[i] for i in ix]; e['raw'] = join(e['keys'])
    def finish(s, others):
        """Turn the content back into indices. New endpoints are appended."""
        for n in list(pe.walk(s.root)):
            for e in n['fields']:
                if 'keys' not in e: continue
                ix = [s.index(k, others) for k in e.pop('keys')]
                e['raw'] = (b'' if e['field']['name'] == TRACK else pe.leb128.encode(len(ix))) + struct.pack(f'<{len(ix)}I', *ix)
        for h, objs in ((POOL, s.pool), (SOURCES, s.sources)):
            i = next((i for i, (_, f) in enumerate(s.root['layout']) if f['hash'] == h), None)
            if i is None:
                if objs: raise Unmergeable('no endpoint list')
                continue
            e = slots(s.root)[i]
            if objs and e is None: e = {'field': s.root['layout'][i][1], 'record': s.root['layout'][i][0]['hash'], 'objs': []}; put(s.root, i, e)
            if e is not None: setlist(e, objs)
        s.d.m_guid_of = s.guids
        return phoenixwrite.save(s.d)
    def index(s, k, others):
        if k in s.at: return s.at[k]
        o = next(x for x in others if k in x.at); n = o.pool[o.at[k]]
        i = struct.unpack('<I', field(n, 'DataProviderIndex')['raw'])[0]; sk = o.skeys[i]
        if sk not in s.skeys: s.skeys.append(sk); s.sources.append(o.sources[i])
        j = struct.pack('<I', s.skeys.index(sk))
        s.pool.append({**n, 'fields': [{**e, 'raw': j} if e['field']['name'] == 'DataProviderIndex' else e for e in n['fields']]})
        s.at[k] = len(s.keys); s.keys.append(k); return s.at[k]

def name_of(n, i=0):
    if n.get('guid'): return str(uuid.UUID(bytes_le=n['guid']))
    for q in IDS:
        e = field(n, q)
        if e: return e['raw'].hex()
    return S18.get(n['schema_type'], {}).get('name') or n['schema_type']
def is_binder(n): return field(n, DST) is not None
def keys_of(objs):
    """One key per element, None if the elements cannot be told apart."""
    out, seen = [], collections.Counter()
    for o in objs:
        e = next((e for e in (field(o, q) for q in IDS) if e), None)
        if o.get('guid'): k = b'g' + o['guid']
        elif is_binder(o):
            k = b'b' + enc(o); k += struct.pack('<I', seen[k]); seen[k[:-4]] += 1
        elif field(o, TRACK): k = b't' + struct.pack('<I', o['type']) + field(o, TRACK)['raw']
        elif e: k = b'i' + e['raw']
        else: return None
        out.append(k)
    return out if len(set(out)) == len(out) else None

def merge_object(o0, a, b, path, rep):
    """Bring the changes from o0 to b into a."""
    if a['type'] != b['type'] or a['type'] != o0['type'] or not (a['n'] == b['n'] == o0['n']) or \
       [f['hash'] for _, f in a['layout']] != [f['hash'] for _, f in b['layout']]:
        return 'replace'
    s0, sb = slots(o0), slots(b)
    for i, (_, f) in enumerate(a['layout']):
        if f['hash'] in (POOL, SOURCES): continue
        e0, ea, eb = s0[i], slots(a)[i], sb[i]; x0, xa, xb = fbytes(e0), fbytes(ea), fbytes(eb)
        if xb == x0 or xa == xb: continue
        if xa == x0: put(a, i, eb); continue
        where = path + '/' + (f['name'] or f['hash'])
        if f['code'] == '0x4201' and f['hash'] not in PATHS and None not in (ea, eb) and merge_list(e0, ea, eb, where, rep): continue
        rep.append(('value', where)); put(a, i, eb)

def merge_list(e0, ea, eb, path, rep):
    o0, oa, ob = (e['objs'] if e else [] for e in (e0, ea, eb)); k0, ka, kb = keys_of(o0), keys_of(oa), keys_of(ob)
    if None in (k0, ka, kb): return False
    d0, da, db = dict(zip(k0, o0)), dict(zip(ka, oa)), dict(zip(kb, ob)); res = list(ka)
    common = lambda ks: [k for k in ks if k in d0 and k in da and k in db]
    if common(kb) != common(k0):                      # the later mod sorted the elements anew
        if common(ka) not in (common(k0), common(kb)): rep.append(('order', path))
        it = iter(common(kb)); res = [next(it) if k in d0 and k in db else k for k in res]
    for k in k0:
        if k in db or k not in da: continue
        if enc(da[k]) == enc(d0[k]): res.remove(k)
        else: rep.append(('removed and changed', f'{path}[{name_of(da[k])}]'))
    for i, k in enumerate(kb):
        w = lambda: f'{path}[{name_of(db[k])}]'
        if k in da:
            if k not in d0:
                if enc(da[k]) != enc(db[k]): rep.append(('both added', w())); da[k] = db[k]
            elif enc(db[k]) != enc(d0[k]):
                if merge_object(d0[k], da[k], db[k], w(), rep) == 'replace':
                    if enc(da[k]) != enc(d0[k]): rep.append(('value', w()))
                    da[k] = db[k]
            continue
        if k in d0:
            if enc(db[k]) == enc(d0[k]): continue
            rep.append(('removed and changed', w()))
        at = next((res.index(p) + 1 for p in reversed(kb[:i]) if p in res), 0)
        while at < len(res) and res[at] not in d0 and res[at] not in db: at += 1   # behind additions of earlier mods
        res.insert(at, k); da[k] = db[k]
    # Both replaced the same binding: the later one wins, otherwise two bindings would write one target.
    dst = lambda ks: {x for k in ks for x in field(d0[k] if k in d0 else db[k] if k in db else da[k], DST)['keys']}
    lost = {x for k in k0 if k[:1] == b'b' and k not in ka and k not in db for x in dst([k])}
    if lost:
        new = dst(k for k in kb if k[:1] == b'b' and k not in d0) & lost
        for k in [k for k in ka if k[:1] == b'b' and k not in d0 and k not in db and dst([k]) & new]:
            res.remove(k); rep.append(('value', path + '[binding]'))
    setlist(ea, [da[k] for k in res]); return True

def inventory(root):
    g = {n['guid'] for n in pe.walk(root) if n.get('guid')}; c = field(root, 'CustomProperties')
    return g, {field(o, 'UniqueId')['raw'] for o in c['objs']} if c else set()
def targets(docs):
    """Endpoint content to (GUIDs, own property it starts from)."""
    out = {}
    for d in docs:
        for k, n in zip(d.keys, d.pool):
            if k in out: continue
            src = d.sources[struct.unpack('<I', field(n, 'DataProviderIndex')['raw'])[0]]
            refs = [r['raw'] for r in (field(x, 'DataProviderObject') for x in field(src, 'DataProviderPath')['objs']) if r]
            g = [r[5:21] for r in refs if len(r) == 21]; p = field(n, 'PropertyPath')['objs']
            out[k] = g, field(p[0], 'UniqueId')['raw'] if p and not g else None
    return out
def bindings(root):
    for n in pe.walk(root):
        for e in n['fields']:
            for o in e['objs']:
                ks = [k for f in o['fields'] if 'keys' in f for k in f['keys']]
                if ks: yield e, o, ks
def loose(root, gone, to):
    return {enc(o) for _, o, ks in bindings(root) if any(set(to[k][0]) & gone[0] or to[k][1] in gone[1] for k in ks)}

def merge_next(o, a, others, rep):
    """Bring the changes of the last mod b (against the original o) into a."""
    b = others[-1]
    for t, g in b.guids.items():
        if a.guids.setdefault(t, g) != g: raise Unmergeable(f'different format versions of type {t}')
    if o.d.m_data[:16] != a.d.m_data[:16] or a.d.m_data[:16] != b.d.m_data[:16] or a.root['guid'] != b.root['guid']: raise Unmergeable('different file headers')
    had = [inventory(x.root) for x in (o, a, b)]; to = targets((o, a, *others))   # a already uses endpoints that only the files of the mods before b describe
    union = [set().union(*(h[i] for h in had)) for i in (0, 1)]
    before = set().union(*(loose(x.root, [union[i] - h[i] for i in (0, 1)], to) for x, h in ((a, had[1]), (b, had[2]))))
    if merge_object(o.root, a.root, b.root, '', rep) == 'replace': raise Unmergeable('different root layouts')
    now = inventory(a.root); gone = [union[i] - now[i] for i in (0, 1)]
    drop = loose(a.root, gone, to) - before if any(gone) else set()
    if drop:                                          # one mod removed what the other one binds to
        rep.append(('binding to removed element', f'{len(drop)} dropped'))
        for n in list(pe.walk(a.root)):
            for e in n['fields']:
                if e['objs'] and any(enc(x) in drop for x in e['objs']): setlist(e, [x for x in e['objs'] if enc(x) not in drop])

def merge(base, mods):
    """(bytes, conflicts). bytes is None if the last mod's own file is already the right one."""
    todo = []
    for i, m in enumerate(mods):
        if m != base and m not in [x for _, x in todo]: todo.append((i, m))
    if not todo: return None, []
    rep, o, a, others = [], Doc(base), Doc(todo[0][1]), []
    for i, m in todo[1:]:
        b = Doc(m); others.append(b); r = []; merge_next(o, a, others, r); rep += [(i, *x) for x in r]
    out = a.finish(others) if others else todo[0][1]
    return (None if out == mods[-1] else out), rep
