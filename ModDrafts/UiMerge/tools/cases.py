"""Named conflict cases and the real drafts: python cases.py FILES.pkl MODDRAFTS [DUMPFOLDER]"""
from check import *
U = pickle.load(open(sys.argv[1], 'rb')); drafts = Path(sys.argv[2]); dump = Path(sys.argv[3]) if len(sys.argv) > 3 else None
BAR = 'eff2372a-9b6d-44c8-8b18-fb143d7f338f'; V = U[BAR]; ok = True
def edit(*fs, data=V):
    d = phoenixread.load(data, S18); [f(d.m_root) for f in fs]; return phoenixwrite.save(d)
W = lambda r: field(r, 'WidgetInstances'); B = lambda r: field(r, 'DataBinderInstances')
named = lambda r, n: next(o for o in W(r)['objs'] if pe.object_name(o) == n)
def setf(n, f, v): return lambda r: field(named(r, n), f).__setitem__('raw', v)
def remove(n): return lambda r: setlist(W(r), [o for o in W(r)['objs'] if pe.object_name(o) != n])
def expect(what, data, mods, kinds, test=lambda r, out: True, base_errors=None):
    global ok
    try: out, rep = merge(data, mods)
    except Unmergeable as e: out, rep = 'unmergeable', [(0, 'unmergeable', str(e))]
    final = mods[-1] if out is None else out; got = [x[1] for x in rep]
    good = got == kinds and (out == 'unmergeable' or test(phoenixread.load(final, S18).m_root, final))
    if out != 'unmergeable':
        allowed = [x for m in [data, *mods] for x in innerrefs.check(phoenixread.load(m, S18).m_root)]
        new = [x for x in innerrefs.check(phoenixread.load(final, S18).m_root) if (x.code, str(x.params)) not in {(y.code, str(y.params)) for y in allowed}]
        good = good and not [x for x in new if 'placed_component' not in x.code]
    ok &= good; print('OK ' if good else 'BAD', what, got if not good else '')
    if dump: write_case(dump, what.replace(' ', '_'), data, mods, b'' if out == 'unmergeable' else final, 'unmergeable' if out == 'unmergeable' else rep)
n1, n2 = [pe.object_name(o) for o in W(phoenixread.load(V, S18).m_root)['objs']][:2]
P1, P2 = struct.pack('<3f', 1, 2, 3), struct.pack('<3f', 4, 5, 6)
z = lambda r: W(r)['objs']
expect('no change', V, [V, V], [])
expect('same change twice', V, [edit(setf(n1, 'Position', P1))] * 2, [])
expect('same field', V, [edit(setf(n1, 'Position', P1)), edit(setf(n1, 'Position', P2))], ['value'], lambda r, _: field(named(r, n1), 'Position')['raw'] == P2)
expect('last mod unchanged', V, [edit(setf(n1, 'Position', P1)), V], [], lambda r, _: field(named(r, n1), 'Position')['raw'] == P1)
expect('removed and changed', V, [edit(remove(n1)), edit(setf(n1, 'Position', P1))], ['removed and changed'], lambda r, _: named(r, n1))
expect('changed and removed', V, [edit(setf(n1, 'Position', P1)), edit(remove(n1))], ['removed and changed'], lambda r, _: named(r, n1))
expect('both removed', V, [edit(remove(n1)), edit(remove(n1), remove(n2))], [], lambda r, _: len(z(r)) == 26)
def swap(r): o = W(r)['objs']; setlist(W(r), [o[1], o[0], *o[2:]])
expect('order and value', V, [edit(swap), edit(setf(n1, 'Position', P1))], [], lambda r, _: [pe.object_name(o) for o in z(r)][:2] == [n2, n1] and field(named(r, n1), 'Position')['raw'] == P1)
def rebind(to):                                        # both point the same binding at another source
    def f(r): e = field(B(r)['objs'][5], SRC); e['raw'] = b'\1' + struct.pack('<I', to)
    return f
expect('same binding', V, [edit(rebind(40)), edit(rebind(41))], ['value'], lambda r, _: len(B(r)['objs']) == 130)
d = Doc(V); refs = targets([d]); cand = None
for w in d.root and W(d.root)['objs']:
    ks = [i for i, k in enumerate(d.keys) if w['guid'] in refs[k][0]]
    if ks: cand = pe.object_name(w), ks[0]; break
def bindto(r): b = B(r); n = copy.deepcopy(b['objs'][0]); field(n, DST)['raw'] = b'\1' + struct.pack('<I', cand[1]); field(n, SRC)['raw'] = b'\1' + struct.pack('<I', 41); setlist(b, b['objs'] + [n])
def clean(r):                                          # remove the element together with every binding to it
    g = named(r, cand[0])['guid']; bad = {i for i, k in enumerate(d.keys) if g in refs[k][0]}; remove(cand[0])(r)
    setlist(B(r), [o for o in B(r)['objs'] if not bad & set(u32s(field(o, SRC)['raw']) + u32s(field(o, DST)['raw']))])
expect('binding to removed element', V, [edit(clean), edit(bindto)], ['binding to removed element'], lambda r, _: len(B(r)['objs']) == len(B(phoenixread.load(edit(clean), S18).m_root)['objs']))
expect('other kind of file', V, [edit(setf(n1, 'Position', P1)), next(v for v in U.values() if v[:5] == b'PHXSC')], ['unmergeable'])
s = (drafts / 'ScrollableBuildTabs/Scrollable Construction Tabs (Serp)/data/ui/studio/generated' / BAR).read_bytes()
def three(r): setf(n1, 'Position', P1)(r); rebind(41)(r); swap(r)
for tag, mods in ('scroll first', [s, edit(three)]), ('scroll last', [edit(three), s]):
    expect(tag, V, mods, [], lambda r, _: len(B(r)['objs']) == len(B(phoenixread.load(s, S18).m_root)['objs']) and len(z(r)) == 30 and field(named(r, n1), 'Position')['raw'] == P1 and field(named(r, 'ConstrBarTabList'), 'PropertyValues') is not None)
def move(i): return lambda r: field(z(r)[i], 'Position').__setitem__('raw', struct.pack('<3f', i, i, 0))      # names repeat
many = [edit(move(i)) for i, o in enumerate(z(phoenixread.load(V, S18).m_root)[:8])]
expect('nine mods', V, many + [s], [], lambda r, _: all(field(next(q for q in z(r) if q['guid'] == o['guid']), 'Position')['raw'] == struct.pack('<3f', i, i, 0) for i, o in enumerate(z(phoenixread.load(V, S18).m_root)[:8])) and len(z(r)) == 30)
expect('scroll in the middle', V, [edit(setf(n1, 'Position', P1)), s, edit(setf(n1, 'Position', P2))], ['value'], lambda r, _: field(named(r, n1), 'Position')['raw'] == P2 and len(z(r)) == 30)
print('all good' if ok else 'PROBLEMS'); sys.exit(not ok)
