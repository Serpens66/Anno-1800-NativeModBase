"""Rechnet die Verknuepfungen der gebauten Dateien nach: Breiten, Scrollen und Tooltip bei 1 bis 25 Reitern.

    python -B simulate.py <anno-toolbox> <Mod-Ordner>

Das ersetzt keinen Spieltest: Wie das Spiel Groessen misst, Klickflaechen bildet und Elemente anordnet, ist hier nur angenommen.
"""
import math, struct, sys, uuid
from pathlib import Path
T = Path(sys.argv[1]); sys.path.insert(0, str(T / 'src'))
from annotoolbox.formats import phoenix, phoenixedit as pe, phoenixfields as pf, phoenixread
from annotoolbox.uiengine import bindings as B
schema = phoenix.load_schema(T / 'docs/formats/phoenix-schema-1800.json')
gid = lambda n: str(uuid.uuid5(uuid.NAMESPACE_URL, 'Scrollable_Construction_Tabs_Serp/' + n))
load = lambda n: phoenixread.load((Path(sys.argv[2]) / 'data/ui/studio/generated' / n).read_bytes(), schema).m_root
BAR, LIST, TAB = load('eff2372a-9b6d-44c8-8b18-fb143d7f338f'), load(gid('list')), load(gid('tab'))
uid = lambda f, n: pe.unique_id(0x10000000, gid(f), n)
node = lambda r, n: pe.find_named(r, n)[0]; inst = lambda o: str(uuid.UUID(bytes_le=o['guid']))
POS, SIZE, VIS, TEXT = 0x80000001, 0x80000004, 0x80000007, 0x80000008
FIRST, TOTAL, COUNT, SEL, NAME, DATA = 0x344F4426, 0x3E50D33B, 0x374A4E11, 0x2E7B2E06, 0x28A70DA7, 0x3D453EE4
ENTER, LEAVE, RELEASE = 0x37FBD979, 0x3F62520F, 0x302142A6
OPS = {'Assign': lambda a: a, 'Add': lambda a, b: a + b, 'Substract': lambda a, b: a - b, 'Divide': lambda a, b: a / b, 'Max': max,
       'Clamp': lambda x, lo, hi: min(max(x, lo), hi), 'Floor': math.floor, 'Greater': lambda a, b: a > b, 'Equal': lambda a, b: a == b, 'LogicalInvert': lambda a: not a}
T_ = inst(node(BAR, 'ConstrBarTabList')); OWN = {TAB['guid']: 'tab', LIST['guid']: 'list', BAR['guid']: 'bar'}
def own_ids(r, names): return {int(B.property_info(p)['uid']): B.property_info(p) for p in B.custom_properties(r)}
class Sim:
    def __init__(self, n, selected=0):
        self.v = {}; self.n = n; self.rules = []; self.pending = []
        for r, wid in ((BAR, 'bar'), (LIST, 'list'), *((TAB, f'tab{i}') for i in range(n))):
            for u, p in own_ids(r, 0).items(): self.v[wid, (u,), 1] = p['default'][1] if isinstance(p['default'], tuple) else None
        self.v['list', (TOTAL,), 1] = n; self.v['list', (FIRST,), 1] = 0
        self.v['list', (POS,), 2] = struct.unpack('<3f', pe.raw_of(node(BAR, 'ConstrBarTabList'), 'Position'))[0]
        for i in range(n): self.v[f'tab{i}', (DATA, SEL), 1] = i == selected; self.v[f'tab{i}', (DATA, NAME), 1] = f'Name{i}'
        self.v['bar/' + inst(node(BAR, 'ConstrTabTip_Name')), (SIZE,), 2] = 100.0
        known = set(self.v)
        for r, wid in ((BAR, 'bar'), (LIST, 'list'), *((TAB, f'tab{i}') for i in range(n))):
            for b in B.read(r).bindings:
                each = any(e.mode == 3 for e in (*b.sources, *b.targets)) if wid == 'list' else False
                for i in (range(n) if each else [None]):
                    key = lambda e: ((f'tab{i}' if e.mode == 3 else 'elem' if e.mode == 4 else wid if e.instance is None else 'list' if e.instance == T_ else f'{wid}/{e.instance}'), tuple(e.ids), e.field)
                    self.rules.append((b.op_name, [key(e) for e in b.sources], [key(e) for e in b.targets]))
        self.settle()
    def put(self, k, val):
        old = self.v.get(k)
        if old == val: return False
        self.v[k] = val
        if old is not None: self.pending.append(k)      # fuer ValueChange
        return True
    def layout(self):   # Annahme: sichtbare Reiter nebeneinander, mittig um den Ursprung der Liste
        first, count = self.v['list', (FIRST,), 1], self.v.get(('list', (COUNT,), 1), 17)
        vis = range(first, min(self.n, first + count)); w = [self.v[f'tab{i}', (uid('tab', 'TabWidth'),), 1] for i in vis]; x = -sum(w) / 2; ch = False
        self.place = {}
        for i, wi in zip(vis, w): ch |= bool(self.put((f'tab{i}', (POS,), 2), x)); self.place[i] = (x, wi); x += wi
        return ch
    def settle(self):
        for _ in range(60):
            ch = self.layout()
            for op, s, t in self.rules:
                a = [self.v.get(k) for k in s]
                if any(x is None for x in a): continue
                if op in OPS: r = OPS[op](*a)
                elif op == 'IfTrueAssign' and a[1] is True: r = a[0]
                elif op == 'IfFalseAssign' and a[1] is False: r = a[0]
                else: continue
                for k in t: ch |= self.put(k, r)
            todo, self.pending = self.pending, []
            for k in todo: self.changed(k)
            if not ch and not self.pending: return
        raise SystemExit('keine Ruhe: Verknuepfungen laufen im Kreis')
    def changed(self, k):
        for op, s, t in self.rules:
            if op == 'ValueChange' and s == [k]:
                for x in t: self.fire(x)
    def fire(self, k, depth=0):
        assert depth < 9
        for op, s, t in self.rules:
            if k not in s: continue
            if op == 'EventAssign' and s[1] == k:
                val = self.v.get(s[0])
                for x in t: self.put(x, val)
            elif op == 'EventToFalse': [self.put(x, False) for x in t]
            elif op == 'Assign' or (op == 'IfTrueAssign' and s[0] == k and self.v.get(s[1]) is True): [self.fire(x, depth + 1) for x in t]
    def event(self, *k): self.fire(k); self.settle()
    def g(self, name, prop=VIS, field=1): return self.v.get(('bar/' + inst(node(BAR, name)), (prop,), field))
