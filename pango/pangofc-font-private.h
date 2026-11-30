/* Pango
 * pangofc-font.h: Base fontmap type for fontconfig-based backends
 *
 * Copyright (C) 2003 Red Hat Software
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifndef __PANGO_FC_FONT_PRIVATE_H__
#define __PANGO_FC_FONT_PRIVATE_H__

#include <pango/pango-version-macros.h>

#include <pango/pangofc-font.h>
#include <pango/pangofc-fontmap.h>
#include <pango/pango-font-private.h>

PANGO_BEGIN_DECLS

#define PANGO_FC_FONT_CLASS(klass)      (PANGO_TYPE_CHECK_CLASS_CAST ((klass), PANGO_TYPE_FC_FONT, PangoFcFontClass))
#define PANGO_IS_FC_FONT_CLASS(klass)   (pango_type_is_a (((const PangoObjectClass *) (klass))->type, PANGO_TYPE_FC_FONT))
#define PANGO_FC_FONT_GET_CLASS(obj)    (PANGO_TYPE_INSTANCE_GET_CLASS ((obj), PangoFcFontClass))

/**
 * PangoFcFontClass:
 * @lock_face: Returns the FT_Face of the font and increases
 *  the reference count for the face by one.
 * @unlock_face: Decreases the reference count for the
 *  FT_Face of the font by one. When the count is zero,
 *  the `PangoFcFont` subclass is allowed to free the
 *  FT_Face.
 * @has_char: Return %true if the the font contains a glyph
 *   corresponding to the specified character.
 * @get_glyph: Gets the glyph that corresponds to the given
 *   Unicode character.
 * @get_unknown_glyph: (nullable): Gets the glyph that
 *   should be used to display an unknown-glyph indication
 *   for the specified Unicode character.  May be %NULL.
 * @shutdown: (nullable): Performs any font-specific
 *   shutdown code that needs to be done when
 *   pango_fc_font_map_shutdown is called.  May be %NULL.
 *
 * Class structure for `PangoFcFont`.
 **/
struct _PangoFcFontClass
{
  /*< private >*/
  PangoFontClass parent_class;

  /*< public >*/
  FT_Face    (*lock_face)         (PangoFcFont      *font);
  void       (*unlock_face)       (PangoFcFont      *font);
  bool   (*has_char)          (PangoFcFont      *font,
				   uint32_t          wc);
  unsigned int      (*get_glyph)         (PangoFcFont      *font,
				   uint32_t          wc);
  PangoGlyph (*get_unknown_glyph) (PangoFcFont      *font,
				   uint32_t          wc);
  void       (*shutdown)          (PangoFcFont      *font);
  /*< private >*/

  /* Padding for future expansion */
  void (*_pango_reserved1) (void);
  void (*_pango_reserved2) (void);
  void (*_pango_reserved3) (void);
  void (*_pango_reserved4) (void);
};

void pango_fc_font_set_face (PangoFcFont   *fcfont,
                             PangoFontFace *face);

/* Set the pattern and the fontmap of a new font. Both can be NULL if they
 * are set by another call. A value can be set only once. */
PANGO_AVAILABLE_IN_ALL
void _pango_fc_font_init_internal (PangoFcFont    *fcfont,
                                   PangoFcFontMap *fcfontmap,
                                   FcPattern      *pattern);

PANGO_END_DECLS
#endif /* __PANGO_FC_FONT_PRIVATE_H__ */
