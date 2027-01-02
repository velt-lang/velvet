// What a phone's system calls (native/host.h), down to the events that a program reads, without a phone: this file is the system and the
// program. native/phone/host.c with all of native/common. It says nothing when all is well. tests/chosen.test.velt builds it, with the
// compiler's checks of addresses where it has them.
#include "../native/host.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef _WIN32
#include <pthread.h>
#endif
#include <stdatomic.h>

#include "../native/common/common.h"
#include "../native/phone.h"
#include "../native/phone/windows.h"

// --- The system: a clock that only the test moves, and nothing else.
static double clock_now = 100;
double vui_now(void) { return clock_now; }
#include "phone_os.h"
#include "heard_bytes.h"

static int failed;
static char said[1 << 14];
static void say(const char *form, ...) {
  va_list all;
  va_start(all, form);
  size_t n = strlen(said);
  vsnprintf(said + n, sizeof said - n, form, all);
  va_end(all);
}
static void is(int line, const char *wanted) {
  if (strcmp(said, wanted)) failed = printf("FAILED line %d: \"%s\", not \"%s\"\n", line, said, wanted);
  said[0] = 0;
}
// What the program heard since the last one.
#define IS(wanted) is(__LINE__, wanted)
#define OK(claim) if (!(claim)) failed = printf("FAILED line %d: %s\n", __LINE__, #claim)

// --- The program: it writes down what it reads, and draws when a frame comes.
static vui_window *win;
static vui_phone_surface *on;
static int wakes, pictures, drew_on, asks_again;
static void (*in_turn)(void); // once, in its next turn
static void wake(void *context) { (void)context, wakes++; }
static void going(void *of) { (void)of, say("going;"); }

static void program(void *context) {
  (void)context;
  say("[");
  for (vui_event e = vui_next_event(); e.kind; e = vui_next_event()) {
    switch (e.kind) {
      case VUI_RESIZE: say("size %gx%g@%g;", e.x, e.y, e.z); break;
      case VUI_COVERED: say("covered %g %g %g %g %g;", e.x, e.y, e.z, e.w, e.at_y); break;
      case VUI_FOCUS: say("focus %d;", e.a); break;
      case VUI_PAUSED: say("paused %d;", e.a); break;
      case VUI_TOUCH: say("finger %d %d %g,%g at %g mods %d;", e.a, e.b, e.x, e.y, e.z, e.c); break;
      case VUI_BACK: say("back %d %g;", e.a, e.x); break;
      case VUI_LINK: say("link %s;", e.text); break;
      case VUI_HEARD: say("heard %d;", e.a); break;
      case VUI_ASK: say("ask %d %d of %d;", e.a, e.b, e.c); break;
      case VUI_SELECT: say("select %d %d;", e.c, e.d); break;
      case VUI_KEY: say("key %d %d;", e.a, e.b); break;
      case VUI_TEXT: say("text %c;", e.a); break;
      case VUI_COMMIT: say("commit '%s' %d %d;", e.text, e.c, e.d); break;
      case VUI_COMPOSE: say("compose '%s';", e.text); break;
      case VUI_EDIT: say("edit %d;", e.a); break;
      case VUI_FRAME:
        if (on->surface && vui_window_visible(win)) pictures++, drew_on = on->number, say("draws;");
        else say("sees nothing;");
        if (asks_again) vui_window_request_frame(win);
        break;
      default: say("%d %d;", e.kind, e.a);
    }
  }
  void (*now)(void) = in_turn;
  in_turn = NULL;
  if (now) now();
  say("]");
}

// --- Other threads that leave work for the program and wake it: the last of it must not lie there without a turn to come.
#ifndef _WIN32
static atomic_int left_there, view_asked;
static int found;
static void ask_view(void *context) { (void)context, atomic_store(&view_asked, 1); }
static void finds(void *context) {
  (void)context;
  while (vui_next_event().kind) {
  }
  found = atomic_load(&left_there);
}
static void *leaves(void *context) {
  for (int i = 0; i < 20000; i++) {
    atomic_fetch_add(&left_there, 1);
    vui_wake(NULL);
  }
  return context;
}
static void by_threads(int32_t how) {
  pthread_t all[3];
  vui_host_begin(ask_view, NULL);
  vui_host_front(0, how);
  vui_turn_begin(finds, NULL);
  atomic_store(&left_there, 0);
  for (int i = 0; i < 3; i++) pthread_create(&all[i], NULL, leaves, NULL);
  int soon = 0, joined = 0;
  time_t late = time(NULL) + 20;
  for (;;) {
    if (time(NULL) > late) {
      printf("FAILED it never rests\n");
      exit(1); // with threads that may still run
    }
    // As the view does: a turn when it was asked for one, or when a call said that one is due, but for that not behind another app.
    if (atomic_exchange(&view_asked, 0) || soon) {
      soon = vui_host_turn().due == 0 && how != VUI_HOST_BEHIND;
    } else if (joined) {
      break;
    } else if (atomic_load(&left_there) == 60000) {
      for (int i = 0; i < 3; i++) pthread_join(all[i], NULL);
      joined = 1;
    }
  }
  OK(found == 60000);
}
#else
static void by_threads(int32_t how) { (void)how; }
#endif

