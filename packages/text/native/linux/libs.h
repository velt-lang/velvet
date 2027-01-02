// The libraries that Linux draws text with, opened at run time: a program then starts where one isn't there. Include this
// in place of their headers; HarfBuzz's, FreeType's and fontconfig's functions keep their names.
#ifndef VTEXT_LINUX_LIBS_H
#define VTEXT_LINUX_LIBS_H

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_BBOX_H
#include FT_COLOR_H
#include FT_MULTIPLE_MASTERS_H
#include FT_OUTLINE_H
#include <fontconfig/fontconfig.h>
#include <hb-ot.h>
#include <hb.h>
#include <stdbool.h>

#define FREETYPE_FUNCTIONS(X) \
  X(FT_Init_FreeType) X(FT_New_Face) X(FT_New_Memory_Face) X(FT_Done_Face) X(FT_Set_Char_Size) X(FT_Select_Size) X(FT_Load_Glyph) X(FT_Outline_Translate) \
  X(FT_Outline_Transform) X(FT_Outline_EmboldenXY) X(FT_Outline_Get_BBox) X(FT_Outline_Get_Bitmap) X(FT_Get_MM_Var) \
  X(FT_Done_MM_Var) X(FT_Get_Var_Design_Coordinates) X(FT_Set_Var_Design_Coordinates) X(FT_Palette_Data_Get) \
  X(FT_Palette_Select) X(FT_Get_Color_Glyph_Layer)
#define HARFBUZZ_FUNCTIONS(X) \
  X(hb_blob_create) X(hb_blob_create_from_file) X(hb_blob_destroy) X(hb_face_create) X(hb_face_destroy) X(hb_face_get_upem) \
  X(hb_font_create) X(hb_font_set_scale) X(hb_font_set_var_coords_design) X(hb_font_get_nominal_glyph) \
  X(hb_font_get_glyph_h_advance) X(hb_font_get_glyph_extents) X(hb_ot_metrics_get_position) X(hb_buffer_create) X(hb_buffer_destroy) \
  X(hb_buffer_clear_contents) X(hb_buffer_add_utf16) X(hb_buffer_set_direction) X(hb_buffer_set_script) \
  X(hb_buffer_set_language) X(hb_buffer_set_flags) X(hb_buffer_get_glyph_infos) X(hb_buffer_get_glyph_positions) \
  X(hb_shape) X(hb_language_from_string) X(hb_language_get_default) X(hb_unicode_funcs_get_default) X(hb_unicode_script) \
  X(hb_unicode_general_category) X(hb_unicode_compose) X(hb_script_get_horizontal_direction) X(hb_font_get_h_extents) X(hb_font_get_face)
#define FONTCONFIG_FUNCTIONS(X) \
  X(FcInit) X(FcConfigCreate) X(FcConfigAppFontAddFile) X(FcPatternCreate) X(FcPatternDestroy) X(FcPatternAddString) X(FcPatternAddDouble) X(FcPatternAddInteger) \
  X(FcPatternAddBool) X(FcPatternGetString) X(FcPatternGetInteger) X(FcPatternGetBool) X(FcPatternGetDouble) X(FcPatternGetMatrix) \
  X(FcPatternGetCharSet) X(FcConfigSubstitute) X(FcDefaultSubstitute) X(FcFontMatch) X(FcFontSort) \
  X(FcFontRenderPrepare) X(FcFontSetDestroy) X(FcCharSetHasChar) X(FcStrCmpIgnoreCase) X(FcWeightFromOpenTypeDouble) \
  X(FcWeightToOpenTypeDouble)

#define DECLARE(name) extern __typeof__(name) *vt_##name;
FREETYPE_FUNCTIONS(DECLARE)
HARFBUZZ_FUNCTIONS(DECLARE)
FONTCONFIG_FUNCTIONS(DECLARE)
#undef DECLARE

// True when all three are there. The first time it opens them, and says which is missing.
bool vt_libraries(void);

