// Where a user's programs keep their settings: Application Support, of the user or of the container an app is in.
#import "mac.h"

const char *vui_settings_folder(void) {
  static char *kept;
  free(kept);
  kept = NULL;
  @autoreleasepool {
    NSArray<NSString *> *all = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
    const char *path = all.count > 0 ? all[0].fileSystemRepresentation : NULL;
    kept = path ? strdup(path) : NULL;
  }
  return kept;
}
