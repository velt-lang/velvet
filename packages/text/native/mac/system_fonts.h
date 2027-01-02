// The system's fonts by one set of names: a Mac's, which an iPhone has under names of its own.
#ifndef VTEXT_SYSTEM_FONTS_H
#define VTEXT_SYSTEM_FONTS_H

#include <TargetConditionals.h>

#if TARGET_OS_IPHONE
#import <UIKit/UIKit.h>

#define NSFont UIFont
#define NSFontDescriptor UIFontDescriptor
#define NSFontDescriptorSymbolicTraits UIFontDescriptorSymbolicTraits
#define NSFontDescriptorTraitItalic UIFontDescriptorTraitItalic
#define NSFontDescriptorSystemDesignSerif UIFontDescriptorSystemDesignSerif
#define NSFontFamilyAttribute UIFontDescriptorFamilyAttribute
#define NSFontTraitsAttribute UIFontDescriptorTraitsAttribute
#define NSFontWeightTrait UIFontWeightTrait
#else
#import <Cocoa/Cocoa.h>
#endif

#endif
