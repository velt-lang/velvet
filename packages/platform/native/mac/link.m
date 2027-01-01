// A link that goes out of the app: the user's own browser or mail program, which comes to the front.
#import "mac.h"

#include "../link.h"

int32_t vui_link_out(const char *url) {
  @autoreleasepool {
    NSString *text = [NSString stringWithUTF8String:url];
    NSURL *address = text ? [NSURL URLWithString:text] : nil;
    return address && [NSWorkspace.sharedWorkspace openURL:address];
  }
}
