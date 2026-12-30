# Pacdude 3.01-2, 1996-05-22 (Worldgroup 2 DOS) / pacdude-dos: HANDOFF (2026-12-23)

**Status: byte-identical.** `out/MJWPAC.DLL` is TLINK's own output, 35,480 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `b7bee77d3bdd8cc904d7e74e69cebf049b729a0279f253ec6f4d8ea5c2a6e016`.

    python3 build.py        # deletes obj/, out/ and ref/, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

| Seg | Content | Bytes | Data diff | Relocs | Reloc diff |
|---|---|---|---|---|---|
| 1 | start-up, code | 424 | 0 | 12 | 0 |
| 2 | PACDUDE, code (21 functions) | 12,717 | 0 | 828 | 0 |
| 3 | PACDATA and PACLIB, code (25 functions, packed by TLINK) | 2,772 | 0 | 166 | 0 |
| 4 | PACDUDE, data | 754 | 0 | 5 | 0 |
| 5 | PACDATA, data | 2,324 | 0 | 0 | 0 |
| 6 | PACLIB, data | 5,308 | 0 | 0 | 0 |
| 7 | start-up, data | 152 | 0 | 0 | 0 |
| 8 | stack | 0 | 0 | 0 | 0 |

Header and NE tables: 0 of 512 bytes differ. Relocation records: 1,011 of 1,011.

## The original

Archive (only read): `2 Modules/Games/Pacdude/Pacdude 3.01 DOS.zip` (SHA-256 `e6489220...`); the DLL stands in its inner
`PACDUDE_.ZIP`. `INSTALL.CFG` says version 3.01-2, "for Worldgroup 2.0 and up"; `FILE_ID.DIZ` still says 3.00.

It looks like Majorware's own release: Majorware's installer and texts, DLL dated 1996-05-22, no trace of Elwynor or of
a crack, and the activation check is complete (it follows the pattern of the same vendor's Mutants! 3.17). The outer
files are dated 2003, so somebody packed the archive again then. There is no second copy of this DLL to compare with.

`MJWPACX.MSG`, `MJWPAC.MDF` and `MJWPACHI.DAT` in the inner archive have a password. It was not attacked; the build does
not need them. So the message numbers in `SRC/MJWPACX.H` are read from the code, and all names but `ACTIVATE` and
`PLAYKEY` (from `PACDUDE.DOC`) are ours.

## Files

- `SRC/PACDUDE.C` (game), `PACDATA.C` (tables, variables), `PACLIB.C` (registration, file and RIP routines),
  `PACDUDE.H`, `MJWPACX.H`, `MJWPAC.DEF`. C only, no inline assembly. The sources are UTF-8; `prepare.py` turns them
  into code page 437 for the compiler.
- `SRC/LICENSE.H`: the constants of the activation check, read from the released DLL. **Do not publish, print or commit
  it.** The same goes for `out/`, `ref/` and `obj/` (vendor files, and a copy of `LICENSE.H`).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader).
- `analysis/`: `view.py`, `lift.py` (pseudo-C) and `flow.py` list the code, `fdiff.py` compares function by function.
  They leave out the activation check and the routine that calls it. `nedis.py` is the raw disassembler and does not.

`PACLIB.C` is based on `MUTRIP.C` and `MUTREG.C` of our Mutants! 3.17 reconstruction (same vendor, same library).

## Toolchain

All vendor tools, run in DOSBox Staging from `research/wg200-patches` (read-only); `build.py` checks the hashes.

| | |
|---|---|
| Compiler | Borland C++ 4.52 `BCC.EXE` (`d9ac724e30c1`), options of the Worldgroup SDK's `MAKDLL.CFG` |
| Linker | TLINK 7.00 (`9e6a56c81c8f`), `/m /n /s /Twd` |
| Start-up object | Phar Lap 286 `BC4\LIB\C0PHDLL.OBJ` (`dcfbc031cab0`) |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`) and `BCH286.LIB` (`94a1700887d9`); Worldgroup 2 `GALIMP.LIB` (`ca6ef38bf659`), `GSBLIMP.LIB` (`dfaffac657aa`) |

Flags: `-2 -P-c -d -mh! -h -Tt -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches and `-g255`.

- With `-O` (as in the Major BBS 6 SDK) the game code does not match.
- `BCH286.LIB` only gives the start-up object's `__stklen`; `FPDMY.OBJ` and `MATHH.LIB` are not in this DLL.
- The six warnings (`atol` used as an index) are expected.

## What is certain and what is not

The match proves code and data, not names, comments, layout or file names. That there were three source files follows
from the data segments. `spare` in `PACDATA.C` and in `struct hiscore` is never used: size and place are certain, the
types are guesses.

## Found in the original, and kept

- `movepac` leaves the number 2 in the square Pacdude leaves, not the character '2'. It works by accident: `atol` makes
  0 of it, and squares 0 and 2 are both shown as a blank.
- After a game is started from the menu, substate 2 is replaced by 1 at once; the same after the scores and the help.
- `newlevel` already places Pacdude and the ghosts, and both of its callers do it again.
- `hiscores` lists up to 11 players; the documentation promises ten.
- `regcheck` clears only the first 30 bytes of a new demo record, and copies up to 50 bytes into a key of 25.
- The RIP routines are linked in, but the game calls none of them.

Not done: the DLL was not run on a BBS. The archive was not changed. Nothing committed.
