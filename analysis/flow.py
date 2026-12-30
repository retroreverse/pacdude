"""Condensed listing (jumps, stores, calls, compares) of one function: flow.py DLL SEG START"""
import sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(Path(__file__).resolve().parent), str(HERE)]
import view
import re
fs = view.functions(sys.argv[1], int(sys.argv[2]))
f = min(fs, key=lambda f: abs(f[0][0] - int(sys.argv[3], 16)))
if not view.secret(f):
    for off, n, t, note in f:
        if t[0] == 'j' or re.match(r'(mov|inc|dec|cmp) (BYTE|WORD) PTR', t) or t.startswith(('call', 'ret')):
            print(f'{off - f[0][0]:4x} {t.replace("WORD PTR ", "")} {note}')
