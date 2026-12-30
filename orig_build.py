"""Clean build of MJWPAC.DLL (Pacdude 3.01-2 for Worldgroup DOS), then the comparison.

    python3 build.py        # exit 0 only if the DLL is byte-identical

Deletes obj/, out/ and ref/, stages everything again (prepare.py), then in headless DOSBox Staging: BCC, TLINK.
TLINK's output is the DLL; nothing is changed after the link and nothing is taken from the original DLL.
"""
import shutil, subprocess, sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import dos, prepare

HERE, OBJ, OUT = prepare.HERE, prepare.OBJ, prepare.OUT
SHAS = {'BIN/BCC.EXE': 'd9ac724e30c1', 'BIN/TLINK.EXE': '9e6a56c81c8f', 'BC4/LIB/C0PHDLL.OBJ': 'dcfbc031cab0',
        'BC4/LIB/PHAPI.LIB': '9a3858381611', 'BC4/LIB/BCH286.LIB': '94a1700887d9',
        'GALIMP.LIB': 'ca6ef38bf659', 'GSBLIMP.LIB': 'dfaffac657aa'}


def main():
    for d in (OBJ, OUT, prepare.REF): shutil.rmtree(d, ignore_errors=True)
    OBJ.mkdir(); OUT.mkdir()
    for drive, names in dos.TOOLS.items():
        for n in names:
            sha = sha256((dos.MOUNTS[drive] / n).read_bytes()).hexdigest()[:12]
            assert SHAS[n] == sha, f'{n} is not the expected file'
    prepare.main()
    bad = dos.run(OBJ, 'RUN.BAT') != 0
    for o in prepare.OBJECTS:
        log = OBJ / f'{o}.LOG'
        lines = log.read_text('latin1').splitlines() if log.exists() else ['Error: not run']
        errors = [l for l in lines if l.startswith(('Error', 'Fatal'))]
        warnings = [l for l in lines if l.startswith('Warning')]
        made = (OBJ / f'{o}.OBJ').exists()
        bad |= bool(errors) or not made
        print(f'{o}: {len(errors)} errors, {len(warnings)} warnings, object {"made" if made else "MISSING"}')
        for l in errors + warnings: print('   ', l)
    link = (OBJ / 'LINK.LOG').read_text('latin1') if (OBJ / 'LINK.LOG').exists() else 'Error: not run'
    for l in link.splitlines():
        if 'rror' in l or 'arning' in l or 'ndefined' in l: print('TLINK:', l)
    if bad or not (OBJ / 'LINK.OK').exists(): print('build failed'); return 1
    shutil.copyfile(OBJ / prepare.DLL, OUT / prepare.DLL)
    return subprocess.run([sys.executable, '-B', str(HERE / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
