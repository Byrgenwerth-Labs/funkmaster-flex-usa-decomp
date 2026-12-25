// language.c -- the texts of the game. The table has room for one language. init_Language knows the files of five, but
// this release always takes the first, american.txt

#include "common.h"

static char *g_pOutOfStrings = "OutOfStrings";
LANGUAGE language[LANGUAGE_LINES];
int the_language;
SPRITE_LIST_TEX *lang_sprite_tex;
char *lang_strings;
VRAM_ALLOCATION lang_vram_allocation;

/*
================
select_language

Loads the texts and the saved configuration behind the loading screen. In spite of its name it asks nothing
================
*/
void select_language(void)
{
    int lang = 1;

    cconfig[0].scroll = 1;

    VU1_AddCode((u_int *) &video_micro_flick, eVuVideoFlick);

    load_image(&lang_vram_allocation, "ee/interface/basetex/dhf_load_screen.tm2", 2, NO_PREP);
    lang_sprite_tex = create_sprite_list_tex(&lang_vram_allocation.TIM2, 1);
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.x = 27648;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.y = 28672;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.z = 30000;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.y = (SQUEEZE_Y(512) << 4) + 28672;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.z = 30000;

    init_Language(lang);

    memcard_autoload_config();

    free_sprite_list_tex(lang_sprite_tex);
    free_vram_allocation(&lang_vram_allocation);
}

/*
================
init_Language

Reads the text file of a language, 1 to 5, and finds the start of each line. The lines end in CR and LF
================
*/
void init_Language(int language_nr)
{
    int i;
    int nLen;
    char *ptr;
    char isayso;

    the_language = language_nr;

    switch (the_language) {
    case 1:
        nLen = WadPositionFile(0, "ee/language/american.txt");
        lang_strings = WadReadAlloc(0, "ee/language/american.txt");
        break;
    case 2:
        nLen = WadPositionFile(0, "ee/language/french.txt");
        lang_strings = WadReadAlloc(0, "ee/language/french.txt");
        break;
    case 3:
        nLen = WadPositionFile(0, "ee/language/german.txt");
        lang_strings = WadReadAlloc(0, "ee/language/german.txt");
        break;
    case 4:
        nLen = WadPositionFile(0, "ee/language/italian.txt");
        lang_strings = WadReadAlloc(0, "ee/language/italian.txt");
        break;
    case 5:
        nLen = WadPositionFile(0, "ee/language/spanish.txt");
        lang_strings = WadReadAlloc(0, "ee/language/spanish.txt");
        break;
    }
    ptr = lang_strings;
    language[0].string = ptr;

    for (i = 1; i < LANGUAGE_LINES + 1; i++) {
        // BUG: goes one past the table: when the file has a line too few, this writes behind language[]
        isayso = 1;

        while (isayso) {
            if (nLen <= ptr - lang_strings) {
                language[i].string = g_pOutOfStrings;
                break;
            }

            if (*ptr == '\r') {
                *ptr = '\0';

                ptr += 2;

                if (i != LANGUAGE_LINES) {
                    language[i].string = ptr;
                }

                isayso = 0;
            }
            *ptr = *ptr++;    // NOTE: the original steps on this way: the character is written back to its place
        }
    }
}
