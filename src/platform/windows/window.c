#include "platform/windows/window.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 PoeWindow *w=(PoeWindow *)GetWindowLongPtrW(h,GWLP_USERDATA);
 if(m==WM_NCCREATE){w=(PoeWindow *)((CREATESTRUCTW *)lp)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)w);}
 if(m==WM_CLOSE){if(w)w->closing=1;DestroyWindow(h);return 0;}
 if(m==WM_DESTROY){if(w)w->hwnd=NULL;PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,wp,lp);
}
int poe_window_create(PoeWindow *w,const wchar_t *title){
 WNDCLASSEXW c={0};HINSTANCE i=GetModuleHandleW(NULL);if(!w)return 0;w->hwnd=NULL;w->closing=0;c.cbSize=sizeof(c);c.lpfnWndProc=proc;c.hInstance=i;c.hCursor=LoadCursorW(NULL,IDC_ARROW);c.lpszClassName=L"PoePriceChecker";
 if(!RegisterClassExW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return 0;
 w->hwnd=CreateWindowExW(0,c.lpszClassName,title,WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1100,720,NULL,NULL,i,w);if(!w->hwnd)return 0;ShowWindow(w->hwnd,SW_SHOW);return 1;
}
void poe_window_events(PoeWindow *w){MSG m;while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){if(m.message==WM_QUIT&&w)w->closing=1;TranslateMessage(&m);DispatchMessageW(&m);}}
void poe_window_destroy(PoeWindow *w){if(w&&w->hwnd)DestroyWindow(w->hwnd);if(w)w->hwnd=NULL;}
