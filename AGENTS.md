# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. All functions match. One that no longer does leaves `src/` and goes to
  `notes/open/NAME.c`, with what differs and what was tried.
- **Start from [Music 3000](https://github.com/lemiur/music-3000-europe-decomp):** it is the same game from another compiler, and 2,097 functions have a namesake there. Keep its comments only where they are true here.
- **Names** are the recorded ones, odd spellings included. 48 locals of the optimised files have no record; their names are ours and marked so. The debug info also has names for the game's numbers (`include/constants.h`):
  use them where the number has that meaning, and only in files whose debug info has them. A number without such a meaning stays a number, unless a hardware manual names it.
- **Generated files:** `include/types.h`, `constants.h`, `functions.h`, `globals.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **The compiler:** SN Systems' ee-gcc 2.95.3 build 1.36 for every file, with the GNU assembler that SN ships beside it. 81 files are built with `-O0`, 11 with `-O2` and dj_supermixer.c with `-O1`; 10 have `-G0`. Compile only through
  `tools/build.py`, `tools/compare.py` or `match`: they apply the settings of `config/toolchain.json`. NOTES.md has the evidence for each.
  The assembler makes a listing (`-al=/dev/null` in "asflags"): Music 3000 shows it, no function here does.
- **Texts:** the game's are cp850. `src/` is UTF-8, and the build converts it.
- **Drafts** (`build/bin/draft NAME`) are a start, not a finished function: read them against `show.py NAME`, and settle every `??` and every `structure:` note. There are none for the optimised files.
- **Messages:** this release has almost none. Where Music 3000 calls `scePrintf` or an assert, write nothing; in an empty `if` that is left, the comment `// nothing under this test in the release; Music 3000 prints "..."`.
  `MESSAGE_GONE()` stands only in the 60 places, in 26 functions, where the instructions show that something was left. `messages_gone` in `tools/rules.c` has the list, and NOTES.md the evidence.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them. SQUEEZE_Y, SQUEEZE_GS_Y and UNSQUEEZE_GS_Y are for the picture of 448 lines (NOTES.md, "The squeezed picture").
- **`do { } while (0)` outside a macro (R17):** only in sample_edit_button_click (sampedit.c), twice, where the original has both jumps of such a loop. `is_once_loop` in `tools/rules.c` has the list.
- **Odd forms (R17)** stand only where the original's code shows them: `if (0)` around code that the original still has behind a jump, and a member assigned to itself. A local that is set and never read needs the debug info as proof; `x` and
  `fmix` of process_mix_buffers (sound.c) have it from Music 3000 (`is_dead_local` in `tools/rules.c`).
- **`volatile` (R17):** a global needs a `// volatile: <evidence>` note. Four variables of sound.c are `volatile` where they are defined and not in the header, as the original's code shows. A `volatile` local is never allowed.
- **Empty tests (R17).** At `-O0` this compiler keeps an empty `if`, so the instructions prove it. `rules` accepts it where the function matches, and asks for a comment in the braces.
- **Inline assembly (R18):** only where the original has instructions that C can't give, and only for the stretch that has them.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games.
