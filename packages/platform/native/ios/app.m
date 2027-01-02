// The app, its one scene, and its life. iOS has one loop, UIApplicationMain's, which never returns; on it come all calls of host.h.
#import "ios.h"

#import <QuartzCore/QuartzCore.h>
#include <crt_externs.h>
#include <os/log.h>

#include "../vui.h"

PhoneView *host_view;
static CFRunLoopSourceRef source; // made before the app begins, for good: `wake` needs it on any thread

static void perform(void *info) {
  (void)info;
  @autoreleasepool {
    [host_view next:vui_host_turn()];
  }
}

// (stderr is read only by who starts the app by cable; the system's log is there for everybody, so nothing of the user's is in a line.)
void vui_host_fault(const char *line) {
  fprintf(stderr, "%s\n", line);
  os_log_error(OS_LOG_DEFAULT, "%{public}s", line);
}
void vui_host_failed(void) { abort(); }
double vui_now(void) { return CACurrentMediaTime(); }
static void wake(void *info) {
  (void)info;
  CFRunLoopSourceSignal(source);
  CFRunLoopWakeUp(CFRunLoopGetMain());
}

@interface PhoneController : UIViewController
@end
@implementation PhoneController
- (void)loadView {
  self.view = host_view = [[[PhoneView alloc] initWithFrame:UIScreen.mainScreen.bounds] autorelease];
}
- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
  return UIInterfaceOrientationMaskAll;
}
@end

@interface PhoneScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, retain) UIWindow *window;
@end
@implementation PhoneScene
- (void)dealloc {
  [_window release];
  [super dealloc];
}
- (void)open:(NSSet<UIOpenURLContext *> *)links {
  for (UIOpenURLContext *c in links) [host_view next:vui_host_link(0, c.URL.absoluteString.UTF8String)];
}
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
  if (![scene isKindOfClass:[UIWindowScene class]]) return;
  self.window = [[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene] autorelease];
  self.window.rootViewController = [[[PhoneController alloc] init] autorelease];
  // (The link before the surface: then the first picture is already of the page it leads to.)
  [self.window.rootViewController loadViewIfNeeded];
  [self open:options.URLContexts];
  for (NSUserActivity *a in options.userActivities) [self scene:scene continueUserActivity:a];
  [self.window makeKeyAndVisible];
}
- (void)scene:(UIScene *)scene openURLContexts:(NSSet<UIOpenURLContext *> *)links {
  [self open:links];
}
- (void)scene:(UIScene *)scene continueUserActivity:(NSUserActivity *)activity {
  if ([activity.activityType isEqualToString:NSUserActivityTypeBrowsingWeb] && activity.webpageURL)
    [host_view next:vui_host_link(0, activity.webpageURL.absoluteString.UTF8String)];
}
// In front: it will be seen, with or without the input. What the system puts over it takes only the input.
- (void)sceneWillEnterForeground:(UIScene *)scene {
  [host_view front:VUI_HOST_SEEN];
}
- (void)sceneDidBecomeActive:(UIScene *)scene {
  [host_view front:VUI_HOST_FRONT];
}
- (void)sceneWillResignActive:(UIScene *)scene {
  [host_view front:VUI_HOST_SEEN];
}
- (void)sceneDidEnterBackground:(UIScene *)scene {
  [host_view front:VUI_HOST_BEHIND];
}
@end

@interface PhoneApp : UIResponder <UIApplicationDelegate>
@end
@implementation PhoneApp
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)options {
  // Which copy of the app this is stands in the packed app alone, as a text in its Info.plist. Whatever is there is told as it is, so that
  // the program says of a wrong one that it was packed wrongly; what started the app never says it.
  id variant = [NSBundle.mainBundle objectForInfoDictionaryKey:@"VelvetVariant"];
  if (variant) {
    vui_host_variant([variant isKindOfClass:NSString.class] ? [variant UTF8String] : NULL);
  }
  // What the app said yes to stands beside it. One packed before this was written has none, and then it said yes to nothing.
  id allows = [NSBundle.mainBundle objectForInfoDictionaryKey:@"VelvetAllows"];
  if ([allows isKindOfClass:NSString.class]) vui_host_allows([allows UTF8String]);
  vui_host_begin(wake, NULL); // (Its answer waits: each later call gives another, and there is no view yet.)
  return YES;
}
- (void)applicationDidReceiveMemoryWarning:(UIApplication *)app {
  [host_view next:vui_host_memory()];
}
- (void)applicationWillTerminate:(UIApplication *)app {
  vui_host_end();
}
@end

void host_run(void) {
  @autoreleasepool {
    CFRunLoopSourceContext context = {.perform = perform};
    source = CFRunLoopSourceCreate(NULL, 0, &context);
    CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
    UIApplicationMain(*_NSGetArgc(), *_NSGetArgv(), nil, NSStringFromClass([PhoneApp class]));
  }
}
