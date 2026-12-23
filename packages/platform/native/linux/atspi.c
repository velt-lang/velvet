// What a screen reader hears of a window (AT-SPI): not there yet.
#include "bus.h"
#include "linux.h"

void vui_os_heard(vui_window *w, int32_t what) { (void)w, (void)what; }
void atspi_begin(DBusConnection *bus) { (void)bus; }
void atspi_take(DBusMessage *m) { (void)m; }
void atspi_end(void) {}
