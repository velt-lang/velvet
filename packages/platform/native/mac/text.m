// Keys and text: the view as the input method's client (NSTextInputClient). An input method counts in
// a text where what is being composed stands in the selection's place; the program counts in its own
// text, without it. `mapped:` goes from the first to the second.
#import "mac.h"

static NSString *plain(id s) {
  return ([s isKindOfClass:[NSAttributedString class]] ? [s string] : s) ?: @"";
}

char *vui_copy_of(NSString *s) {
  NSData *d = [s dataUsingEncoding:NSUTF8StringEncoding allowLossyConversion:YES];
  char *text = malloc(d.length + 1);
  if (text) {
    memcpy(text, d.bytes, d.length);
    text[d.length] = 0;
  }
  return text;
}

static NSRange span(NSUInteger from, NSUInteger to) {
  return NSMakeRange(from, to > from ? to - from : 0);
}

static const NSRange NONE = {NSNotFound, 0};

// The part of `r` from `from` to `to`. A range from outside may lie anywhere and be of any length, and
// NSString throws, which ends the process: nothing cuts a string with one that did not go through here.
static NSRange clip(NSRange r, NSUInteger from, NSUInteger to) {
  NSUInteger at = MIN(r.location, to);
  NSUInteger end = r.length > to - at ? to : at + r.length;
  return span(MAX(at, from), MAX(end, from));
}

NSString *vui_string(const char *text) {
  NSString *s = [NSString stringWithUTF8String:text] ?: @"";
  // Foundation takes a byte order mark away, and every place after it would be off by one.
  return strncmp(text, "\xef\xbb\xbf", 3) ? s : [@"\ufeff" stringByAppendingString:s];
}

@implementation VuiView (Text)

- (NSTextInputContext *)inputContext {
  // None while no text input is set: the keys of a game or a list must not start composing.
  if (!input) {
    return nil;
  }
  return stand_in ?: [super inputContext];
}

- (void)keyDown:(NSEvent *)e {
  int action = e.isARepeat ? 2 : 1;
  if (!input) {
    [self key:e action:action];
    [self type:e];
    return;
  }
  // The key's events wait until it is known whose the key is. AppKit may run its loop in here, and
  // the program may close the window then.
  [[self retain] autorelease];
  BOOL composing = marked != nil;
  NSMutableData *events = [NSMutableData data];
  given_back = NO;
  held = events;
  [self interpretKeyEvents:@[ e ]];
  held = nil;
  // A key that nothing was said about was the input method's own (Escape in the accents of a held key):
  // it gives back what it has no use for, also what no command is bound to (`noop:`). Shortcuts alone
  // it may leave without a word.
  BOOL silent = !given_back && !events.length;
  BOOL shortcut = (e.modifierFlags & NSEventModifierFlagCommand) != 0;
  BOOL ours = silent ? shortcut : composing ? given_back : marked == nil;
  // A key comes before what it does. What it committed on the way comes before the key.
  const vui_event *made = events.bytes;
  NSUInteger n = events.length / sizeof *made, i = 0;
  while (composing && i < n && made[i].kind != VUI_EDIT) {
    vui_push(made[i++]);
  }
  if (ours) {
    [self key:e action:action];
  }
  for (; i < n; i++) {
    // The input method kept the key: its commands are nobody's.
    if (ours || made[i].kind != VUI_EDIT) {
      vui_push(made[i]);
    }
  }
  vui_wake(NULL);
}

// What a key types without an input method: its characters, unless it is a shortcut or a key that
// edits (AppKit gives those control characters, or its own from U+F700 on).
- (void)type:(NSEvent *)e {
  if (e.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) {
    return;
  }
  NSData *d = [e.characters dataUsingEncoding:NSUTF32LittleEndianStringEncoding];
  const uint32_t *cp = d.bytes;
  for (NSUInteger i = 0; i < d.length / 4; i++) {
    if (cp[i] >= 0x20 && cp[i] != 0x7f && !(cp[i] >= 0xf700 && cp[i] <= 0xf8ff)) {
      vui_event ev = vui_event_of(w, VUI_TEXT);
      ev.a = (int32_t)cp[i];
      vui_push(ev);
    }
  }
}

// Of a key that went down for the input method the program is not told (`key:action:`).
- (void)keyUp:(NSEvent *)e { [self key:e action:0]; }

