// What the user's keyboard prints on a key: `x` and `y` of a VUI_KEY.
#import <Carbon/Carbon.h>

#import "mac.h"

// The character a layout has for a key with these of Carbon's modifiers held, a dead key's sign too; 0: none.
static uint32_t types(const UCKeyboardLayout *layout, unsigned short code, UInt32 held) {
  UInt32 waits = 0;
  UniCharCount n = 0;
  UniChar s[4] = {0};
  OSStatus failed = UCKeyTranslate(layout, code, kUCKeyActionDisplay, held >> 8 & 0xFF, LMGetKbdType(),
                                   kUCKeyTranslateNoDeadKeysMask, &waits, 4, &n, s);
  if (failed || !n) {
    return 0;
  }
  if (n > 1 && CFStringIsSurrogateHighCharacter(s[0])) {
    return CFStringGetLongCharacterForSurrogatePair(s[0], s[1]);
  }
  return s[0] <= 0x20 || s[0] == 0x7F ? 0 : s[0];
}

void vui_layout_prints(const void *layout, unsigned short code, uint32_t prints[2]) {
  prints[0] = types(layout, code, 0);
  prints[1] = types(layout, code, shiftKey);
  // Menus ask with Command: a layout without Latin letters gives them then, and "Dvorak - QWERTY Command" other ones. Where
  // that is the same it isn't asked, as Shift may count for nothing beside Command.
  uint32_t menu = types(layout, code, cmdKey);
  if (menu && menu != prints[0]) {
    uint32_t shifted = types(layout, code, cmdKey | shiftKey);
    prints[0] = menu;
    prints[1] = shifted == menu ? 0 : shifted;
  }
}

void vui_key_prints(unsigned short code, uint32_t prints[2]) {
  prints[0] = prints[1] = 0;
  if (vui_key_of(code) >= 256 && vui_key_of(code) < 320) {
    return; // Escape to F12: some of those type a sign of old
  }
  TISInputSourceRef source = TISCopyCurrentKeyboardLayoutInputSource();
  CFDataRef data = source ? TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData) : NULL;
  if (data) {
    vui_layout_prints(CFDataGetBytePtr(data), code, prints);
  }
  if (source) {
    CFRelease(source);
  }
}
