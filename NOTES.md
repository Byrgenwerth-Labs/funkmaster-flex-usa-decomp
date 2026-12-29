# Notes

What is said here is about this release. NOTES.md of [Music 3000](https://github.com/lemiur/music-3000-europe-decomp) has the rest: the macros with their evidence, the forms that only the bytes explain, the studio's mistakes.

## Status, 2026-12-25

| | Functions | Bytes |
|---|---|---|
| **In `src/`** | **2,120 of 2,120** | 1,034,368 of 1,034,368, **100%** |

- All 93 files with functions are complete. lessons.c has only data, and all of it is right.
- `compare.py`, `rules` (0 [match] findings) and `build.py --types` all exit with 0. Since all files are complete, `compare.py` also checks that no constant is missing between two files. That showed the alignment of g_SinCosTable
  (video_vu.c): 128, not 64.
- 31 of the functions match only in a form that needed a judgement: the trace of the removed messages (26), `volatile` in sound.c (4), and two locals that are never read (process_mix_buffers).

## Judgements

Five forms in `src/` are judgements: MESSAGE_GONE(), `volatile` for four variables of sound.c, the two locals of process_mix_buffers, the macros for the squeezed picture, and DEBUG_ONLY() in InitSound.
The next sections have the evidence. Two more points, together with Music 3000:

- **The listing:** the assembler gets `-al=/dev/null`, as there. See "The compiler", "The listing".
- **No `p += 4;` at the end of setLoadImageTagsGeneral** (video.c): Music 3000 has it there, because its code shows it. Here the function matches with it and without it, so it is left out.

About one of the five:

- **DEBUG_ONLY()** in InitSound (sound.c) is taken over from Music 3000, as `do { } while (0)`. The code of this game shows only the first of its 14 places, by the order of two assignments; the others are there because Music 3000 shows
  them.

## The trace of the removed messages

In most functions nothing is left where Music 3000 prints a message. In 26 the code shows that a statement stood there that gives no instruction, but that the compiler doesn't move or join anything across.
`src/` writes it as `MESSAGE_GONE()`, which is `__asm__("")` (our name; include/library.h).

- `__asm__("");` in the places where Music 3000 prints makes all 26 match, down to the last instruction. Without it 2 to 58 instructions differ in each: 381 in all.
- 24 of the 26 are optimised, and there it matters most, because the compiler moves code. The two others are game_disc_in (wadload.c), where the cases of a switch do nothing but `break` and would be joined, and tutorials_mode_init
  (tutorial.c), where a `nop` moves.
- Music 3000 prints in 78 places of these 26 functions. `src/` has the macro in 60 of them, those that the instructions show:
  - 45 prove themselves: with that one left out and all others in place, the function differs, by up to 37 instructions.
  - 15 show only as a group. In game_disc_in at least one of every two neighbouring numbers needs it (10 places), in checkproduct at least one of the three in front of the first call, in printfixed one of the last two. Which one can't be
    told, so all of them stand there, as in Music 3000. A comment says so.
  - 18 aren't needed, whatever the others do, and are left out: 4 in _hum_a_tune_process, 3 each in huma_samplea_process_buttons and checkproduct, 2 each in huma_process_specific_buttons, huma_sampler_start_playback and
    Load_Video_to_mem, 1 each in FileReadAlloc and game_disc_in (`default`).
- `messages_gone` in `tools/rules.c` has the functions and the number of places in each. One more is a [match] finding.
- It isn't there everywhere. create_grid (griddraw.c) and init_video (vid_track.c) match only without it, though Music 3000 prints there. 148 unoptimised functions with messages match with it and without it.
- Tried in its place, and different: nothing, `;`, a text, the arguments alone, `(void) 0`, `({ })`, `if (0)`, `do { } while (0)`, an empty inline function with and without arguments, a variable that is set or read, a volatile read.
- **The line records show the same.** A statement without code leaves a line of its own in the debug info, an empty line leaves nothing. 57 of the 78 places have one. The other 21, ten in FileSystemInit and the
  eleven of game_disc_in, share a line with the statement beside them, where none can show. create_grid and init_video have none.
- By these records the trace isn't limited to the 26: 161 of the other 203 unoptimised functions that print in Music 3000, and all 33 that only have asserts there, have more records than our source gives. Their instructions don't need the
  statement, so `src/` leaves it out.
- The macro isn't DEBUG_ONLY(): with `__asm__("")` in its place InitSound differs.
- The seven real calls of scePrintf show that the messages went through a macro with a name of its own.
- What the macro really was isn't known. `__asm__("")` is the simplest thing that does what the code shows.
- Instructions that differ without any of them: FileSystemInit 58, _hum_a_tune_process 50, game_disc_in 41, new_envelope 39, huma_process_specific_buttons 24, huma_sampler_start_playback 19, FileReadAlloc 18, FileOpen 17,
  leeCdSync 17, set_bpm 13, hum_spawn_process 10, DecodeMovieToMem 9, hum_spawn_finished 9, getdjsquare 7, Load_Video_to_mem 6, PS_update_song_position 6, checkproduct 6, PS_trigger_note 4, dj_joypad 4, findNoteFast 4,
  huma_samplea_process_buttons 4, huma_sampler_stop_playback 4, init_ctrl_thread 4, printfixed 4, Hum_a_riff_close 2, tutorials_mode_init 2.
- new_envelope has an ASSERT in this place in Music 3000, not a message.
- In game_disc_in a statement that is only a register variable would do it as well, but not in the optimised functions. In tutorials_mode_init `j = 0; for (; j < 19; j++)` would, but nobody would write that.

## Volatile variables of the sound driver

The timer interrupt, the mixing thread and the main program share these four. sound.c defines them, and only there the code treats them as volatile:

| Variable | What the original shows | Without `volatile` |
|---|---|---|
| disable_sound_driver | its store stays out of the delay slot of a call (disable_sound_mixer), its load out of that of a jump (ctrl_thread) | 3 of 35 and 1 of 81 differ |
| timer100 | read again after each store (music4timer) | 13 of 43 differ |
| alarm_count | its store stays out of a delay slot (music4timer); the order of the loads (music4vb) | 3 of 43 and 11 of 44 differ |
| timer100check | the order of the loads (music4vb). The least certain of the four: `volatile` for timer_test would do as well | 11 of 44 differ |

PS_play (soundplay.c) does read disable_sound_driver in a delay slot. So the header had no `volatile`, only the definitions: `volatile int disable_sound_driver = 0;`. The compiler takes both together without a warning, and all functions
of sound.c and soundplay.c match that way. `globals.h` can stay as it is.

`__asm__("");` behind the store would give the same instructions in disable_sound_mixer, but it doesn't explain ctrl_thread, and Music 3000 has no message there.

## Locals that are never read: process_mix_buffers

process_mix_buffers (sound.c, 176 bytes) sets `x` and `fmix` and never reads them. This game's debug info doesn't list them, because sound.c is optimised here. Music 3000's does, where the file is unoptimised. Without both, 33 of 44
instructions differ. It is the line that sets `fmix` that does it; `x` alone changes nothing. `is_dead_local` in `tools/rules.c` allows these two and no others.

## The squeezed picture

The interface is laid out for 480 lines. An NTSC picture has 448, so this release squeezes each y to 14/15 around the middle, on its way into a list. `src/` has three macros for it (include/library.h, our names), 210 times in 48 functions:

| Macro | Use | Formula |
|---|---|---|
| `SQUEEZE_Y(y)` | a y in pixels | `((y) - 240) * 14 / 15 + 224` |
| `SQUEEZE_GS_Y(y)` | a y that is in the GS's units already | `SQUEEZE_Y(((int) (y) - 28672) / 16) * 16 + 28672` |
| `UNSQUEEZE_GS_Y(y)` | the way back | `((((int) (y) - 28672) / 16 - 224) * 15 / 14 + 240) * 16 + 28672` |

- They are for the reader, and every function that uses one matches. The names aren't recorded. That there were macros, and that they did nothing in a PAL game, shows in Music 3000: in the same places it has the plain y, and
  assignments of a member to itself for the second kind.
- **SQUEEZE_Y is only the middle of the formula; the shift and the 28672 stand outside**: `(SQUEEZE_Y(y + 20) << 4) + 28672`, where Music 3000 has `((y + 20) << 4) + 28672`. Two things show it:
  - Six functions squeeze a y that stays in pixels, and Music 3000 has the y alone there: the SetScissor of pod_leds (dj_supermixer.c), render_grid (griddraw.c) and VF_PrintKeyboard (vecfont.c), and EUI_ShowDoughnut, input_vol_vu_init and
    Video_frame_sprite.
  - In init_pod_graph_triangles (dj_supermixer.c) two of the four triangles have the shift inside the brackets: `SQUEEZE_Y((y + 15) << 4) + 28672`. A comment says so. The place is right all the same, to less than a dot.
- With the macro, the argument is what Music 3000 writes there, also where the compiler has folded it: `sample_edit_window_y1 + 28672` (sampedit.c), `vfx_layer_sprites_y[i] + y + 1` (vid_effect.c), `nCentreY - 240` (editorui.c), and
  `- 28672 - 32` behind it (process_row_column_at_cursor, griddraw.c). The `(int)` stands in the macro because of the lines of envelopeedit.c, whose y is unsigned: Music 3000 has no cast there.
- Eight places in six functions are written out:
  - A height, which needs only `* 14 / 15` or `* 15 / 14`: update_pointer (twice), process_row_column_at_cursor, VF_PrintKeyboard, VS_Play_Routine, and the width in Video_frame_sprite.
  - VS_Play_Routine adds the 224 in a statement of its own, and BF_IconEditIcon goes back to pixels, with `>> 4` in place of `/ 16`.
- Video_frame_sprite (video.c) squeezes the width instead of the height. That is the original's mistake (`// BUG`).
- The video part still counts 50 frames a second (`50.0f` in vid_effect.c and vid_fxproc.c, `25.0f` in video_ed.c and vid_track.c), though calculate_playtime (main.c) counts 60.

## What this game shows about Music 3000

What this game shows about it:

- **Taken over there (2026-12-25):** the forms that match here for snap_grid_to_cell, process_grid_selection and setLoadImageTagsGeneral, the steps of `iU1` in FX_MoveRG2BA, and the alignment of g_SinCosTable. In setLoadImageTagsGeneral Music 3000
  needs one statement more, the last `p += 4;`.
- **Still open there:** envelope_process_track, by two registers. That source matches here, so this game shows nothing more about it.
- Its accepted "member assigned to itself" (dj_supermixer.c, griddraw.c, qwerty.c, sample.c) is the macro of the squeezed picture.
- In process_channels and process_channels_dj_mixer, `"r" (Sgather)` in place of `"0" (Sgather)` gives the right code here.
- Its `compare.py` and `match` pair the halves of an address in the way that was wrong here, see "Checks".

## The program

- SLUS-20785, *Funkmaster Flex: Digital Hitz Factory (USA)*, 2004. The records name the source folder `C:\source\MUSIC3~1\ee`: it is Music 3000.
- 2,120 functions of the studio in 93 files (1,034,368 bytes), and lessons.c. vramview.c of Music 3000 isn't in it. The programs of the vector unit in `.vutext` (12,320 bytes) are in `vu/` and aren't counted.
- 2,097 functions have a namesake in Music 3000. 23 are new, 13 of Music 3000 are gone. Nine have another prototype: ChangeEnvelopeProperties, new_instrument, memcardtext_save_failed_memory, resize_riff, prime_riffedit, VS_trim_video,
  Load_Video_Library_Riff, vfx_init, tutinput.
- The 1,114 recorded names for numbers are the same, with the same values.

## What differs from Music 3000

- **The messages are gone.** Music 3000 calls scePrintf 760 times, this release 7 times (comms 1, main 1, newmem 2, slider 2, sound 1). The macros left no loop and no jump, but see "The trace of the removed messages". The
  test in front of a message is still there. printf has 22 calls, in place of 7.
- **The asserts are gone, too**: 11 `break 0` are left of 65 (button 1, comms 3, humatune 1, newmem 2, video 4), and "no sync" is only the call of sceGsSyncPath, 69 times.
- **The picture has 448 lines**: see "The squeezed picture". Tables in dj_supermixer.c, humatune.c and options.c also differ by a few lines.
- **Memory:** functions that make something now say when there is no room (resize_riff, new_instrument, riff_to_work_buffer, prime_riffedit, vfx_init), and their callers ask. Loading counts the free places first.
- **Undo** has its own functions for its lists, and unused envelopes are looked for like unused notes, not counted.
- **Memory cards:** a save that already exists is taken apart file by file, and the texts and the order of the questions are others. The game's directory is BASLUS-20785.
- **Films:** VS_trim_video looks at all riffs of a film and cuts off what none of them uses.
- **The screen's buffers** (screen.c): g_DrawNorm, g_DrawFlip, g_DispNorm and g_DispFlip in place of `db`. VIDEO_ED_PREVIEW_X, Y, W and H (video_ed.c) are no variables any more. set_dither_matrix is gone.
- **Texts**: `american.txt` and `tut_american.txt` in place of the English ones.
- Changed variables: `movie_loader` is `char [1000][128]`, `new_riff_nrs` has 1,024 entries, `bpm_fast_lookup` 999, and `progress_lastwidth` is an int.

## The compiler

**SN Systems' `ee-gcc 2.95.3` build 1.36 with SN's GNU assembler.** Music 3000's source as it was at first, in the files that compiled (1,339 functions):

| Release | Functions that match |
|---|---|
| **2.95.3-136** | **1,066** |
| 2.95.3-114 | 361 |
| 2.95.2-273a | 361 |

- The other two store `$ra` with `sd`, and in another order; the original and 1.36 with `sq`.
- **Assembler:** the debug info has the text `GNU as v2.9-ee-991111b`. That is the text of `as.exe`, which all three of SN's packages have, with the same contents. `Ps2EeAs.exe` has no such text.
- **Music 3000 has the same text**, so it was assembled with this `as.exe`, though its compiler is Sony's. Its NOTES.md says so, too, since 2026-12-25. In a copy of that project it gave the same 2,109 functions as Sony's 991111a.

### The listing

The assembler gets `-al=/dev/null`: it makes a listing, which nobody keeps. Without one it adds four `nop` to a loop of Load_Video_Library_Riff in Music 3000 that the original doesn't have; NOTES.md there has the evidence.
**Nothing in this game shows it:** all 2,120 functions match with it and without it. It is here because the two games come from the same source and the same assembler. Why the original's build made a listing isn't known.

### The optimised files

12 files: the 11 of Music 3000, and sound.c. The same source with other flags, 279 functions that compiled:

| Flags | Functions that match |
|---|---|
| **`-O2`, dj_supermixer.c `-O1`** | **209** |
| `-O3` | 151 |
| `-O2 -fno-gcse` | 129 |
| `-O2 -fno-schedule-insns` | 67 |
| `-O1` | 66 |

dj_supermixer.c: 42 functions with `-O1`, 2 with `-O2`.

### The files without small data

`-G0` in place of `-G8`: the same ten files as in Music 3000. All their small globals stand in `.data` or `.bss`, and no other file has one there, apart from one table of two in sampleariff.c.

## The untouched drafts

| Size | Unoptimised functions | Drafts that match |
|---|---|---|
| under 256 bytes | 992 | 968, 98% |
| 256 to 1,023 bytes | 587 | 472, 80% |
| 1,024 bytes and up | 198 | 115, 58% |
| all | 1,777 | 1,555, 88%; 65% of the bytes |

Seven don't compile: BuildPackets, JML_LoadFile, LoadModel, drawtutmessage, not_apply_changes, strFileOpen, vfx_reject_changes.

## How `src/` was made

1. A script took each file of Music 3000, left out what isn't in this game, put in the declarations that changed, and compiled each function in two forms: as it stood, and without the messages. What matched stayed (1,771).
2. The other 349 were fitted by hand, with this game's machine draft and the recorded lines as evidence.
3. Comments: for the 339 functions whose code differs from Music 3000 by more than messages, each comment was read against this game's code. In the 1,749 others the code is the same, so the comments of Music 3000 hold; there only those
   with numbers, names of files or frames were read. 12 were wrong or incomplete here and are corrected.

What helped with the optimised files is in `docs/idioms.md`, "Found in Funkmaster Flex".

## Checks, 2026-12-25

- Planted mistakes (`mutate -s src -n 1`), one in each function: 1,210 that compile, 6 unnoticed, all read and harmless: three names inside `sizeof()` of the same size (note.c, soundfx.c, trackenv.c), `while (2)` for `while (1)` twice
  (main.c, qwerty.c), and `>=` for `>` at the limit of a value that is cut off there (process_allpass).
- The same for the ten files that changed when the 31 functions came in, with two to four seeds each: 796 that compile, 4 unnoticed, read and harmless: another name of the same size inside `sizeof()` twice (soundfx.c, dj_supermixer.c),
  `while (2)` (tutorial.c), and `<=` for `<` at a limit where the value is cut off (process_allpass).
- video.c again, with FX_MoveRG2BA in it: 76 that compile, all noticed.
- What was changed in the tools:
  - `rules.c` knows the forms of "Judgements": `messages_gone` has the functions with MESSAGE_GONE() and how many places each has, `is_dead_local` the two locals of process_mix_buffers.
  - `compare.py` and `match` pair the two halves of an address by the register. A `lui` belongs to the low half that uses its register; before, two addresses in the same variable could be exchanged (PS_check_envelope_tracks was a false
    alarm).
  - `stabs.py` knows the size of SN's 128-bit integers. `sceDevGifCnd` had a bit-field of 128 bits, which made `build.py --types` fail. Only that line of types.h changed.
  - From the setup: `extract.py`, `elf.h`, `draft.c` and `rules.c` treat SN's 2.95 like Sony's 2.9; `draft` gives a function pointer the parameters that globals.h has; `carry.sh` came over from Go Go Golf.

## Not checked

- Nothing was run.
