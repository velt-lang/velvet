// platform (internal): what native/win/input.c says is printed on a key, by the layout that the user has: no other is loaded,
// as Windows may keep it. The keys take the loop's way, TranslateMessage first. On stderr are the numbers.
// win.test.velt builds and runs it with the rest of native/common and native/win.
#include "../../native/win/input.c"

#include <stdio.h>

static int wrong;
static vui_window *w;

// Presses a key and lets it go: the first VUI_KEY that comes of it.
static vui_event press(UINT vk) {
  HWND hwnd = vui_window_surface(w);
  UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
  PostMessageW(hwnd, WM_KEYDOWN, vk, 1 | (LPARAM)scan << 16);
  PostMessageW(hwnd, WM_KEYUP, vk, 1 | (LPARAM)scan << 16 | (LPARAM)3 << 30);
  for (MSG m; PeekMessageW(&m, hwnd, 0, 0, PM_REMOVE);) {
    TranslateMessage(&m);
    DispatchMessageW(&m);
  }
  vui_event first = {0};
  for (vui_event e; (e = vui_next_event()).kind;) if (e.kind == VUI_KEY && e.b && !first.kind) first = e;
  return first;
}
// What Windows says of it when nothing waits. Below 0: a dead key.
static int alone(UINT vk, int shift, uint32_t *sign) {
  BYTE state[256] = {[VK_SHIFT] = shift ? 0x80 : 0};
  wchar_t s[8] = {0};
  int n = ToUnicodeEx(vk, MapVirtualKeyW(vk, MAPVK_VK_TO_VSC), state, s, 8, 4, GetKeyboardLayout(0));
  *sign = n && s[0] > ' ' ? s[0] : 0;
  return n;
}
static uint32_t prints[256][2]; // of each key, asked before any is pressed: while a dead key waits it is another
static void check(UINT vk, const char *what) {
  uint32_t plain = prints[vk][0], shifted = prints[vk][1];
  vui_event e = press(vk);
  fprintf(stderr, "%s, key %02x: %x %x; told %x %x\n", what, vk, plain, shifted, (unsigned)e.x, (unsigned)e.y);
  if (e.kind == VUI_KEY && e.x == plain && e.y == shifted) return;
  wrong = 1;
  printf("%s, key %02x: told %x %x, not %x %x\n", what, vk, (unsigned)e.x, (unsigned)e.y, plain, shifted);
}

int main(void) {
  vui_begin();
  w = vui_window_open("keys", 40, 50, 300, 200, 1, 0);
  if (!w) return printf("no window\n"), 1;
  vui_told_keyboard(w, 1);
  for (vui_event e; (e = vui_next_event()).kind;) {}
  for (UINT vk = 0; vk < 256; vk++) alone(vk, 0, &prints[vk][0]), alone(vk, 1, &prints[vk][1]);
  check('Z', "a letter");
  check('7', "a digit");
  int dead = 0;
  for (UINT vk = VK_OEM_1; vk <= VK_OEM_102; vk++) {
    uint32_t sign;
    if (!MapVirtualKeyW(vk, MAPVK_VK_TO_VSC) || (alone(vk, 0, &sign) >= 0 && alone(vk, 1, &sign) >= 0)) continue;
    dead++;
    check(vk, "a dead key");
    check('E', "the letter after it");
    check('E', "and one more");
  }
  if (!dead) fprintf(stderr, "this layout has no dead key\n");
  vui_window_close(w);
  vui_end();
  return wrong;
}
