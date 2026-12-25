# Funkmaster Flex: Digital Hitz Factory decompilation (USA)

A byte-matching decompilation of **Funkmaster Flex: Digital Hitz Factory**, PlayStation 2, SLUS-20785: the American version of Music 3000. The executable has full debug info, so types, names, source files and lines are the originals.
81 of the 93 files with functions were built unoptimised, 11 with `-O2` and one with `-O1`.

**Progress: 2,119 of 2,120 functions** of the game's own code compile to the original's bytes, 99.9% of 1,034,368 bytes, and 92 of the 93 files with functions are complete. The last function, `FX_MoveRG2BA` in `video.c`, differs in 16 of
its 210 instructions, all by their order: `notes/open/` has the best version, with what was tried.

NOTES.md says what differs from Music 3000, how the compiler was found, and which forms in the source are judgements.

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the source doesn't match without
them: mostly the messages of `memcardtext.c` and `progress.c`, in several languages. They belong to their owners. This is an unofficial project, not connected with the game's developer or publishers.

[Music 3000](https://github.com/lemiur/music-3000-europe-decomp) (Europe) has a decompilation of its own, and this source started as a copy of it: 2,097 functions have the same names. That game was built with Sony's compiler and still has its debug messages.

## Setup

1. Put the disc's `SLUS_207.85` in `orig/`. SHA-1: `fd1814e7762d24d089c264c6d096a63cb1ef12ee`. For `near`, also `SLES_513.63` of Music 3000 (Europe), if you have it. Without it, `near` only looks in this game.
2. Get `ee-gcc2.95.3-136` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json` or set `HH_COMPILERS` (for the C tools it has to be set in WSL). The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and
   Sony's preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 2,843 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 40 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Working on a function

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

## Compiler

| | |
|---|---|
| Compiler | SN Systems' `ee-gcc 2.95.3` build 1.36, C, without any workaround |
| Assembler | the GNU `as.exe` of the same package, `2.9-ee-991111b` |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8` |
| `-O1` in place of `-O0` | dj_supermixer |
| `-O2` in place of `-O0` | envelope, fft, file, griddraw, humatune, djsound, soundfx, spectrum, sound, soundplay, video |
| `-G0` in place of `-G8` | main, sound, dj_supermixer, fft, file, humatune, soundfx, soundplay, spectrum, video |

NOTES.md has the evidence.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `ee` |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `notes/open/` | the function that doesn't match, with what was tried |
| `NOTES.md`, `AGENTS.md` | what is known and open; the source rules |

## Is the comparison to be trusted?

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round on the finished source (2026-12-25) planted 1,686 mistakes that compile, and 7 of them still matched. All were read, and none is a hole,
because they compile to the same code: `while (2)` for `while (1)` twice, and another variable of the same size inside `sizeof()` five times.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp), where the tools come from.

## Not done yet

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The programs of the vector unit (12,320 bytes) are not covered.
- 48 locals of the optimised files have names of ours, because the debug info doesn't list them. They are marked `// our name`.
