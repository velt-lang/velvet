// gpu (internal): what the parts of the Windows side share.
#ifndef VGPU_WIN_H
#define VGPU_WIN_H

#include <windows.h>

// panel.c
int vgpu_win_clear(HWND window);       // whether it was made to be seen through
void *vgpu_win_panel(HWND window);     // an `ISwapChainPanelNative` that shows its chain in the window; NULL: it can't be had
void vgpu_win_panel_release(void *p);

#endif
