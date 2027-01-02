// What the system's keyboard, its input methods and dictation speak with (UITextInput). They ask at any time and want the answer at once, so it comes
// from a copy of the text (phone/copy.h); what they type goes into the copy first, and then to the app.
//
// Here: single letters, deleting, composing, the caret moved by the system, the kinds of keyboard. Not yet, and told to nobody: where each
// letter stands, so there are no handles, no magnifier, no menu and no corrections in place (README.md says what that takes).
#import "ios.h"

#include <objc/runtime.h>
#include <stdlib.h>

#include "../vui.h"

@interface PhoneAt : UITextPosition {
 @public
  int64_t at;
}
@end
@implementation PhoneAt
- (BOOL)isEqual:(id)other {
  return [other isKindOfClass:[PhoneAt class]] && ((PhoneAt *)other)->at == at;
}
- (NSUInteger)hash {
  return (NSUInteger)at;
}
@end
static PhoneAt *position(int64_t at) {
  PhoneAt *p = [[[PhoneAt alloc] init] autorelease];
  p->at = at;
  return p;
}
static int64_t place(UITextPosition *p) { return p ? ((PhoneAt *)p)->at : 0; }

@interface PhoneSpan : UITextRange {
 @public
  span s;
}
@end
@implementation PhoneSpan
- (UITextPosition *)start {
  return position(s.from);
}
- (UITextPosition *)end {
  return position(s.to);
}
- (BOOL)isEmpty {
  return s.from == s.to;
}
- (BOOL)isEqual:(id)other {
  return [other isKindOfClass:[PhoneSpan class]] && ((PhoneSpan *)other)->s.from == s.from && ((PhoneSpan *)other)->s.to == s.to;
}
- (NSUInteger)hash {
  return (NSUInteger)(s.from * 31 + s.to);
}
@end
static PhoneSpan *range(int64_t from, int64_t to) {
  PhoneSpan *r = [[[PhoneSpan alloc] init] autorelease];
  r->s = (span){from < to ? from : to, from < to ? to : from};
  return r;
}
static span of(UITextRange *r) { return r ? ((PhoneSpan *)r)->s : (span){-1, -1}; }

// Good until the next one.
static const vui_places *at(span selected, span replace) {
  static vui_places p;
  p = (vui_places){selected.from, selected.to, replace.from, replace.to, -1, -1};
  return &p;
}

@implementation PhoneText {
  PhoneView *view; // not held: it holds this
  copy text;
  int32_t kind, flags;
  UITextInputStringTokenizer *words;
  id listens; // weak: the system's own
}
@synthesize markedTextStyle;

- (id<UITextInputDelegate>)inputDelegate {
  return objc_loadWeak(&listens);
}
- (void)setInputDelegate:(id<UITextInputDelegate>)d {
  objc_storeWeak(&listens, d);
}

- (instancetype)initWithView:(PhoneView *)v {
  if (!(self = [super initWithFrame:CGRectZero])) return nil;
  view = v;
  text = (copy){.composed = {-1, -1}};
  self.userInteractionEnabled = NO;
  words = [[UITextInputStringTokenizer alloc] initWithTextInput:self];
  return self;
}
- (void)stop {
  view = nil;
}
- (void)dealloc {
  objc_storeWeak(&listens, nil);
  copy_free(&text);
  [words release];
  [markedTextStyle release];
  [super dealloc];
}
- (BOOL)canBecomeFirstResponder {
  return view && vui_host_field_now(view.number);
}

// --- What the app has now.

- (void)told {
  const vui_host_field *f = view ? vui_host_field_now(view.number) : NULL;
  if (!f) return; // (the focus goes with VUI_WANTS_KEYBOARD)
  BOOL other = kind != f->kind || flags != f->flags;
  kind = f->kind, flags = f->flags;
  // What the system typed itself stands in the copy already, and then it hears nothing. It would begin its composing and its suggestions anew.
  int what = copy_against(&text, f->text, f->start, f->from, f->to);
  // (Whoever hears of it may ask for the caret at once: then `f` is no longer good.)
  char *now = strdup(f->text);
  int64_t start = f->start, from = f->from, to = f->to;
  if (what == COPY_TEXT) [self.inputDelegate textWillChange:self];
  if (what) [self.inputDelegate selectionWillChange:self];
  copy_told(&text, now, start, from, to);
  free(now);
  if (what) [self.inputDelegate selectionDidChange:self];
  if (what == COPY_TEXT) [self.inputDelegate textDidChange:self];
  if (other && self.isFirstResponder) [self reloadInputViews];
}

// --- What kind of keyboard. Corrections wait for the letters' places: without them the system would show them at the caret.

