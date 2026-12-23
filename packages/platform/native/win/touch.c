// Fingers on a touch screen: WM_POINTER. What isn't handled here Windows makes a mouse of: a pen, and a finger on the
// title bar, which drags the window and presses the bar's buttons that way.
#include "win.h"

#include "../touch.h"

// Tells of the finger `id`. Nobody hears of one that didn't begin here.
static void tell(vui_window *w, UINT32 id, int32_t what, const POINTER_TOUCH_INFO *t) {
  POINT at = t->pointerInfo.ptPixelLocation;
  ScreenToClient(vui_win_of(w)->hwnd, &at);
  double wide = t->touchMask & TOUCH_MASK_CONTACTAREA ? (t->rcContact.right - t->rcContact.left) : 0;
  vui_told_touch(w, id, what, at.x / w->scale, at.y / w->scale, wide / w->scale, vui_mods_now(w));
}

// Gives 1 when the message was a finger's.
int vui_touch_message(vui_window *w, UINT m, WPARAM wp) {
  if (m != WM_POINTERDOWN && m != WM_POINTERUPDATE && m != WM_POINTERUP && m != WM_POINTERCAPTURECHANGED) return 0;
  UINT32 id = GET_POINTERID_WPARAM(wp);
  POINTER_INPUT_TYPE type;
  POINTER_TOUCH_INFO t;
  if (!GetPointerType(id, &type) || type != PT_TOUCH || !GetPointerTouchInfo(id, &t)) return 0;
  POINTER_FLAGS flags = t.pointerInfo.pointerFlags;
  if (m == WM_POINTERCAPTURECHANGED || (flags & POINTER_FLAG_CANCELED)) tell(w, id, VUI_TOUCH_CANCEL, &t);
  else if (m == WM_POINTERDOWN) tell(w, id, VUI_TOUCH_BEGIN, &t);
  else if (m == WM_POINTERUP) tell(w, id, VUI_TOUCH_END, &t);
  else if (flags & POINTER_FLAG_INCONTACT) tell(w, id, VUI_TOUCH_MOVE, &t); // else it is only near
  return 1;
}
