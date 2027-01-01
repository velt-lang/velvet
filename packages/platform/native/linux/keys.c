// evdev's key codes (places on the keyboard) as the package's key codes (src/event.velt).
#include "linux.h"

#include "libs.h"

enum { CODES = 160 };
static const short keys[CODES] = {
    [1] = 256, [2] = 49, [3] = 50, [4] = 51, [5] = 52, [6] = 53, [7] = 54, [8] = 55, [9] = 56, [10] = 57,
    [11] = 48, [12] = 45, [13] = 61, [14] = 259, [15] = 258, [16] = 81, [17] = 87, [18] = 69, [19] = 82,
    [20] = 84, [21] = 89, [22] = 85, [23] = 73, [24] = 79, [25] = 80, [26] = 91, [27] = 93, [28] = 257,
    [29] = 341, [30] = 65, [31] = 83, [32] = 68, [33] = 70, [34] = 71, [35] = 72, [36] = 74, [37] = 75,
    [38] = 76, [39] = 59, [40] = 39, [41] = 96, [42] = 340, [43] = 92, [44] = 90, [45] = 88, [46] = 67,
    [47] = 86, [48] = 66, [49] = 78, [50] = 77, [51] = 44, [52] = 46, [53] = 47, [54] = 344, [55] = 332,
    [56] = 342, [57] = 32, [59] = 290, [60] = 291, [61] = 292, [62] = 293, [63] = 294, [64] = 295, [65] = 296,
    [66] = 297, [67] = 298, [68] = 299, [71] = 327, [72] = 328, [73] = 329, [74] = 333, [75] = 324,
    [76] = 325, [77] = 326, [78] = 334, [79] = 321, [80] = 322, [81] = 323, [82] = 320, [83] = 330,
    [87] = 300, [88] = 301, [96] = 257, [97] = 345, [98] = 331, [100] = 346, [102] = 268, [103] = 265,
    [104] = 266, [105] = 263, [106] = 262, [107] = 269, [108] = 264, [109] = 267, [110] = 260, [111] = 261,
    [125] = 343, [126] = 347, [158] = 350,
};

int32_t vui_key_of(int32_t code) { return code >= 0 && code < CODES && keys[code] ? keys[code] : -1; }
int32_t vui_code_of(int32_t key) {
  for (int32_t i = 0; i < CODES; i++) if (keys[i] == key) return i;
  return -1;
}

// The character of a symbol: a dead key's is its sign, as it types that before a space.
static uint32_t sign_of(uint32_t sym) {
  static const uint16_t dead[] = {'`', '\'', '^', '~', 0xAF, 0x2D8, 0x2D9, '"', 0x2DA, 0x2DD, 0x2C7, 0xB8, 0x2DB}; // XK_dead_grave on
  if (sym >= 0xFE50 && sym < 0xFE50 + sizeof dead / sizeof *dead) return dead[sym - 0xFE50];
  return vui_xkb_keysym_to_utf32 ? vui_xkb_keysym_to_utf32(sym) : sym < 0x100 ? sym : 0;
}
void vui_key_symbols(int32_t code, uint32_t modifiers, uint32_t (*sym)(uint32_t modifiers, void *context), void *context) {
  enum { SHIFT = 1, LOCK = 2, CONTROL = 4, ALT = 8, SUPER = 64, ALTGR = 128 };
  uint32_t plain = modifiers & ~(uint32_t)(SHIFT | LOCK | CONTROL | ALT | SUPER | ALTGR);
  uint32_t alone = sign_of(sym(plain, context)), shifted = sign_of(sym(plain + SHIFT, context));
  if (modifiers & ALTGR) {
    // Many a layout has nothing there, and the key types what it does without.
    uint32_t c = sign_of(sym(plain | ALTGR | (modifiers & SHIFT), context));
    if (c && c != (modifiers & SHIFT ? shifted : alone)) alone = shifted = c;
  }
  vui_key_prints(code, alone, shifted);
}

static struct xkb_state *asked; // a state of our own, to ask what a key types with others held
static uint32_t held, held_group;
void vui_xkb_layout(struct xkb_keymap *layout) {
  xkb_state_unref(asked);
  asked = layout ? xkb_state_new(layout) : NULL;
}
void vui_xkb_held(uint32_t modifiers, uint32_t group) {
  held = modifiers;
  held_group = group;
}
static uint32_t symbol(uint32_t modifiers, void *code) {
  xkb_state_update_mask(asked, modifiers, 0, 0, 0, 0, held_group);
  return xkb_state_key_get_one_sym(asked, *(uint32_t *)code + 8);
}
void vui_xkb_prints(uint32_t code) {
  if (asked) vui_key_symbols((int32_t)code, held, symbol, &code);
}

int32_t vui_xkb_mods(struct xkb_state *keys_now) {
  static const char *const names[] = {XKB_MOD_NAME_SHIFT, XKB_MOD_NAME_CTRL, XKB_MOD_NAME_ALT,
                                      XKB_MOD_NAME_LOGO, XKB_MOD_NAME_CAPS, XKB_MOD_NAME_NUM};
  int32_t mods = 0;
  for (int i = 0; keys_now && i < 6; i++) {
    if (xkb_state_mod_name_is_active(keys_now, names[i], XKB_STATE_MODS_EFFECTIVE) > 0) mods |= 1 << i;
  }
  return mods;
}
