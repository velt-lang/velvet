// A link that goes out of the app: the shell's own list of who opens what, given the address as it is.
#include "win.h"

#include <shellapi.h>

#include "../link.h"

int32_t vui_link_out(const char *url) {
  wchar_t *address = vui_wide(url);
  if (!address) return 0;
  // (Without a box of the system's own when nobody can open it.)
  SHELLEXECUTEINFOW what = {.cbSize = sizeof what, .fMask = SEE_MASK_FLAG_NO_UI, .lpVerb = L"open", .lpFile = address, .nShow = SW_SHOWNORMAL};
  int32_t handed = ShellExecuteExW(&what) != 0;
  free(address);
  return handed;
}
