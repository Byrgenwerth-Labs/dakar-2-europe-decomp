<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Dakar 2. Europe, 2002. A road between two races. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Dakar 2 (Europe)*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **Dakar 2 (Europe)**, PlayStation 2, SLES-50879, of 2002-11-28. Its executable has the debug info, so types, names, source files and lines are the originals. It is optimised.
The studio's next game, XGRA, shares its libraries and has two decompilations of its own, [the American release](https://github.com/Byrgenwerth-Labs/xgra-usa-decomp) and [a prototype](https://github.com/Byrgenwerth-Labs/xgra-prototype-decomp).
Where this game has the same functions, their source was the start.

**Progress: 1,855 of 1,864 functions** of the game's own code compile to the original's bytes, 96.94% of 759,044 bytes: 957 of the 958 functions in the studio's libraries and 898 of the game's own 906. 105 of the 111 files with functions are
complete, constants included. Nine functions are open: `notes/open/` has the best version of each, and "Not done yet" below lists them.

NOTES.md says how the compiler was found, what this game has in common with XGRA, which odd forms the source has and why, which mistakes the original has, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the release's executable in `orig/` as `SLES_508.79` (9,329,596 bytes; it has this name on the disc). SHA-1: `13642616fa4aa5dee34c2451174e491f7b71ccd3`
2. Get `ee-gcc2.95.3-114` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and Sony's
   preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py` has to come first: it writes `include/fefonts_data.h`, without which FEFONTS.c doesn't compile. Then `python tools/build.py --types`: all 5,360 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` (about a minute) must say `1855 of 1864 functions match` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

Three tools use XGRA as well, if you have it. None of the steps above needs it:

