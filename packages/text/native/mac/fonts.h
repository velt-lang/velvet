// Faces by number, between the files of this folder.
#ifndef VTEXT_FONTS_H
#define VTEXT_FONTS_H

#import <CoreText/CoreText.h>

#include "../system.h"

// The face at a size: to be retained by who keeps it.
CTFontRef vtext_font_at(int32_t face, double size);
// The face of a font CoreText chose, at whatever size.
int32_t vtext_face_of(CTFontRef font);

#endif
