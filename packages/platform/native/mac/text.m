// Keys and text: the view as the input method's client (NSTextInputClient). An input method counts in
// a text where what is being composed stands in the selection's place; the program counts in its own
// text, without it. `mapped:` goes from the first to the second.
#import "mac.h"

static NSString *plain(id s) {
  return [s isKindOfClass:[NSAttributedString class]] ? [s string] : s;
}

// `s` as UTF-8 from malloc, which the queue frees. A lone surrogate becomes a question mark.
static char *copy_of(NSString *s) {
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
    taken[e.keyCode & 255] = NO;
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
  // The input method leaves shortcuts alone without saying so.
  BOOL shortcut = (e.modifierFlags & NSEventModifierFlagCommand) && !events.length;
  BOOL ours = composing ? (shortcut ? YES : given_back) : marked == nil;
  taken[e.keyCode & 255] = !ours;
  if (ours && !composing) {
    [self key:e action:action];
  }
  const vui_event *made = events.bytes;
  for (NSUInteger i = 0; i < events.length / sizeof *made; i++) {
    vui_push(made[i]);
  }
  if (ours && composing) {
    [self key:e action:action];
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

- (void)keyUp:(NSEvent *)e {
  if (!taken[e.keyCode & 255]) {
    [self key:e action:0];
  }
  taken[e.keyCode & 255] = NO;
}

- (void)emit:(vui_event)e {
  if (held) {
    [held appendBytes:&e length:sizeof e];
  } else {
    vui_push(e);
    vui_wake(NULL);
  }
}
- (void)commit:(NSString *)s replace:(NSRange)r {
  vui_event e = vui_event_of(w, VUI_COMMIT);
  e.text = copy_of(s);
  e.c = r.location == NSNotFound ? -1 : (int32_t)r.location;
  e.d = r.location == NSNotFound ? -1 : (int32_t)NSMaxRange(r);
  [self emit:e];
}
- (void)compose:(NSString *)s clause:(NSRange)part replace:(NSRange)r {
  vui_event e = vui_event_of(w, VUI_COMPOSE);
  e.text = copy_of(s);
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

// `r` of the input method's text in the program's: none when it is the selection's place, or when the
// program told nothing of its text.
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
  NSUInteger end = start + context.length;
  return span(MIN(MAX(from, start), end), MIN(MAX(to, start), end));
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
  if (selected.location == NSNotFound) {
    selected = NSMakeRange(s.length, 0);
  }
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
  [self mark:s selection:NSIntersectionRange(selected, NSMakeRange(0, s.length))];
  if (marked && !selected.length) {
    marked_selection = NSMakeRange(MIN(selected.location, s.length), 0);
  }
  [self compose:s clause:part replace:replace];
}

- (void)unmarkText {
  // What is marked stays, as typed text.
  if (marked) {
    [self insertText:[[marked retain] autorelease] replacementRange:NONE];
  }
}

- (void)doCommandBySelector:(SEL)selector {
  // Keys that edit (arrows, delete) arrive as key events; no beep.
  given_back = YES;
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
  NSUInteger from = MAX(r.location, start), to = MIN(NSMaxRange(r), start + all.length);
  if (from >= to) {
    return nil;
  }
  if (actual) {
    *actual = span(from, to);
  }
  NSString *s = [all substringWithRange:NSMakeRange(from - start, to - from)];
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
    if (!on && v->marked) {
      [v mark:@"" selection:NONE];
      [v.inputContext discardMarkedText];
    }
    v->input = on != 0;
    v->caret = NSMakeRect(x, y, width, height);
    [v->context release];
    v->context = start < 0 ? nil : [[NSString alloc] initWithUTF8String:text];
    v->start = v->context ? (NSUInteger)start : 0;
    v->selection = v->context ? NSMakeRange((NSUInteger)from, (NSUInteger)(to - from))
                              : NSMakeRange(0, 0);
    if (was != v->input) {
      // AppKit keeps the first responder's input context: this makes it ask again.
      [NSApp updateWindows];
    }
    [v.inputContext invalidateCharacterCoordinates];
  }
}
