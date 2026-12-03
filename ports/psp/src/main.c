#include <pspkernel.h>
#include "psp_input.h"
#include "psp_ui.h"

PSP_MODULE_INFO("osu!lazer PSP Edition", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define MENU_ITEMS 5

static int selected;
static int current_page; /* 0 = menu, 1..4 = smoke-test placeholder screens */
static const char *const page_titles[] = {
    "", "OSU INPUT TEST", "SONG SELECT", "SETTINGS", "CREDITS"
};

static void activate_selection(void)
{
    if (selected == MENU_ITEMS - 1) {
        current_page = 0;
        selected = 0;
        return;
    }
    current_page = selected + 1;
}

int main(void)
{
    int running = 1;
    psp_input_init();
    psp_ui_init();

    while (running) {
        PspInputFrame input = psp_input_poll();

        if (input.pressed & INPUT_START) {
            running = 0;
        } else if (current_page == 0) {
            if (input.pressed & INPUT_UP) selected = (selected + MENU_ITEMS - 1) % MENU_ITEMS;
            if (input.pressed & INPUT_DOWN) selected = (selected + 1) % MENU_ITEMS;
            if (input.pressed & INPUT_CONFIRM) activate_selection();
            if (input.pressed & INPUT_BACK) selected = 0;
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
            psp_ui_page(page_titles[current_page], "SETTINGS PLACEHOLDER",
                        "PSP BUTTON INPUT IS ACTIVE");
        } else {
            psp_ui_page(page_titles[current_page], "INDEPENDENT PSP-NATIVE PROTOTYPE",
                        "INSPIRED BY THE OPEN BEATMAP FORMAT");
        }
        psp_ui_end_frame();
    }

    psp_ui_shutdown();
    sceKernelExitGame();
    return 0;
}
