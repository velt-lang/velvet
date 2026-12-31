// platform (Mac): what a screen reader hears of a window, VoiceOver or whoever else asks the Mac's accessibility interface: who
// listens, and what they are told of changes. The tree itself: native/common/heard.c.
#import "heard_mac.h"

// --- Who listens: VoiceOver, Switch Control, or somebody who has asked. Ghosts have the test's own.

static int reader, asked;

void vui_tell_heard(vui_window *w, int on) {
  if (w->heard->listens == on) return;
  w->heard->listens = on;
  vui_event e = vui_event_of(w, VUI_HEARD);
  e.a = on;
  vui_push(e);
  vui_wake(NULL);
}
static void told(void *context, int64_t id, uint32_t changes, void **skin);
void vui_deafen(vui_window *w) {
  if (!w->heard->tree) return;
  @autoreleasepool {
    NSHashTable *all = [NSHashTable hashTableWithOptions:NSPointerFunctionsObjectPointerPersonality];
    w->heard->going = all;
    heard_close(w->heard->tree, told, w);
    w->heard->tree = NULL;
    w->heard->going = nil;
    for (VuiNode *node in all) {
      node->w = NULL;
      [node release];
    }
  }
}
static void look(void) {
  for (NSWindow *n in NSApp.windows) {
    if (![n.delegate isKindOfClass:[VuiWindowDelegate class]]) continue;
    vui_window *w = ((VuiWindowDelegate *)n.delegate)->w;
    if (w->ghost) continue;
    vui_tell_heard(w, reader || asked);
    if (!w->heard->listens) vui_deafen(w);
  }
}
// The view was asked. The first answer is empty: when the program's tree is there, AppKit is told to ask again.
heard_tree *vui_tree_of(vui_window *w) {
  if (!w) return NULL;
  if (!w->heard->listens && !w->ghost && !asked) {
    asked = 1;
    look();
  }
  return w->heard->tree;
}

@interface VuiReaders : NSObject
@end
@implementation VuiReaders
- (void)observeValueForKeyPath:(NSString *)path ofObject:(id)o change:(NSDictionary *)c context:(void *)context {
  NSWorkspace *all = NSWorkspace.sharedWorkspace;
  int now = all.voiceOverEnabled || all.switchControlEnabled;
  if (now == reader) return;
  reader = now;
  // Whoever else asked will ask again.
  if (!reader) asked = 0;
  look();
}
@end

void vui_heard_begin(void) {
  static VuiReaders *watch;
  NSWorkspace *all = NSWorkspace.sharedWorkspace;
  reader = all.voiceOverEnabled || all.switchControlEnabled;
  asked = 0;
  if (watch) return;
  watch = [[VuiReaders alloc] init];
  [all addObserver:watch forKeyPath:@"voiceOverEnabled" options:0 context:NULL];
  [all addObserver:watch forKeyPath:@"switchControlEnabled" options:0 context:NULL];
}
void vui_heard_made(vui_window *w) {
  w->heard = calloc(1, sizeof *w->heard);
  if (!w->heard) abort();
}
void vui_heard_opened(vui_window *w) {
  if (!w->ghost && (reader || asked)) vui_tell_heard(w, 1);
}
void vui_heard_closed(vui_window *w) {
  vui_deafen(w);
  free(w->heard->announced.text);
  free(w->heard->notices.text);
  for (int i = 0; i < 4; i++) free(w->heard->answers[i]);
  free(w->heard);
  w->heard = NULL;
}

// --- What changed

// `of`: a node, or the view. A ghost's are only written down, for the tests.
static void notify(vui_window *w, id of, NSString *what, NSDictionary *more) {
  if (!w->ghost) {
    NSAccessibilityPostNotificationWithUserInfo(of, what, more);
    return;
  }
  static NSString *const words[][2] = {
      {@"AXFocusedUIElementChanged", @"focus"}, {@"AXValueChanged", @"value"},     {@"AXTitleChanged", @"name"},
      {@"AXLayoutChanged", @"children"},        {@"AXExpandedChanged", @"expanded"}, {@"AXRowExpanded", @"expanded"},
      {@"AXRowCollapsed", @"expanded"},         {@"AXSelectedChildrenChanged", @"selected"},
      {@"AXSelectedRowsChanged", @"selected"},  {@"AXSelectedTextChanged", @"selection"},
      {@"AXUIElementDestroyed", @"gone"},       {@"AXMenuOpened", @"opened"},      {@"AXMenuClosed", @"closed"},
  };
  NSString *word = what;
  for (size_t i = 0; i < sizeof words / sizeof *words; i++) {
    if ([what isEqual:words[i][0]]) word = words[i][1];
  }
  if ([what isEqual:NSAccessibilityAnnouncementRequestedNotification]) {
    int urgent = [more[NSAccessibilityPriorityKey] integerValue] == NSAccessibilityPriorityHigh;
    heard_announced(&w->heard->notices, [more[NSAccessibilityAnnouncementKey] UTF8String], urgent);
    return;
  }
  heard_tree *t = w->heard->tree;
  // Of the view it is said with those that changed.
  for (id e in more[NSAccessibilityUIElementsKey] ?: @[ of ]) {
    heard_notice(&w->heard->notices, t, word.UTF8String, [e isKindOfClass:[VuiNode class]] ? ((VuiNode *)e)->node_id : t ? heard_root(t) : 0);
  }
}

typedef struct {
  vui_window *w;
  int layout;              // what is there changed, or where a reader could go
  NSMutableArray *parents; // whose children did
  int64_t selected_in;     // the last whose selection was told
  int focus;               // the reader has to go elsewhere
} taking;

