// platform (internal): what native/mac/prints.m says of keyboards that the user needn't have: the system gives a layout by its
// name, and nothing is set. mac.test.velt builds and runs it. On stderr are the numbers, to see what a Mac does.
#import "../../native/mac/prints.m"

int32_t vui_key_of(unsigned short code) { return code; } // (Not asked here.)

static int wrong;

// A layout's own data; it stays as long as the source, which is kept.
static const UCKeyboardLayout *country(CFStringRef name) {
  const void *keys[] = {kTISPropertyInputSourceID}, *values[] = {name};
  CFDictionaryRef by = CFDictionaryCreate(NULL, keys, values, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CFArrayRef all = TISCreateInputSourceList(by, true);
  CFRelease(by);
  if (!all || !CFArrayGetCount(all)) {
    return NULL;
  }
  CFDataRef data = TISGetInputSourceProperty((TISInputSourceRef)CFArrayGetValueAtIndex(all, 0), kTISPropertyUnicodeKeyLayoutData);
  return data ? (const UCKeyboardLayout *)CFDataGetBytePtr(data) : NULL;
}

static void key(const char *where, const UCKeyboardLayout *layout, unsigned short code, uint32_t alone, uint32_t shifted) {
  uint32_t got[2];
  vui_layout_prints(layout, code, got);
  fprintf(stderr, "%s key %d: plain %x, Shift %x, Command %x, both %x; told %x %x\n", where, code, types(layout, code, 0),
          types(layout, code, shiftKey), types(layout, code, cmdKey), types(layout, code, cmdKey | shiftKey), got[0], got[1]);
  if (got[0] != alone || got[1] != shifted) {
    wrong = 1;
    printf("%s key %d: %x %x, not %x %x\n", where, code, got[0], got[1], alone, shifted);
  }
}

int main(void) {
  const UCKeyboardLayout *us = country(CFSTR("com.apple.keylayout.US")), *de = country(CFSTR("com.apple.keylayout.German")),
                         *fr = country(CFSTR("com.apple.keylayout.French")), *ru = country(CFSTR("com.apple.keylayout.Russian"));
  if (!us || !de || !fr || !ru) {
    return printf("a layout is missing: US %d, German %d, French %d, Russian %d\n", !!us, !!de, !!fr, !!ru), 1;
  }
  enum { Y = 16, Q = 12, M = 46, C = 8, SEVEN = 26, ONE = 18, EQUAL = 24 };
  key("US", us, EQUAL, '=', '+');
  key("US", us, Y, 'y', 'Y');
  key("Germany", de, Y, 'z', 'Z');
  key("Germany", de, SEVEN, '7', '/');
  key("Germany", de, EQUAL, 0xB4, '`'); // a dead key
  key("France", fr, Q, 'a', 'A');
  key("France", fr, ONE, '&', '1');
  key("France", fr, M, ',', '?');
  uint32_t c[2];
  vui_layout_prints(ru, C, c);
  fprintf(stderr, "Russia key %d: told %x %x\n", C, c[0], c[1]);
  if (c[0] != 'c' && c[0] != 0x441) {
    wrong = 1;
    printf("Russia key %d: %x\n", C, c[0]);
  }
  return wrong;
}
