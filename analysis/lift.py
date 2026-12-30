"""Pseudo-C of the functions of a MJWPAC.DLL, by symbolic execution of each basic block.
lift.py DLL SEG first last     The activation check is never shown."""
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(Path(__file__).resolve().parent), str(HERE)]
import view
from ne import NE

R16 = {'ax', 'bx', 'cx', 'dx', 'si', 'di', 'es', 'ds'}
LO = {'al': 'ax', 'bl': 'bx', 'cl': 'cx', 'dl': 'dx', 'ah': 'ax', 'bh': 'bx', 'ch': 'cx', 'dh': 'dx'}
SIZES = {0x2a: 'stats', 0xcc: 'plr/game', 0x29: 'user'}
JC = dict(je='==', jne='!=', jl='<', jge='>=', jg='>', jle='<=', jb='<u', jae='>=u', ja='>u', jbe='<=u', js='<0', jns='>=0')

def ops(t):
    m, _, o = t.partition(' ')
    return m, [x.strip() for x in o.split(',')] if o else []

def regs_in(x):
    return {LO.get(r, r) for r in re.findall(r'\b(ax|bx|cx|dx|si|di|es|al|ah|bl|bh|cl|ch|dl|dh)\b', x)}

def usedef(t):
    m, o = ops(t); u, d = set(), set()
    if m in ('mov', 'lea', 'movsx', 'movzx') or (m == 'imul' and len(o) == 3):
        if '[' in o[0] or ':' in o[0]: u |= regs_in(o[0])
        elif o[0] in LO: d.add(LO[o[0]])
        else: d |= regs_in(o[0])
        for x in o[1:]: u |= regs_in(x)
    elif m == 'les': d |= {'es', o[0]}; u |= regs_in(o[1])
    elif m == 'xor' and o[0] == o[1]: d |= regs_in(o[0])
    elif m == 'pop': d |= regs_in(o[0])
    elif m == 'call': d |= {'ax', 'bx', 'cx', 'dx', 'es'}
    elif m == 'cwd': u.add('ax'); d.add('dx')
    elif m == 'cbw': u.add('ax'); d.add('ax')
    elif m in ('idiv', 'div', 'mul') or (m == 'imul' and len(o) == 1): u |= {'ax'} | regs_in(o[0]); d |= {'ax', 'dx'}
    else:
        for x in o: u |= regs_in(x)
    return u, d