- (UIKeyboardType)keyboardType {
  static const UIKeyboardType types[] = {UIKeyboardTypeDefault,    UIKeyboardTypeEmailAddress, UIKeyboardTypeURL,
                                         UIKeyboardTypeDecimalPad, UIKeyboardTypePhonePad,     UIKeyboardTypeWebSearch};
  return kind >= 0 && kind <= VUI_KIND_SEARCH ? types[kind] : UIKeyboardTypeDefault;
}
- (BOOL)isSecureTextEntry {
  return (flags & VUI_FIELD_SECRET) != 0;
}
- (UITextAutocorrectionType)autocorrectionType {
  return UITextAutocorrectionTypeNo;
}
- (UITextAutocapitalizationType)autocapitalizationType {
  return kind == VUI_KIND_TEXT && !(flags & VUI_FIELD_SECRET) ? UITextAutocapitalizationTypeSentences : UITextAutocapitalizationTypeNone;
}
- (UIReturnKeyType)returnKeyType {
  if (flags & VUI_FIELD_GO) return UIReturnKeyGo;
  if (flags & VUI_FIELD_FIND) return UIReturnKeySearch;
  if (flags & VUI_FIELD_SEND) return UIReturnKeySend;
  if (flags & VUI_FIELD_NEXT) return UIReturnKeyNext;
  if (flags & VUI_FIELD_DONE) return UIReturnKeyDone;
  return kind == VUI_KIND_SEARCH ? UIReturnKeySearch : UIReturnKeyDefault;
}

// --- What the user does.

// (Also what it doesn't know of can be deleted.)
- (BOOL)hasText {
  return text.count > 0 || text.start > 0 || (flags & VUI_FIELD_SECRET);
}
// Of a secret nothing stays here: the system could ask for it.
- (void)forget {
  if (flags & VUI_FIELD_SECRET) copy_told(&text, "", 0, 0, 0);
}
- (void)type:(NSString *)typed at:(span)there {
  const char *utf8 = typed.UTF8String ?: "";
  span gone = copy_type(&text, utf8, there);
  [self forget];
  [view next:vui_host_text(view.number, VUI_TEXT_INSERT, utf8, at((span){-1, -1}, gone))];
}
- (void)insertText:(NSString *)typed {
  if ([typed isEqualToString:@"\n"] && !(flags & VUI_FIELD_LINES)) {
    if (text.composed.from >= 0) [self unmarkText];
    [view next:vui_host_edit(view.number, VUI_EDIT_NEWLINE)];
    return;
  }
  [self type:typed at:text.composed.from >= 0 ? text.composed : text.selected];
}
- (void)deleteBackward {
  span s = text.composed.from >= 0 ? text.composed : text.selected;
  if (s.from == s.to) {
    // It knows nothing before the caret, the app may: a password, or the rest of a long text.
    if (s.from <= text.start) return [self edit:VUI_EDIT_DELETE_BACK];
    // One letter as the user sees it, an emoji of several with it.
    char *before = copy_text(&text, (span){text.start, s.from});
    NSString *known = @(before);
    free(before);
    s.from -= (int64_t)[known rangeOfComposedCharacterSequenceAtIndex:known.length - 1].length;
  }
  [self type:@"" at:s];
}
- (void)replaceRange:(UITextRange *)r withText:(NSString *)typed {
  [self type:typed at:of(r)];
}
- (void)setMarkedText:(NSString *)typed selectedRange:(NSRange)selected {
  const char *utf8 = typed.UTF8String ?: "";
  BOOL known = selected.location != NSNotFound;
  span in = known ? (span){(int64_t)selected.location, (int64_t)NSMaxRange(selected)} : (span){-1, -1};
  span gone = copy_compose(&text, utf8, (span){-1, -1}, in);
  [view next:vui_host_text(view.number, VUI_TEXT_MARK, utf8, at(in, gone))];
}
- (void)unmarkText {
  if (text.composed.from < 0) return;
  copy_settle(&text);
  [self forget];
  [view next:vui_host_text(view.number, VUI_TEXT_UNMARK, "", at((span){-1, -1}, (span){-1, -1}))];
}
- (void)setSelectedTextRange:(UITextRange *)r {
  span s = of(r);
  if (s.from < 0 || (s.from == text.selected.from && s.to == text.selected.to)) return;
  // (The system moves the caret out of what is being composed: that text stays, as typed.)
  copy *all = &text;
  if (all->composed.from >= 0) copy_settle(all);
  copy_select(&text, s);
  [view next:vui_host_text(view.number, VUI_TEXT_SELECT, "", at(text.selected, (span){-1, -1}))];
}

// The system's menu, and the shortcuts of a keyboard with keys.
- (BOOL)canPerformAction:(SEL)action withSender:(id)sender {
  BOOL some = text.selected.from != text.selected.to;
  if (action == @selector(copy:) || action == @selector(cut:)) return some && !(flags & VUI_FIELD_SECRET);
  if (action == @selector(paste:)) return UIPasteboard.generalPasteboard.hasStrings;
  if (action == @selector(selectAll:)) return text.count > 0;
  return NO;
}
- (void)edit:(int32_t)edit {
  [view next:vui_host_edit(view.number, edit)];
}
- (void)copy:(id)sender {
  [self edit:VUI_EDIT_COPY];
}
- (void)cut:(id)sender {
  [self edit:VUI_EDIT_CUT];
}
- (void)paste:(id)sender {
  [self edit:VUI_EDIT_PASTE];
}
- (void)selectAll:(id)sender {
  [self edit:VUI_EDIT_SELECT_ALL];
}

