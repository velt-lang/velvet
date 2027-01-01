// What the system's own part of native/phone/ brings, for tests that play the system: the user's wishes, no gamepads, no screen reader, and how
// many lines went into its log. The clock is each test's.
#ifndef PHONE_OS_H
#define PHONE_OS_H

#include <stdio.h>

#include "../native/built_for.h"
#include "../native/common/common.h"
#include "../native/host.h"
#include "../native/phone/windows.h"

int32_t vui_os_begin(void) { return 1; }
const vui_system *vui_os_system(void) { return &vui_phone_windows; }
int32_t vui_os_built_for(void) { return VUI_FOR_ANDROID; }
int32_t vui_os_less_motion(void) { return 0; }
int32_t vui_os_less_transparency(void) { return 0; }
static int32_t contrast; // as the user wants it
int32_t vui_os_more_contrast(void) { return contrast; }
static int32_t dark; // the same
int32_t vui_os_dark(void) { return dark; }
int32_t vui_os_accent(void) { return -1; }
static double text_scale = 1; // the same
double vui_os_text_scale(void) { return text_scale; }
void vui_os_pads_start(void) {}
void vui_os_pads_stop(void) {}
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) { return (void)pad, (void)strong, (void)weak, (void)seconds, 0; }
int32_t vui_link_out(const char *url) { return (void)url, 0; }
static int faults;
static char fault_said[640];
void vui_host_fault(const char *line) { snprintf(fault_said, sizeof fault_said, "%s", line), faults++; }
// (A test lives on: it counts.)
static int failures;
void vui_host_failed(void) { failures++; }

#endif