static const double EDGES[4] = {50, 0, 30, 0}, FLAT[4];
static int first, second; // surfaces: only their addresses count
static vui_next next;

static void calls_back(void) {
  // As a system does that is asked for the keyboard in the middle of a turn.
  vui_next n = vui_host_keyboard(0, 300, 0);
  OK(n.due == 0 && !n.wants);
}
static int begun, ends;
void vui_program_begin(void) { begun++; }
void vui_program_end(void) { ends++; }
static void says_due(void) { vui_program_due(2); }
static void takes_surface(void) {
  // And as one that takes the surface away meanwhile: it is let go of at once, as nothing may use it once the call is back.
  vui_next n = vui_host_surface(0, NULL, 0, 0, 1, EDGES);
  OK(n.due == 0 && !on->surface);
}
static void wakes_itself(void) { vui_wake(NULL); }
static void writes(void) { vui_window_set_text_input(win, 1, 0, 0, 1, 20, "ab", 0, 2, 2); }
static void writes_same(void) { vui_window_set_text_input(win, 1, 5, 0, 1, 20, "abc", 0, 3, 3); }
// "a", a face of two units, "b", a face: the caret at the end.
static void faces(void) { vui_window_set_text_input(win, 1, 5, 0, 1, 20, "a\xF0\x9F\x98\x80" "b\xF0\x9F\x98\x80", 0, 6, 6); }
static void writes_ax(void) { vui_window_set_text_input(win, 1, 5, 0, 1, 20, "ax", 0, 2, 2); }
static void asks_keyboard(void) { vui_window_ask_keyboard(win); }
static void types_nothing(void) { vui_window_set_text_input(win, 0, 0, 0, 0, 0, "", -1, 0, 0); }
static void mail(void) { vui_window_set_text_kind(win, VUI_KIND_MAIL, VUI_FIELD_NEXT); }
static void secret(void) {
  vui_window_set_text_kind(win, VUI_KIND_TEXT, VUI_FIELD_SECRET);
  vui_window_set_text_input(win, 1, 7, 0, 1, 20, "hunter", 0, 6, 6);
}
// "a", a face of two units, "b", a face: the caret after the first face.
static void secret_faces(void) { vui_window_set_text_input(win, 1, 7, 0, 1, 20, "a\xF0\x9F\x98\x80" "b\xF0\x9F\x98\x80", 0, 3, 3); }
static void secret_before_face(void) { vui_window_set_text_input(win, 1, 7, 0, 1, 20, "a\xF0\x9F\x98\x80" "b", 0, 1, 1); }
static void secret_untold(void) { vui_window_set_text_input(win, 1, 7, 0, 1, 20, "", -1, 0, 0); }
static void fresh_alone(void) {
  vui_window_set_text_kind(win, VUI_KIND_TEXT, VUI_FIELD_FRESH);
  vui_window_set_text_input(win, 1, 7, 0, 1, 20, "hunter", 0, 2, 5);
}
static void plain_again(void) {
  vui_window_set_text_kind(win, VUI_KIND_TEXT, 0);
  vui_window_set_text_input(win, 1, 5, 0, 1, 20, "ax", 0, 1, 2);
}
static void stops(void) { vui_stop(); }