w_ = lambda s, i: s.v[f'tab{i}', (uid('tab', 'TabWidth'),), 1]
print('Reiter offen geschlossen sichtbar von bis linker/rechter Pfeil')
for n in range(1, 26):
    s = Sim(n); x = 485
    lo, hi = min(p for p, _ in s.place.values()) + x, max(p + w for p, w in s.place.values()) + x
    print(f'{n:5} {w_(s,0):6.0f} {w_(s,1) if n>1 else 0:8.0f} {len(s.place):9} {lo:6.0f} {hi:4.0f}  {s.g("ConstrTabScrollLeft")} {s.g("ConstrTabScrollRight")}')
    need = n > 17; assert lo >= (57 if need else 28) and hi <= (913 if need else 941), n
    assert s.g('ConstrTabScrollLeft') is False and s.g('ConstrTabScrollRight') is need
    assert n > 7 or w_(s, n - 1) == 128
L, R = ('bar/' + inst(node(BAR, 'ConstrTabScroll' + x)) for x in ('Left', 'Right'))
s = Sim(20); k = 0
while s.g('ConstrTabScrollRight'): s.event(R, (RELEASE,), 1); k += 1
assert k == 4 and max(s.place) == 19 and s.g('ConstrTabScrollLeft'); print('Scrollen: nach', k, 'Klicks am Ende')
while s.g('ConstrTabScrollLeft'): s.event(L, (RELEASE,), 1)
assert min(s.place) == 0
def tip(s): return s.g('ConstrTabTip_Back'), s.g('ConstrTabTip_Name', TEXT), s.g('ConstrTabTip_Name', POS, 2)
for order in (('leave', 'enter'), ('enter', 'leave')):      # beide denkbaren Reihenfolgen beim Wechsel zum Nachbarn
    s = Sim(12); s.event('tab3', (ENTER,), 1); vis, txt, x = tip(s); px, pw = s.place[3]; assert vis and txt == 'Name3' and x == 485 + px + pw / 2
    for o in order: s.event(*(('tab3', (LEAVE,), 1) if o == 'leave' else ('tab4', (ENTER,), 1)))
    assert tip(s)[0] is True and tip(s)[1] == 'Name4', order
    s.event('tab4', (LEAVE,), 1); assert tip(s)[0] is False
    s.event('tab0', (ENTER,), 1); assert tip(s) == (True, 'Name0', 485 + s.place[0][0] + 64)      # offener Reiter
s = Sim(12); s.event('tab5', (ENTER,), 1); s.event('tab5', (RELEASE,), 1); assert tip(s)[0] is False
s = Sim(20); s.event('tab5', (ENTER,), 1); s.event(R, (RELEASE,), 1); assert tip(s)[0] is False
s = Sim(12); s.event('tab5', (ENTER,), 1); assert tip(s)[0]                                    # Reiterwechsel per Taste
s.put(('tab0', (DATA, SEL), 1), False); s.put(('tab8', (DATA, SEL), 1), True); s.settle(); assert tip(s)[0] is False
assert w_(s, 8) == 128 and w_(s, 0) == 70
s = Sim(20); s.event(R, (RELEASE,), 1); s.put(('list', (TOTAL,), 1), 6); s.settle(); assert s.v['list', (FIRST,), 1] == 0  # andere Ansicht
print('Tooltip: Name, Mitte und Ausblenden stimmen in beiden Reihenfolgen, beim Klick und beim Scrollen')
