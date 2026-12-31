// platform (internal): a stand-in for AppKit that, whenever it is told of a node of native/mac/heard*.m, asks it and what is around it
// at once, keeps it, and asks again when the window is gone. mac.test.velt builds it, where it can with what finds memory that is used
// after it was given back, and runs it. No window and no app are made.
#import "../../native/mac/heard_mac.h"
#include "../heard_bytes.h"

@implementation VuiView
- (void)key:(NSEvent *)e action:(int)action { (void)e, (void)action; }
@end
@implementation VuiWindowDelegate
@end
vui_event vui_event_of(vui_window *w, int32_t kind) { return (vui_event){.window = w, .kind = kind}; }
void vui_push(vui_event e) { (void)e; }
void vui_wake(void *context) { (void)context; }
NSString *vui_string(const char *text) { return @(text); }
char *vui_copy_of(NSString *s) { return strdup(s.UTF8String); }

static NSMutableArray *kept;
static int told, wrong;

// All that it says of itself and of those beside it. How many of these are nodes.
static int asks(id e) {
  int nodes = 0;
  (void)[e accessibilityRole], (void)[e accessibilityLabel], (void)[e accessibilityTitle], (void)[e accessibilityValue];
  id in = [e accessibilityParent];
  NSArray *around = [[e accessibilityChildren] arrayByAddingObjectsFromArray:[in isKindOfClass:[VuiNode class]] ? [in accessibilityChildren] : @[]];
  for (id other in [around arrayByAddingObject:in ?: e]) {
    if (![other isKindOfClass:[VuiNode class]]) continue;
    nodes++;
    (void)[other accessibilityRole], (void)[other accessibilityParent];
    if ([kept indexOfObjectIdenticalTo:other] == NSNotFound) [kept addObject:other];
  }
  return nodes;
}
// In place of AppKit's own.
void NSAccessibilityPostNotificationWithUserInfo(id of, NSAccessibilityNotificationName what, NSDictionary *more) {
  (void)more;
  if (![of isKindOfClass:[VuiNode class]]) return;
  if (![what isEqual:NSAccessibilityUIElementDestroyedNotification]) return (void)asks(of);
  told++;
  if ([[of accessibilityRole] isEqual:NSAccessibilityUnknownRole]) wrong = 1, printf("one that goes says nothing any more while it is told\n");
  asks(of);
}

// A list with a list in it, of texts each.
static void whole(bytes *b) {
  begin(b);
  one(b, 1, HEARD_ROLE_group, 0, NULL, (int64_t[]){2, 20}, 2);
  one(b, 2, HEARD_ROLE_list, 0, NULL, (int64_t[]){3, 4, 5, 6}, 4);
  for (int64_t id = 3; id < 6; id++) one(b, id, HEARD_ROLE_text, 0, "one", NULL, 0);
  one(b, 6, HEARD_ROLE_list, 0, NULL, (int64_t[]){7, 8, 9}, 3);
  for (int64_t id = 7; id < 10; id++) one(b, id, HEARD_ROLE_text, 0, "two", NULL, 0);
  one(b, 20, HEARD_ROLE_button, 0, "stays", NULL, 0);
  finish(b, 10, 1, 0);
}
static void look(id e) {
  asks(e);
  for (id c in [e accessibilityChildren]) look(c);
}
// `ask`: how far a reader got before: 0: to the root, 1: everywhere. `part`: the list goes, and then the rest.
static void round_of(int ask, int part) {
  static bytes b;
  @autoreleasepool {
    vui_window *w = calloc(1, sizeof *w);
    w->view = [[VuiView alloc] initWithFrame:NSMakeRect(0, 0, 100, 100)];
    vui_heard_made(w);
    w->view->w = w;
    vui_tell_heard(w, 1);
    whole(&b);
    vui_window_heard(w, b.all, (int64_t)b.length);
    kept = [NSMutableArray array];
    told = 0;
    if (ask) look(vui_node_of(w, 1));
    else asks(vui_node_of(w, 1));
    if (part) {
      static const int64_t gone[] = {2, 3, 4, 5, 6, 7, 8, 9};
      begin(&b);
      one(&b, 1, HEARD_ROLE_group, 0, NULL, (int64_t[]){20}, 1);
      put(&b, gone, sizeof gone);
      finish(&b, 1, 1, 0);
      ((heard_update *)(void *)b.all)->gone = 8;
      vui_window_heard(w, b.all, (int64_t)b.length);
      if (ask && told != 8) wrong = 1, printf("%d were told of, not 8\n", told);
      for (VuiNode *e in kept) if (e->w && !heard_get(w->heard->tree, e->node_id)) wrong = 1, printf("one that is gone holds the window\n");
    }
    w->view->w = NULL;
    vui_heard_closed(w);
    [w->view release];
    memset(w, 0xA5, sizeof *w); // (Also where nothing finds that it is used.)
    free(w);
    for (VuiNode *e in kept) {
      if (e->w) wrong = 1, printf("ask %d, part %d: node %lld holds the window that is gone\n", ask, part, e->node_id);
      else if ([e accessibilityChildren].count || [e accessibilityParent]) wrong = 1, printf("one that is gone has others\n");
    }
  }
}
int main(void) {
  for (int i = 0; i < 4; i++) round_of(i & 1, i >> 1);
  return wrong;
}
