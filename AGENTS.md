# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. A function that differs, or that matches only with a guess, doesn't stand in `src/`:
  its best version goes to `notes/open/NAME.c`, with what differs, why it stays open and what was tried.
- **Commands:** `python tools/show.py NAME` shows the original, `build/bin/match NAME` compares one function, `build/bin/rules [FILE.c]` checks the source, `python tools/records.py FILE.c` compares the recorded variables and blocks. Before a change counts, `python tools/compare.py` and
  `build/bin/rules` must end with exit code 0, and no function that matched may be lost. If header lines moved, run `python tools/inlines.py` behind `compare.py`.
- **Start from XGRA,** the studio's next game with the same libraries, if you have it: `python tools/xgra.py NAME` prints its version. The [American release](https://github.com/lemiur/xgra-usa-decomp) is optimised like this game but nine months younger, the
  [prototype](https://github.com/lemiur/xgra-prototype-decomp) (`-p`) two months older: a function here can agree with either, or with neither. Keep their comments only where they are true here. Most of the game's own functions have no relative there.
- **Asserts and debug messages:** the asserts of XGRA's prototype left nothing here, no text and no test. Write nothing in their place. `DebugPrintf` and `printf` are real functions, and this game calls them more often than XGRA does; write the calls that the code has
  (`python tools/texts.py NAME` shows the texts).
- **Names** are the recorded ones, odd spellings included. A local that the compiler did without isn't recorded: take XGRA's name (`config/relatives_locals.csv`), else a plain name in the same style that says `// our name`. An inlined function has no name in the debug
  info: it is XGRA's, or ours and says so.
- **Constants:** look for a recorded enum first; `include/types.h` has hundreds. `include/names.h` has names of the original's, from the asserts of XGRA's prototype, and names of ours. A name of ours needs proof of its meaning (the function that takes the number, a
  table, a text of the game) and several places that use it. A number without proof stays a number. Values of Sony's libraries have Sony's names and stand in `include/library.h`. Write flags as `A | B`, and `~A` where the original clears one. A replacement can change the
  code where the type changes (`& 0xFFFFFFFD` is unsigned, `& ~2` is not).
- **Generated files:** `include/types.h`, `functions.h`, `globals.h` and most lists in `config/`. Change `tools/extract.py`, not the files. `config/inlines.csv` comes from `tools/inlines.py`.
- **Nothing from the executable** stands in the project. What the original's source had as a dump of a resource (FEFONTS.c) is written out by `extract.py` (`CONTENTS`) into `include/*_data.h`, which git ignores.
- **Inline functions:** one that several files use stands once, in its header under `src/`, and the headers have only what this game uses. A change in a header can break functions in many files: run `compare.py` afterwards, not only `match NAME`.
- **Globals in several files:** some come from headers without `extern`; `include/globals.h` lists them. With -fcommon that is one variable. `rules` allows it where the records show it.
- **The compiler** needs no workarounds. Libraries/FeckLib is compiled without `-ffast-math`, everything else with it. Compile only through `tools/build.py`, `tools/compare.py` or `match`. NOTES.md has the evidence.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **Dead code (R17):** at `-O2` the comparison doesn't prove a local that is never read, an empty `if`, or a statement without effect. They are left out, even where XGRA has them.
- **Accepted forms (R17, R4)** stand only where the original's code shows them, and a comment never excuses one. `config/accepted.csv` lists each single place with its evidence: a value that nothing reads, a statement that stands twice, an empty macro, an empty `if`, code
  that is never reached. `rules` compiles each without the form, and the entry counts only while the function matches with it and has other instructions without it. NOTES.md, "Accepted forms", has the evidence for all. For a new place, show the original's
  instructions and what differs without the form, and put the function into `notes/open/` until it is accepted. A form whose contents nobody can know (which member was read, which locals are missing) isn't accepted, though the function may match with a guess.
- **`volatile` (R17):** a global or a member needs a `// volatile: <evidence>` note, which says what the code does. The tables are VOLATILE and VOLATILE_GLOBALS in `tools/extract.py`. A `volatile` local is never allowed.
- **Inline assembly (R18):** only where the original has instructions that C can't give, and only for the stretch that has them, through a macro of `include/library.h` or in an inline function of a header. Six functions of Weather.c are (nearly) nothing else. In an inline
  function of a `.c` file it needs `// our name` and lines in `config/inlines.csv` that prove it. A function that was assembly as a whole is listed in `config/original_asm.csv`.
- **Bytes of a colour (R4):** a macro may index them, `((u8 *) &(colour))[1]`, when the value is a sFeckColour. Outside a macro, or for another type, it stays a finding.
- **Calls without a prototype (R25):** where the original's code shows one, the file hides the prototype with `#define F F_with_prototype` in front of its includes and a `RULE-EXCEPTION: R25` note. `functions.h` keeps it for the others. docs/idioms.md says how to see it.
- **Lost texts:** `config/lost_texts.csv` has one of Menu.c and one of pdvfx.c, each with its address. Their code is lost, so don't make it up.
- **Mistakes of the original** stay in the source, with a `// BUG:` comment where the code proves them.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced, at most 150 columns, and a banner with one or two lines that say what the function does. Functions stand in the order of the original's lines, not of their
  addresses. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block. `long` is 64 bits, pointers and `int` are 32.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter, Go Go Golf and XGRA projects, so parts of it speak of those games, or of settings that aren't needed here.
