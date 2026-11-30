/* Pango
 * test-font.c: Test PangoFontDescription
 *
 * Copyright (C) 2014 Red Hat, Inc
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

#include "config.h"

#include "pango-test.h"
#include <string.h>
#include <locale.h>

#include <pango/pangocairo.h>

#include "test-common.h"

#ifdef HAVE_FREETYPE
#include <pango/pangoft2.h>
#include <fontconfig/fontconfig.h>
#endif

static void
test_parse (void)
{
  PangoFontDescription **descs;
  PangoFontDescription *desc;

  descs = pb_new (PangoFontDescription *, 2);

  descs[0] = desc = pango_font_description_from_string ("Cantarell 14");

  pango_assert_cmpstr (pango_font_description_get_family (desc), ==, "Cantarell");
  pango_assert_false (pango_font_description_get_size_is_absolute (desc));
  pango_assert_cmpint (pango_font_description_get_size (desc), ==, 14 * PANGO_SCALE);
  pango_assert_cmpint (pango_font_description_get_style (desc), ==, PANGO_STYLE_NORMAL);
  pango_assert_cmpint (pango_font_description_get_variant (desc), ==, PANGO_VARIANT_NORMAL);
  pango_assert_cmpint (pango_font_description_get_weight (desc), ==, PANGO_WEIGHT_NORMAL);
  pango_assert_cmpint (pango_font_description_get_stretch (desc), ==, PANGO_STRETCH_NORMAL);
  pango_assert_cmpint (pango_font_description_get_gravity (desc), ==, PANGO_GRAVITY_SOUTH);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc), ==, PANGO_FONT_MASK_FAMILY | PANGO_FONT_MASK_STYLE | PANGO_FONT_MASK_VARIANT | PANGO_FONT_MASK_WEIGHT | PANGO_FONT_MASK_STRETCH | PANGO_FONT_MASK_SIZE);

  descs[1] = desc = pango_font_description_from_string ("Sans Bold Italic Condensed 22.5px");

  pango_assert_cmpstr (pango_font_description_get_family (desc), ==, "Sans");
  pango_assert_true (pango_font_description_get_size_is_absolute (desc));
  pango_assert_cmpint (pango_font_description_get_size (desc), ==, 225 * PANGO_SCALE / 10);
  pango_assert_cmpint (pango_font_description_get_style (desc), ==, PANGO_STYLE_ITALIC);
  pango_assert_cmpint (pango_font_description_get_variant (desc), ==, PANGO_VARIANT_NORMAL); 
  pango_assert_cmpint (pango_font_description_get_weight (desc), ==, PANGO_WEIGHT_BOLD);
  pango_assert_cmpint (pango_font_description_get_stretch (desc), ==, PANGO_STRETCH_CONDENSED); 
  pango_assert_cmpint (pango_font_description_get_gravity (desc), ==, PANGO_GRAVITY_SOUTH);  pango_assert_cmpint (pango_font_description_get_set_fields (desc), ==, PANGO_FONT_MASK_FAMILY | PANGO_FONT_MASK_STYLE | PANGO_FONT_MASK_VARIANT | PANGO_FONT_MASK_WEIGHT | PANGO_FONT_MASK_STRETCH | PANGO_FONT_MASK_SIZE);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
  pango_font_descriptions_free (descs, 2);
#pragma GCC diagnostic pop
}

static void
test_roundtrip (void)
{
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_description_from_string ("Cantarell 14");
  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pango_font_description_free (desc);
  pb_free (str);

  desc = pango_font_description_from_string ("Sans Bold Italic Condensed 22.5px");
  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Sans Bold Italic Condensed 22.5px");
  pango_font_description_free (desc);
  pb_free (str);
}

static void
test_variations (void)
{
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;
  char *str;

  desc1 = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc1);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & PANGO_FONT_MASK_VARIATIONS, ==, 0);
  pango_assert_null (pango_font_description_get_variations (desc1));

  str = pango_font_description_to_string (desc1);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  desc2 = pango_font_description_from_string ("Cantarell 14 @wght=100,wdth=235");
  pango_assert_nonnull (desc2);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc2) & PANGO_FONT_MASK_VARIATIONS, !=, 0);
  pango_assert_cmpstr (pango_font_description_get_variations (desc2), ==, "wght=100,wdth=235");

  str = pango_font_description_to_string (desc2);
  pango_assert_cmpstr (str, ==, "Cantarell 14 @wght=100,wdth=235");
  pb_free (str);

  pango_assert_false (pango_font_description_equal (desc1, desc2));

  pango_font_description_set_variations (desc1, "wght=100,wdth=235");
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & PANGO_FONT_MASK_VARIATIONS, !=, 0);
  pango_assert_cmpstr (pango_font_description_get_variations (desc1), ==, "wght=100,wdth=235");

  pango_assert_true (pango_font_description_equal (desc1, desc2));

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
}

static void
test_empty_variations (void)
{
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc);
  pango_assert_cmpint ((pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_VARIATIONS), ==, 0);
  pango_assert_null (pango_font_description_get_variations (desc));

  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  pango_font_description_set_variations (desc, "");
  pango_assert_cmpint ((pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_VARIATIONS), ==, PANGO_FONT_MASK_VARIATIONS);
  pango_assert_cmpstr (pango_font_description_get_variations (desc), ==, "");

  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  pango_font_description_free (desc);
}

static void
test_features (void)
{
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;
  char *str;

  desc1 = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc1);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & PANGO_FONT_MASK_FEATURES, ==, 0);
  pango_assert_null (pango_font_description_get_features (desc1));

  str = pango_font_description_to_string (desc1);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  desc2 = pango_font_description_from_string ("Cantarell 14 #tnum=1,cv05=1");
  pango_assert_nonnull (desc2);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc2) & PANGO_FONT_MASK_FEATURES, !=, 0);
  pango_assert_cmpstr (pango_font_description_get_features (desc2), ==, "tnum=1,cv05=1");

  str = pango_font_description_to_string (desc2);
  pango_assert_cmpstr (str, ==, "Cantarell 14 #tnum=1,cv05=1");
  pb_free (str);

  pango_assert_false (pango_font_description_equal (desc1, desc2));

  pango_font_description_set_features (desc1, "tnum=1,cv05=1");
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & PANGO_FONT_MASK_FEATURES, !=, 0);
  pango_assert_cmpstr (pango_font_description_get_features (desc1), ==, "tnum=1,cv05=1");

  pango_assert_true (pango_font_description_equal (desc1, desc2));

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
}

static void
test_empty_features (void)
{
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc);
  pango_assert_cmpint ((pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_FEATURES), ==, 0);
  pango_assert_null (pango_font_description_get_features (desc));

  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  pango_font_description_set_features (desc, "");
  pango_assert_cmpint ((pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_FEATURES), ==, PANGO_FONT_MASK_FEATURES);
  pango_assert_cmpstr (pango_font_description_get_features (desc), ==, "");

  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  pango_font_description_free (desc);
}

static void
test_features_and_variations (void)
{
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;
  PangoFontDescription *desc3;
  char *str;

  desc1 = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc1);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & (PANGO_FONT_MASK_FEATURES | PANGO_FONT_MASK_VARIATIONS), ==, 0);
  pango_assert_null (pango_font_description_get_features (desc1));

  str = pango_font_description_to_string (desc1);
  pango_assert_cmpstr (str, ==, "Cantarell 14");
  pb_free (str);

  desc2 = pango_font_description_from_string ("Cantarell 14 @wght=666 #tnum=1");
  pango_assert_nonnull (desc2);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc2) & (PANGO_FONT_MASK_FEATURES | PANGO_FONT_MASK_VARIATIONS), ==, PANGO_FONT_MASK_FEATURES | PANGO_FONT_MASK_VARIATIONS);
  pango_assert_cmpstr (pango_font_description_get_features (desc2), ==, "tnum=1");
  pango_assert_cmpstr (pango_font_description_get_variations (desc2), ==, "wght=666");

  str = pango_font_description_to_string (desc2);
  pango_assert_cmpstr (str, ==, "Cantarell 14 @wght=666 #tnum=1");
  pb_free (str);

  pango_assert_false (pango_font_description_equal (desc1, desc2));

  pango_font_description_set_features (desc1, "tnum=1");
  pango_font_description_set_variations (desc1, "wght=666");
  pango_assert_cmpint (pango_font_description_get_set_fields (desc1) & (PANGO_FONT_MASK_FEATURES | PANGO_FONT_MASK_VARIATIONS), ==, PANGO_FONT_MASK_FEATURES | PANGO_FONT_MASK_VARIATIONS);

  pango_assert_true (pango_font_description_equal (desc1, desc2));

  desc3 = pango_font_description_from_string ("Cantarell 14 #tnum=1 @wght=666");
  pango_assert_nonnull (desc3);

  pango_assert_true (pango_font_description_equal (desc2, desc3));

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
  pango_font_description_free (desc3);
}

static void
test_features_serialization (void)
{
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_description_from_string ("Cantarell 14");
  pango_assert_nonnull (desc);
  pango_assert_cmpint (pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_FEATURES, ==, 0);
  pango_assert_null (pango_font_description_get_features (desc));

  pango_font_description_set_features (desc, "tnum 1, cv05 2");
  str = pango_font_description_to_string (desc);
  pango_assert_cmpstr (str, ==, "Cantarell 14 #tnum,cv05=2");
  pb_free (str);

  pango_font_description_free (desc);
}

/* Tests how we handle overlap between PangoVariant and features */
static void
test_features_and_variants (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;
  PangoFontDescription *desc3;
  PangoFont *font1;
  PangoFont *font2;
  PangoFont *font3;
  PangoFontDescription *desc1a;
  PangoFontDescription *desc2a;
  PangoFontDescription *desc3a;

  fontmap = get_font_map_with_cantarell ();
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0)
    {
      pango_test_skip ("CoreText cannot load the bundled Cantarell font");
      pango_object_unref (fontmap);
      return;
    }
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    {
      pango_test_incomplete ("Small Caps support needs to be added to PangoCairoWin32FontMap");
      pango_object_unref (fontmap);
      return;
    }
  context = pango_font_map_create_context (fontmap);

  desc1 = pango_font_description_from_string ("Cantarell Small-Caps 14");
  desc2 = pango_font_description_from_string ("Cantarell 14 #smcp=1");
  desc3 = pango_font_description_from_string ("Cantarell Small-Caps 14 #smcp=1");

  font1 = pango_font_map_load_font (fontmap, context, desc1);
  font2 = pango_font_map_load_font (fontmap, context, desc2);
  font3 = pango_font_map_load_font (fontmap, context, desc3);

  desc1a = pango_font_describe (font1);
  desc2a = pango_font_describe (font2);
  desc3a = pango_font_describe (font3);

  pango_assert_true (pango_font_description_equal (desc1a, desc3));
  pango_assert_true (pango_font_description_equal (desc2a, desc3));
  pango_assert_true (pango_font_description_equal (desc3a, desc3));

  pango_font_description_free (desc1a);
  pango_font_description_free (desc2a);
  pango_font_description_free (desc3a);

  pango_object_unref (font1);
  pango_object_unref (font2);
  pango_object_unref (font3);

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
  pango_font_description_free (desc3);

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

