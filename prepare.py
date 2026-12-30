"""Stage the inputs of the MJWPAC.DLL (Pacdude 3.01-2, Worldgroup for DOS) build in obj/ and ref/.

The sources come from SRC/ (UTF-8 there, code page 437 for the compiler).  Compiler options are those of the
Worldgroup SDK's MAKDLL.CFG.  Every other input is a genuine vendor file, read by DOS from the drives in dos.py.
"""
import io, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, REF, OUT = HERE / 'SRC', HERE / 'obj', HERE / 'ref', HERE / 'out'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Pacdude/'
               'Pacdude 3.01 DOS.zip')
DLL = 'MJWPAC.DLL'
ARCHIVE_SHA = 'e6489220f052cdb9893b4c443e46fb46e19bbcbb2ae4798a5d0c6177eba00fcf'
SHA = 'b7bee77d3bdd8cc904d7e74e69cebf049b729a0279f253ec6f4d8ea5c2a6e016'
OBJECTS = ['PACDUDE', 'PACDATA', 'PACLIB']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-DTSC_C -DPHARLAP -K -c', '-Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-IW:\;S:\;B:\INCLUDE;P:\INC']


def original():
    """The DLL straight from the release archive (read only); it stands in the inner PACDUDE_.ZIP."""
    data = ARCHIVE.read_bytes()
    assert sha256(data).hexdigest() == ARCHIVE_SHA, 'not the Pacdude 3.01 archive'
    inner = zipfile.ZipFile(io.BytesIO(data)).read('PACDUDE_.ZIP')
    dll = zipfile.ZipFile(io.BytesIO(inner)).read(DLL)
    assert sha256(dll).hexdigest() == SHA, 'not the Pacdude 3.01-2 DLL'
    return dll


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    REF.mkdir(exist_ok=True)
    (REF / DLL).write_bytes(original())
    for f in SRC.iterdir(): (OBJ / f.name).write_bytes(f.read_text('utf-8').replace('\n', '\r\n').encode('cp437'))
    put('CC.CFG', CFG); put('TURBOC.CFG', []); put('TLINK.CFG', [])
    lib = r'P:\BC4\LIB'
    put('BUILD.LNK', [rf'{lib}\C0PHDLL +'] + [o + ' +' for o in OBJECTS[:-1]] +
        [OBJECTS[-1], DLL, 'MJWPAC.MAP', rf'{lib}\PHAPI L:\GALIMP L:\GSBLIMP {lib}\BCH286 /m /n /s /Twd', 'MJWPAC.DEF'])
    put('RUN.BAT', ['@echo off', r'path b:\bin'] + [f'bcc @CC.CFG {o}.C > {o}.LOG' for o in OBJECTS] +
        ['tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done', 'echo ok > LINK.OK', ':done'])
