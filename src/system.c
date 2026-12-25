// system.c -- starts the game: the modules of the IOP, then all parts of the program

#include "common.h"

int controller_message = -1;
int old_show_message;

/*
================
Load_irx

Restarts the IOP and loads its modules from the disc
================
*/
void Load_irx(int mode)
{
    char host[256];
    char s[256];
    int i;

    strcpy(host, "cdrom0:\\DATA\\");

    sceSifInitRpc(0);
    sceCdInit(0);

    sprintf(s, "%s%s", host, "IOPRP280.IMG");
    while (!sceSifRebootIop(s)) {
    }

    sceSifLoadFileReset();

    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);

    sceSifInitIopHeap();

    FileSystemInit();

    sprintf(s, "%s%s", host, "SIO2MAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCSERV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "PADMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "LIBSD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "SDRDRV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "USBD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "CDVDSTM.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    sprintf(s, "%s%s", host, "MUSIC.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        exit(0);
    }

    for (i = 0; i < 15; i++) {
        sceGsSyncV(0);
    }
}

/*
================
system_vb_update

Reads the controllers, once a frame. While the first one is missing it shows a message and turns the sound off
================
*/
void system_vb_update(void)
{
    static int pad_check = -1;

    pad_check = PadRead(&controller1, 0, 0);

    if (pad_check == 0 && controller_message == -1) {
        if (bpm_vol_pasting) {
            finish_bpm_vol();
        }

        old_show_message = show_message;
        show_message = 1;

        controller_message = Create_Message2(0, 0, 100, 0, 0, NULL, NULL);
        strcpy(messages[controller_message]->message_text, "Controller removed from controller port 1.");
        set_master_volume(0);
    } else if (pad_check == 1 && controller_message != -1) {
        show_message = old_show_message;
        Kill_Message(controller_message);
        controller_message = -1;
        set_master_volume(options.master_vol);
    }
    PadRead(&controller2, 1, 0);
}

/*
================
ProductScreen

Shows prod_screen.tm2 while the game starts
================
*/
void ProductScreen(void)
{
    SPRITE_LIST_TEX *prod_sprite_tex;
    VRAM_ALLOCATION prod_vram_allocation;
    int i;

    load_image(&prod_vram_allocation, "ee/interface/basetex/prod_screen.tm2", 2, NO_PREP);
    prod_sprite_tex = create_sprite_list_tex(&prod_vram_allocation.TIM2, 1);
    prod_sprite_tex->sprite_set->sprite_list[0].xyz1.x = 27648;
    prod_sprite_tex->sprite_set->sprite_list[0].xyz1.y = 28672;
    prod_sprite_tex->sprite_set->sprite_list[0].xyz1.z = 30000;
    prod_sprite_tex->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    prod_sprite_tex->sprite_set->sprite_list[0].xyz2.y = (448 << 4) + 28672;
    prod_sprite_tex->sprite_set->sprite_list[0].xyz2.z = 30000;
    for (i = 0; i < 2; i++) {
        render_sprite_list_tex(prod_sprite_tex);

        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();
    }
    free_sprite_list_tex(prod_sprite_tex);
    free_vram_allocation(&prod_vram_allocation);
}

/*
================
InitSystem

Starts everything, under the progress bar, and ends in the intro
================
*/
void InitSystem(void)
{
    InitGraphics(0);
    WadInit(0, "DATA\\DATA.DAT", "DATA\\DATA.IND");

    ProductScreen();

    BF_Init();

    InitSound();

    Initialise_Messages();
    options.master_vol = 100;

    select_language();

    create_progress_bar("LEGAL");
    update_progress_bar_range(0.0f, 100.0f);
    update_progress_bar_value(0.0f);

    Set_Btns();
    init_video();
    set_pointer_bounds_to_default();
    init_spectrum();
    init_pointer();
    init_pointer_gravity();
    initialise_doughnut();
    init_icon_control();
    EUI_Init();
    VV_Init();
    VF_Init();
    initialise_undoredo();
    FX_initialise();
    init_video_system();
    init_slider();
    update_progress_bar_value(15.0f);
    update_progress_bar_scale_offs(0.75f, 15.0f);
    EUI_ModeChange(18);
    update_progress_bar_value(90.0f);
    fx_parameters_set_values();
    initialise_modecontrol();
    intro_load_video();
    update_progress_bar_value(100.0f);

    destroy_progress_bar();

    intro_init();
}
