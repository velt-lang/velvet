// What AppKit's commands mean for an editor, the menu's items for one, and the clipboard.
#import "mac.h"

#include <string.h>

// By the names of NSStandardKeyBindingResponding. A key's bindings are the Mac's and the user's own
// (DefaultKeyBinding.dict): only what they are called is known here.
static const struct {
  const char *name;
  int32_t edit;
} commands[] = {
    {"moveLeft:", VUI_EDIT_LEFT},
    {"moveRight:", VUI_EDIT_RIGHT},
    {"moveBackward:", VUI_EDIT_BACK},
    {"moveForward:", VUI_EDIT_FORWARD},
    {"moveUp:", VUI_EDIT_UP},
    {"moveDown:", VUI_EDIT_DOWN},
    {"moveWordLeft:", VUI_EDIT_WORD_LEFT},
    {"moveWordRight:", VUI_EDIT_WORD_RIGHT},
    {"moveWordBackward:", VUI_EDIT_WORD_LEFT},
    {"moveWordForward:", VUI_EDIT_WORD_RIGHT},
    {"moveToBeginningOfLine:", VUI_EDIT_LINE_START},
    {"moveToLeftEndOfLine:", VUI_EDIT_LINE_START},
    {"moveToEndOfLine:", VUI_EDIT_LINE_END},
    {"moveToRightEndOfLine:", VUI_EDIT_LINE_END},
    {"moveToBeginningOfParagraph:", VUI_EDIT_PARAGRAPH_START},
    {"moveToEndOfParagraph:", VUI_EDIT_PARAGRAPH_END},
    {"moveToBeginningOfDocument:", VUI_EDIT_DOCUMENT_START},
    {"moveToEndOfDocument:", VUI_EDIT_DOCUMENT_END},
    {"pageUp:", VUI_EDIT_PAGE_UP},
    {"pageDown:", VUI_EDIT_PAGE_DOWN},
    {"deleteBackward:", VUI_EDIT_DELETE_BACK},
    {"deleteBackwardByDecomposingPreviousCharacter:", VUI_EDIT_DELETE_BACK},
    {"deleteForward:", VUI_EDIT_DELETE_FORWARD},
    {"deleteWordBackward:", VUI_EDIT_DELETE_WORD_BACK},
    {"deleteWordForward:", VUI_EDIT_DELETE_WORD_FORWARD},
    {"deleteToBeginningOfLine:", VUI_EDIT_DELETE_LINE_START},
    {"deleteToEndOfLine:", VUI_EDIT_DELETE_LINE_END},
    {"deleteToBeginningOfParagraph:", VUI_EDIT_DELETE_PARAGRAPH_START},
    {"deleteToEndOfParagraph:", VUI_EDIT_DELETE_PARAGRAPH_END},
    {"insertNewline:", VUI_EDIT_NEWLINE},
    {"insertLineBreak:", VUI_EDIT_NEWLINE},
    {"insertParagraphSeparator:", VUI_EDIT_NEWLINE},
    {"insertNewlineIgnoringFieldEditor:", VUI_EDIT_NEWLINE},
    {"insertTab:", VUI_EDIT_TAB},
    {"insertBacktab:", VUI_EDIT_BACK_TAB},
    {"cancelOperation:", VUI_EDIT_CANCEL},
    {"transpose:", VUI_EDIT_TRANSPOSE},
    {"yank:", VUI_EDIT_YANK},
    {"selectAll:", VUI_EDIT_SELECT_ALL},
    {"copy:", VUI_EDIT_COPY},
    {"cut:", VUI_EDIT_CUT},
    {"paste:", VUI_EDIT_PASTE},
    {"undo:", VUI_EDIT_UNDO},
    {"redo:", VUI_EDIT_REDO},
};

enum { NOTHING = 0 }; // no VUI_EDIT_…

static int32_t edit_of(const char *name) {
  for (size_t i = 0; i < sizeof commands / sizeof *commands; i++) {
    if (!strcmp(commands[i].name, name)) {
      return commands[i].edit;
    }
  }
  return NOTHING;
}

