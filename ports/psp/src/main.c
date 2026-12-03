#include <pspkernel.h>
#include "psp_input.h"
#include "mode_input.h"
#include "psp_ui.h"

PSP_MODULE_INFO("osu!lazer PSP Edition", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define MENU_ITEMS 5

static int selected;
static int current_page; /* 0 = menu, 1..4 = prototype pages */
static int mode_test_mode = OSU_MODE_MANIA;
static int mania_keys = 4;
static const char *const page_titles[] = {
    "", "OSU INPUT TEST", "SONG SELECT", "MODE INPUT TEST", "SETTINGS"
};

static void activate_selection(void)
{
    current_page = selected + 1;
}

int main(void)
{
    int running = 1;
    psp_input_init();
    psp_ui_init();

    while (running) {
        PspInputFrame input = psp_input_poll();

        if ((input.pressed & INPUT_START) && current_page == 0) {
            running = 0;
        } else if (current_page == 0) {
            if (input.pressed & INPUT_UP) selected = (selected + MENU_ITEMS - 1) % MENU_ITEMS;
            if (input.pressed & INPUT_DOWN) selected = (selected + 1) % MENU_ITEMS;
            if ((input.pressed & INPUT_CONFIRM) && selected == MENU_ITEMS - 1) running = 0;
            else if (input.pressed & INPUT_CONFIRM) activate_selection();
            if (input.pressed & INPUT_BACK) selected = 0;
        } else if (current_page == 3) {
            if (input.pressed & INPUT_START) current_page = 0;
            if (mode_test_mode == OSU_MODE_MANIA) {
                if (input.pressed & INPUT_LEFT)
                    mania_keys = mania_keys == 4 ? 8 : mania_keys == 5 ? 4 : mania_keys == 6 ? 5 : 6;
                if (input.pressed & INPUT_RIGHT)
                    mania_keys = mania_keys == 4 ? 5 : mania_keys == 5 ? 6 : mania_keys == 6 ? 8 : 4;
                if (input.pressed & INPUT_UP) mode_test_mode = OSU_MODE_TAIKO;
                if (input.pressed & INPUT_DOWN) mode_test_mode = OSU_MODE_CATCH;
            } else if (mode_test_mode == OSU_MODE_TAIKO) {
                if (input.pressed & INPUT_UP) mode_test_mode = OSU_MODE_MANIA;
                if (input.pressed & INPUT_DOWN) mode_test_mode = OSU_MODE_CATCH;
            } else {
                if (input.pressed & INPUT_UP) mode_test_mode = OSU_MODE_TAIKO;
                if (input.pressed & INPUT_DOWN) mode_test_mode = OSU_MODE_MANIA;
            }
        } else if (input.pressed & INPUT_BACK) {
            current_page = 0;
        }

        psp_ui_begin_frame();
        if (current_page == 0) {
            psp_ui_menu(selected, "PHASE 1 DISPLAY / INPUT TEST");
        } else if (current_page == 1) {
            psp_ui_page(page_titles[current_page], "MOVE LEFT STICK - R CLICK",
                        (input.held & INPUT_CLICK) ? "R CLICK HELD" : "CONTROL TEST ONLY - NO GAMEPLAY");
            psp_ui_pointer(input.pointer_x, input.pointer_y,
                           (input.held & INPUT_CLICK) != 0);
        } else if (current_page == 2) {
            psp_ui_page(page_titles[current_page], "NO SONGS LOADED YET",
                        "BEATMAP BROWSER PLANNED FOR PHASE 2");
        } else if (current_page == 3) {
            ModeInput mapped = mode_input_map(&input, mode_test_mode, mania_keys);
            const char *mode_title = mode_test_mode == OSU_MODE_MANIA ?
                (mania_keys == 4 ? "MANIA 4B" : mania_keys == 5 ? "MANIA 5B" :
                 mania_keys == 6 ? "MANIA 6B" : "MANIA 8B") :
                mode_test_mode == OSU_MODE_TAIKO ? "TAIKO" : "CATCH";
            psp_ui_mode_demo(mode_title, mode_test_mode, mania_keys,
                             mapped.mania_held_lanes, mapped.taiko_held,
                             mapped.catch_direction);
        } else {
            psp_ui_page(page_titles[current_page], "SETTINGS PLACEHOLDER",
                        "PSP BUTTON INPUT IS ACTIVE");
        }
        psp_ui_end_frame();
    }

    psp_ui_shutdown();
    sceKernelExitGame();
    return 0;
}
