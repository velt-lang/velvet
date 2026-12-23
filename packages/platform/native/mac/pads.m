// Gamepads, through GameController. A pad has a place of its own (0 to VUI_PADS - 1) for as long as it
// is connected. Its changes go to the window that has the keyboard; that it came or went, to all.
#import "mac.h"
#import <CoreHaptics/CoreHaptics.h>
#import <GameController/GameController.h>

typedef struct {
  GCController *pad;
  char name[128];
  // As the pad is, and as the window with the keyboard was last told. Buttons, then axes.
  float now[VUI_PAD_ALL], told[VUI_PAD_ALL];
  BOOL down[VUI_PAD_BUTTONS], told_down[VUI_PAD_BUTTONS];
  // The left handle's motor (heavy) and the right's (light), once used.
  CHHapticEngine *engine[2];
  id<CHHapticPatternPlayer> player[2];
} place;
static place places[VUI_PADS];
static NSMutableArray *watches;
// Only tests' pads: a real one, moved by somebody meanwhile, would spoil them.
static BOOL pretend;

static void push(vui_window *w, int32_t kind, int32_t pad, int32_t which, int32_t down, double value) {
  vui_event e = vui_event_of(w, kind);
  e.a = pad;
  e.b = which;
  e.c = down;
  e.x = value;
  vui_push(e);
}

static vui_window *window_of(NSWindow *w) {
  return [w.delegate isKindOfClass:[VuiWindowDelegate class]] ? ((VuiWindowDelegate *)w.delegate)->w
                                                              : NULL;
}

static void tell_all(int32_t pad, int32_t connected) {
  for (NSWindow *window in NSApp.windows) {
    vui_window *w = window_of(window);
    if (w) {
      push(w, VUI_PAD, pad, connected, 0, 0);
    }
  }
  vui_wake(NULL);
}

void vui_pads_greet(vui_window *w) {
  for (int32_t i = 0; i < VUI_PADS; i++) {
    if (places[i].pad) {
      push(w, VUI_PAD, i, 1, 0, 0);
    }
  }
}

// Tells the window with the keyboard what is new to it.
static void tell(void) {
  vui_window *w = vui_keyed();
  for (int32_t i = 0; w && i < VUI_PADS; i++) {
    place *p = &places[i];
    for (int32_t k = 0; k < VUI_PAD_ALL; k++) {
      BOOL button = k < VUI_PAD_BUTTONS;
      if (p->now[k] == p->told[k] && (!button || p->down[k] == p->told_down[k])) {
        continue;
      }
      p->told[k] = p->now[k];
      if (button) {
        p->told_down[k] = p->down[k];
        push(w, VUI_PAD_BUTTON, i, k, p->down[k], p->now[k]);
      } else {
        push(w, VUI_PAD_AXIS, i, k - VUI_PAD_BUTTONS, 0, p->now[k]);
      }
      vui_wake(NULL);
    }
  }
}

// The window with the keyboard loses it: for it, everything is let go.
void vui_pads_silent(void) {
  vui_window *w = vui_keyed();
  for (int32_t i = 0; i < VUI_PADS; i++) {
    place *p = &places[i];
    for (int32_t k = 0; k < VUI_PAD_ALL; k++) {
      BOOL button = k < VUI_PAD_BUTTONS;
      if (w && button && (p->told_down[k] || p->told[k])) {
        push(w, VUI_PAD_BUTTON, i, k, 0, 0);
      } else if (w && !button && p->told[k]) {
        push(w, VUI_PAD_AXIS, i, k - VUI_PAD_BUTTONS, 0, 0);
      }
      p->told[k] = 0;
      if (button) {
        p->told_down[k] = NO;
      }
    }
  }
}

