#ifndef POE_WINDOW_H
#define POE_WINDOW_H
#include <windows.h>
typedef struct PoeWindow { HWND hwnd; int closing; } PoeWindow;
int poe_window_create(PoeWindow *w,const wchar_t *title);
void poe_window_events(PoeWindow *w);
void poe_window_destroy(PoeWindow *w);
#endif