static void selected_in(taking *k, int64_t id) {
  heard_tree *t = k->w->heard->tree;
  const heard_node *in = heard_get(t, id);
  // A row group is no place of its own.
  while (in && (in->role == HEARD_ROLE_rowgroup || in->role == HEARD_ROLE_row)) in = heard_get(t, id = heard_parent(t, id));
  if (!in || k->selected_in == id) return;
  k->selected_in = id;
  notify(k->w, vui_node_of(k->w, id), in->role == HEARD_ROLE_tree || table_is(in) ? NSAccessibilitySelectedRowsChangedNotification
                                                                              : NSAccessibilitySelectedChildrenChangedNotification, nil);
}
static void told(void *context, int64_t id, uint32_t changes, void **skin) {
  taking *k = changes == HEARD_IS_GONE ? NULL : context;
  VuiNode *node = *skin;
  if (changes == HEARD_IS_GONE) {
    // (`context` is the window: when it closes too.)
    if (!node) return;
    vui_window *w = node->w;
    if (heard_get(w->heard->tree, id)->role == HEARD_ROLE_menu) notify(w, node, @"AXMenuClosed", nil);
    notify(w, node, NSAccessibilityUIElementDestroyedNotification, nil);
    if (w->heard->going) return [w->heard->going addObject:node];
    node->w = NULL;
    *skin = NULL;
    [node autorelease];
    return;
  }
  vui_window *w = k->w;
  heard_tree *t = w->heard->tree;
  const heard_node *n = heard_get(t, id);
  if (id == w->heard->chosen_in && changes & (HEARD_NEW_SELECTION | HEARD_NEW_VALUE)) w->heard->chosen_in = 0;
  if (changes & HEARD_NEW_FOCUS) {
    k->focus = 1;
    return;
  }
  // A paragraph is a part of its field's value, which is told of.
  if (n->role == HEARD_ROLE_paragraph) return;
  if (is_field(n)) changes &= ~(uint32_t)HEARD_NEW_CHILDREN;
  if (changes & (HEARD_IS_NEW | HEARD_NEW_CHILDREN | HEARD_NEW_STATE)) k->layout = 1;
  if (changes & HEARD_NEW_CHILDREN && !(changes & HEARD_IS_NEW)) [k->parents addObject:vui_node_of(w, id) ?: w->view];
  if (changes & HEARD_IS_NEW && n->role == HEARD_ROLE_menu) notify(w, vui_node_of(w, id), @"AXMenuOpened", nil);
  if (changes & HEARD_IS_NEW) return;
  if (changes & HEARD_NEW_ACTIVE) {
    const char *active = heard_part(n, HEARD_ACTIVE);
    int64_t to = active ? *(const int64_t *)active : 0;
    if (id == heard_focus(t) && vui_focus_of(t) != id) k->focus = 1;
    else if (heard_get(t, to)) selected_in(k, heard_parent(t, to));
  }
  if (changes & HEARD_NEW_SELECTED) selected_in(k, heard_parent(t, id));
  // Nobody can watch a node that nobody asked for yet.
  if (!node) return;
  if (changes & HEARD_NEW_NAME) notify(w, node, NSAccessibilityTitleChangedNotification, nil);
  if (changes & HEARD_NEW_VALUE) notify(w, node, NSAccessibilityValueChangedNotification, nil);
  if (changes & HEARD_NEW_SELECTION) notify(w, node, NSAccessibilitySelectedTextChangedNotification, nil);
  if (changes & HEARD_NEW_EXPANDED) {
    int open = HEARD_STATE(n, EXPANDED) == 2;
    NSString *row = open ? NSAccessibilityRowExpandedNotification : NSAccessibilityRowCollapsedNotification;
    notify(w, node, [vui_role_words[n->role].role isEqual:@"AXRow"] ? row : @"AXExpandedChanged", nil);
  }
}

static void speak(vui_window *w, NSString *text, int urgent) {
  if (!text.length) return;
  NSDictionary *more = @{
    NSAccessibilityAnnouncementKey : text,
    NSAccessibilityPriorityKey : @(urgent ? NSAccessibilityPriorityHigh : NSAccessibilityPriorityMedium)
  };
  notify(w, w->window, NSAccessibilityAnnouncementRequestedNotification, more);
  if (w->ghost) {
    heard_words *all = &w->heard->announced;
    if (all->length) heard_write(all, "\n");
    if (urgent) heard_write(all, "! ");
    heard_write(all, [text stringByReplacingOccurrencesOfString:@"\n" withString:@" "].UTF8String);
  }
}
static void live(void *context, const char *text, int urgent) { speak(((taking *)context)->w, vui_string(text), urgent); }

void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  if (!w->heard->listens) return;
  @autoreleasepool {
    if (!w->heard->tree) w->heard->tree = heard_open();
    taking k = {.w = w, .parents = [NSMutableArray array]};
    heard_take(w->heard->tree, bytes, (size_t)length, told, live, &k);
    if (k.layout) {
      NSDictionary *more = k.parents.count ? @{NSAccessibilityUIElementsKey : k.parents} : nil;
      notify(w, w->view, NSAccessibilityLayoutChangedNotification, more);
    }
    // Last, when the reader knows what there is to come to.
    if (k.focus) {
      int64_t at = vui_focus_of(w->heard->tree);
      notify(w, at ? vui_node_of(w, at) : w->view, NSAccessibilityFocusedUIElementChangedNotification, nil);
    }
  }
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  if (!w->heard->listens) return;
  @autoreleasepool {
    speak(w, vui_string(text), urgent);
  }
}