- `tools/xgra.py` prints XGRA's version of a function. Clone its two repositories and set `HH_XGRA` and `HH_XGRA_PROTOTYPE` to their folders, or put them beside this one.
- `near` also looks for near-twins in the American executable, `orig/XGRA_SLUS_206.32.elf` (SHA-1 `e442b3063ad9dd5515d1071204e0ba4ff14ab7d4`).
- With that file and the prototype's, `orig/XGRA_SLES_000.00` (SHA-1 `d3f700c5545f447dacd966306c179b3d34e660fc`), in place, `extract.py` writes `config/relatives_locals.csv` anew.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py VehicleRepair                      # instructions with source lines, inlined functions, variables with registers
python tools/show.py ParisDakar2/CODE/MAIN/src/Hud.c    # a file's functions, in order
python tools/texts.py Game.c                            # the texts that a file's functions, or one function, use
python tools/xgra.py FontPrint                          # XGRA's version, if you have it (-p: the prototype's too, without its asserts; -a: with them)
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
python tools/records.py Detail.c                        # variables and blocks in the debug info, ours against the original's (no file: all of src/)
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match FontPrint                               # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match ParisDakar2/CODE/MAIN/src/Hud.c         # one line for each function in the file
build/bin/draft ParisDakar2/CODE/MAIN/src/Hud.c         # the variables at the top of a file, with their values
build/bin/near FontPrint                                # near-twins in this game and in XGRA
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the records suggest another form. In optimised code many of these lines come from inlined functions and mean nothing.
- `CONSTANTS`, `ORDER` and `DECLARE` lines are about the constants and variables of a file as a whole. `ABSENT` is a static function that nothing calls yet, so that the compiler drops it.
- "2 files count without their lost texts": Menu.c and pdvfx.c each have a text that no code reads. NOTES.md, "Accepted forms", 14.
- To try an open function, copy its code from `notes/open/NAME.c` into its file, in the order of `python tools/show.py FILE.c`. Some notes have a variable of the file as well, or say which header needs what.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` limits the parallel jobs.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->1,855 of 1,864 functions matched (99.52%), 735,780 of 759,044 bytes (96.94%).

<!-- whole:figures -->With the libraries that the program contains: 2,625 of 2,872 functions (91.40%), 879,792 of 953,400 bytes (92.28%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/dakar-2-europe-decomp) shows these.

<!-- linked:figures -->Linked: 85 of 111 files, 378,620 of 759,044 bytes (49.88%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 759,044 of the 1,012,412 bytes of code in the executable (75%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 154 | 22,784 | part of every PS2 game |
| Logitech's library for steering wheels | 30 | 7,500 | Logitech's |
| Without a name: the space between functions, and small pieces of the libraries |  | 5,700 |  |

The programs for the vector units, 51,328 bytes, are here: 1 file in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLES_508.79 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 824 functions 770 match (144,012 bytes), with everything they refer to; 54 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which files</b></summary>

`src/` is the original's `X:/Dev/`: `ParisDakar2/CODE/MAIN/src/Vehicle.c`, `Libraries/MATHS/inc/vecmat.h`. `ParisDakar2` is the game's name in its own paths. The files keep the spelling of the debug info. An inline function of a header
stands once, in its header; the debug info tells which instructions came from which of its lines, and `config/inlines.csv` has the result.

**In `named/`:** zlib and the two C++ files of MATHS (`Spline.cpp`, `Bezier.cpp`). Sony's, Logitech's and the C library have no debug info; a part of them is in `named/`. `tools/game.h` and the top of `tools/stabs.py` decide this.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems ProDG for PS2, `ee-gcc2.95.3-114` (`cc1.exe`), C |
| Assembler | SN's own, `ps2eeas.exe` of the same release |
| Preprocessor | Sony's `2.9-ee-991111` |
| Flags | `-O2 -g -G8 -ffast-math`; the files of `Libraries/FeckLib` without `-ffast-math`. Assembler `-g -G8`. Not `-fno-common` |

NOTES.md has the test of the combinations. There are no workarounds in the compiler.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C and the headers with inline functions, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/fefonts_data.h` | not in the repository: the game's fonts, which `extract.py` writes from your executable. git ignores the file |
| `include/library.h` | our macros, and what the game uses of other people's libraries: functions, registers and values. Written by hand |
| `include/names.h` | constants that no debug record has, each group with its proof. Written by hand |
| `config/functions.csv`, `headers.csv`, `header_lines.csv`, `variables.csv`, `symbols.csv`, `relatives_locals.csv` | generated by `extract.py`: functions, lines of headers, variables and symbols, and the locals of XGRA's functions |
| `config/inlines.csv` | generated by `tools/inlines.py` from the functions that match: which inline function stands on which lines of a header or a .c file |
| `config/original_asm.csv`, `accepted.csv`, `lost_texts.csv` | functions that were assembly in the original; single places with a form that a rule forbids, each with its evidence; texts that no code reads. `rules` and `compare.py` check them. AGENTS.md says when |
| `config/toolchain.json` | compiler, flags, and the include folders of each project |
| `docs/idioms.md` | which C gives which instructions. The first section is about this game |
| `notes/open/` | the best version of each function that isn't in `src/`, `NAME.c` |
| `NOTES.md` | what is known about the game's source and the compiler, and what is open |
| `AGENTS.md` | the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again. A round on the finished source (`mutate -s src -n 1 -r 7`) planted 1,290 mistakes. 1,231 of them compiled, and 7 of these still matched. All were read, and none
is a hole: they compile to the same code, or change the size of a local array within its padding. In another test each of the 16,335 addresses in the matching functions was changed in the original, one at a time. All but 14 were noticed, and in
those the other address holds the same value. NOTES.md, "Tests of the tools", has the details.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- Nine functions are open. NOTES.md, "The open functions", says what is known about each.

  | function | file | instructions that differ | why it is open |
  |---|---|---|---|
  | CameraReplayCamSelect | Camera.c | 3 of 86 | the address of a variable is loaded in another way |
  | DakPAdd | dakpart.c | 12 of 161 | two registers are swapped |
  | VehicleAIPositionInit | VehicleAI.c | 31 of 680 | two registers are swapped |
  | VehicleControlAINear | VehicleAI.c | 18 of 911 | a test is left whose body is gone |
  | VehicleLoadVehicle | Vehicle.c | 12 of 127 | a member was read that nothing uses, and nothing shows which one |
  | VehicleResetVehicle | Vehicle.c | 20 of 563 | seven values have other places on the stack |
  | WorldRender | World.c | 11 of 1,599 | three values have other places on the stack; five to eight unknown locals are missing |
  | WorldTrainRender | World.c | 20 of 78 | the train's address is taken twice in the original |
  | XRenderObject | xrender_ps2.c | 22 of 1,611 | the same instructions stand in another order |

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The names of over 200 locals and inline functions and of many constants are ours, because the debug info doesn't have them. They say `// our name`, or stand in `include/names.h`. Others come from XGRA.
- Several forms of source can give the same optimised code. Where the records suggest another form than ours, `match` says so; these notes were not settled one by one.

</details>
<details>
<summary><b>Credits</b></summary>

The tools come from the decompilations of [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), Go Go Golf and XGRA. The compilers are kept by [decompme](https://github.com/decompme/compilers).

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. One source file, FEFONTS.c, was nothing but the game's fonts as numbers (340,424 bytes):
they aren't here either, and step 3 of the setup takes them from your executable. The texts that stand in the code are here, because the source doesn't match without them. They belong to their owners.
This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
