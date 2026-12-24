// What the files of UI Automation share: uia.c answers and tells, uia_words.c has the words, uia_test.c asks as a reader does.
#ifndef VUI_UIA_H
#define VUI_UIA_H

#define COBJMACROS
#define CINTERFACE
#include "win.h"

#include <ole2.h>
#include <uiautomation.h>

#include "../common/heard_tree.h"

// Newer than the headers of some compilers: HeadingLevel_None. The levels follow it.
enum { NO_HEADING = 80050 };

// uia_words.c
CONTROLTYPEID uia_type(const heard_node *n);
LANDMARKTYPEID uia_landmark(const heard_node *n); // 0: none
// What UI Automation has no property for, as the web's attributes: "haspopup=menu;busy=true". From malloc.
char *uia_attributes(const heard_node *n);
// The keys that do the same, as Windows' own menus have them: "Ctrl+C"; several with a space between. From malloc, NULL:
// none. Tests: `uia_keys_back` makes the header's of them again.
char *uia_keys(const heard_node *n);
char *uia_keys_back(const char *keys);
BSTR uia_text(const char *text); // from UTF-8; for SysFreeString

// uia.c
// Tests. From the first call on no real reader is looked at, but only who asks for a window that was given to `uia_listen`.
int uia_only_tests(void); // 0: there is no UI Automation here
// `hwnd`: through which it is asked for; `ours`: it goes with it.
void uia_listen(vui_window *w, HWND hwnd, int ours);
void uia_ignore(vui_window *w);
HWND uia_window(vui_window *w); // NULL: nobody listens
char *uia_notices(void);        // since the last call, from malloc: `heard_notice`'s lines
long uia_said(void);            // how many announcements were sent, ever; for tests each has its number as its activity
long uia_objects(void);         // how many there are
IRawElementProviderFragmentRoot *uia_top(vui_window *w); // the window's, to be released; somebody listens

#endif