int32_t vui_edits_of(SEL selector, int32_t edits[2]) {
  const char *name = sel_getName(selector), *more = strstr(name, "AndModifySelection:");
  edits[1] = NOTHING;
  if (!more) {
    edits[0] = edit_of(name);
    return edits[0] != NOTHING;
  }
  // These two are one command with the selection and two without: to where the paragraph ends, and on to
  // the next one's end from there.
  if (!strncmp(name, "moveParagraphBackward", 21) || !strncmp(name, "moveParagraphForward", 20)) {
    int back = name[13] == 'B';
    edits[0] = (back ? VUI_EDIT_BACK : VUI_EDIT_FORWARD) | VUI_EDIT_SELECT;
    edits[1] = (back ? VUI_EDIT_PARAGRAPH_START : VUI_EDIT_PARAGRAPH_END) | VUI_EDIT_SELECT;
    return 2;
  }
  char move[64];
  snprintf(move, sizeof move, "%.*s:", (int)(more - name), name);
  int32_t edit = edit_of(move);
  edits[0] = edit == NOTHING ? edit : edit | VUI_EDIT_SELECT;
  return edit != NOTHING;
}

NSMenuItem *vui_edit_item(NSMenu *menu, NSEvent *e) {
  const NSEventModifierFlags all = NSEventModifierFlagCommand | NSEventModifierFlagControl |
                                   NSEventModifierFlagOption | NSEventModifierFlagShift;
  for (NSMenuItem *item in menu.itemArray) {
    if (item.submenu) {
      NSMenuItem *in = vui_edit_item(item.submenu, e);
      if (in) {
        return in;
      }
      continue;
    }
    // A capital is Shift too. What a key types with Command is the Latin letter in every keyboard layout.
    NSString *key = item.keyEquivalent, *small = key.lowercaseString;
    NSEventModifierFlags held =
        item.keyEquivalentModifierMask | ([key isEqualToString:small] ? 0 : NSEventModifierFlagShift);
    int32_t edits[2];
    if (key.length && [small isEqualToString:e.characters.lowercaseString] &&
        held == (e.modifierFlags & all) && vui_edits_of(item.action, edits)) {
      return item;
    }
  }
  return nil;
}

// The items of the menu Edit (app.m): their shortcuts are the menu's, and the view hears of no key then.
@implementation VuiView (Edits)
- (void)act:(SEL)selector {
  int32_t edits[2];
  if (!input || !vui_edits_of(selector, edits)) {
    return;
  }
  if (marked) {
    // It is for the text with what is being composed in it.
    [self unmarkText];
    [self.inputContext discardMarkedText];
  }
  [self edit:edits[0] into:nil];
}
- (void)undo:(id)sender { [self act:_cmd]; }
- (void)redo:(id)sender { [self act:_cmd]; }
- (void)cut:(id)sender { [self act:_cmd]; }
- (void)copy:(id)sender { [self act:_cmd]; }
- (void)paste:(id)sender { [self act:_cmd]; }
- (void)selectAll:(id)sender { [self act:_cmd]; }
- (BOOL)validateMenuItem:(NSMenuItem *)item { return input; }
// AppKit asks this before the menu, which keeps the key of a grey item to itself. Without a text input Command-C
// is a key as any other.
- (BOOL)performKeyEquivalent:(NSEvent *)e {
  if (!input && vui_edit_item(NSApp.mainMenu, e)) {
    [self keyDown:e];
    return YES;
  }
  return [super performKeyEquivalent:e];
}
@end

// The ghosts' own; nil: the user's is used.
static NSPasteboard *played;
void vui_play_clipboard(int on) {
  [played releaseGlobally];
  [played release];
  played = on ? [[NSPasteboard pasteboardWithUniqueName] retain] : nil;
}

static NSPasteboard *board(void) { return played ?: NSPasteboard.generalPasteboard; }

void vui_clipboard_set(const char *text) {
  @autoreleasepool {
    NSPasteboard *b = board();
    [b clearContents];
    [b setString:vui_string(text) forType:NSPasteboardTypeString];
  }
}

void vui_window_ask_clipboard(vui_window *w) {
  @autoreleasepool {
    vui_event e = vui_event_of(w, VUI_CLIPBOARD);
    NSString *s = [board() stringForType:NSPasteboardTypeString];
    // AppKit has read all of it by now and can't be asked before; but each step below makes one more of it.
    if (s && [s lengthOfBytesUsingEncoding:NSUTF8StringEncoding] <= VUI_PASTE_MOST) {
      s = [s stringByReplacingOccurrencesOfString:@"\r\n" withString:@"\n"];
      s = [s stringByReplacingOccurrencesOfString:@"\r" withString:@"\n"];
      s = [s stringByReplacingOccurrencesOfString:@"\0" withString:@""];
      e.a = 1;
      e.text = vui_copy_of(s);
    }
    vui_push(e);
    vui_wake(NULL);
  }
}

int64_t vui_test_clipboard_changes(void) {
  @autoreleasepool {
    return NSPasteboard.generalPasteboard.changeCount;
  }
}