// --- What a screen reader hears: a page with a heading, a button that is named by the text in it, and a dialog over them.
typedef struct {
  int64_t id;
  uint32_t role, states;
  int32_t can;
  float box[4];
  const char *label, *text, *words;
  const char *const *actions;
  uint32_t many_actions;
  const int64_t *in;
  uint32_t many;
} made;
// (The parts in heard.h's order.)
static void node(bytes *b, const made *m) {
  size_t start = b->length;
  heard_node n = {.id = m->id, .role = m->role, .states = m->states, .can = m->can,
                  .x = m->box[0], .y = m->box[1], .width = m->box[2], .height = m->box[3]};
  put(b, &n, sizeof n);
  if (m->label) n.parts |= HEARD_LABEL, put_text(b, m->label);
  if (m->many_actions) {
    n.parts |= HEARD_ACTIONS, put(b, (uint32_t[]){m->many_actions, 0}, 8);
    for (uint32_t i = 0; i < m->many_actions; i++) put_text(b, m->actions[i]);
  }
  if (m->many) n.parts |= HEARD_CHILDREN, put(b, (uint32_t[]){m->many, 0}, 8), put(b, m->in, 8 * m->many);
  if (m->text) n.parts |= HEARD_TEXT, put_text(b, m->text);
  if (m->words) n.parts |= HEARD_STATES_TEXT, put_text(b, m->words);
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
}
enum { PAGE = 1, TITLE, SAVE, SAVE_TEXT, SURE, YES, YES_TEXT, DISK, GAP };
static const char *const MORE[] = {"Rename", "Delete"};
static bytes tree;
static const char *save_name = "Save", *title_states;
// (With `actions` it has a picture in it too, which a reader would come to by itself anywhere else.)
static void button(bytes *b, int64_t id, int64_t text, float y, const char *name, uint32_t actions) {
  node(b, &(made){.id = id, .role = HEARD_ROLE_button, .can = HEARD_CAN_PRESS | HEARD_CAN_FOCUS, .box = {10, y, 100, 40},
                  .actions = MORE, .many_actions = actions, .in = (int64_t[]){text, DISK}, .many = actions ? 2 : 1});
  node(b, &(made){.id = text, .role = HEARD_ROLE_text, .box = {5, 5, 50, 20}, .text = name});
  if (actions) node(b, &(made){.id = DISK, .role = HEARD_ROLE_img, .box = {70, 5, 20, 20}, .label = "A disk"});
}
// The page, with or without the dialog.
static void gives(int dialog, int64_t focus) {
  begin(&tree);
  node(&tree, &(made){.id = PAGE, .role = HEARD_ROLE_application, .box = {0, 0, 400, 800}, .label = "Page",
                      .in = (int64_t[]){TITLE, SAVE, GAP, SURE}, .many = dialog ? 4 : 3});
  node(&tree, &(made){.id = GAP, .role = HEARD_ROLE_group, .box = {10, 600, 100, 40}}); // a box without a name
  node(&tree, &(made){.id = TITLE, .role = HEARD_ROLE_heading, .box = {10, 10, 200, 30}, .text = "Notes", .words = title_states});
  button(&tree, SAVE, SAVE_TEXT, 50, save_name, 2);
  if (dialog) {
    node(&tree, &(made){.id = SURE, .role = HEARD_ROLE_dialog, .states = 1u << HEARD_MODAL, .box = {50, 300, 300, 200},
                        .label = "Sure?", .in = (int64_t[]){YES}, .many = 1});
    button(&tree, YES, YES_TEXT, 100, "Yes", 0);
  }
  finish(&tree, dialog ? 9 : 6, PAGE, focus);
  vui_window_heard(win, tree.all, (int64_t)tree.length);
}
static void gives_page(void) { gives(0, SAVE); }
static void gives_dialog(void) { gives(1, SAVE); }
// (A node that is gone is named in the update: the dialog and what was in it.)
static void gives_page_again(void) {
  begin(&tree);
  node(&tree, &(made){.id = PAGE, .role = HEARD_ROLE_application, .box = {0, 0, 400, 800}, .label = "Page",
                      .in = (int64_t[]){TITLE, SAVE, GAP}, .many = 3});
  put(&tree, (int64_t[]){SURE, YES, YES_TEXT}, 24);
  heard_update u = {.version = HEARD_VERSION, .nodes = 1, .gone = 3, .root = PAGE, .focus = SAVE};
  memcpy(tree.all, &u, sizeof u);
  vui_window_heard(win, tree.all, (int64_t)tree.length);
}
static void says_saved(void) { vui_window_announce(win, "Saved", 0); }

