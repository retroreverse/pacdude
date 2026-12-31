"""Headless DOSBox Staging runner: no window, no sound; only the given batch file runs.

Mounts, all read-only except W:   B: Borland C++ 4.52   P: Phar Lap 286|DOS-Extender SDK 3.1
                                  S: Worldgroup 2 SDK headers   L: its import libraries   W: work directory
"""
import os, subprocess
from pathlib import Path

WG = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/wg200-patches'
MOUNTS = {'b': WG / 'toolchain/BC45', 'p': WG / 'toolchain/PHAR312', 's': WG / 'work/base200/src',
          'l': WG / 'toolchain/WG20DLIB'}
TOOLS = {'b': ['BIN/BCC.EXE', 'BIN/TLINK.EXE'],
         'p': ['BC4/LIB/C0PHDLL.OBJ', 'BC4/LIB/PHAPI.LIB', 'BC4/LIB/BCH286.LIB'],
         'l': ['GALIMP.LIB', 'GSBLIMP.LIB']}


def run(work, batch, timeout=600):
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', TZ='UTC')
    env.pop('DISPLAY', None); env.pop('WAYLAND_DISPLAY', None)
    args = ['timeout', str(timeout), 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in MOUNTS.items(): args += ['-c', f'mount {d} {p} -ro']
    args += ['-c', f'mount w {work}', '-c', 'w:', '-c', f'call {batch}', '-c', 'exit']
    with (work / 'dosbox.log').open('w') as f:
        return subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
