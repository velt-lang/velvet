// The numbers of fonts, between the files of this folder.
#ifndef VTEXT_FONTS_H
#define VTEXT_FONTS_H

#import <CoreText/CoreText.h>

#include "../text.h"

CTFontRef vtext_font_at(int32_t font);
int32_t vtext_number_of(CTFontRef font);

#endif
