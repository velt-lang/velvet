// Where a user's programs keep their settings: the known folder RoamingAppData.
#include "win.h"

#include <initguid.h>
#include <knownfolders.h>
#include <shlobj.h>

const char *vui_settings_folder(void) {
  static char *kept;
  free(kept);
  kept = NULL;
  PWSTR path = NULL;
  if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, NULL, &path))) {
    kept = vui_narrow(path, (int)wcslen(path));
  }
  CoTaskMemFree(path);
  return kept;
}
