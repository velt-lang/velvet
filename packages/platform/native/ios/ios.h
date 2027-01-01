// The iPhone's view, app and text input among themselves. Compiled without ARC.
#ifndef IOS_H
#define IOS_H

#import <UIKit/UIKit.h>

#include "../phone/copy.h"
#include "../host.h"

@class PhoneText;

// One view fills its window: it is drawn on, hears fingers and keys, and is what the user types into.
@interface PhoneView : UIView
@property(nonatomic, readonly) int32_t number; // the window's
@property(nonatomic, readonly) PhoneText *text;
// What the app answered: when its next turn is due, and what it wants.
- (void)next:(vui_next)n;
- (void)front:(int32_t)how; // a VUI_HOST_…
@end

// --- text.m: what the system's keyboard, input methods and dictation speak with. It lies in the view without a size, and has the focus of the system
// while a field of the app's has that of the app.
@interface PhoneText : UIView <UITextInput>
- (instancetype)initWithView:(PhoneView *)view;
- (void)told; // `vui_host_field_now` gives another field or text
- (void)stop;
@end

// --- keys.m
int32_t host_key(UIKeyboardHIDUsage usage); // a code of vui.h's, 0: none
int32_t host_mods(UIKeyModifierFlags flags);
int32_t host_edit(int32_t key, int32_t mods); // the VUI_EDIT_… that a key means in a field; 0: none, and the system makes text of it

// --- keyboard.m: the keyboard on the screen, as `vui_host_keyboard` wants it.
@interface PhoneKeyboard : NSObject
- (instancetype)initWithView:(PhoneView *)view;
- (void)stop;
- (void)again; // the view has another size: the system says soon what the keyboard covers now, and if not it is worked out
@end

// --- heard.m: the app's tree for VoiceOver and the system's other helpers.
@interface PhoneReader : NSObject
- (instancetype)initWithView:(PhoneView *)view;
- (void)stop;
- (NSArray *)elements; // what the system asks the view for: one for each node that a reader stops at
- (void)changed;       // the app said VUI_WANTS_HEARD
@end

// --- app.m
void host_run(void); // the system's loop: it never comes back
extern PhoneView *host_view; // nil: there is none (yet)

#endif