static void look(place *p) {
  GCExtendedGamepad *g = p->pad.extendedGamepad;
  // By place, as a browser's standard gamepad numbers them. GameController's A is the lowest of the
  // four, whatever is printed on it.
  GCControllerButtonInput *buttons[VUI_PAD_BUTTONS] = {
      g.buttonA,      g.buttonB,       g.buttonX,     g.buttonY,
      g.leftShoulder, g.rightShoulder, g.leftTrigger, g.rightTrigger,
      g.buttonOptions, g.buttonMenu,   g.leftThumbstickButton, g.rightThumbstickButton,
      g.dpad.up,      g.dpad.down,     g.dpad.left,   g.dpad.right,
      g.buttonHome};
  float axes[] = {g.leftThumbstick.xAxis.value, -g.leftThumbstick.yAxis.value,
                  g.rightThumbstick.xAxis.value, -g.rightThumbstick.yAxis.value};
  for (int i = 0; i < VUI_PAD_ALL; i++) {
    float v = i < VUI_PAD_BUTTONS ? buttons[i].value : axes[i - VUI_PAD_BUTTONS];
    // A stick at rest trembles by a step or two of its 256: no reason to wake anybody.
    if (fabsf(v - p->now[i]) > 0.01f || v == 0 || fabsf(v) == 1) {
      p->now[i] = v + 0.0f; // no -0
    }
    if (i < VUI_PAD_BUTTONS) {
      p->down[i] = buttons[i].pressed;
    }
  }
}

static void take(place *p) {
  look(p);
  tell();
}

void vui_pads_tell(void) {
  // An app in the background is told of no change: what was let go meanwhile must not count as held.
  for (int32_t i = 0; i < VUI_PADS; i++) {
    if (places[i].pad) {
      look(&places[i]);
    }
  }
  tell();
}

static int32_t find(GCController *c) {
  for (int32_t i = 0; i < VUI_PADS; i++) {
    if (places[i].pad == c) {
      return i;
    }
  }
  return -1;
}

static int32_t arrive(GCController *c) {
  int32_t at = find(nil);
  // A remote control has no sticks: no gamepad. Told of twice: in the list and by the notification.
  if (!c.extendedGamepad || find(c) >= 0 || at < 0) {
    return find(c);
  }
  place *p = &places[at];
  *p = (place){.pad = [c retain]};
  strlcpy(p->name, (c.vendorName ?: @"").UTF8String, sizeof p->name);
  c.playerIndex = (GCControllerPlayerIndex)MIN(at, 3);
  c.extendedGamepad.valueChangedHandler = ^(GCExtendedGamepad *g, GCControllerElement *e) {
    take(p);
  };
  tell_all(at, 1);
  take(p);
  return at;
}

static void leave(GCController *c) {
  int32_t at = c ? find(c) : -1;
  if (at < 0) {
    return;
  }
  place *p = &places[at];
  c.extendedGamepad.valueChangedHandler = nil;
  memset(p->now, 0, sizeof p->now);
  memset(p->down, 0, sizeof p->down);
  tell();
  for (int i = 0; i < 2; i++) {
    [p->player[i] release];
    [p->engine[i] stopWithCompletionHandler:nil];
    [p->engine[i] release];
  }
  *p = (place){0};
  [c release];
  tell_all(at, 0);
}

static void arrive_all(void) {
  for (GCController *c in GCController.controllers) {
    arrive(c);
  }
}

void vui_pads_start(void) {
  @autoreleasepool {
    if (watches || pretend) {
      return;
    }
    watches = [[NSMutableArray alloc] init];
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    void (^came)(NSNotification *) = ^(NSNotification *n) {
      arrive(n.object);
    };
    void (^went)(NSNotification *) = ^(NSNotification *n) {
      leave(n.object);
      // One more than there are places for may have waited.
      arrive_all();
    };
    [watches addObject:[center addObserverForName:GCControllerDidConnectNotification
                                           object:nil
                                            queue:nil
                                       usingBlock:came]];
    [watches addObject:[center addObserverForName:GCControllerDidDisconnectNotification
                                           object:nil
                                            queue:nil
                                       usingBlock:went]];
    // Those known already; one connected before the program began may be told of later.
    arrive_all();
  }
}

void vui_pads_stop(void) {
  @autoreleasepool {
    for (id watch in watches) {
      [NSNotificationCenter.defaultCenter removeObserver:watch];
    }
    [watches release];
    watches = nil;
    for (int i = 0; i < VUI_PADS; i++) {
      leave(places[i].pad);
    }
    pretend = NO;
  }
}

