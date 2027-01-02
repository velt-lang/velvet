// What the user wants of all programs: less motion, dark colours, a colour for what is chosen. Each window is
// told when one of them changes.
#include "../built_for.h"
#import "mac.h"

// `played`: as a test has it (REALLY: as the user does). `told`: as the windows know it.
enum { REALLY = -2 };
typedef struct {
  int32_t kind;
  int32_t (*ask)(void);
  int32_t played, told;
} wish;

static int32_t less_motion(void) { return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion; }

static int32_t less_transparency(void) { return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceTransparency; }
static int32_t more_contrast(void) { return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldIncreaseContrast; }

static int32_t dark(void) {
  NSArray *both = @[ NSAppearanceNameAqua, NSAppearanceNameDarkAqua ];
  return [[NSApp.effectiveAppearance bestMatchFromAppearancesWithNames:both] isEqual:NSAppearanceNameDarkAqua];
}

static int32_t part(CGFloat v) { return (int32_t)lround(fmin(fmax(v, 0), 1) * 255); }

static int32_t accent(void) {
  __block int32_t rgb = -1;
  // It is another shade in the dark.
  [NSApp.effectiveAppearance performAsCurrentDrawingAppearance:^{
    NSColor *c = [NSColor.controlAccentColor colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
    if (c) rgb = part(c.redComponent) << 16 | part(c.greenComponent) << 8 | part(c.blueComponent);
  }];
  return rgb;
}

static wish wishes[] = {
    {VUI_LESS_MOTION, less_motion, REALLY, 0},
    {VUI_DARK, dark, REALLY, 0},
    {VUI_ACCENT, accent, REALLY, -1},
    {VUI_LESS_TRANSPARENCY, less_transparency, REALLY, 0},
    {VUI_MORE_CONTRAST, more_contrast, REALLY, 0},
};
enum { WISHES = sizeof wishes / sizeof *wishes };

static int32_t now(int i) {
  @autoreleasepool {
    return wishes[i].played == REALLY ? wishes[i].ask() : wishes[i].played;
  }
}

@interface VuiWishes : NSObject
@end
@implementation VuiWishes
- (void)look:(NSNotification *)n {
  // One notification stands for several settings, so each is asked for.
  for (int i = 0; i < WISHES; i++) {
    int32_t is = now(i);
    if (is == wishes[i].told) continue;
    wishes[i].told = is;
    for (NSWindow *w in NSApp.windows) {
      if ([w.delegate isKindOfClass:[VuiWindowDelegate class]]) {
        vui_event e = vui_event_of(((VuiWindowDelegate *)w.delegate)->w, wishes[i].kind);
        e.a = is;
        vui_push(e);
      }
    }
    vui_wake(NULL);
  }
}
- (void)observeValueForKeyPath:(NSString *)path ofObject:(id)o change:(NSDictionary *)c context:(void *)context {
  [self look:nil];
}
@end

// The size of text, as a test plays it (0: it doesn't), and as the windows know it.
static double text_played, text_told = 1;

void vui_wishes_begin(void) {
  static VuiWishes *watch;
  NSApp.appearance = nil;
  for (int i = 0; i < WISHES; i++) {
    wishes[i].played = REALLY;
    wishes[i].told = now(i);
  }
  text_played = 0, text_told = 1;
  if (watch) return;
  watch = [[VuiWishes alloc] init];
  [NSWorkspace.sharedWorkspace.notificationCenter
      addObserver:watch
         selector:@selector(look:)
             name:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification
           object:nil];
  [NSNotificationCenter.defaultCenter addObserver:watch
                                         selector:@selector(look:)
                                             name:NSSystemColorsDidChangeNotification
                                           object:nil];
  [NSApp addObserver:watch forKeyPath:@"effectiveAppearance" options:0 context:NULL];
}

int32_t vui_os_built_for(void) { return VUI_FOR_MAC; }

int32_t vui_less_motion(void) { return now(0); }
int32_t vui_dark(void) { return now(1); }
int32_t vui_accent(void) { return now(2); }
int32_t vui_less_transparency(void) { return now(3); }
int32_t vui_more_contrast(void) { return now(4); }

// The size of text: macOS has no setting for all programs that another program may read, so it is 1 unless a test plays one.
double vui_text_scale(void) { return text_played > 0 ? fmin(fmax(text_played, 0.5), 3.5) : 1; }
void vui_test_text_scale(double times) {
  text_played = times > 0 ? times : 0;
  double is = vui_text_scale();
  if (is == text_told) return;
  text_told = is;
  for (NSWindow *w in NSApp.windows) {
    if ([w.delegate isKindOfClass:[VuiWindowDelegate class]]) {
      vui_event e = vui_event_of(((VuiWindowDelegate *)w.delegate)->w, VUI_TEXT_SCALE);
      e.x = is;
      vui_push(e);
    }
  }
  vui_wake(NULL);
}

// Tests go the system's own way: by its notifications, and by an appearance that the app has really.
static void play(int i, int32_t on) {
  wishes[i].played = on < 0 ? REALLY : on;
  [NSWorkspace.sharedWorkspace.notificationCenter
      postNotificationName:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification
                    object:nil];
}
void vui_test_less_motion(int32_t on) { play(0, on); }
void vui_test_less_transparency(int32_t on) { play(3, on); }
void vui_test_more_contrast(int32_t on) { play(4, on); }
void vui_test_dark(int32_t on) {
  @autoreleasepool {
    NSAppearanceName name = on ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua;
    NSApp.appearance = on < 0 ? nil : [NSAppearance appearanceNamed:name];
  }
}
void vui_test_accent(int32_t rgb) {
  wishes[2].played = rgb;
  [NSNotificationCenter.defaultCenter postNotificationName:NSSystemColorsDidChangeNotification object:nil];
}