- (void)emit:(vui_event)e {
  if (held) {
    [held appendBytes:&e length:sizeof e];
  } else {
    vui_push(e);
    vui_wake(NULL);
  }
}
- (void)edit:(int32_t)what into:(NSMutableData *)events {
  vui_event e = vui_event_of(w, VUI_EDIT);
  e.a = what;
  if (events) {
    [events appendBytes:&e length:sizeof e];
  } else {
    vui_push(e);
    vui_wake(NULL);
  }
}
// What the key under way made for a text input that is over.
- (void)forget {
  vui_forget_text(w);
  vui_event *made = held.mutableBytes;
  NSUInteger kept = 0;
  for (NSUInteger i = 0; i < held.length / sizeof *made; i++) {
    if (!vui_outdated(&made[i])) {
      made[kept++] = made[i];
    }
  }
  held.length = kept * sizeof *made;
}
- (void)commit:(NSString *)s replace:(NSRange)r {
  vui_event e = vui_event_of(w, VUI_COMMIT);
  e.text = vui_copy_of(s);
  e.c = r.location == NSNotFound ? -1 : (int32_t)r.location;
  e.d = r.location == NSNotFound ? -1 : (int32_t)NSMaxRange(r);
  [self emit:e];
}
- (void)compose:(NSString *)s clause:(NSRange)part replace:(NSRange)r {
  vui_event e = vui_event_of(w, VUI_COMPOSE);
  e.text = vui_copy_of(s);
  e.a = (int32_t)marked_selection.location;
  e.b = (int32_t)NSMaxRange(marked_selection);
  e.c = r.location == NSNotFound ? -1 : (int32_t)r.location;
  e.d = r.location == NSNotFound ? -1 : (int32_t)NSMaxRange(r);
  e.x = part.location == NSNotFound ? -1 : (double)part.location;
  e.y = part.location == NSNotFound ? -1 : (double)NSMaxRange(part);
  [self emit:e];
}
- (void)mark:(NSString *)s selection:(NSRange)r {
  NSString *old = marked;
  marked = s.length ? [s copy] : nil;
  marked_selection = marked ? r : NSMakeRange(0, 0);
  [old release];
}

// The program's text once `s` took the place of `r` in it (none: of the selection), with the caret
// after `s`. The program does the same when it reads the event; until then the input method is
// answered from here.
- (void)insert:(NSString *)s at:(NSRange)r {
  if (!context) {
    return;
  }
  NSRange at = r.location == NSNotFound ? selection : r;
  NSString *old = context;
  NSRange inside = NSMakeRange(at.location - start, at.length);
  context = [[old stringByReplacingCharactersInRange:inside withString:s] copy];
  [old release];
  selection = NSMakeRange(at.location + s.length, 0);
}

// `r` as far as it lies in the text the input method was told of; none when it lies nowhere in it.
- (NSRange)known:(NSRange)r {
  NSUInteger end = start + context.length + (marked ? marked.length - selection.length : 0);
  if (r.location == NSNotFound || r.location > end) {
    return NONE;
  }
  if (r.location < start && r.length <= start - r.location) {
    return NONE;
  }
  return clip(r, start, end);
}

// `r`, a known range of the input method's text, in the program's: none when it is the selection's
// place, or when the program told nothing of its text.
- (NSRange)mapped:(NSRange)r {
  if (!context || r.location == NSNotFound) {
    return NONE;
  }
  NSUInteger from = r.location, to = NSMaxRange(r);
  if (marked) {
    NSUInteger at = selection.location, after = at + marked.length;
    if (from > at) {
      from = from < after ? at : from - marked.length + selection.length;
    }
    if (to > at) {
      to = to < after ? NSMaxRange(selection) : to - marked.length + selection.length;
    }
  }
  return span(from, to);
}

// A range inside what is being composed changes that part of it only: `s` then becomes the whole,
// and the answer is where the given `s` starts in it.
- (NSUInteger)splice:(NSString **)s range:(NSRange *)r {
  NSRange m = [self markedRange];
  if (!marked || r->location == NSNotFound || r->location < m.location ||
      NSMaxRange(*r) > NSMaxRange(m)) {
    return 0;
  }
  NSUInteger at = r->location - m.location;
  *s = [marked stringByReplacingCharactersInRange:NSMakeRange(at, r->length) withString:*s];
  *r = NONE;
  return at;
}

- (void)insertText:(id)string replacementRange:(NSRange)r {
  if (!input) {
    return;
  }
  NSString *s = plain(string);
  r = [self known:r];
  [self splice:&s range:&r];
  NSRange replace = [self mapped:r];
  if (marked) {
    [self mark:@"" selection:NONE];
    [self compose:@"" clause:NONE replace:NONE];
  }
  [self insert:s at:replace];
  if (s.length || replace.length) {
    [self commit:s replace:replace];
  }
}

- (void)setMarkedText:(id)string selectedRange:(NSRange)selected replacementRange:(NSRange)r {
  if (!input) {
    return;
  }
  NSString *s = plain(string);
  __block NSRange part = NONE;
  if (s != string) {
    [string enumerateAttribute:NSUnderlineStyleAttributeName
                       inRange:NSMakeRange(0, s.length)
                       options:0
                    usingBlock:^(id value, NSRange at, BOOL *stop) {
                      if (([value integerValue] & 0xf) == NSUnderlineStyleThick) {
                        part = at;
                        *stop = YES;
                      }
                    }];
  }
  // Nowhere (NSNotFound) becomes the end.
  selected = clip(selected, 0, s.length);
  r = [self known:r];
  NSUInteger at = [self splice:&s range:&r];
  selected.location += at;
  if (part.location != NSNotFound) {
    part.location += at;
  }
  NSRange replace = [self mapped:r];
  if (!marked && !s.length && !replace.length) {
    return;
  }
  if (replace.location != NSNotFound) {
    [self insert:@"" at:replace];
  }
  [self mark:s selection:selected];
  [self compose:s clause:part replace:replace];
}

