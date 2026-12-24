// Wayland's and xkbcommon's functions, from their libraries opened at run time: a program then starts where they
// aren't there. Include this in place of their headers; the functions keep their names.
#ifndef VUI_LINUX_LIBS_H
#define VUI_LINUX_LIBS_H

#include <wayland-client-core.h>
#include <wayland-cursor.h>
#include <xkbcommon/xkbcommon.h>

#define WAYLAND_FUNCTIONS(X) \
  X(wl_display_connect) X(wl_display_disconnect) X(wl_display_get_fd) X(wl_display_get_error) \
  X(wl_display_roundtrip) X(wl_display_prepare_read) X(wl_display_cancel_read) X(wl_display_read_events) \
  X(wl_display_dispatch_pending) X(wl_display_flush) X(wl_proxy_marshal_flags) X(wl_proxy_add_listener) \
  X(wl_proxy_destroy) X(wl_proxy_get_version) X(wl_proxy_set_user_data) X(wl_proxy_get_user_data)
#define CURSOR_FUNCTIONS(X) \
  X(wl_cursor_theme_load) X(wl_cursor_theme_destroy) X(wl_cursor_theme_get_cursor) X(wl_cursor_image_get_buffer)
#define XKB_FUNCTIONS(X) \
  X(xkb_context_new) X(xkb_keymap_new_from_buffer) X(xkb_keymap_unref) X(xkb_keymap_key_repeats) \
  X(xkb_state_new) X(xkb_state_unref) X(xkb_state_update_mask) X(xkb_state_key_get_utf8) \
  X(xkb_state_mod_name_is_active) X(xkb_state_key_get_one_sym) X(xkb_keysym_to_utf32)

#define DECLARE(name) extern __typeof__(name) *vui_##name;
WAYLAND_FUNCTIONS(DECLARE)
CURSOR_FUNCTIONS(DECLARE)
XKB_FUNCTIONS(DECLARE)
#undef DECLARE

// 1 when the library is there, with all of them. Again it does nothing.
int vui_load_wayland(void); // with its cursors, and xkbcommon
int vui_load_xkb(void);

#ifndef VUI_LIBS_OWN
#define wl_display_connect vui_wl_display_connect
#define wl_display_disconnect vui_wl_display_disconnect
#define wl_display_get_fd vui_wl_display_get_fd
#define wl_display_get_error vui_wl_display_get_error
#define wl_display_roundtrip vui_wl_display_roundtrip
#define wl_display_prepare_read vui_wl_display_prepare_read
#define wl_display_cancel_read vui_wl_display_cancel_read
#define wl_display_read_events vui_wl_display_read_events
#define wl_display_dispatch_pending vui_wl_display_dispatch_pending
#define wl_display_flush vui_wl_display_flush
#define wl_proxy_marshal_flags vui_wl_proxy_marshal_flags
#define wl_proxy_add_listener vui_wl_proxy_add_listener
#define wl_proxy_destroy vui_wl_proxy_destroy
#define wl_proxy_get_version vui_wl_proxy_get_version
#define wl_proxy_set_user_data vui_wl_proxy_set_user_data
#define wl_proxy_get_user_data vui_wl_proxy_get_user_data
#define wl_cursor_theme_load vui_wl_cursor_theme_load
#define wl_cursor_theme_destroy vui_wl_cursor_theme_destroy
#define wl_cursor_theme_get_cursor vui_wl_cursor_theme_get_cursor
#define wl_cursor_image_get_buffer vui_wl_cursor_image_get_buffer
#define xkb_context_new vui_xkb_context_new
#define xkb_keymap_new_from_buffer vui_xkb_keymap_new_from_buffer
#define xkb_keymap_unref vui_xkb_keymap_unref
#define xkb_keymap_key_repeats vui_xkb_keymap_key_repeats
#define xkb_state_new vui_xkb_state_new
#define xkb_state_unref vui_xkb_state_unref
#define xkb_state_update_mask vui_xkb_state_update_mask
#define xkb_state_key_get_utf8 vui_xkb_state_key_get_utf8
#define xkb_state_mod_name_is_active vui_xkb_state_mod_name_is_active
#define xkb_state_key_get_one_sym vui_xkb_state_key_get_one_sym
#define xkb_keysym_to_utf32 vui_xkb_keysym_to_utf32
// After those names: its functions are written with them.
#include <wayland-client-protocol.h>
#endif

#endif