static void reader(void) {
  int64_t ids[8];
  int32_t kinds, urgent = 7;
  // Nobody listens: what the program gives is kept nowhere, and the view is told of nothing.
  in_turn = gives_page;
  OK(!(vui_host_turn().wants & VUI_WANTS_HEARD) && !vui_host_heard_node(0, 0) && !vui_host_heard_changed(0, ids, 8, &kinds) && !kinds);
  // Somebody does: the program hears it, and its tree is a new screen to the view.
  vui_host_heard(0, 1);
  OK(!vui_host_heard_node(0, 0));
  in_turn = gives_page;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD);
  IS("[][heard 1;][]");
  OK(vui_host_heard_changed(0, ids, 8, &kinds) == 6 && kinds == (VUI_CHANGE_SCREEN | VUI_CHANGE_NODES | VUI_CHANGE_FOCUS));
  const vui_host_node *n = vui_host_heard_node(0, 0);
  OK(n && n->id == PAGE && !n->parent && n->children == 3 && !strcmp(n->name, "Page") && n->width == 400 && !n->more);
  OK(vui_host_heard_child(0, 0, 1) == SAVE && !vui_host_heard_child(0, PAGE, 3) && !vui_host_heard_child(0, PAGE, -1));
  // A box without a name and with nothing in it is no stop: it is there for who walks the tree, and a touch on it is nobody's.
  OK(vui_host_heard_child(0, PAGE, 2) == GAP && !vui_host_heard_node(0, GAP)->more && !vui_host_heard_at(0, 20, 610));
  OK(vui_host_heard_node(0, TITLE)->more == (VUI_NODE_WHOLE | VUI_NODE_STOP));
  // A button is read as one: named by the text in it, which is no node of its own here; where it is counts from the window.
  n = vui_host_heard_node(0, SAVE);
  OK(n && n->role == HEARD_ROLE_button && n->parent == PAGE && !strcmp(n->name, "Save A disk") && !n->children && !*n->value);
  OK(n && n->more == (VUI_NODE_WHOLE | VUI_NODE_FOCUSED | VUI_NODE_STOP) && n->can == (HEARD_CAN_PRESS | HEARD_CAN_FOCUS) && n->x == 10 && n->y == 50);
  OK(n && n->actions == 2 && isnan(n->now) && n->from == -1 && !n->level && n->index == -1 && !*n->states_said);
  OK(!strcmp(vui_host_heard_action(0, SAVE, 1), "Delete") && !vui_host_heard_action(0, SAVE, 2) && !vui_host_heard_action(0, TITLE, 0));
  OK(!vui_host_heard_child(0, SAVE, 0) && vui_host_heard_at(0, 20, 60) == SAVE && vui_host_heard_at(0, 20, 20) == TITLE);
  OK(vui_host_heard_at(0, 85, 60) == SAVE); // on the picture in it
  OK(!vui_host_heard_at(0, 300, 700) && vui_host_heard_focus(0) == SAVE && !vui_host_heard_node(0, 99) && !vui_host_heard_node(1, 0));
  // What a listener asks is an event to the program, if the node can it.
  vui_host_ask(0, SAVE, VUI_ASK_PRESS, 0, 0, 0, NULL);
  vui_host_ask(0, TITLE, VUI_ASK_PRESS, 0, 0, 0, NULL);
  vui_host_ask(0, SAVE, VUI_ASK_NAMED, 1, 0, 0, NULL);
  vui_host_ask(0, SAVE, VUI_ASK_NAMED, 2, 0, 0, NULL);
  IS("[ask 1 0 of 3;][][ask 4096 1 of 3;][]");
  // A change right after the view was told waits a fifth of a second, and is told once until the view has asked.
  save_name = "Saved";
  in_turn = gives_page;
  vui_next next = vui_host_turn();
  OK(!(next.wants & VUI_WANTS_HEARD) && next.due > 0.19 && next.due < 0.21);
  clock_now += 0.1;
  OK(!(vui_host_turn().wants & VUI_WANTS_HEARD));
  clock_now += 0.11;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD && !(vui_host_turn().wants & VUI_WANTS_HEARD));
  clock_now += 0.5; // (nor later, for as long as the view hasn't asked)
  OK(!(vui_host_turn().wants & VUI_WANTS_HEARD));
  OK(vui_host_heard_changed(0, ids, 8, &kinds) == 2 && kinds == VUI_CHANGE_NODES && (ids[0] == SAVE || ids[1] == SAVE));
  OK(!vui_host_heard_changed(0, ids, 8, &kinds) && !kinds && !strcmp(vui_host_heard_node(0, SAVE)->name, "Saved A disk"));
  IS("[][][][][]");
  // The program's own words for states that a system may have no sign for come with the node, and a change of them is one.
  OK(!*vui_host_heard_node(0, TITLE)->states_said);
  clock_now += 1;
  title_states = "required, not valid";
  in_turn = gives_page;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD && vui_host_heard_changed(0, ids, 8, &kinds) == 1 && ids[0] == TITLE);
  OK(!strcmp(vui_host_heard_node(0, TITLE)->states_said, "required, not valid") && !*vui_host_heard_node(0, SAVE)->states_said);
  IS("[]");
  // A dialog over the page is all that is read: the root has it alone, and nothing under it is reached, by no way.
  clock_now += 1;
  in_turn = gives_dialog;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD && vui_host_heard_changed(0, ids, 1, &kinds) == -1 && kinds & VUI_CHANGE_SCREEN);
  n = vui_host_heard_node(0, 0);
  OK(n && n->children == 1 && vui_host_heard_child(0, 0, 0) == SURE && !vui_host_heard_child(0, 0, 1));
  n = vui_host_heard_node(0, SURE);
  OK(n && n->parent == PAGE && n->children == 1 && n->x == 50 && vui_host_heard_node(0, YES)->y == 400);
  OK(!vui_host_heard_node(0, SAVE) && !vui_host_heard_node(0, TITLE) && !vui_host_heard_at(0, 20, 60) && !vui_host_heard_focus(0));
  OK(vui_host_heard_at(0, 70, 410) == YES && !vui_host_heard_action(0, SAVE, 0));
  vui_host_ask(0, SAVE, VUI_ASK_PRESS, 0, 0, 0, NULL);
  vui_host_ask(0, YES, VUI_ASK_PRESS, 0, 0, 0, NULL);
  IS("[][][ask 1 0 of 6;]");
  // The dialog goes: a new screen again. What is to be said though it is no node waits for the view, the oldest first.
  clock_now += 1;
  in_turn = gives_page_again;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD && vui_host_heard_changed(0, ids, 8, &kinds) >= 0 && kinds & VUI_CHANGE_SCREEN);
  OK(vui_host_heard_node(0, SAVE) && !vui_host_heard_node(0, YES));
  clock_now += 1;
  in_turn = says_saved;
  OK(vui_host_turn().wants & VUI_WANTS_HEARD && !vui_host_heard_changed(0, ids, 8, &kinds) && kinds == VUI_CHANGE_SAID);
  OK(!strcmp(vui_host_heard_said(0, &urgent), "Saved") && !urgent && !vui_host_heard_said(0, &urgent));
  IS("[][]");
  // Nobody listens any more: the program hears it, nothing is kept, and the view is told of nothing.
  vui_host_heard(0, 0);
  in_turn = gives_page;
  OK(!(vui_host_turn().wants & VUI_WANTS_HEARD) && !vui_host_heard_node(0, 0) && !vui_host_heard_said(0, &urgent));
  IS("[heard 0;][]");
}