- (void)unmarkText {
  // What is marked stays, as typed text.
  if (marked) {
    [self insertText:[[marked retain] autorelease] replacementRange:NONE];
  }
}

// A place of the program's text that is known and cuts no letter in two: one in the middle goes to the letter's start.
- (NSUInteger)whole:(int64_t)at {
  NSUInteger i = (NSUInteger)MIN(MAX(at, (int64_t)start), (int64_t)(start + context.length)) - start;
  if (i > 0 && i < context.length && CFStringIsSurrogateHighCharacter([context characterAtIndex:i - 1]) &&
      CFStringIsSurrogateLowCharacter([context characterAtIndex:i])) {
    i--;
  }
  return start + i;
}
// No input method of a Mac puts the caret by itself, as a phone's keyboard does; the tests' stand-in does, so that a program is
// tried with it here too. Only in a text that the program told: of a secret's it told none.
- (void)selectFrom:(int64_t)from to:(int64_t)to {
  if (!input || !context || from < 0 || to < 0) {
    return;
  }
  [self unmarkText];
  NSUInteger a = [self whole:from], b = [self whole:to];
  // (Here at once, so that an input method is answered with it before the program has read the event.)
  selection = NSMakeRange(MIN(a, b), MAX(a, b) - MIN(a, b));
  vui_event e = vui_event_of(w, VUI_SELECT);
  e.c = (int32_t)a;
  e.d = (int32_t)b;
  [self emit:e];
}

- (void)doCommandBySelector:(SEL)selector {
  // One that nobody knows is nothing, and no beep.
  given_back = YES;
  int32_t edits[2], n = input ? vui_edits_of(selector, edits) : 0;
  for (int32_t i = 0; i < n; i++) {
    [self edit:edits[i] into:held];
  }
}

- (NSRange)selectedRange {
  return marked ? NSMakeRange(selection.location + marked_selection.location,
                              marked_selection.length)
                : selection;
}
- (NSRange)markedRange {
  return marked ? NSMakeRange(selection.location, marked.length) : NONE;
}
- (BOOL)hasMarkedText { return marked != nil; }

- (NSAttributedString *)attributedSubstringForProposedRange:(NSRange)r
                                                actualRange:(NSRangePointer)actual {
  NSString *all = context ?: @"";
  if (marked) {
    NSRange at = NSMakeRange(selection.location - start, selection.length);
    all = [all stringByReplacingCharactersInRange:at withString:marked];
  }
  if (r.location == NSNotFound) {
    return nil;
  }
  r = clip(r, start, start + all.length);
  if (!r.length) {
    return nil;
  }
  if (actual) {
    *actual = r;
  }
  NSString *s = [all substringWithRange:NSMakeRange(r.location - start, r.length)];
  return [[[NSAttributedString alloc] initWithString:s] autorelease];
}
- (NSArray<NSAttributedStringKey> *)validAttributesForMarkedText {
  return @[ NSUnderlineStyleAttributeName, NSMarkedClauseSegmentAttributeName ];
}

// The caret's, whatever the range: the program tells no other place.
- (NSRect)firstRectForCharacterRange:(NSRange)r actualRange:(NSRangePointer)actual {
  if (actual) {
    *actual = r;
  }
  return [self.window convertRectToScreen:[self convertRect:caret toView:nil]];
}
- (NSUInteger)characterIndexForPoint:(NSPoint)p { return NSNotFound; }
@end

void vui_window_set_text_input(vui_window *w, int32_t on, double x, double y, double width,
                               double height, const char *text, int64_t start, int64_t from,
                               int64_t to) {
  @autoreleasepool {
    VuiView *v = w->view;
    BOOL was = v->input;
    if (!on) {
      if (v->marked) {
        [v mark:@"" selection:NONE];
        [v.inputContext discardMarkedText];
      }
      [v forget];
    }
    v->input = on != 0;
    v->caret = NSMakeRect(x, y, width, height);
    [v->context release];
    v->context = start < 0 ? nil : [vui_string(text) retain];
    v->start = v->context ? (NSUInteger)start : 0;
    v->selection = v->context ? clip(NSMakeRange((NSUInteger)from, (NSUInteger)(to - from)),
                                     v->start, v->start + v->context.length)
                              : NSMakeRange(0, 0);
    if (was && !on) {
      // Else AppKit keeps the input method's session (a candidate window, say) until the app's next
      // event; turning it on needs no more than the line below. Seen in a program that took itself for
      // the active one; no test here can tell, as AppKit has no session while another app is active.
      [NSApp updateWindows];
    }
    [v.inputContext invalidateCharacterCoordinates];
  }
}
