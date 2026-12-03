#ifndef PSP_UI_H
#define PSP_UI_H

void psp_ui_init(void);
void psp_ui_begin_frame(void);
void psp_ui_end_frame(void);
void psp_ui_shutdown(void);
void psp_ui_menu(int selected, const char *message);
void psp_ui_page(const char *title, const char *line1, const char *line2);
void psp_ui_pointer(int x, int y, int pressed);
void psp_ui_mode_demo(const char *title, int mode, int mania_keys,
                      unsigned int mania_lanes, unsigned int taiko_hits,
                      int catch_direction);

#endif
