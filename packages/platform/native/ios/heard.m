// velvet/platform (internal): what VoiceOver and the system's other helpers hear of the view. The app's tree (host.h, "a screen reader") is
// given as elements, one for each node that a reader stops at, in the tree's order; each reads its node anew whenever the system
// asks, so nothing is kept here but which nodes there are.
#import "ios.h"

#include <math.h>

#include "../common/heard.h"
#include "../vui.h"

// Nothing on iOS says for every helper that it listens (VoiceOver and Switch Control do, Voice Control and a test's questions don't): so
// the first question counts, and when none came for this long and none of those that say so runs, nobody listens any more.
static const NSTimeInterval QUIET = 5;

static NSString *text(const char *s) { return s && *s ? @(s) : nil; }
static NSString *joined(NSString *a, NSString *b) { return a && b ? [NSString stringWithFormat:@"%@, %@", a, b] : a ? a : b; }

// One node. It holds the tree's id alone: the node may be another, or gone, by the time it is asked.
@interface PhoneNode : UIAccessibilityElement
@property(nonatomic) int64_t node;
@property(nonatomic, assign) PhoneView *view;
@end

@implementation PhoneNode
- (const vui_host_node *)now {
  return vui_host_heard_node(_view.number, _node);
}
- (BOOL)isAccessibilityElement {
  return YES;
}
- (NSString *)accessibilityLabel {
  const vui_host_node *n = [self now];
  if (!n) return nil;
  NSString *name = text(n->name);
  return name ? name : text(n->placeholder);
}
// A switch says "1" or "0" as the system's own does, which VoiceOver reads as on and off in the user's language; what has no sign on iOS
// (mixed, required, invalid) is said in the app's words.
- (NSString *)accessibilityValue {
  const vui_host_node *n = [self now];
  if (!n) return nil;
  NSString *value = text(n->said);
  if (!value) value = text(n->value);
  uint32_t checked = n->states >> HEARD_CHECKED & 3;
  if (!value && (checked == 1 || checked == 2) && n->role != HEARD_ROLE_radio && n->role != HEARD_ROLE_menuitemradio) value = checked == 2 ? @"1" : @"0";
  if (!value && !isnan(n->now)) value = [NSString stringWithFormat:@"%g", n->now];
  return joined(value, text(n->states_said));
}
- (NSString *)accessibilityHint {
  const vui_host_node *n = [self now];
  return n ? text(n->description) : nil;
}
- (UIAccessibilityTraits)accessibilityTraits {
  const vui_host_node *n = [self now];
  if (!n) return UIAccessibilityTraitNone;
  UIAccessibilityTraits t = UIAccessibilityTraitNone;
  switch (n->role) {
    case HEARD_ROLE_button: case HEARD_ROLE_menuitem: case HEARD_ROLE_tab: case HEARD_ROLE_option: case HEARD_ROLE_treeitem:
    case HEARD_ROLE_combobox: case HEARD_ROLE_radio: case HEARD_ROLE_menuitemradio:
      t = UIAccessibilityTraitButton;
      break;
    case HEARD_ROLE_switch: case HEARD_ROLE_checkbox: case HEARD_ROLE_menuitemcheckbox:
      t = UIAccessibilityTraitButton | UIAccessibilityTraitToggleButton;
      break;
    case HEARD_ROLE_link: t = UIAccessibilityTraitLink; break;
    case HEARD_ROLE_heading: t = UIAccessibilityTraitHeader; break;
    case HEARD_ROLE_img: t = UIAccessibilityTraitImage; break;
    case HEARD_ROLE_text: case HEARD_ROLE_paragraph: t = UIAccessibilityTraitStaticText; break;
    case HEARD_ROLE_searchbox: t = UIAccessibilityTraitSearchField; break;
    case HEARD_ROLE_progressbar: case HEARD_ROLE_timer: case HEARD_ROLE_log: t = UIAccessibilityTraitUpdatesFrequently; break;
    default: break;
  }
  if (n->can & HEARD_CAN_STEP) t |= UIAccessibilityTraitAdjustable;
  uint32_t checked = n->states >> HEARD_CHECKED & 3;
  BOOL chosen = (n->role == HEARD_ROLE_radio || n->role == HEARD_ROLE_menuitemradio) && checked == 2;
  if ((n->states >> HEARD_SELECTED & 3) == 2 || chosen) t |= UIAccessibilityTraitSelected;
  if (n->states >> HEARD_DISABLED & 1) t |= UIAccessibilityTraitNotEnabled;
  return t;
}
- (CGRect)accessibilityFrame {
  const vui_host_node *n = [self now];
  if (!n) return CGRectZero;
  return UIAccessibilityConvertFrameToScreenCoordinates(CGRectMake(n->x, n->y, n->width, n->height), _view);
}

// What the listener asks. NO lets the system do its own, which is a tap in the node's middle.
- (BOOL)ask:(int32_t)what which:(int32_t)which {
  const vui_host_node *n = [self now];
  if (!n || (what != VUI_ASK_NAMED && !(n->can & what))) return NO;
  [_view next:vui_host_ask(_view.number, _node, what, which, 0, 0, NULL)];
  return YES;
}
- (BOOL)accessibilityActivate {
  return [self ask:VUI_ASK_PRESS which:0] || [self ask:VUI_ASK_FOCUS which:0];
}
- (void)accessibilityIncrement {
  [self ask:VUI_ASK_STEP which:1];
}
- (void)accessibilityDecrement {
  [self ask:VUI_ASK_STEP which:-1];
}
- (NSArray<UIAccessibilityCustomAction *> *)accessibilityCustomActions {
  const vui_host_node *n = [self now];
  if (!n || n->actions < 1) return nil;
  NSMutableArray *all = [NSMutableArray array];
  for (int32_t i = 0, many = n->actions; i < many; i++) {
    const char *name = vui_host_heard_action(_view.number, _node, i);
    if (!name || !*name) continue;
    PhoneNode *me = self; // (no ARC: the block doesn't hold it, and the list lives no longer than the element)
    [all addObject:[[[UIAccessibilityCustomAction alloc] initWithName:@(name) actionHandler:^BOOL(UIAccessibilityCustomAction *a) {
      return [me ask:VUI_ASK_NAMED which:i];
    }] autorelease]];
  }
  return all;
}
@end

