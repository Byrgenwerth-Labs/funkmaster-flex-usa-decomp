<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Funkmaster Flex. USA. Music 3000, under other lights. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Funkmaster Flex: Digital Hitz Factory*<br>
*(PlayStation 2, USA): C that the original compiler turns back*<br>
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

A byte-matching decompilation of **Funkmaster Flex: Digital Hitz Factory**, PlayStation 2, SLUS-20785: the American version of Music 3000. The executable has full debug info, so types, names, source files and lines are the originals.
81 of the 93 files with functions were built unoptimised, 11 with `-O2` and one with `-O1`.

**Progress: done.** All 2,120 functions of the game's own code (1,034,368 bytes) compile to the original's bytes, with the constants and variables of all files.

NOTES.md says what differs from Music 3000, how the compiler was found, and which forms in the source are judgements.

[Music 3000](https://github.com/Byrgenwerth-Labs/music-3000-europe-decomp) (Europe) has a decompilation of its own, and this source started as a copy of it: 2,097 functions have the same names. That game was built with Sony's compiler and still has its debug messages.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the disc's `SLUS_207.85` in `orig/`. SHA-1: `fd1814e7762d24d089c264c6d096a63cb1ef12ee`. For `near`, also `SLES_513.63` of Music 3000 (Europe), if you have it. Without it, `near` only looks in this game.
2. Get `ee-gcc2.95.3-136` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json` or set `HH_COMPILERS` (for the C tools it has to be set in WSL). The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and
   Sony's preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 2,843 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 40 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py create_palette                       # prototype, locals, original source lines and instructions with names
python tools/show.py palette.c                              # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/draft create_palette                            # a first draft in C; also FILE.c, or all -o DIR
build/bin/match create_palette                            # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match palette.c                                   # one line for each function in the file
build/bin/near create_palette                             # near-twins in this game
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Settle those that show another structure, such as an `else` or a value in a declaration, before a function is finished. Missing braces and line breaks are layout. NOTES.md says which are left, and why they stay.
- `DECLARE` lines are about variables: size, contents, static or not. They are the only check of lessons.c, which has no function.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->2,120 of 2,120 functions matched (100%), 1,034,368 of 1,034,368 bytes (100%).

<!-- whole:figures -->With the libraries that the program contains: 2,970 of 3,084 functions (96.30%), 1,173,568 of 1,215,212 bytes (96.57%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/funkmaster-flex-usa-decomp) shows these.

<!-- linked:figures -->Linked: 42 of 93 files, 233,488 of 1,034,368 bytes (22.57%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 1,034,368 of the 1,234,484 bytes of code in the executable (84%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 13 | 3,780 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 6,092 |  |

The programs for the vector units, 12,320 bytes, are here: 3 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_207.85 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: most of Sony's libraries; and those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 951 functions 850 match (139,200 bytes), with everything they refer to; 101 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. Some files are still in several pieces, with a number at the end of the name (`graphdev_2.c`). The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems' `ee-gcc 2.95.3` build 1.36, C, without any workaround |
| Assembler | the GNU `as.exe` of the same package, `2.9-ee-991111b` |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8 -al=/dev/null` |
| `-O1` in place of `-O0` | dj_supermixer |
| `-O2` in place of `-O0` | envelope, fft, file, griddraw, humatune, djsound, soundfx, spectrum, sound, soundplay, video |
| `-G0` in place of `-G8` | main, sound, dj_supermixer, fft, file, humatune, soundfx, soundplay, spectrum, video |

NOTES.md has the evidence.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `ee` |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `NOTES.md`, `AGENTS.md` | what is known and open; the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round on the finished source (2026-12-25) planted 1,686 mistakes that compile, and 7 of them still matched. All were read, and none is a hole,
because they compile to the same code: `while (2)` for `while (1)` twice, and another variable of the same size inside `sizeof()` five times.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The programs of the vector unit (12,320 bytes) are in `vu/`. The figures don't count them.
- 48 locals of the optimised files have names of ours, because the debug info doesn't list them. They are marked `// our name`.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the source doesn't match without
them: mostly the messages of `memcardtext.c` and `progress.c`, in several languages. They belong to their owners. This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