#ifndef VTEXT_LIBS_OWN
#define FT_Init_FreeType vt_FT_Init_FreeType
#define FT_New_Face vt_FT_New_Face
#define FT_New_Memory_Face vt_FT_New_Memory_Face
#define FT_Done_Face vt_FT_Done_Face
#define FT_Set_Char_Size vt_FT_Set_Char_Size
#define FT_Select_Size vt_FT_Select_Size
#define FT_Load_Glyph vt_FT_Load_Glyph
#define FT_Outline_Translate vt_FT_Outline_Translate
#define FT_Outline_Transform vt_FT_Outline_Transform
#define FT_Outline_EmboldenXY vt_FT_Outline_EmboldenXY
#define FT_Outline_Get_BBox vt_FT_Outline_Get_BBox
#define FT_Outline_Get_Bitmap vt_FT_Outline_Get_Bitmap
#define FT_Get_MM_Var vt_FT_Get_MM_Var
#define FT_Done_MM_Var vt_FT_Done_MM_Var
#define FT_Get_Var_Design_Coordinates vt_FT_Get_Var_Design_Coordinates
#define FT_Set_Var_Design_Coordinates vt_FT_Set_Var_Design_Coordinates
#define FT_Palette_Data_Get vt_FT_Palette_Data_Get
#define FT_Palette_Select vt_FT_Palette_Select
#define FT_Get_Color_Glyph_Layer vt_FT_Get_Color_Glyph_Layer
#define hb_blob_create vt_hb_blob_create
#define hb_blob_create_from_file vt_hb_blob_create_from_file
#define hb_blob_destroy vt_hb_blob_destroy
#define hb_face_create vt_hb_face_create
#define hb_face_destroy vt_hb_face_destroy
#define hb_face_get_upem vt_hb_face_get_upem
#define hb_font_create vt_hb_font_create
#define hb_font_set_scale vt_hb_font_set_scale
#define hb_font_set_var_coords_design vt_hb_font_set_var_coords_design
#define hb_font_get_nominal_glyph vt_hb_font_get_nominal_glyph
#define hb_font_get_glyph_h_advance vt_hb_font_get_glyph_h_advance
#define hb_font_get_glyph_extents vt_hb_font_get_glyph_extents
#define hb_ot_metrics_get_position vt_hb_ot_metrics_get_position
#define hb_buffer_create vt_hb_buffer_create
#define hb_buffer_destroy vt_hb_buffer_destroy
#define hb_buffer_clear_contents vt_hb_buffer_clear_contents
#define hb_buffer_add_utf16 vt_hb_buffer_add_utf16
#define hb_buffer_set_direction vt_hb_buffer_set_direction
#define hb_buffer_set_script vt_hb_buffer_set_script
#define hb_buffer_set_language vt_hb_buffer_set_language
#define hb_buffer_set_flags vt_hb_buffer_set_flags
#define hb_buffer_get_glyph_infos vt_hb_buffer_get_glyph_infos
#define hb_buffer_get_glyph_positions vt_hb_buffer_get_glyph_positions
#define hb_shape vt_hb_shape
#define hb_language_from_string vt_hb_language_from_string
#define hb_language_get_default vt_hb_language_get_default
#define hb_unicode_funcs_get_default vt_hb_unicode_funcs_get_default
#define hb_unicode_script vt_hb_unicode_script
#define hb_unicode_general_category vt_hb_unicode_general_category
#define hb_unicode_compose vt_hb_unicode_compose
#define hb_script_get_horizontal_direction vt_hb_script_get_horizontal_direction
#define hb_font_get_h_extents vt_hb_font_get_h_extents
#define hb_font_get_face vt_hb_font_get_face
#define FcInit vt_FcInit
#define FcConfigCreate vt_FcConfigCreate
#define FcConfigAppFontAddFile vt_FcConfigAppFontAddFile
#define FcPatternCreate vt_FcPatternCreate
#define FcPatternDestroy vt_FcPatternDestroy
#define FcPatternAddString vt_FcPatternAddString
#define FcPatternAddDouble vt_FcPatternAddDouble
#define FcPatternAddInteger vt_FcPatternAddInteger
#define FcPatternAddBool vt_FcPatternAddBool
#define FcPatternGetString vt_FcPatternGetString
#define FcPatternGetInteger vt_FcPatternGetInteger
#define FcPatternGetBool vt_FcPatternGetBool
#define FcPatternGetDouble vt_FcPatternGetDouble
#define FcPatternGetMatrix vt_FcPatternGetMatrix
#define FcPatternGetCharSet vt_FcPatternGetCharSet
#define FcConfigSubstitute vt_FcConfigSubstitute
#define FcDefaultSubstitute vt_FcDefaultSubstitute
#define FcFontMatch vt_FcFontMatch
#define FcFontSort vt_FcFontSort
#define FcFontRenderPrepare vt_FcFontRenderPrepare
#define FcFontSetDestroy vt_FcFontSetDestroy
#define FcCharSetHasChar vt_FcCharSetHasChar
#define FcStrCmpIgnoreCase vt_FcStrCmpIgnoreCase
#define FcWeightFromOpenTypeDouble vt_FcWeightFromOpenTypeDouble
#define FcWeightToOpenTypeDouble vt_FcWeightToOpenTypeDouble
#endif

#endif
