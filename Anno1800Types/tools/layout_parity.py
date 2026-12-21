"""Compare static layout witnesses. Never load or execute either game image."""
import bisect
import hashlib
import struct
import sys
import capstone
from capstone import x86_const as x
import pefile
import numpy as np

def require(test, reason):
    if not test:
        raise ValueError(reason)

class Image:

    def __init__(self, path, digest):
        with open(path, 'rb') as f:
            require(hashlib.file_digest(f, 'sha256').hexdigest() == digest, 'unknown image')
        self.pe = pefile.PE(path, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.top = self.pe.sections[0].VirtualAddress+self.pe.sections[0].Misc_VirtualSize
        directory = self.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
        rows = np.frombuffer(self.read(directory.VirtualAddress, directory.Size), '<u4').reshape(-1, 3)
        self.allstart, self.allend = rows[:, 0].tolist(), rows[:, 1].tolist()
        self.data = self.pe.sections[1].VirtualAddress
        self.limit = self.pe.sections[2].VirtualAddress
        rows = rows[(rows[:, 0] >= 4096) & (rows[:, 1] <= self.top)]
        self.start, self.end = rows[:, 0].tolist(), rows[:, 1].tolist()
        require(self.start == sorted(self.start), 'unordered unwind table')
        # A local constellation of exact sizes AND inter-function padding.
        self.shape = ((rows[:, 1]-rows[:, 0]).astype(np.uint64)<<32) | np.diff(rows[:, 0], append=self.top).astype(np.uint64)

    def read(self, addr, n):
        b = self.pe.get_data(addr, n)
        require(len(b) == n, f'short read at {addr:x}')
        return b

    def extent(self, pc):
        i = bisect.bisect_left(self.allstart, pc)
        end = pc
        while i < len(self.allstart) and self.allstart[i] == end:
            end = self.allend[i]
            i += 1
        return end-pc

def match(u, s):

    def hashes(image):
        a = image.shape
        # Mix both halves before combining the ordered seven-entry context.
        z = (a ^ (a >> 24))*np.uint64(0x9E3779B185EBCA87)
        out = z[:-6].copy()
        for i in range(1, 7):
            out = (out*np.uint64(0x100000001B3)) ^ z[i:i+len(out)]
        return np.unique(out, return_index=True, return_counts=True)
    (a, i, n), (b, j, m) = hashes(u), hashes(s)
    _, x1, x2 = np.intersect1d(a, b, assume_unique=True, return_indices=True)
    good = (n[x1] == 1) & (m[x2] == 1)
    pairs = sorted(zip(i[x1[good]].tolist(), j[x2[good]].tolist()))
    # Check actual values after hashing. Discard inconsistent contexts.
    anchors = {}
    for a, b in pairs:
        if not (u.shape[a:a+7] == s.shape[b:b+7]).all():
            continue
        for k in range(7):
            key = a+k
            anchors[key] = b+k if anchors.get(key, b+k) == b+k else None
    return {i:j for i, j in anchors.items() if j is not None}

class Comparison:

    def __init__(self, ubisoft, steam):
        self.u = Image(ubisoft, 'b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535')
        self.s = Image(steam, 'c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7')
        self.pairs = match(self.u, self.s)
        self.keys = sorted(self.pairs)
        self.dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.dis.detail = True
        self.cache = {}

    def mapped(self, i):
        if i in self.pairs:
            return self.pairs[i]
        p = bisect.bisect_left(self.keys, i)
        if p == 0 or p == len(self.keys):
            return None
        a, b = self.keys[p-1:p+1]
        j = self.pairs[a]+i-a
        if self.pairs[b]-self.pairs[a] == b-a and self.u.shape[i] == self.s.shape[j]:
            return j

    def locate(self, addr):
        u, s = self.u, self.s
        # The surrounding matched entries bracket a different padding
        # pattern. Compare the balance constructor and the leaf through RET.
        if addr in (0x146D120, 0x1B05360):
            i = bisect.bisect_right(u.start, addr)-1
            for neighbor in (i-1, i+1):
                require(s.start[self.pairs[neighbor]]-u.start[neighbor] == 0x39C0, 'unpaired neighbors')
            return addr, addr+0x39C0, 395 if addr == 0x146D120 else 38
        i = bisect.bisect_right(u.start, addr)-1
        if i < 0 or i+1 >= len(u.start):
            return
        j = self.mapped(i)
        if j is None:
            return
        if addr < u.end[i]:
            a, b = u.start[i], s.start[j]
            n = u.extent(a)
            return a, b, n if s.extent(b) == n else u.end[i]-a
        if self.mapped(i+1) == j+1 and u.start[i+1]-u.end[i] == s.start[j+1]-s.end[j]:
            return u.end[i], s.end[j], u.start[i+1]-u.end[i]

    def compare(self, addr):
        seg = self.locate(addr)
        if not seg:
            return 'unmapped'
        if seg not in self.cache:
            self.cache[seg] = self.check(*seg)
        return self.cache[seg]

    def accesses(self, img, a, n):
        seq = []
        end = a
        prev = None
        for ins in self.dis.disasm(img.read(a, n), a):
            end += ins.size
            if ins.mnemonic == 'nop':
                prev = None
                continue
            for op in ins.operands:
                if op.type == x.X86_OP_MEM and op.mem.base not in (x.X86_REG_RIP, x.X86_REG_RSP):
                    # Three additional Steam writes through an address just
                    # formed from RIP. These touch globals, not a receiver.
                    if ins.address in (0xF6417B6, 0xFD04DCE, 0x183DA93E):
                        require(prev and prev.mnemonic == 'lea' and prev.operands[1].mem.base == x.X86_REG_RIP
                                and prev.operands[0].reg == op.mem.base, 'unexpected global')
                        continue
                    # Same 32-bit destination, different source (EDX vs immediate).
                    operand = ins.op_str
                    if ins.address in (0x764FF6A, 0x1834148E):
                        operand = operand.split(',')[0]
                    seq.append((ins.mnemonic, op.size, operand))
            prev = ins
        require(end == a+n, 'partial decode')
        return seq

    def check(self, a, b, n):
        u, s = self.u, self.s
        left, right = u.read(a, n), s.read(b, n)
        if left == right:
            return 'exact'
        # Decode complete instruction pairs. Normalize RIP references, indexed tables and
        # direct branch displacements. Never mask base-relative fields.
        last = max(i for i, (l, r) in enumerate(zip(left, right)) if l != r)
        k = 0
        while k < n:
            if k > last:
                break
            # Inline switch entries must point back into nearby code and
            # move by exactly the enclosing range delta.
            if (a+k)%4 == 0 and k+4 <= n:
                v, w = struct.unpack_from('<I', left, k)[0], struct.unpack_from('<I', right, k)[0]
                if a-4096 < v < a+n and w-v == b-a:
                    k += 4
                    continue
            pc = a+k
            ins = next(self.dis.disasm(left[k:k+15], pc, 1), None)
            if ins is None:
                return f'decode:{pc:X}'
            z = k+ins.size
            if left[k:z] != right[k:z]:
                other = next(self.dis.disasm(right[k:k+15], b+k, 1), None)
                if not other or other.id != ins.id or other.size != ins.size:
                    return f'op:{pc:X}'
                off = size = 0
                if any(op.type == x.X86_OP_MEM and op.mem.base == x.X86_REG_RIP for op in ins.operands):
                    off, size = ins.disp_offset, 4
                elif ins.group(capstone.CS_GRP_BRANCH_RELATIVE):
                    off, size = ins.imm_offset, ins.imm_size
                elif any(op.type == x.X86_OP_MEM and op.mem.index for op in ins.operands):
                    v, w = ins.disp, other.disp
                    if (u.data <= v < u.limit and s.data <= w < s.limit) or (v > 0x700000 and abs(pc-v) < 65536 and w-v == b-a):
                        off, size = ins.disp_offset, ins.disp_size
                if not size or left[k:k+off] != right[k:k+off] or left[k+off+size:z] != right[k+off+size:z]:
                    return f'operand:{pc:X}'
            k = z
        return 'linked'

    def target(self, t):
        a, b, _ = self.locate(t)
        result = []
        for img, pc in ((self.u, t), (self.s, t+b-a)):
            require(img.read(pc, 1) == b'\xe9', f'bad jump at {pc:X}')
            result.append(pc+5+struct.unpack('<i', img.read(pc+1, 4))[0])
        return result

    def secondary(self, t):
        a, b = self.target(t)
        n, m = self.u.extent(a), self.s.extent(b)
        if t == 0x22D5ED0:  # leaf through RET
            n = m = 181
        require(n and m, 'missing function range')
        if n == m and self.check(a, b, n) in ('exact', 'linked'):
            return a, b, n, 'body'
        left = self.accesses(self.u, a, n)
        right = self.accesses(self.s, b, m)
        require(left and left == right, f'access mismatch at {a:X}')
        return a, b, n, 'access'

    def table(self, base, target, slots):
        for off in slots:
            v, w = [struct.unpack('<Q', im.read(addr+off, 8))[0]-im.base
                 for im, addr in [(self.u, base), (self.s, target)]]
            a, b, _ = self.locate(v)
            require(w-v == b-a, f'slot mismatch {base:X}+{off:X}')

# Paired table bases only. Slot offsets come directly from the catalog.
tables = {
    'CombatAreaObjectManagerVtable': [(0x50D2BC0, 0x50D6250)],
    'CombatWalkingVtable': [(0x5122650, 0x5125CE0)],
    'CombatBlockingVtable': [(0x5120558, 0x5123BE8)],
    'StorageVtable': [(0x5148A88, 0x514C118), (0x51483F8, 0x514BA88)],
    'ConditionCreatorVtable': [(0x50F7E18, 0x50FB4A8)],
    'AllocationItemContainerVtable': [(0x5146040, 0x51496D0)],
    'PirateVtable': [(0x5144968, 0x5147FF8)],
    'TerrainManagerVtable': [(0x5203220, 0x5206CE0)],
    'TerrainRequestVtable': [(0x52A17C8, 0x52A4E18)],
    'EventWrapperVtable': [(0x517D010, 0x51806B0)],
    'ScriptManagerVtable': [(0x50D63B8, 0x50D9A48)],
    'AreaHappinessVtable': [(0x5101928, 0x5104FB8)],
}

def main():
    import catalog
    from collections import Counter
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ubisoft')
    parser.add_argument('steam')
    parser.add_argument('--details', action='store_true', help='Print range pairs as TSV')
    args = parser.parse_args()
    c = Comparison(args.ubisoft, args.steam)
    if args.details:
        print('View', 'Ubisoft RVA', 'Steam RVA', 'Evidence', sep='\t')

    def report(name, a, b, mode):
        if args.details:
            print(name, f'{a:X}', f'{b:X}', mode, sep='\t')

    records = catalog.load()
    jumps = {}
    counts = Counter()
    for t in (0xAB2800, 0xCF5450, 0xE540D0, 0x104ABC0, 0x15D2740, 0x1DD90D0,
              0x1F76CC0, 0x203A490, 0x20BB0D0, 0x212A3E0, 0x217D5E0, 0x2195A80,
              0x224EE90, 0x2255B90, 0x225E2F0, 0x225E600, 0x2266470, 0x2268200,
              0x22905F0, 0x2293340, 0x2297590, 0x22A76E0, 0x22D5ED0, 0x22EE6B0,
              0x2356170, 0x2373F50):
        a, b, n, mode = c.secondary(t)
        counts[mode] += 1
        jumps[t] = (a, b, n, mode)
    for name, pairs in tables.items():
        for a, b in pairs:
            report(name, a, b, "slots")
            c.table(a, b, [field[0] for field in records[name][2].values()])
    owners = set()
    total = 0
    for name, _, sites in catalog.witnesses():
        owners.add(name)
        total += len(records[name][2])
        for pc in sites:
            match = next((v for t, v in jumps.items() if pc == t or v[0] <= pc < v[0]+v[2]), None)
            if match:
                a, b, _, mode = match
                report(name, a, b, mode)
                continue
            if any(pc == a for a, b in tables.get(name, [])):
                continue
            result = c.compare(pc)
            a, b, _ = c.locate(pc)
            report(name, pc, pc+b-a, result)
            require(result in ('exact', 'linked'), f'{name} {pc:X}: {result}')
    require(len(owners) == 344 and total == 958, 'incomplete parity audit')
    print(len(owners), 'views,', total, 'fields,', len(c.cache), 'primary ranges,',
          dict(counts), 'secondary ranges,', sum(map(len, tables.values())), 'tables', file=sys.stderr if args.details else sys.stdout)

if __name__ == '__main__':
    main()