int32_t vui_pad_connected(int32_t pad) { return places[pad].pad != nil; }
const char *vui_pad_name(int32_t pad) { return places[pad].name; }
double vui_pad_value(int32_t pad, int32_t which) { return vui_keyed() ? places[pad].now[which] : 0; }
int32_t vui_pad_down(int32_t pad, int32_t button) {
  return vui_keyed() && places[pad].down[button];
}

static BOOL shake(place *p, int side, double strength, double seconds) {
  GCHapticsLocality where = side ? GCHapticsLocalityRightHandle : GCHapticsLocalityLeftHandle;
  if (!p->engine[side]) {
    p->engine[side] = [[p->pad.haptics createEngineWithLocality:where] retain];
    // The pad's motors and nothing else.
    p->engine[side].playsHapticsOnly = YES;
    p->engine[side].autoShutdownEnabled = YES;
  }
  [p->player[side] stopAtTime:0 error:nil];
  [p->player[side] release];
  p->player[side] = nil;
  if (strength <= 0 || seconds <= 0) {
    return YES;
  }
  NSArray *how = @[
    [[[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticIntensity
                                                   value:(float)strength] autorelease],
    [[[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticSharpness
                                                   value:side ? 0.8f : 0.2f] autorelease]
  ];
  CHHapticEvent *event =
      [[[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticContinuous
                                     parameters:how
                                   relativeTime:0
                                       duration:seconds] autorelease];
  CHHapticPattern *pattern = [[[CHHapticPattern alloc] initWithEvents:@[ event ]
                                                           parameters:@[]
                                                                error:nil] autorelease];
  if (!pattern || ![p->engine[side] startAndReturnError:nil]) {
    return NO;
  }
  p->player[side] = [[p->engine[side] createPlayerWithPattern:pattern error:nil] retain];
  return [p->player[side] startAtTime:0 error:nil];
}

int32_t vui_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  @autoreleasepool {
    place *p = &places[pad];
    if (!p->pad.haptics) {
      return 0;
    }
    BOOL left = shake(p, 0, strong, seconds);
    return shake(p, 1, weak, seconds) && left;
  }
}

int32_t vui_test_pad(void) {
  @autoreleasepool {
    pretend = YES;
    return arrive([GCController controllerWithExtendedGamepad]);
  }
}
void vui_test_pad_leave(int32_t pad) {
  @autoreleasepool {
    leave(places[pad].pad);
  }
}
void vui_test_pad_set(int32_t pad, int32_t which, double value) {
  @autoreleasepool {
    GCExtendedGamepad *g = places[pad].pad.extendedGamepad;
    float v = (float)value;
    GCControllerDirectionPad *d = which < VUI_PAD_BUTTONS      ? g.dpad
                                  : which < VUI_PAD_BUTTONS + 2 ? g.leftThumbstick
                                                               : g.rightThumbstick;
    // GameController's own names, so that what is tested is which of them is which here.
    GCControllerButtonInput *buttons[] = {g.buttonA,      g.buttonB,       g.buttonX,
                                          g.buttonY,      g.leftShoulder,  g.rightShoulder,
                                          g.leftTrigger,  g.rightTrigger,  g.buttonOptions,
                                          g.buttonMenu,   g.leftThumbstickButton,
                                          g.rightThumbstickButton};
    if (which < 12) {
      [buttons[which] setValue:v];
    } else if (which < 14) {
      [d setValueForXAxis:d.xAxis.value yAxis:which == 12 ? v : -v];
    } else if (which < 16) {
      [d setValueForXAxis:which == 15 ? v : -v yAxis:d.yAxis.value];
    } else if (which >= VUI_PAD_BUTTONS && (which - VUI_PAD_BUTTONS) % 2) {
      [d setValueForXAxis:d.xAxis.value yAxis:-v];
    } else if (which >= VUI_PAD_BUTTONS) {
      [d setValueForXAxis:v yAxis:d.yAxis.value];
    }
    // The system calls it for a real pad, but only while the app is the active one.
    if (vui_keyed()) {
      g.valueChangedHandler(g, g.buttonA);
    }
  }
}
