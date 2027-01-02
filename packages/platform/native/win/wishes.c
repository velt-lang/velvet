// What the user wants of all programs, by Windows' settings. Less motion is "Animation effects", turned off.
#include "../built_for.h"
#include "win.h"

int32_t vui_os_built_for(void) { return VUI_FOR_WINDOWS; }

int32_t vui_os_less_motion(void) {
  BOOL animate = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
  return !animate;
}

// A number of the user's settings; `none` where there is none.
static DWORD setting(const wchar_t *key, const wchar_t *name, DWORD none) {
  DWORD value, size = sizeof value;
  return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_DWORD, NULL, &value, &size) == ERROR_SUCCESS ? value
                                                                                                             : none;
}
// Of apps; Windows' own taskbar and menus have a setting beside it.
int32_t vui_os_dark(void) {
  return !setting(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 1);
}
// "Transparency effects", turned off, beside the one for dark.
int32_t vui_os_less_transparency(void) {
  return !setting(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", 1);
}
// "Contrast themes": colours that the user picked for everything. They are not followed yet, only that there is a wish for contrast.
int32_t vui_os_more_contrast(void) {
  HIGHCONTRASTW all = {.cbSize = sizeof all};
  return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof all, &all, 0) && (all.dwFlags & HCF_HIGHCONTRASTON) != 0;
}
// Not read yet: Windows has it as UISettings.TextScaleFactor (1 to 2.25), and tells a change by TextScaleFactorChanged.
double vui_os_text_scale(void) { return 1; }
// Kept as 0xAABBGGRR. (Its neighbour ColorizationColor is mixed with others.)
int32_t vui_os_accent(void) {
  DWORD c = setting(L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", 0);
  return c ? (int32_t)((c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF)) : -1;
}