class Lift:
    def __init__(s, dll):
        s.ne = NE(dll); s.seg = SEG; s.data = s.ne.segs[{2: 3, 3: 5}[SEG]]['data']; s.fs = view.functions(dll, SEG)
        s.idx = {f[0][0]: i for i, f in enumerate(s.fs)}

    def string(s, off):
        e = s.data.find(b'\0', off)
        return '"' + s.data[off:e].decode('cp437').replace('\n', '\\n').replace('\r', '\\r').replace('\x1b', '\\e') + '"' if (0x40 if SEG == 2 else 0x12f0) <= off < len(s.data) else f'&g_{off:x}'

    def run(s, i):
        f = s.fs[i]; out = [f'==== f{i} @{f[0][0]:04x}']
        if view.secret(f): return out + ['   activation check: not shown']
        rows = [r for r in f if not r[2].startswith(('dw', 'db'))]
        table = [r[2][3:] for r in f if r[2].startswith('dw')]
        targets = {int(m[1], 16) for r in rows for m in [re.match(r'j\w+ 0x([0-9a-f]+)$', r[2])] if m} | {int(t, 16) for t in table}
        blocks = []; cur = []
        for r in rows:
            if r[0] in targets and cur: blocks.append(cur); cur = []
            cur.append(r)
            if r[2][0] == 'j' or r[2].startswith('ret'): blocks.append(cur); cur = []
        if cur: blocks.append(cur)
        start = {b[0][0]: k for k, b in enumerate(blocks)}
        succ = []
        for k, b in enumerate(blocks):
            t = b[-1][2]; m = re.match(r'(j\w+) 0x([0-9a-f]+)$', t); q = []
            if m: q.append(start.get(int(m[2], 16)))
            elif t.startswith('jmp'): q += [start.get(int(x, 16)) for x in table]
            if not t.startswith(('jmp', 'ret')) and k + 1 < len(blocks): q.append(k + 1)
            succ.append([x for x in q if x is not None])
        live = [set() for _ in blocks]; change = True
        while change:
            change = False
            for k in range(len(blocks) - 1, -1, -1):
                L = set().union(*[live[x] for x in succ[k]]) if succ[k] else set()
                for r in reversed(blocks[k]):
                    u, d = usedef(r[2]); L = (L - d) | u
                if L != live[k]: live[k] = L; change = True
        s.r = {}; s.st = []; s.flag = ('?', '?'); s.fstart = f[0][0]
        for k, b in enumerate(blocks):
            if b[0][0] in targets:
                s.r = {}; out.append(f'L{b[0][0]:x}:' )
            elif k and blocks[k - 1][-1][2].startswith(('jmp', 'ret')): s.r = {}
            need = set().union(*[live[x] for x in succ[k]]) if succ[k] else set()
            s.block(b, out, need - {'si', 'di', 'ds'})
        if table: out.append('table ' + ' '.join(t[2:] for t in table))
        return out

    def g(s, x):
        if x in ('si', 'di'): return x
        if x == 'ds': return 'DS'
        if x in LO: 
            v = s.g(LO[x]); return v if x[1] == 'l' else f'HI8({v})'
        return s.r.get(x, x)

    def mem(s, o, note):
        size = 'b' if 'BYTE' in o else 'd' if 'DWORD' in o else ''
        o = re.sub(r'(D?WORD|BYTE) PTR ', '', o)
        m = re.match(r'(?:(\w\w):)?(?:\[(.*)\]|0x([0-9a-f]+))$', o)
        if not m: return None
        seg, inner, absol = m[1], m[2], m[3]
        if absol is not None:
            a = int(absol, 16)
            if note and note != 'fixup': return re.sub(r'\bS[3456]:', 'g_', note.strip()).lstrip('_').lower()
            return f'{s.g(seg) if seg == "es" else "g"}_{a:x}'
        mm = re.match(r'([a-z]\w)?(?:\+([a-z]\w))?(?:([+-])0x([0-9a-f]+))?$', inner)
        base, idx, sign, disp = mm.groups()
        disp = int(disp, 16) if disp else 0
        if note.startswith('S3:'): disp = int(note[3:7], 16); 
        if base == 'bp':
            n = f'{"a" if sign == "+" else "v"}{disp:x}'
            return f'{n}[{s.g(idx)}]' if idx else n
        e = s.g(base) + (f'+{s.g(idx)}' if idx else '')
        if seg == 'es':
            q = s.g('es')
            sfx = f'.b{disp:x}' if size == 'b' else f'.{disp:x}'
            if q in ('DS', 'SS', 'G5', 'G6'): return f'{q}[{e}]{sfx}'
            m = re.match(r'^(.*)\+\((.*)\)\*0x([0-9a-f]+)$', e)
            if m: return f'{m[1]}[{m[2]}]{sfx}'
            return f'({e})->{sfx[1:]}' if re.search(r'[+ ]', e) else f'{e}->{sfx[1:]}'
        if seg == 'ss': return f'SS[{e}+{disp:x}]'
        return f'{size}g_{disp:x}[{e}]'

    def val(s, o, note=''):
        if re.match(r'0x[0-9a-f]+$', o):
            if note:
                if note.endswith(' seg'): return 'SEG'
                if note.startswith('seg'): return {'S4': 'DS', 'S5': 'G5', 'S6': 'G6'}.get(note[-2:], 'CS')
                return note
            n = int(o, 16); return str(n if n < 0x8000 else n - 0x10000) if n < 10 or n > 0xff00 else hex(n)
        if '[' in o or ':' in o: return s.mem(o, note)
        return s.g(o)

    def args(s, n):
        a = []
        while n > 0 and s.st: a.append(s.st.pop()); n -= 2
        out = []; i = 0
        while i < len(a):
            if i + 1 < len(a) and a[i + 1] in ('DS', 'SS', 'SEG', 'CS', 'G5', 'G6') or (i + 1 < len(a) and a[i + 1].endswith('.hi')):
                x, h = a[i], a[i + 1]
                if h == 'DS':
                    x = s.string(int(x, 0)) if re.match(r'(0x)?[0-9a-f]+$', x) else f'DS+{x}'
                elif h in ('G5', 'G6'): x = f'{h}+{x}'
                elif h == 'SS': x = '&' + x.lstrip('&')
                out.append(x); i += 2
            else: out.append(a[i]); i += 1
        if n > 0: out.append(f'<stk {n}>')
        return ', '.join(out)

    def block(s, b, out, need):
        P = lambda x: out.append('    ' + x)
        i = 0; changed = set()
        def setr(r, v):
            if r in ('si', 'di'): P(f'{r} = {v}')
            elif r in LO: s.r[LO[r]] = v; changed.add(LO[r])
            else: s.r[r] = v; changed.add(r)
        def flush():
            for r in sorted(need & changed):
                if s.r.get(r, r) != r: P(f'{r} := {s.r[r]}'); 
            for r in need: s.r[r] = r
        while i < len(b):
            a, n, t, note = b[i]; m, o = ops(t); i += 1
            if m in ('enter', 'leave', 'nop', 'cld'): 
                if m == 'enter' and o[0] != '0x0': P(f'locals {o[0]}')
                continue
            if m == 'push':
                if o[0] in ('si', 'di') and a - s.start(b) < 12 and len(out) < 4: continue
                if o[0] == 'cs' or (o[0] == 'ds' and a - s.fstart < 12): continue
                if o[0] == 'ss': s.st.append('SS'); continue
                s.st.append(s.val(o[0], note)); continue
            if m == 'pop':
                if o[0] in ('si', 'di', 'ds', 'bp'): continue
                setr(o[0], s.st.pop() if s.st and o[0] == 'es' else 'junk'); continue
            if m == 'call':
                nx = b[i:i + 1]; cnt = 0
                if nx and nx[0][2].startswith('add sp,'): cnt = int(nx[0][2][7:], 16); i += 1
                elif nx and nx[0][2] == 'pop cx': 
                    cnt = 2; i += 1
                    if b[i:i+1] and b[i][2] == 'pop cx': cnt = 4; i += 1
                name = note.lstrip('_').lower() if note and note != 'fixup' else f'f{s.idx.get(int(o[-1].split(":")[-1], 16), o)}'
                c = f'{name}({s.args(cnt)})'
                P(c); s.r = {k: v for k, v in s.r.items() if k in ('ds',)}
                s.r['ax'] = f'{name}()'; s.r['dx'] = f'{name}().hi'; changed.add('ax'); changed.add('dx'); continue
            if m == 'les':
                v = s.mem(o[1], note); setr(o[0], v); setr('es', v + '.hi'); continue
            if m == 'lea': setr(o[0], '&' + s.mem(o[1], note)); continue
            if m == 'mov':
                if o[0] == 'ds': continue
                d = s.mem(o[0], note) if '[' in o[0] or ':' in o[0] else None
                wnote = note if (d is None or re.match(r'0x', o[1]) and 'g_' not in d) else ''
                v = s.val(o[1], '' if d is not None else note)
                if d is not None:
                    # pair stores hi/lo of far pointers
                    nx = b[i][2] if i < len(b) else ''
                    P(f'{d} = {v}')
                elif o[0] in R16 or o[0] in LO:
                    if o[0] in LO and o[0][1] == 'l' and '[' in o[1]: v = 'c:' + v
                    setr(o[0], v)
                continue
            if m == 'xor' and o[0] == o[1]: setr(o[0], '0'); continue
            if m in ('cwd', 'cbw'): 
                if m == 'cwd': s.r['dx'] = 'sx'; changed.add('dx')
                continue
            if m == 'imul' and len(o) == 3: setr(o[0], f'({s.g(o[1])})*{o[2]}'); continue
            if m in ('idiv', 'div', 'mul', 'imul') and len(o) == 1:
                x, y = s.g('ax'), s.val(o[0], note)
                if 'div' in m: s.r['ax'] = f'({x})/{y}'; s.r['dx'] = f'({x})%{y}'
                else: s.r['ax'] = f'({x})*{y}'
                changed |= {'ax', 'dx'}; continue
            if m in ('cmp', 'test'):
                s.flag = (s.val(o[0], note if '[' in o[0] or ':' in o[0] else ''), s.val(o[1], '' if '[' in o[0] or ':' in o[0] else note), m); continue
            if m in ('inc', 'dec', 'neg', 'not'):
                if '[' in o[0] or ':' in o[0]: v = s.mem(o[0], note); P({'inc': f'{v}++', 'dec': f'{v}--'}.get(m, f'{m} {v}')); s.flag = (v, '0', 'cmp')
                else:
                    x = s.g(o[0])
                    if o[0] in ('si', 'di'): P(f'{o[0]}{dict(inc="++", dec="--").get(m, m)}')
                    else: setr(o[0], {'inc': f'({x}+1)', 'dec': f'({x}-1)'}.get(m, f'{m}({x})'))
                    s.flag = (o[0], '0', 'cmp')
                continue
            sym = dict(add='+', sub='-', shl='<<', shr='>>u', sar='>>', xor='^', adc='+c', sbb='-c'); sym['and'] = '&'; sym['or'] = '|'
            if m in sym:
                if m == 'or' and o[0] == o[1]: s.flag = (s.g(o[0]), '0', 'cmp'); continue
                if '[' in o[0] or ':' in o[0]:
                    d = s.mem(o[0], note); P(f'{d} {sym[m]}= {s.val(o[1])}'); s.flag = (d, '0', 'cmp')
                else:
                    x, y = s.g(o[0]), s.val(o[1], note)
                    if o[0] in ('si', 'di'): P(f'{o[0]} {sym[m]}= {y}')
                    else: setr(o[0], f'{x}{sym[m]}{y}' if m == 'add' else f'({x}{sym[m]}{y})')
                    s.flag = (s.g(o[0]), '0', 'cmp')
                continue
            if m == 'jmp':
                left = [x for x in s.st if x not in ('es',)]
                flush()
                if 'cs:' in t: P(f'switch ({s.g("bx")})')
                else: P(('push ' + ', '.join(reversed(left)) + ' ' if left else '') + f'goto L{o[0][2:]}')
                s.st = [] ; continue
            if m in JC or m[0] == 'j':
                x = s.flag; flush()
                c = f'{x[0]} {JC.get(m, m)} {x[1]}' if x[2:] != ('test',) else f'({x[0]} & {x[1]}) {JC.get(m, m)} 0'
                P(f'if ({c}) goto L{o[0][2:]}'); continue
            if m.startswith('ret'): P(f'return {s.g("ax")}' ); s.st = []; continue
            P(f'?? {t} ; {note}')
        if b and not b[-1][2].startswith(('j', 'ret')): 
            flush()
            if s.st: P('  stack: ' + ' | '.join(reversed(s.st)))

    def start(s, b): return b[0][0]

if __name__ == '__main__':
    SEG = int(sys.argv[2]); L = Lift(sys.argv[1]); a, z = int(sys.argv[3]), int(sys.argv[4])
    for i in range(a, z + 1):
        t = '\n'.join(L.run(i))
        t = t.replace('G5_d4', 'plr')
        print(t)