int main(void) {
  // Which copy was packed is told before the program begins, which finds it there.
  OK(!*vui_app_variant());
  vui_host_variant("007");
  vui_host_variant("store");
  OK(!strcmp(vui_app_variant(), "007") && !vui_app_variant_wrong());
  // And what the app said yes to, once too.
  OK(!vui_app_allows());
  vui_host_allows(NULL);
  OK(!vui_app_allows());
  vui_host_allows("camera photos");
  vui_host_allows("microphone");
  OK(!strcmp(vui_app_allows(), "camera photos"));
  // What the system tells before the program is there is kept.
  // An error of the app's own before there is a host waits for it. With one: a line in the system's log, and the process ends as failed.
  vui_failed("Error: early");
  OK(!faults && !failures);
  OK(!vui_types_on_screen());
  // Its system's part says what the program was built for (phone_os.h), before it begins too; a test may play another, and take it back.
  OK(vui_built_for() == VUI_FOR_ANDROID);
  vui_test_built_for(VUI_FOR_IOS);
  OK(vui_built_for() == VUI_FOR_IOS);
  vui_test_built_for(0);
  OK(vui_built_for() == VUI_FOR_ANDROID);
  vui_host_begin(wake, NULL);
  OK(begun == 1);
  // A phone's host: one types on the screen here.
  OK(vui_types_on_screen() == 1);
  OK(faults == 1 && failures == 1 && !strcmp(fault_said, "velvet: the app failed: Error: early"));
  vui_failed("Error: it fell");
  OK(faults == 2 && failures == 2 && !strcmp(fault_said, "velvet: the app failed: Error: it fell"));
  faults = 0;
  vui_host_surface(0, &first, 400, 800, 3, EDGES);
  vui_host_link(0, "app://a");
  vui_host_front(0, VUI_HOST_SEEN);
  OK(!vui_begin());
  vui_turn_begin(program, NULL);
  win = vui_window_open("", NAN, NAN, 640, 480, 0, 0);
  OK(win && !vui_window_open("", 0, 0, 1, 1, 0, 0));
  on = vui_window_surface(win);
  on->going = going;
  double covered[5];
  vui_window_covered(win, covered);
  OK(vui_window_width(win) == 400 && vui_window_height(win) == 800 && covered[0] == 50 && covered[2] == 30);
  OK(on->surface == &first);
  vui_window_request_frame(win);
  OK(wakes == 1); // for all of it
  next = vui_host_turn();
  IS("[size 400x800@3;covered 50 0 30 0 0;link app://a;size 400x800@3;]");
  OK(next.wants == VUI_WANTS_PICTURE && next.due < 0);
  next = vui_host_front(0, VUI_HOST_FRONT);
  IS("[focus 1;]");
  next = vui_host_picture(0, 100.016, 0.008);
  IS("[draws;]");
  OK(!next.wants && pictures == 1);

  // No picture comes by itself, however long the view waits with it.
  vui_window_request_frame(win);
  clock_now += 10;
  next = vui_host_turn();
  IS("[]");
  OK(next.wants == VUI_WANTS_PICTURE);
  vui_host_picture(0, 0, 0);
  IS("[draws;]");

  // Turned: one turn, one layout, and it is drawn when the call is back. Another surface is another number, and the old one goes first.
  vui_host_surface(0, &first, 800, 400, 3, FLAT);
  IS("[size 800x400@3;covered 0 0 0 0 0;draws;]");
  int number = on->number;
  vui_host_surface(0, &second, 800, 400, 3, FLAT);
  IS("going;[draws;]");
  OK(on->surface == &second && on->number == number + 1 && drew_on == on->number);
  vui_host_surface(0, NULL, 0, 0, 1, FLAT);
  IS("going;");
  OK(!on->surface);
  vui_host_picture(0, 0, 0);
  IS("");
  vui_host_surface(0, &first, 400, 800, 3, EDGES);
  IS("[size 400x800@3;covered 50 0 30 0 0;draws;]");

  // Fingers: each with its time, and behind another app all are cancelled and the program has written what it keeps when the call is back.
  vui_finger two[] = {{7, VUI_TOUCH_BEGIN, 1, 2, 0, 99.5}, {8, VUI_TOUCH_BEGIN, 3, 4, 0, 99.6}};
  vui_host_fingers(0, two, 2, 1);
  IS("[finger 0 1 1,2 at 99.5 mods 1;finger 1 1 3,4 at 99.6 mods 1;]");
  vui_finger all = {-1, VUI_TOUCH_CANCEL, 0, 0, 0, 0};
  vui_host_fingers(0, &all, 1, 0);
  IS("[finger 0 4 1,2 at 110 mods 1;finger 1 4 3,4 at 110 mods 1;]");
  vui_host_fingers(0, two, 1, 0);
  IS("[finger 0 1 1,2 at 99.5 mods 0;]");
  wakes = 0;
  vui_host_front(0, VUI_HOST_BEHIND);
  IS("[finger 0 4 1,2 at 110 mods 0;focus 0;paused 1;]going;");
  OK(!vui_window_visible(win) && !wakes);
  // A wake is the only way to a turn there: what asks for one within a call isn't lost with its `due`.
  in_turn = wakes_itself;
  vui_host_turn();
  OK(wakes == 1);
  vui_wake(NULL);
  OK(wakes == 1); // the view was asked already
  vui_host_turn();
  vui_wake(NULL);
  OK(wakes == 2);
  IS("[][]");
  vui_host_turn();
  IS("[]");
  vui_host_front(0, VUI_HOST_FRONT);
  IS("[paused 0;draws;focus 1;]");

  // The system calls from within a call: nothing runs in the middle of the turn, and it is made up for.
  in_turn = calls_back;
  next = vui_host_turn();
  IS("[]");
  OK(next.due == 0);
  next = vui_host_turn();
  IS("[covered 50 0 30 0 300;]");
  OK(next.due < 0);
  vui_host_keyboard(0, 0, 0);
  IS("[covered 50 0 30 0 0;]");

  in_turn = takes_surface;
  vui_host_turn();
  IS("[going;]");
  OK(!(vui_host_turn().wants & VUI_WANTS_PICTURE));
  vui_host_surface(0, &first, 400, 800, 3, EDGES);
  IS("[][draws;]");

  // When a task of the program's is due, counted from the end of each call.
  in_turn = says_due;
  OK(vui_host_turn().due == 2);
  clock_now += 0.5;
  OK(vui_host_fingers(1, two, 1, 0).due == 1.5);
  clock_now += 5;
  OK(vui_host_keyboard(0, 0, 0).due == 0);
  vui_program_due(-1);
  OK(vui_host_turn().due < 0);
  IS("[][]");
  // And native/common's own: how long it waits for the clipboard.
  vui_window_ask_clipboard(win);
  OK(vui_host_turn().due == 1.5);
  clock_now += 2;
  OK(vui_host_turn().due == 0); // that is over, and makes a turn more
  OK(vui_host_turn().due < 0);
  IS("[24 0;][][]");
  clock_now = 110;

  // "Back" is the program's as soon as it says so.
  OK(vui_leads_back());
  OK(!(vui_host_back(0, VUI_TOUCH_END, 0, 0).wants & VUI_WANTS_BACK));
  IS("");
  vui_window_set_takes_back(win, 1);
  OK(vui_host_turn().wants & VUI_WANTS_BACK);
  vui_host_back(0, VUI_TOUCH_END, 0, 0);
  IS("[][back 3 0;]");

  reader();
  clock_now = 110;

  // The keyboard that "back" sent away comes again by a tap on the field, which has the text input all the while.
  in_turn = writes;
  vui_host_turn();
  vui_host_keyboard(0, 300, 0);
  OK(!(vui_host_back(0, VUI_TOUCH_END, 0, 0).wants & VUI_WANTS_KEYBOARD));
  OK(!(vui_host_keyboard(0, 0, 0.2).wants & VUI_WANTS_KEYBOARD));
  in_turn = writes;
  OK(!(vui_host_turn().wants & VUI_WANTS_KEYBOARD));
  in_turn = asks_keyboard;
  OK(vui_host_turn().wants & VUI_WANTS_KEYBOARD);
  // (Once: sent away again, it stays away.)
  vui_host_keyboard(0, 300, 0);
  vui_host_back(0, VUI_TOUCH_END, 0, 0);
  OK(!(vui_host_turn().wants & VUI_WANTS_KEYBOARD));
  in_turn = types_nothing;
  OK(!(vui_host_turn().wants & VUI_WANTS_KEYBOARD));
  said[0] = 0;

  // What is typed. The system hears of the text when the program changed it, and not of what it typed itself.
  in_turn = writes;
  next = vui_host_turn();
  OK(next.wants & VUI_WANTS_TEXT && next.wants & VUI_WANTS_KEYBOARD);
  vui_places at = {-1, -1, -1, -1, -1, -1};
  in_turn = writes_same;
  next = vui_host_text(0, VUI_TEXT_INSERT, "c", &at);
  OK(!(next.wants & VUI_WANTS_TEXT));
  IS("[][commit 'c' -1 -1;]");
  at.replace_from = 1, at.replace_to = 3;
  vui_host_text(0, VUI_TEXT_INSERT, "", &at);
  IS("[commit '' 1 3;]");
  at.replace_from = at.replace_to = -1;
  vui_host_text(0, VUI_TEXT_MARK, "x", &at);
  // The field as the system may ask for it between two calls: the text with what is composed, the caret, the kind.
  const vui_host_field *f = vui_host_field_now(0);
  OK(f && !strcmp(f->text, "ax") && f->start == 0 && f->from == 2 && f->to == 2);
  OK(f && f->x == 5 && f->y == 0 && f->width == 1 && f->height == 20 && f->kind == VUI_KIND_TEXT && !f->flags);
  OK(!vui_host_field_now(1));
  vui_host_text(0, VUI_TEXT_UNMARK, NULL, &at);
  IS("[compose 'x';][compose '';commit 'x' -1 -1;]");
  // The system's input puts the caret: the program hears where, and the system is answered with it at once. A place in the middle
  // of a letter of two units goes to its start, one beyond the text to its end, and backwards stays backwards for the program.
  in_turn = faces;
  vui_host_turn();
  at.from = 1, at.to = 4;
  vui_host_text(0, VUI_TEXT_SELECT, NULL, &at);
  f = vui_host_field_now(0);
  OK(f && f->from == 1 && f->to == 4);
  at.from = 99, at.to = 2;
  vui_host_text(0, VUI_TEXT_SELECT, NULL, &at);
  f = vui_host_field_now(0);
  OK(f && f->from == 1 && f->to == 6);
  // What is composed counts as typed before the caret goes.
  at.from = at.to = -1;
  vui_host_text(0, VUI_TEXT_MARK, "x", &at);
  at.from = at.to = 0;
  vui_host_text(0, VUI_TEXT_SELECT, NULL, &at);
  IS("[][select 1 4;][select 6 1;][compose 'x';][compose '';commit 'x' -1 -1;select 0 0;]");
  at.from = at.to = -1;
  in_turn = writes_ax;
  vui_host_turn();
  IS("[]");
  // Another kind of field is told as another text is, though its text is the same; the same kind once more is not.
  in_turn = mail;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  f = vui_host_field_now(0);
  OK(f && f->kind == VUI_KIND_MAIL && f->flags == VUI_FIELD_NEXT && !strcmp(f->text, "ax"));
  in_turn = mail;
  OK(!(vui_host_turn().wants & VUI_WANTS_TEXT));
  // Of a secret nothing is on the system's side, its length neither. What is typed reaches the program all the same, at its
  // own caret whatever places a view gives, and deleting is a command.
  in_turn = secret;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  f = vui_host_field_now(0);
  OK(f && f->flags == VUI_FIELD_SECRET && !f->text[0] && !f->start && !f->from && !f->to && f->x == 7);
  at.replace_from = 0, at.replace_to = 6;
  vui_host_text(0, VUI_TEXT_INSERT, "7", &at);
  at.replace_from = at.replace_to = -1;
  f = vui_host_field_now(0);
  OK(f && !f->text[0] && !f->from && !f->to);
  vui_host_edit(0, VUI_EDIT_DELETE_BACK);
  at.from = at.to = 1;
  vui_host_text(0, VUI_TEXT_SELECT, NULL, &at); // a view has no places in a secret: nothing comes of it
  at.from = at.to = -1;
  IS("[][][][commit '7' -1 -1;][edit 64;][]");
  // A view that has no text can't count in it: so much before and after the caret goes, found in what the program has. (The
  // program of this test leaves its text as it told it: "hunter" and the 7.)
  vui_host_delete(0, 2, 0, 0);
  IS("[commit '' 5 7;]");
  // Half a letter is never left, in units; and in code points a letter of two units is one.
  in_turn = secret_faces;
  vui_host_turn();
  vui_host_delete(0, 1, 1, 0);
  IS("[][commit '' 3 4;commit '' 1 3;]");
  in_turn = secret_faces;
  vui_host_turn();
  vui_host_delete(0, 2, 1, 1);
  IS("[][commit '' 3 4;commit '' 0 3;]");
  vui_host_delete(0, 5, 5, 1);
  IS("[commit '' 0 2;]");
  in_turn = secret_before_face;
  vui_host_turn();
  vui_host_delete(0, 0, 2, 1);
  IS("[][commit '' 1 4;]");
  // Where the program tells nothing of its text each is a command.
  in_turn = secret_untold;
  vui_host_turn();
  vui_host_delete(0, 2, 1, 0);
  IS("[][edit 65;edit 64;edit 64;]");
  // A secret that is made now is one, also when only that was said.
  in_turn = fresh_alone;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  f = vui_host_field_now(0);
  OK(f && f->flags == (VUI_FIELD_SECRET | VUI_FIELD_FRESH) && !f->text[0] && !f->from && !f->to);
  IS("[]");
  // What a view types after another kind of field came, and before it asked for that: it was meant for the field before, and goes
  // nowhere. So what a keyboard still had to say to a name never reaches the password after it.
  in_turn = plain_again;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  f = vui_host_field_now(0);
  in_turn = secret;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  vui_host_text(0, VUI_TEXT_INSERT, "late", &at);
  vui_host_text(0, VUI_TEXT_MARK, "late", &at);
  vui_host_text(0, VUI_TEXT_UNMARK, NULL, &at);
  vui_host_delete(0, 1, 0, 0);
  vui_host_edit(0, VUI_EDIT_DELETE_BACK);
  IS("[][][][][][][]");
  f = vui_host_field_now(0);
  vui_host_text(0, VUI_TEXT_INSERT, "8", &at);
  IS("[commit '8' -1 -1;]");
  in_turn = plain_again;
  OK(vui_host_turn().wants & VUI_WANTS_TEXT);
  f = vui_host_field_now(0);
  OK(f && !f->flags && !strcmp(f->text, "ax") && f->from == 1 && f->to == 2);
  IS("[]");
  vui_host_key(0, 259, 1, 0, 67, "b"); // a real keyboard's: the key alone, as the system says the rest
  vui_host_key(0, 259, 0, 0, 67, NULL);
  IS("[key 259 1;][key 259 0;]");
  vui_host_edit(0, VUI_EDIT_NEWLINE);
  IS("[edit 80;]");
  vui_window_set_text_input(win, 0, 0, 0, 0, 0, "", -1, 0, 0);
  OK(!vui_host_field_now(0));
  OK(!(vui_host_edit(0, VUI_EDIT_NEWLINE).wants & VUI_WANTS_KEYBOARD));
  IS("[]");
  vui_host_key(0, 65, 1, 0, 29, "a");
  vui_host_key(0, 65, 0, 0, 29, NULL);
  IS("[key 65 1;text a;][key 65 0;]");

  dark = 1;
  vui_host_wishes();
  IS("[26 1;]");
  // Larger text: told once, held in its bounds, and nothing when it is the same.
  text_scale = 1.3;
  vui_host_wishes();
  IS("[40 0;]");
  OK(vui_text_scale() == 1.3);
  vui_host_wishes();
  IS("[]");
  text_scale = 9;
  vui_host_wishes();
  OK(vui_text_scale() == 3.5);
  IS("[40 0;]");
  text_scale = 1;
  vui_host_wishes();
  IS("[40 0;]");
  vui_host_memory();
  IS("[35 0;]");

  for (int i = 0; i < 20; i++) by_threads(i % 2 ? VUI_HOST_BEHIND : VUI_HOST_FRONT);
  vui_turn_begin(program, NULL);
  vui_host_begin(wake, NULL);
  vui_host_front(0, VUI_HOST_FRONT);
  said[0] = 0;

  vui_window_request_frame(win);
  vui_host_turn();
  said[0] = 0;
  // Another window is refused in words, and changes nothing.
  next = vui_host_front(1, VUI_HOST_BEHIND);
  OK(next.wants == (VUI_WANTS_BACK | VUI_WANTS_PICTURE) && vui_window_visible(win));
  IS("");

  // It closes its window and leaves its loop: the view hears that it is over, and of nothing else after that.
  in_turn = stops;
  next = vui_host_turn();
  OK(next.wants == VUI_WANTS_END && next.due < 0 && !on->surface);
  next = vui_host_front(0, VUI_HOST_BEHIND);
  OK(next.wants == VUI_WANTS_END && vui_host_picture(0, 0, 0).wants == VUI_WANTS_END);
  IS("[]going;"); // and once
  OK(ends == 1);
  vui_host_end();
  OK(ends == 1);
  vui_window_close(win);
  vui_end();
  OK(faults == 3 && !strcmp(vui_app_variant(), "007"));
  return failed != 0;
}