@implementation PhoneReader {
  PhoneView *view; // not held: it holds this
  NSMutableDictionary<NSNumber *, PhoneNode *> *known; // by id: the same element for a node as long as it lives, so that VoiceOver stays on it
  NSArray *list; // nil: to be read anew
  NSTimer *quiet;
  NSTimeInterval asked;
  BOOL on;
}
- (instancetype)initWithView:(PhoneView *)v {
  if (!(self = [super init])) return nil;
  view = v;
  known = [[NSMutableDictionary alloc] init];
  [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(helper) name:UIAccessibilityVoiceOverStatusDidChangeNotification object:nil];
  [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(helper) name:UIAccessibilitySwitchControlStatusDidChangeNotification object:nil];
  [self helper];
  return self;
}
- (void)stop {
  [NSNotificationCenter.defaultCenter removeObserver:self];
  [quiet invalidate];
  quiet = nil;
  if (on) vui_host_heard(view.number, 0);
  on = NO;
  view = nil;
}
- (void)dealloc {
  [known release];
  [list release];
  [super dealloc];
}

static BOOL helped(void) { return UIAccessibilityIsVoiceOverRunning() || UIAccessibilityIsSwitchControlRunning(); }

- (void)listen:(BOOL)now {
  if (now == on || !view) return;
  on = now;
  if (!now) {
    [list release];
    list = nil;
    [known removeAllObjects];
  }
  [view next:vui_host_heard(view.number, now)];
}
- (void)helper {
  if (helped()) [self listen:YES];
  else [self wait];
}
// (One timer, not one for each question: VoiceOver asks many times a second.)
- (void)wait {
  if (quiet || !on) return;
  quiet = [NSTimer timerWithTimeInterval:QUIET target:self selector:@selector(silent:) userInfo:nil repeats:NO];
  [NSRunLoop.mainRunLoop addTimer:quiet forMode:NSRunLoopCommonModes];
}
- (void)silent:(NSTimer *)t {
  quiet = nil;
  if (helped()) return;
  if (NSProcessInfo.processInfo.systemUptime - asked < QUIET) [self wait];
  else [self listen:NO];
}

- (void)gather:(int64_t)id into:(NSMutableArray *)all seen:(NSMutableSet *)seen depth:(int)depth {
  const vui_host_node *n = vui_host_heard_node(view.number, id);
  if (!n || depth > 64) return;
  int64_t own = n->id;
  int32_t more = n->more, children = n->children;
  if (more & VUI_NODE_STOP) {
    NSNumber *key = @(own);
    PhoneNode *e = known[key];
    if (!e) {
      e = [[[PhoneNode alloc] initWithAccessibilityContainer:view] autorelease];
      e.node = own;
      e.view = view;
      known[key] = e;
    }
    [all addObject:e];
    [seen addObject:key];
  }
  if (more & VUI_NODE_WHOLE) return;
  for (int32_t i = 0; i < children; i++) {
    int64_t child = vui_host_heard_child(view.number, own, i);
    if (child) [self gather:child into:all seen:seen depth:depth + 1];
  }
}
- (NSArray *)elements {
  if (!view) return @[];
  asked = NSProcessInfo.processInfo.systemUptime;
  [self listen:YES];
  [self wait];
  if (list) return list;
  NSMutableArray *all = [NSMutableArray array];
  NSMutableSet *seen = [NSMutableSet set];
  [self gather:0 into:all seen:seen depth:0];
  for (NSNumber *key in known.allKeys)
    if (![seen containsObject:key]) [known removeObjectForKey:key];
  // (Until the app's turn brought the tree there is nothing, and that isn't kept: the next question reads again.)
  if (!all.count) return all;
  list = [all retain];
  return list;
}

// The app said VUI_WANTS_HEARD: what is another, told to the system in its own three words.
- (void)changed {
  if (!on || !view) return;
  int64_t ids[64];
  int32_t kinds = 0;
  int32_t many = vui_host_heard_changed(view.number, ids, 64, &kinds);
  if (kinds & (VUI_CHANGE_SCREEN | VUI_CHANGE_NODES) || many) {
    [list release];
    list = nil;
  }
  if (kinds & VUI_CHANGE_SCREEN) UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
  else if (kinds & VUI_CHANGE_NODES || many) UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
  if (!(kinds & VUI_CHANGE_SAID)) return;
  int32_t urgent = 0;
  for (const char *s; (s = vui_host_heard_said(view.number, &urgent));) {
    if (!*s) continue;
    NSString *priority = urgent ? UIAccessibilityPriorityHigh : UIAccessibilityPriorityDefault;
    NSAttributedString *say = [[[NSAttributedString alloc] initWithString:@(s) attributes:@{UIAccessibilitySpeechAttributeAnnouncementPriority : priority}] autorelease];
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, say);
  }
}
@end
