// The buses that a screen reader needs (bus.c): the session's, which tells whether anybody listens, and the one for
// accessibility, on which they ask. And libdbus-1's functions, by its documentation, opened at run time.
#ifndef VUI_BUS_H
#define VUI_BUS_H

#include <poll.h>
#include <stdint.h>

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *room[16]; } DBusMessageIter; // the library's has 14 of them or fewer
#define BUS_FUNCTIONS(X) \
  X(uint32_t, dbus_threads_init_default, (void)) \
  X(DBusConnection *, dbus_bus_get_private, (int bus, void *error)) \
  X(DBusConnection *, dbus_connection_open_private, (const char *address, void *error)) \
  X(uint32_t, dbus_bus_register, (DBusConnection *, void *error)) \
  X(const char *, dbus_bus_get_unique_name, (DBusConnection *)) \
  X(void, dbus_bus_add_match, (DBusConnection *, const char *rule, void *error)) \
  X(void, dbus_connection_set_exit_on_disconnect, (DBusConnection *, uint32_t)) \
  X(uint32_t, dbus_connection_get_unix_fd, (DBusConnection *, int *fd)) \
  X(uint32_t, dbus_connection_read_write, (DBusConnection *, int milliseconds)) \
  X(DBusMessage *, dbus_connection_pop_message, (DBusConnection *)) \
  X(uint32_t, dbus_connection_send, (DBusConnection *, DBusMessage *, uint32_t *serial)) \
  X(DBusMessage *, dbus_connection_send_with_reply_and_block, \
    (DBusConnection *, DBusMessage *, int milliseconds, void *error)) \
  X(uint32_t, dbus_connection_has_messages_to_send, (DBusConnection *)) \
  X(void, dbus_connection_close, (DBusConnection *)) \
  X(void, dbus_connection_unref, (DBusConnection *)) \
  X(DBusMessage *, dbus_message_new_method_call, (const char *to, const char *path, const char *interface, const char *)) \
  X(DBusMessage *, dbus_message_new_method_return, (DBusMessage *)) \
  X(DBusMessage *, dbus_message_new_error, (DBusMessage *, const char *name, const char *text)) \
  X(DBusMessage *, dbus_message_new_signal, (const char *path, const char *interface, const char *name)) \
  X(void, dbus_message_set_auto_start, (DBusMessage *, uint32_t)) \
  X(uint32_t, dbus_message_get_no_reply, (DBusMessage *)) \
  X(int, dbus_message_get_type, (DBusMessage *)) \
  X(uint32_t, dbus_message_get_reply_serial, (DBusMessage *)) \
  X(const char *, dbus_message_get_path, (DBusMessage *)) \
  X(const char *, dbus_message_get_interface, (DBusMessage *)) \
  X(const char *, dbus_message_get_member, (DBusMessage *)) \
  X(const char *, dbus_message_get_signature, (DBusMessage *)) \
  X(uint32_t, dbus_message_is_signal, (DBusMessage *, const char *interface, const char *name)) \
  X(uint32_t, dbus_message_iter_init, (DBusMessage *, DBusMessageIter *)) \
  X(uint32_t, dbus_message_iter_next, (DBusMessageIter *)) \
  X(int, dbus_message_iter_get_arg_type, (DBusMessageIter *)) \
  X(void, dbus_message_iter_recurse, (DBusMessageIter *, DBusMessageIter *)) \
  X(void, dbus_message_iter_get_basic, (DBusMessageIter *, void *)) \
  X(void, dbus_message_iter_init_append, (DBusMessage *, DBusMessageIter *)) \
  X(uint32_t, dbus_message_iter_append_basic, (DBusMessageIter *, int type, const void *)) \
  X(uint32_t, dbus_message_iter_open_container, (DBusMessageIter *, int type, const char *in, DBusMessageIter *)) \
  X(uint32_t, dbus_message_iter_close_container, (DBusMessageIter *, DBusMessageIter *)) \
  X(uint32_t, dbus_validate_utf8, (const char *text, void *error)) \
  X(void, dbus_message_unref, (DBusMessage *))
#define BUS_DECLARE(gives, name, takes) extern gives(*bus_##name) takes;
BUS_FUNCTIONS(BUS_DECLARE)
#undef BUS_DECLARE
enum { BUS_CALL = 1, BUS_RETURN = 2, BUS_ERROR = 3, BUS_SIGNAL = 4 }; // kinds of message

int bus_load(void); // 1 when the library is there. On any thread; again it only looks
// Looks for the session's bus on another thread, and from then on whether anybody listens. Once; again it does nothing.
void bus_watch(void);
void bus_fds(struct pollfd fds[2]); // what the loop waits on; an fd of -1: nothing
void bus_read(void);      // one of them had something, or `vui_wake` was called
void bus_end(void);       // both are closed; nobody listens any more
// Tests: this one is the bus for accessibility from now on, and no other is looked for.
void bus_test(DBusConnection *c);
const char *bus_name(void); // ours on the bus for accessibility; "": there is none

// atspi.c's, called on the first thread. Somebody listens now, and asks on this bus; or nobody does, and it is closed after
// this. Messages are the callee's to read only.
void atspi_begin(DBusConnection *bus);
void atspi_take(DBusMessage *m);
void atspi_end(void);

#endif