// A key goes to the app, as everywhere. Then it is an editor's command, which the app gets, or the system makes text of it.
- (void)pressesBegan:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  NSMutableSet<UIPress *> *left = [NSMutableSet set];
  for (UIPress *p in presses) {
    [view pressesBegan:[NSSet setWithObject:p] withEvent:event];
    int32_t edit = p.key && text.composed.from < 0 ? host_edit(host_key(p.key.keyCode), host_mods(p.key.modifierFlags)) : 0;
    if (edit) [self edit:edit];
    else [left addObject:p];
  }
  if (left.count) [super pressesBegan:left withEvent:event];
}

// --- What the system asks.

- (NSString *)textInRange:(UITextRange *)r {
  char *some = copy_text(&text, of(r));
  NSString *s = @(some);
  free(some);
  return s;
}
- (UITextRange *)selectedTextRange {
  return range(text.selected.from, text.selected.to);
}
- (UITextRange *)markedTextRange {
  return text.composed.from < 0 ? nil : range(text.composed.from, text.composed.to);
}
- (UITextPosition *)beginningOfDocument {
  return position(text.start);
}
- (UITextPosition *)endOfDocument {
  return position(copy_end(&text));
}
- (UITextRange *)textRangeFromPosition:(UITextPosition *)a toPosition:(UITextPosition *)b {
  return range(place(a), place(b));
}
- (UITextPosition *)positionFromPosition:(UITextPosition *)p offset:(NSInteger)n {
  int64_t to = place(p) + n;
  return to < text.start || to > copy_end(&text) ? nil : position(copy_place(&text, to));
}
- (UITextPosition *)positionFromPosition:(UITextPosition *)p inDirection:(UITextLayoutDirection)d offset:(NSInteger)n {
  // (Up and down need the letters' places. The arrow keys don't come here: they are the app's.)
  if (d != UITextLayoutDirectionLeft && d != UITextLayoutDirectionRight) return nil;
  return [self positionFromPosition:p offset:d == UITextLayoutDirectionLeft ? -n : n];
}
- (NSComparisonResult)comparePosition:(UITextPosition *)a toPosition:(UITextPosition *)b {
  return place(a) < place(b) ? NSOrderedAscending : place(a) > place(b) ? NSOrderedDescending : NSOrderedSame;
}
- (NSInteger)offsetFromPosition:(UITextPosition *)a toPosition:(UITextPosition *)b {
  return (NSInteger)(place(b) - place(a));
}
- (id<UITextInputTokenizer>)tokenizer {
  return words;
}
- (UITextPosition *)positionWithinRange:(UITextRange *)r farthestInDirection:(UITextLayoutDirection)d {
  return d == UITextLayoutDirectionLeft || d == UITextLayoutDirectionUp ? r.start : r.end;
}
- (UITextRange *)characterRangeByExtendingPosition:(UITextPosition *)p inDirection:(UITextLayoutDirection)d {
  BOOL back = d == UITextLayoutDirectionLeft || d == UITextLayoutDirectionUp;
  return back ? range(text.start, place(p)) : range(place(p), copy_end(&text));
}
- (NSWritingDirection)baseWritingDirectionForPosition:(UITextPosition *)p inDirection:(UITextStorageDirection)d {
  return NSWritingDirectionNatural;
}
- (void)setBaseWritingDirection:(NSWritingDirection)d forRange:(UITextRange *)r {
}
// Of all places only the caret's is known: an input method's list of words appears there. Asked for anew each time: it moves with the
// page too, as when the phone is turned, and of that alone nobody is told.
- (CGRect)caret {
  const vui_host_field *f = view ? vui_host_field_now(view.number) : NULL;
  return f ? [self convertRect:CGRectMake(f->x, f->y, f->width, f->height) fromView:view] : CGRectZero;
}
- (CGRect)firstRectForRange:(UITextRange *)r {
  return [self caret];
}
- (CGRect)caretRectForPosition:(UITextPosition *)p {
  return [self caret];
}
- (NSArray<UITextSelectionRect *> *)selectionRectsForRange:(UITextRange *)r {
  return @[];
}
- (UITextPosition *)closestPositionToPoint:(CGPoint)at {
  return position(text.selected.to);
}
- (UITextPosition *)closestPositionToPoint:(CGPoint)at withinRange:(UITextRange *)r {
  return position(text.selected.to);
}
- (UITextRange *)characterRangeAtPoint:(CGPoint)at {
  return nil;
}
@end