/* Check that other features don't interfere with variants either,
 * See https://gitlab.gnome.org/GNOME/pango/-/issues/855
 */
static void
test_features_and_variants2 (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;
  PangoFontDescription *desc3;
  PangoFont *font1;
  PangoFont *font2;
  PangoFont *font3;
  PangoFontDescription *desc1a;
  PangoFontDescription *desc2a;
  PangoFontDescription *desc3a;

  fontmap = get_font_map_with_cantarell ();
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0)
    {
      pango_test_skip ("CoreText cannot load the bundled Cantarell font");
      pango_object_unref (fontmap);
      return;
    }
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    {
      pango_test_incomplete ("Small Caps support needs to be added to PangoCairoWin32FontMap");
      pango_object_unref (fontmap);
      return;
    }
  context = pango_font_map_create_context (fontmap);

  desc1 = pango_font_description_from_string ("Cantarell Small-Caps 14 #onum=1");
  desc2 = pango_font_description_from_string ("Cantarell 14 #smcp=1,onum=1");
  desc3 = pango_font_description_from_string ("Cantarell Small-Caps 14 #smcp=1,onum=1");

  font1 = pango_font_map_load_font (fontmap, context, desc1);
  font2 = pango_font_map_load_font (fontmap, context, desc2);
  font3 = pango_font_map_load_font (fontmap, context, desc3);

  desc1a = pango_font_describe (font1);
  desc2a = pango_font_describe (font2);
  desc3a = pango_font_describe (font3);

  pango_assert_true (pango_font_description_equal (desc1a, desc3));
  pango_assert_true (pango_font_description_equal (desc2a, desc3));
  pango_assert_true (pango_font_description_equal (desc3a, desc3));

  pango_font_description_free (desc1a);
  pango_font_description_free (desc2a);
  pango_font_description_free (desc3a);

  pango_object_unref (font1);
  pango_object_unref (font2);
  pango_object_unref (font3);

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
  pango_font_description_free (desc3);

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_metrics (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFontMetrics *metrics;
  char *str;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);

  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    desc = pango_font_description_from_string ("Verdana 11");
  else
    desc = pango_font_description_from_string ("Cantarell 11");

  str = pango_font_description_to_string (desc);

  metrics = pango_context_get_metrics (context, desc, pango_language_get_default ());

  pango_test_message ("%s metrics", str);
  pango_test_message ("\tascent: %d", pango_font_metrics_get_ascent (metrics));
  pango_test_message ("\tdescent: %d", pango_font_metrics_get_descent (metrics));
  pango_test_message ("\theight: %d", pango_font_metrics_get_height (metrics));
  pango_test_message ("\tchar width: %d",
                  pango_font_metrics_get_approximate_char_width (metrics));
  pango_test_message ("\tdigit width: %d",
                  pango_font_metrics_get_approximate_digit_width (metrics));
  pango_test_message ("\tunderline position: %d",
                  pango_font_metrics_get_underline_position (metrics));
  pango_test_message ("\tunderline thickness: %d",
                  pango_font_metrics_get_underline_thickness (metrics));
  pango_test_message ("\tstrikethrough position: %d",
                  pango_font_metrics_get_strikethrough_position (metrics));
  pango_test_message ("\tstrikethrough thickness: %d",
                  pango_font_metrics_get_strikethrough_thickness (metrics));

  pango_font_metrics_unref (metrics);
  pb_free (str);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_extents (void)
{
  const char *str = "Composer";
  PangoList *items;
  PangoItem *item;
  PangoGlyphString *glyphs;
  PangoRectangle ink, log;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  desc = pango_font_description_from_string("Cantarell 11");
  pango_context_set_font_description (context, desc);
  pango_font_description_free (desc);

  items = pango_itemize (context, str, 0, strlen (str), NULL, NULL);
  glyphs = pango_glyph_string_new ();
  item = items->data;
  pango_shape (str, strlen (str), &item->analysis, glyphs);
  pango_glyph_string_extents (glyphs, item->analysis.font, &ink, &log);

  pango_assert_cmpint (ink.width, >=, 0);
  pango_assert_cmpint (ink.height, >=, 0);
  pango_assert_cmpint (log.width, >=, 0);
  pango_assert_cmpint (log.height, >=, 0);

  pango_glyph_string_free (glyphs);
  pango_list_free_full (items, (PangoDestroyNotify)pango_item_free);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_enumerate (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontFamily **families;
  PangoFontFamily *family;
  int n_families;
  int i;
  PangoFontFace **faces;
  PangoFontFace *face;
  int n_faces;
  PangoFontDescription *desc;
  PangoFont *font;
  bool found_face;

  fontmap = get_font_map_with_cantarell ();
  context = pango_font_map_create_context (fontmap);

  pango_font_map_list_families (fontmap, &families, &n_families);
  pango_assert_cmpint (n_families, >, 0);

  for (i = 0; i < n_families; i++)
    {
      family = pango_font_map_get_family (fontmap, pango_font_family_get_name (families[i]));
      pango_assert_true (family == families[i]);
    }

  pango_font_family_list_faces (families[0], &faces, &n_faces);
  pango_assert_cmpint (n_faces, >, 0);
  for (i = 0; i < n_faces; i++)
    {
      face = pango_font_family_get_face (families[0], pango_font_face_get_face_name (faces[i]));
      pango_assert_cmpstr (pango_font_face_get_face_name (face), ==, pango_font_face_get_face_name (faces[i]));
    }

  desc = pango_font_description_new ();
  pango_font_description_set_family (desc, pango_font_family_get_name (families[0]));
  pango_font_description_set_size (desc, 10*PANGO_SCALE);

  font = pango_font_map_load_font (fontmap, context, desc);
  face = pango_font_get_face (font);
  found_face = false;
  for (i = 0; i < n_faces; i++)
    {
      if (face == faces[i])
        {
          found_face = true;
          break;
        }
    }
  pango_assert_true (found_face);

  pango_object_unref (font);
  pango_font_description_free (desc);
  pb_free (faces);
  pb_free (families);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_plain (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;

#ifdef HAVE_CARBON
  desc = pango_font_description_from_string ("Helvetica 11");
#else
  desc = pango_font_description_from_string ("Cantarell 11");
#endif

  fontmap = get_font_map_with_cantarell ();
  context = pango_font_map_create_context (fontmap);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_absolute (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;

#ifdef HAVE_CARBON
  desc = pango_font_description_from_string ("Helvetica 11");
#else
  desc = pango_font_description_from_string ("Cantarell 11");
#endif

  pango_font_description_set_absolute_size (desc, 11 * 1024.0);

  fontmap = get_font_map_with_cantarell ();
  context = pango_font_map_create_context (fontmap);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe_with_absolute_size (font);

  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_variations (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;

#ifdef HAVE_CARBON
  desc = pango_font_description_from_string ("Helvetica 11 @wght=444");
#else
  desc = pango_font_description_from_string ("Cantarell 11 @wght=444");
#endif

  fontmap = get_font_map_with_cantarell ();
  context = pango_font_map_create_context (fontmap);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_small_caps (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;
  hb_feature_t features[32];
  unsigned int num = 0;

  fontmap = pango_cairo_font_map_new ();
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0 ||
      strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    {
      pango_test_incomplete_printf ("Small Caps support needs to be added to %s",
                                pango_type_name (pango_object_get_type_of (fontmap)));
      pango_object_unref (fontmap);
      return;
    }

  context = pango_font_map_create_context (fontmap);

  desc = pango_font_description_from_string ("Cantarell Small-Caps 11");
  pango_assert_true (pango_font_description_get_variant (desc) == PANGO_VARIANT_SMALL_CAPS);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  num = 0;
  pango_font_get_features (font, features, PB_N_ELEMENTS (features), &num);
  pango_assert_true (num == 1);
  pango_assert_true (features[0].tag == HB_TAG ('s', 'm', 'c', 'p'));
  pango_assert_true (features[0].value == 1);
  pango_assert_true (pango_font_description_get_variant (desc2) == PANGO_VARIANT_SMALL_CAPS);
  pango_assert_false (pango_font_description_equal (desc2, desc));

  pango_font_description_set_features_static (desc, "smcp=1");
  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_all_small_caps (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;
  hb_feature_t features[32];
  unsigned int num = 0;

  fontmap = pango_cairo_font_map_new ();
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0 ||
      strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    {
      pango_test_incomplete_printf ("Small Caps support needs to be added to %s",
                                pango_type_name (pango_object_get_type_of (fontmap)));
      pango_object_unref (fontmap);
      return;
    }

  context = pango_font_map_create_context (fontmap);

  desc = pango_font_description_from_string ("Cantarell All-Small-Caps 11");
  pango_assert_true (pango_font_description_get_variant (desc) == PANGO_VARIANT_ALL_SMALL_CAPS);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  num = 0;
  pango_font_get_features (font, features, PB_N_ELEMENTS (features), &num);
  pango_assert_true (num == 2);
  pango_assert_true (features[0].tag == HB_TAG ('s', 'm', 'c', 'p'));
  pango_assert_true (features[0].value == 1);
  pango_assert_true (features[1].tag == HB_TAG ('c', '2', 's', 'c'));
  pango_assert_true (features[1].value == 1);
  pango_assert_true (pango_font_description_get_variant (desc2) == PANGO_VARIANT_ALL_SMALL_CAPS);
  pango_assert_false (pango_font_description_equal (desc2, desc));

  pango_font_description_set_features_static (desc, "smcp=1,c2sc=1");
  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_unicase (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;
  hb_feature_t features[32];
  unsigned int num = 0;

  fontmap = pango_cairo_font_map_new ();
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0 ||
      strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoWin32FontMap") == 0)
    {
      pango_test_incomplete_printf ("Small Caps support needs to be added to %s",
                                pango_type_name (pango_object_get_type_of (fontmap)));
      pango_object_unref (fontmap);
      return;
    }

  context = pango_font_map_create_context (fontmap);

  desc = pango_font_description_from_string ("Cantarell Unicase 11");
  pango_assert_true (pango_font_description_get_variant (desc) == PANGO_VARIANT_UNICASE);

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  num = 0;
  pango_font_get_features (font, features, PB_N_ELEMENTS (features), &num);
  pango_assert_true (num == 1);
  pango_assert_true (features[0].tag == HB_TAG ('u', 'n', 'i', 'c'));
  pango_assert_true (features[0].value == 1);
  pango_assert_true (pango_font_description_get_variant (desc2) == PANGO_VARIANT_UNICASE);
  pango_assert_false (pango_font_description_equal (desc2, desc));

  pango_font_description_set_features_static (desc, "unic=1");
  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_roundtrip_emoji (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc, *desc2;
  PangoFont *font;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);

  /* This is how pango_itemize creates the emoji font desc */
  desc = pango_font_description_from_string ("Cantarell 11");
  pango_font_description_set_family_static (desc, "emoji");

  font = pango_context_load_font (context, desc);
  desc2 = pango_font_describe (font);

  /* We can't expect the family name to match, since we go in with
   * a generic family
   */
  pango_font_description_unset_fields (desc, PANGO_FONT_MASK_FAMILY);
  pango_font_description_unset_fields (desc2, PANGO_FONT_MASK_FAMILY);
  pango_assert_true (pango_font_description_equal (desc2, desc));

  pango_font_description_free (desc2);
  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_font_models (void)
{
  PangoFontMap *map = pango_cairo_font_map_new ();
  bool monospace_found = false;
  int n_families = 0;
  int n_variable_families = 0;
  int n_monospace_families = 0;
  PangoFontFamily **families;
  int n_listed;

  pango_font_map_list_families (map, &families, &n_listed);

  for (int i = 0; i < n_listed; i++)
    {
      PangoObject *obj = (PangoObject *) families[i];
      PangoFontFace **faces;
      int n_faces;

      pango_assert_true (PANGO_IS_FONT_FAMILY (obj));

      if (pb_ascii_strcasecmp (pango_font_family_get_name (PANGO_FONT_FAMILY (obj)), "monospace") == 0)
        {
          pango_assert_true (pango_font_family_is_monospace (PANGO_FONT_FAMILY (obj)));
        }

      n_families++;

      if (pango_font_family_is_variable (PANGO_FONT_FAMILY (obj)))
        n_variable_families++;

      if (pango_font_family_is_monospace (PANGO_FONT_FAMILY (obj)))
        n_monospace_families++;

      pango_font_family_list_faces (PANGO_FONT_FAMILY (obj), &faces, &n_faces);

      for (int j = 0; j < n_faces; j++)
        {
          PangoObject *obj2 = (PangoObject *) faces[j];
          int *sizes;
          int n_sizes;

          pango_assert_true (PANGO_IS_FONT_FACE (obj2));

          pango_assert_true (pango_font_face_get_family (PANGO_FONT_FACE (obj2)) == (PangoFontFamily *)obj);

          pango_font_face_list_sizes (PANGO_FONT_FACE (obj2), &sizes, &n_sizes);
          pango_assert_true ((sizes == NULL) == (n_sizes == 0));
          pb_free (sizes);

          if (pango_font_family_is_monospace (PANGO_FONT_FAMILY (obj)))
            {
              if (pango_font_face_is_synthesized (PANGO_FONT_FACE (obj2)))
                {
                  monospace_found = true;
                }
            }

        }

      pb_free (faces);
    }

  pango_assert_true (monospace_found);

  if (pango_test_verbose ())
    {
      pango_test_message ("# %d font families, %d monospace, %d variable",
                      n_families, n_monospace_families, n_variable_families);

      for (int i = 0; i < n_listed; i++)
        pango_test_message ("%s", pango_font_family_get_name (families[i]));
    }

  pb_free (families);
  pango_object_unref (map);
}

static void
test_glyph_extents (void)
{
  PangoRectangle ink, logical;

  pango_font_get_glyph_extents (NULL, 0, &ink, &logical);
  pango_assert_cmpint (ink.height, ==, (PANGO_UNKNOWN_GLYPH_HEIGHT - 2) * PANGO_SCALE);
  pango_assert_cmpint (ink.width, ==, (PANGO_UNKNOWN_GLYPH_WIDTH - 2) * PANGO_SCALE);
  pango_assert_cmpint (logical.height, ==, PANGO_UNKNOWN_GLYPH_HEIGHT * PANGO_SCALE);
  pango_assert_cmpint (logical.width, ==, PANGO_UNKNOWN_GLYPH_WIDTH * PANGO_SCALE);
}

static void
test_font_metrics (void)
{
  PangoFontMetrics *metrics;

  metrics = pango_font_get_metrics (NULL, NULL);

  pango_assert_cmpint (metrics->approximate_char_width, ==, PANGO_SCALE * PANGO_UNKNOWN_GLYPH_WIDTH);
  pango_assert_cmpint (metrics->approximate_digit_width, ==, PANGO_SCALE * PANGO_UNKNOWN_GLYPH_WIDTH);

  pango_font_metrics_unref (metrics);
}

static void
test_to_filename (void)
{
  PangoFontDescription *desc;
  char *str;

  desc = pango_font_description_from_string ("Futura Medium Italic 14");
  str = pango_font_description_to_filename (desc);

  pango_assert_nonnull (strstr (str, "futura"));
  pango_assert_nonnull (strstr (str, "medium"));
  pango_assert_nonnull (strstr (str, "italic"));

  pb_free (str);

  pango_font_description_free (desc);
}

static void
test_set_gravity (void)
{
  PangoFontDescription *desc;

  desc = pango_font_description_from_string ("Futura Medium Italic 14");
  pango_font_description_set_gravity (desc, PANGO_GRAVITY_SOUTH);
  pango_assert_true (pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_GRAVITY);

  pango_font_description_set_gravity (desc, PANGO_GRAVITY_AUTO);
  pango_assert_false (pango_font_description_get_set_fields (desc) & PANGO_FONT_MASK_GRAVITY);

  pango_font_description_free (desc);
}

static void
test_match (void)
{
  PangoFontDescription *desc;
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;

  desc = pango_font_description_from_string ("Futura Medium Italic 14");
  desc1 = pango_font_description_from_string ("Futura Bold 16");
  pango_font_description_set_style (desc1, PANGO_STYLE_OBLIQUE);
  desc2 = pango_font_description_from_string ("Futura Medium 16");
  pango_font_description_set_style (desc2, PANGO_STYLE_ITALIC);

  pango_assert_true (pango_font_description_better_match (desc, desc1, desc2));

  pango_font_description_free (desc);
  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
}

static void
test_stretch_vs_width (void)
{
  PangoFontDescription *desc1;
  PangoFontDescription *desc2;

  desc1 = pango_font_description_from_string ("Futura Italic Semi-Expanded 14");
  desc2 = pango_font_description_from_string ("Futura Bold width=1200 16");

  pango_assert_true (pango_font_description_get_set_fields (desc1) & PANGO_FONT_MASK_STRETCH);
  pango_assert_true (pango_font_description_get_stretch (desc1) == PANGO_STRETCH_SEMI_EXPANDED);
  pango_assert_true (pango_font_description_get_width (desc1) == PANGO_WIDTH_SEMI_EXPANDED);

  pango_assert_true (pango_font_description_get_set_fields (desc2) & PANGO_FONT_MASK_STRETCH);
  pango_assert_true (pango_font_description_get_stretch (desc2) == PANGO_STRETCH_EXPANDED);
  pango_assert_true (pango_font_description_get_width (desc2) == 1200);

  pango_font_description_free (desc1);
  pango_font_description_free (desc2);
}

static void
test_font_scale (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoFont *scaled_font;
  PangoFontDescription *scaled_desc;
  char *str;
  cairo_font_options_t *options;
  cairo_scaled_font_t *sf;
  cairo_font_options_t *options2;

  fontmap = get_font_map_with_cantarell ();

  context = pango_font_map_create_context (fontmap);

  options = cairo_font_options_create ();
  cairo_font_options_set_antialias (options, CAIRO_ANTIALIAS_NONE);
  cairo_font_options_set_hint_style (options, CAIRO_HINT_STYLE_FULL);
  cairo_font_options_set_hint_metrics (options, CAIRO_HINT_METRICS_ON);

  pango_cairo_context_set_font_options (context, options);

  desc = pango_font_description_from_string ("Cantarell 11");

  font = pango_font_map_load_font (fontmap, context, desc);

  if (strcmp (pango_font_family_get_name (pango_font_face_get_family (pango_font_get_face (font))), "Cantarell") != 0)
    {
      pango_test_skip ("Fontmap has no Cantarell");

      pango_font_description_free (desc);
      cairo_font_options_destroy (options);
      pango_object_unref (context);
      pango_object_unref (fontmap);

      return;
    }

  scaled_font = pango_font_map_reload_font (fontmap, font, 1.5, NULL, NULL);

  pango_assert_true (scaled_font != font);

  scaled_desc = pango_font_describe_with_absolute_size (scaled_font);

  /* FIXME there are rounding errors in the win32 font map code, so we have
   * to compare the sizes with some slop
   */
  pango_assert_cmpfloat_with_epsilon (16.5 * 96.0 / 72.0, pango_font_description_get_size (scaled_desc) / (double) PANGO_SCALE, 0.005);

  pango_font_description_set_size (scaled_desc, 16.5 * 1024);

  str = pango_font_description_to_string (scaled_desc);

  pango_assert_cmpstr (str, ==, "Cantarell 16.5");

  /* check that we also preserve font options */
  options2 = cairo_font_options_create ();
  sf = pango_cairo_font_get_scaled_font (PANGO_CAIRO_FONT (scaled_font));
  cairo_scaled_font_get_font_options (sf, options2);
  pango_assert_true (cairo_font_options_equal (options, options2));

  pango_object_unref (scaled_font);
  pango_font_description_free (scaled_desc);
  pb_free (str);

  /* Try again, this time with different font options */

  cairo_font_options_set_hint_style (options, CAIRO_HINT_STYLE_NONE);
  cairo_font_options_set_hint_metrics (options, CAIRO_HINT_METRICS_OFF);

  pango_cairo_context_set_font_options (context, options);

  scaled_font = pango_font_map_reload_font (fontmap, font, 1, context, NULL);

  pango_assert_true (scaled_font != font);

  scaled_desc = pango_font_describe (scaled_font);
  str = pango_font_description_to_string (scaled_desc);
  pango_assert_cmpstr (str, ==, "Cantarell 11");

  sf = pango_cairo_font_get_scaled_font (PANGO_CAIRO_FONT (scaled_font));
  cairo_scaled_font_get_font_options (sf, options2);
  pango_assert_true (cairo_font_options_equal (options, options2));

  cairo_font_options_destroy (options);
  cairo_font_options_destroy (options2);

  pango_object_unref (scaled_font);
  pango_font_description_free (scaled_desc);
  pb_free (str);

  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_font_scale_variations (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoFont *scaled_font;
  PangoFontDescription *scaled_desc;
  char *str;
  cairo_font_options_t *options;

  fontmap = get_font_map_with_cantarell ();

  context = pango_font_map_create_context (fontmap);

  options = cairo_font_options_create ();
  cairo_font_options_set_antialias (options, CAIRO_ANTIALIAS_NONE);
  cairo_font_options_set_hint_style (options, CAIRO_HINT_STYLE_FULL);
  cairo_font_options_set_hint_metrics (options, CAIRO_HINT_METRICS_ON);

  pango_cairo_context_set_font_options (context, options);

  desc = pango_font_description_from_string ("Cantarell 11");

  font = pango_font_map_load_font (fontmap, context, desc);

  if (strcmp (pango_font_family_get_name (pango_font_face_get_family (pango_font_get_face (font))), "Cantarell") != 0)
    {
      pango_test_skip ("Fontmap has no Cantarell");

      pango_font_description_free (desc);
      cairo_font_options_destroy (options);
      pango_object_unref (context);
      pango_object_unref (fontmap);

      return;
    }

  scaled_font = pango_font_map_reload_font (fontmap, font, 1, NULL, "wght=666");

  scaled_desc = pango_font_describe (scaled_font);
  str = pango_font_description_to_string (scaled_desc);
  pango_assert_cmpstr (str, ==, "Cantarell 11 @wght=666");

  pango_object_unref (scaled_font);
  pango_font_description_free (scaled_desc);
  pb_free (str);

  pango_object_unref (font);
  pango_font_description_free (desc);
  cairo_font_options_destroy (options);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_font_custom (void)
{
  PangoFontMap *fontmap;
  char *path;
  PangoError *error = NULL;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoFontFace *face;
  const char *name;
  int n_families_before, n_families_after;

  fontmap = pango_cairo_font_map_new ();

  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") == 0)
    {
      pango_test_incomplete_printf ("%s does not support adding custom fonts",
                                pango_type_name (pango_object_get_type_of (fontmap)));
      return;
    }

  context = pango_font_map_create_context (fontmap);

  desc = pango_font_description_from_string ("Sans 11");

  font = pango_font_map_load_font (fontmap, context, desc);
  face = pango_font_get_face (font);

  path = pango_test_build_filename (PANGO_TEST_DIST, "fonts", "Cantarell-VF.otf", NULL);
  if (pango_test_verbose ())
    pango_test_message ("adding %s to font map", path);
  pango_font_map_add_font_file (fontmap, path, &error);
  pango_assert_no_error (error);

  /* Adding a font should not affect existing fonts *and* their faces */
  pango_assert_true (pango_font_get_face (font) == face);

  pango_object_unref (font);
  pango_font_description_free (desc);

  /* Check that we get the added font */
  desc = pango_font_description_from_string ("Cantarell 11");
  font = pango_font_map_load_font (fontmap, context, desc);

  pango_assert_true (font != NULL);

  name = pango_font_family_get_name (pango_font_face_get_family (pango_font_get_face (font)));

  pango_assert_cmpstr (name, ==, "Cantarell");

  /* Check that we got our Cantarell, not the system one.
   * FIXME: do a similar check for dwrite
   */
#ifdef HAVE_FREETYPE
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoFcFontMap") == 0)
    {
      FcPattern *pattern;
      const char *filename;

      pattern = pango_fc_font_get_pattern (PANGO_FC_FONT (font));
      if (FcPatternGetString (pattern, FC_FILE, 0, (FcChar8 **)&filename) != FcResultMatch)
        filename = "tough luck";

      pango_assert_cmpstr (filename, ==, path);
    }
#endif

  pango_object_unref (font);
  pango_font_description_free (desc);
  pango_object_unref (context);

  /* Add the font again, check that nothing changed */
  pango_font_map_list_families (fontmap, NULL, &n_families_before);
  pango_font_map_add_font_file (fontmap, path, &error);
  pango_assert_no_error (error);
  pango_font_map_list_families (fontmap, NULL, &n_families_after);
  pango_assert_cmpint (n_families_before, ==, n_families_after);

  pb_free (path);

  pango_object_unref (fontmap);
}

static void
test_font_lifecycle (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoFontFace *face1, *face2;
  hb_font_t *hb_font1, *hb_font2;

  fontmap = pango_cairo_font_map_new ();

  context = pango_font_map_create_context (fontmap);
  desc = pango_font_description_from_string ("Sans 11");

  font = pango_font_map_load_font (fontmap, context, desc);
  pango_assert_nonnull (font);

  face1 = pango_font_get_face (font);
  pango_assert_nonnull (face1);
  hb_font1 = pango_font_get_hb_font (font);

  pango_font_description_free (desc);
  pango_object_unref (context);
  pango_object_unref (fontmap);

  face2 = pango_font_get_face (font);
  if (face2)
    {
      pango_assert_true (face2 == face1);
      pango_assert_true (PANGO_IS_FONT_FACE (face2));
    }
  hb_font2 = pango_font_get_hb_font (font);

  pango_assert_true (hb_font_get_face (hb_font1) == hb_font_get_face (hb_font2));

  pango_object_unref (font);
}

int
main (int argc, char *argv[])
{
  setlocale (LC_ALL, "");

  pango_test_init (&argc, &argv);
  pango_test_set_nonfatal_assertions ();

  pango_test_add_func ("/pango/font/metrics", test_metrics);
  pango_test_add_func ("/pango/fontdescription/parse", test_parse);
  pango_test_add_func ("/pango/fontdescription/roundtrip", test_roundtrip);
  pango_test_add_func ("/pango/fontdescription/variations", test_variations);
  pango_test_add_func ("/pango/fontdescription/empty-variations", test_empty_variations);
  pango_test_add_func ("/pango/fontdescription/features", test_features);
  pango_test_add_func ("/pango/fontdescription/features-and-variations", test_features_and_variations);
  pango_test_add_func ("/pango/fontdescription/empty-features", test_empty_features);
  pango_test_add_func ("/pango/fontdescription/features-serialization", test_features_serialization);
  pango_test_add_func ("/pango/fontdescription/to-filename", test_to_filename);
  pango_test_add_func ("/pango/fontdescription/set-gravity", test_set_gravity);
  pango_test_add_func ("/pango/fontdescription/match", test_match);
  pango_test_add_func ("/pango/fontdescription/stretch-vs-width", test_stretch_vs_width);
  pango_test_add_func ("/pango/font/extents", test_extents);
  pango_test_add_func ("/pango/font/enumerate", test_enumerate);
  pango_test_add_func ("/pango/font/roundtrip/plain", test_roundtrip_plain);
  pango_test_add_func ("/pango/font/roundtrip/absolute", test_roundtrip_absolute);
  pango_test_add_func ("/pango/font/roundtrip/variations", test_roundtrip_variations);
  pango_test_add_func ("/pango/font/roundtrip/small-caps", test_roundtrip_small_caps);
  pango_test_add_func ("/pango/font/roundtrip/all-small-caps", test_roundtrip_all_small_caps);
  pango_test_add_func ("/pango/font/roundtrip/unicase", test_roundtrip_unicase);
  pango_test_add_func ("/pango/font/roundtrip/emoji", test_roundtrip_emoji);
  pango_test_add_func ("/pango/font/models", test_font_models);
  pango_test_add_func ("/pango/font/glyph-extents", test_glyph_extents);
  pango_test_add_func ("/pango/font/font-metrics", test_font_metrics);
  pango_test_add_func ("/pango/font/scale-font/plain", test_font_scale);
  pango_test_add_func ("/pango/font/scale-font/variations", test_font_scale_variations);
  pango_test_add_func ("/pango/font/custom", test_font_custom);
  pango_test_add_func ("/pango/font/features-and-variants", test_features_and_variants);
  pango_test_add_func ("/pango/font/features-and-variants2", test_features_and_variants2);
  pango_test_add_func ("/pango/font/lifecycle", test_font_lifecycle);

  return pango_test_run ();
}
