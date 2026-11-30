/* Pango
 *
 * Copyright (C) 2021 Matthias Clasen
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
#include <pango/pangocairo.h>
#include "test-error.h"
#include <pango/pangocairo-fc.h>

static PangoFontMap *generate_font_map (void);

static void
test_serialize_attr_list (void)
{
  const char *valid[] = {
    "5 16 style italic",
    "    5     16     style      italic     ",
    "0 -1 language    de    ",
    "0 1 family    Times",
    "0 1 family    \"Times\"    ",
    "0 1 family    \"Times\\n\\\"New\\\" Roman\"    ",
    "0 1 family    Times    ",
    "0 10 foreground red, 5 15 weight bold, 0 200 font-desc \"Sans Small-Caps 10\"",
    "0 10 foreground red\n5 15 weight bold\n0 200 font-desc \"Sans Small-Caps 10\"",
    "  0   10   fallback  false,\n 5 15 weight semilight\n\n \n \n",
    "0 100 font-desc \"Cantarell, Sans, Italic Ultra-Light 64\", 10 11 weight 100",
    "0 -1 size 10",
    "0 1 weight 700, 2 4 weight book",
    "0 200 rise 100\n5 15 family Times\n10 11 size 10240\n11 100 fallback 0\n30 60 stretch 2\n",
    "weight bold",
    "font-features \"tnum=1,sinf\"",
    "0 -1 word 1",
    "",
  };
  const char *roundtripped[] = {
    "5 16 style italic",
    "5 16 style italic",
    "0 4294967295 language de",
    "0 1 family \"Times\"",
    "0 1 family \"Times\"",
    "0 1 family \"Times\\n\\\"New\\\" Roman\"",
    "0 1 family \"Times    \"",
    "0 10 foreground #ffff00000000\n5 15 weight bold\n0 200 font-desc \"Sans Small-Caps 10\"",
    "0 10 foreground #ffff00000000\n5 15 weight bold\n0 200 font-desc \"Sans Small-Caps 10\"",
    "0 10 fallback false\n5 15 weight semilight",
    "0 100 font-desc \"Cantarell,Sans Ultra-Light Italic 64\"\n10 11 weight thin",
    "0 4294967295 size 10",
    "0 1 weight bold\n2 4 weight book",
    "0 200 rise 100\n5 15 family \"Times\"\n10 11 size 10240\n11 100 fallback false\n30 60 stretch condensed",
    "0 4294967295 weight bold",
    "0 4294967295 font-features \"tnum=1,sinf\"",
    "0 4294967295 word 1",
    "",
  };
  const char *invalid[] = {
    "not an attr list",
    "0 -1 FOREGROUND xyz",
    ",,bla.wewq",
    " 0 10 font-desc aCantarell 11\"",
  };

  for (int i = 0; i < PB_N_ELEMENTS (valid); i++)
    {
      PangoAttrList *attrs;
      char *str;

      attrs = pango_attr_list_from_string (valid[i]);
      pango_assert_nonnull (attrs);
      str = pango_attr_list_to_string (attrs);
      pango_assert_cmpstr (str, ==, roundtripped[i]);
      pb_free (str);
      pango_attr_list_unref (attrs);
    }

  for (int i = 0; i < PB_N_ELEMENTS (invalid); i++)
    {
      PangoAttrList *attrs;

      attrs = pango_attr_list_from_string (invalid[i]);
      pango_assert_null (attrs);
    }
}

static void
test_serialize_tab_array (void)
{
  const char *valid[] = {
    "0 10 100 200 400",
    "0px 10px 100px 200px 400px",
    "  0    10   ",
    "20 10",
    "left:10px right:20px center:30px decimal:40px",
    "decimal:10240:94",
    ""
  };
  const char *roundtripped[] = {
    "0\n10\n100\n200\n400",
    "0px\n10px\n100px\n200px\n400px",
    "0\n10",
    "20\n10",
    "10px\nright:20px\ncenter:30px\ndecimal:40px",
    "decimal:10240:94",
    ""
  };
  const char *invalid[] = {
    "not a tabarray",
    "-10:-20",
    "10ps 20pu",
    "10, 20",
    "10 20px 30",
  };

  for (int i = 0; i < PB_N_ELEMENTS (valid); i++)
    {
      PangoTabArray *tabs;
      char *str;

      tabs = pango_tab_array_from_string (valid[i]);
      pango_assert_nonnull (tabs);
      str = pango_tab_array_to_string (tabs);
      pango_assert_cmpstr (str, ==, roundtripped[i]);
      pb_free (str);
      pango_tab_array_free (tabs);
    }

  for (int i = 0; i < PB_N_ELEMENTS (invalid); i++)
    {
      PangoTabArray *tabs;

      tabs = pango_tab_array_from_string (invalid[i]);
      pango_assert_null (tabs);
    }
}

static void
test_serialize_font (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontDescription *desc;
  PangoFont *font;
  PangoFont *font2;
  hb_blob_t *bytes;
  hb_blob_t *bytes2;
  PangoError *error = NULL;
  const char *expected =
    "{\n"
    "  \"description\" : \"Cantarell 20 @wght=600\",\n"
    "  \"checksum\" : \"5bcb6ee14ee9d210b2e91d643de1fe456e9d1aea770983fdb05951545efebbe2\",\n"
    "  \"variations\" : {\n"
    "    \"wght\" : 5583\n"
    "  },\n"
    "  \"matrix\" : [\n"
    "    1,\n"
    "    -0,\n"
    "    -0,\n"
    "    1,\n"
    "    0,\n"
    "    0\n"
    "  ]\n"
    "}";

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);
  desc = pango_font_description_from_string ("Cantarell Italic 20 @wght=600");
  font = pango_context_load_font (context, desc);

  bytes = pango_font_serialize (font);
  pango_assert_cmpstr (hb_blob_get_data (bytes, NULL), ==, expected);

  font2 = pango_font_deserialize (context, bytes, &error);
  pango_assert_no_error (error);
  pango_assert_nonnull (font2);

  bytes2 = pango_font_serialize (font2);
  {
    unsigned int len1, len2;
    const char *d1 = hb_blob_get_data (bytes, &len1);
    const char *d2 = hb_blob_get_data (bytes2, &len2);

    pango_assert_cmpuint (len1, ==, len2);
    pango_assert_cmpint (memcmp (d1, d2, len1), ==, 0);
  }

  pango_object_unref (font);
  pango_object_unref (font2);
  pango_font_description_free (desc);

  hb_blob_destroy (bytes);
  hb_blob_destroy (bytes2);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_serialize_layout_minimal (void)
{
  const char *test =
    "{\n"
    "  \"text\" : \"Almost nothing\"\n"
    "}\n";

  PangoFontMap *fontmap;
  PangoContext *context;
  hb_blob_t *bytes;
  PangoLayout *layout;
  PangoError *error = NULL;
  hb_blob_t *out_bytes;
  const char *str;

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);

  bytes = hb_blob_create (test, strlen (test) + 1, HB_MEMORY_MODE_READONLY, NULL, NULL);

  layout = pango_layout_deserialize (context, bytes, PANGO_LAYOUT_DESERIALIZE_DEFAULT, &error);
  pango_assert_no_error (error);
  pango_assert_true (PANGO_IS_LAYOUT (layout));
  pango_assert_cmpstr (pango_layout_get_text (layout), ==, "Almost nothing");
  pango_assert_null (pango_layout_get_attributes (layout));
  pango_assert_null (pango_layout_get_tabs (layout));
  pango_assert_null (pango_layout_get_font_description (layout));
  pango_assert_cmpint (pango_layout_get_alignment (layout), ==, PANGO_ALIGN_LEFT);
  pango_assert_cmpint (pango_layout_get_width (layout), ==, -1);

  out_bytes = pango_layout_serialize (layout, PANGO_LAYOUT_SERIALIZE_DEFAULT);
  str = hb_blob_get_data (out_bytes, NULL);

  pango_assert_cmpstr (str, ==, test);

  hb_blob_destroy (out_bytes);

  pango_object_unref (layout);
  hb_blob_destroy (bytes);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_serialize_layout_valid (void)
{
  const char *test =
    "{\n"
    "  \"text\" : \"Some fun with layouts!\",\n"
    "  \"attributes\" : [\n"
    "    {\n"
    "      \"end\" : 4,\n"
    "      \"type\" : \"foreground\",\n"
    "      \"value\" : \"#ffff00000000\"\n"
    "    },\n"
    "    {\n"
    "      \"start\" : 5,\n"
    "      \"end\" : 8,\n"
    "      \"type\" : \"foreground\",\n"
    "      \"value\" : \"#000080800000\"\n"
    "    },\n"
    "    {\n"
    "      \"start\" : 14,\n"
    "      \"type\" : \"foreground\",\n"
    "      \"value\" : \"#ffff0000ffff\"\n"
    "    }\n"
    "  ],\n"
    "  \"font\" : \"Sans Bold 32\",\n"
    "  \"tabs\" : {\n"
    "    \"positions-in-pixels\" : true,\n"
    "    \"positions\" : [\n"
    "      {\n"
    "        \"position\" : 0,\n"
    "        \"alignment\" : \"left\",\n"
    "        \"decimal-point\" : 0\n"
    "      },\n"
    "      {\n"
    "        \"position\" : 50,\n"
    "        \"alignment\" : \"center\",\n"
    "        \"decimal-point\" : 0\n"
    "      },\n"
    "      {\n"
    "        \"position\" : 100,\n"
    "        \"alignment\" : \"decimal\",\n"
    "        \"decimal-point\" : 94\n"
    "      }\n"
    "    ]\n"
    "  },\n"
    "  \"alignment\" : \"center\",\n"
    "  \"width\" : 350000,\n"
    "  \"line-spacing\" : 1.5\n"
    "}\n";

  PangoFontMap *fontmap;
  PangoContext *context;
  hb_blob_t *bytes;
  PangoLayout *layout;
  PangoTabArray *tabs;
  PangoError *error = NULL;
  hb_blob_t *out_bytes;
  char *s;

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);

  bytes = hb_blob_create (test, strlen (test) + 1, HB_MEMORY_MODE_READONLY, NULL, NULL);

  layout = pango_layout_deserialize (context, bytes, PANGO_LAYOUT_DESERIALIZE_DEFAULT, &error);
  pango_assert_no_error (error);
  pango_assert_true (PANGO_IS_LAYOUT (layout));
  pango_assert_cmpstr (pango_layout_get_text (layout), ==, "Some fun with layouts!");
  pango_assert_nonnull (pango_layout_get_attributes (layout));
  tabs = pango_layout_get_tabs (layout);
  pango_assert_nonnull (tabs);
  pango_tab_array_free (tabs);
  s = pango_font_description_to_string (pango_layout_get_font_description (layout));
  pango_assert_cmpstr (s, ==, "Sans Bold 32");
  pb_free (s);
  pango_assert_cmpint (pango_layout_get_alignment (layout), ==, PANGO_ALIGN_CENTER);
  pango_assert_cmpint (pango_layout_get_width (layout), ==, 350000);
  pango_assert_cmpfloat_with_epsilon (pango_layout_get_line_spacing (layout), 1.5, 0.0001);

  out_bytes = pango_layout_serialize (layout, PANGO_LAYOUT_SERIALIZE_DEFAULT);

  if (strcmp (hb_blob_get_data (out_bytes, NULL), hb_blob_get_data (bytes, NULL)) != 0)
    {
      pb_print ("expected:\n%s\ngot:\n%s\n",
               (char *)hb_blob_get_data (bytes, NULL),
               (char *)hb_blob_get_data (out_bytes, NULL));
    }

  pango_assert_cmpstr (hb_blob_get_data (out_bytes, NULL), ==, hb_blob_get_data (bytes, NULL));

  hb_blob_destroy (out_bytes);
  hb_blob_destroy (bytes);

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_serialize_layout_context (void)
{
  const char *test =
    "{\n"
    "  \"context\" : {\n"
    "    \"base-gravity\" : \"east\",\n"
    "    \"language\" : \"de-de\",\n"
    "    \"round-glyph-positions\" : false\n"
    "  },\n"
    "  \"text\" : \"Some fun with layouts!\"\n"
    "}\n";

  PangoFontMap *fontmap;
  PangoContext *context;
  hb_blob_t *bytes;
  PangoLayout *layout;
  PangoError *error = NULL;

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);

  bytes = hb_blob_create (test, strlen (test) + 1, HB_MEMORY_MODE_READONLY, NULL, NULL);

  layout = pango_layout_deserialize (context, bytes, PANGO_LAYOUT_DESERIALIZE_CONTEXT, &error);
  pango_assert_no_error (error);
  pango_assert_true (PANGO_IS_LAYOUT (layout));
  pango_assert_cmpstr (pango_layout_get_text (layout), ==, "Some fun with layouts!");

  pango_assert_cmpint (pango_context_get_base_gravity (context), ==, PANGO_GRAVITY_EAST);
  pango_assert_true (pango_context_get_language (context) == pango_language_from_string ("de-de"));
  pango_assert_false (pango_context_get_round_glyph_positions (context));

  pango_object_unref (layout);
  hb_blob_destroy (bytes);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_serialize_layout_invalid (void)
{
  struct {
    const char *json;
    int expected_error;
  } test[] = {
    {
      "{\n"
      "  \"attributes\" : [\n"
      "    {\n"
      "      \"type\" : \"caramba\"\n"
      "    }\n"
      "  ]\n"
      "}\n",
      PANGO_LAYOUT_DESERIALIZE_INVALID_VALUE
    },
    {
      "{\n"
      "  \"attributes\" : [\n"
      "    {\n"
      "      \"type\" : \"weight\"\n"
      "    }\n"
      "  ]\n"
      "}\n",
      PANGO_LAYOUT_DESERIALIZE_MISSING_VALUE
    },
    {
      "{\n"
      "  \"attributes\" : [\n"
      "    {\n"
      "      \"type\" : \"alignment\",\n"
      "      \"value\" : \"nonsense\"\n"
      "    }\n"
      "  ]\n"
      "}\n",
      PANGO_LAYOUT_DESERIALIZE_INVALID_VALUE
    },
    {
      "{\n"
      "  \"alignment\" : \"nonsense\"\n"
      "}\n",
      PANGO_LAYOUT_DESERIALIZE_INVALID_VALUE
    },
    {
      "{\n"
      "  \"attributes\" : {\n"
      "    \"name\" : \"This is wrong\"\n"
      "  }\n"
      "}\n",
      0,
    }
  };

  PangoFontMap *fontmap;
  PangoContext *context;

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);

  for (int i = 0; i < PB_N_ELEMENTS (test); i++)
    {
      hb_blob_t *bytes;
      PangoLayout *layout;
      PangoError *error = NULL;

       bytes = hb_blob_create (test[i].json, strlen (test[i].json) + 1, HB_MEMORY_MODE_READONLY, NULL, NULL);
       layout = pango_layout_deserialize (context, bytes, PANGO_LAYOUT_DESERIALIZE_DEFAULT, &error);
       pango_assert_null (layout);
       if (test[i].expected_error)
         pango_assert_error (error, PANGO_LAYOUT_DESERIALIZE_ERROR, test[i].expected_error);
       else
         pango_assert_nonnull (error);
       hb_blob_destroy (bytes);
       pango_clear_error (&error);
    }

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

/* Find a string in a buffer that has no terminating zero byte. */
static const char *
test_memstr (const char *data, size_t size, const char *needle)
{
  size_t n = strlen (needle);

  for (size_t i = 0; i + n <= size; i++)
    if (memcmp (data + i, needle, n) == 0)
      return data + i;

  return NULL;
}

static void
test_serialize_shape_flags (void)
{
  const char *text = "سلامسلام";
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *layout;
  PangoFontDescription *font;
  hb_blob_t *bytes;
  const char *data;
  unsigned int size;

  fontmap = generate_font_map ();
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_new (context);
  font = pango_font_description_from_string ("DejaVu Sans 12");

  pango_layout_set_font_description (layout, font);
  pango_layout_set_text (layout, text, -1);
  bytes = pango_layout_serialize (layout, PANGO_LAYOUT_SERIALIZE_OUTPUT);
  data = hb_blob_get_data (bytes, &size);
  pango_assert_nonnull (test_memstr (data, size, "\"unsafe-to-break\" : true"));
  pango_assert_nonnull (test_memstr (data, size, "\"unsafe-to-concat\" : true"));

  hb_blob_destroy (bytes);
  pango_font_description_free (font);
  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static PangoFontMap *
generate_font_map (void)
{
  char *dir;
  FcConfig *config;
  PangoFontMap *map;
  char *path;
  size_t len;
  char *conf;

  dir = pango_test_build_filename (PANGO_TEST_DIST, "fonts", NULL);

  map = pango_object_new (PANGO_TYPE_CAIRO_FC_FONT_MAP);

  config = FcConfigCreate ();

  path = pango_test_build_filename (PANGO_TEST_DIST, "fonts/fonts.conf", NULL);
  pango_test_get_file_contents (path, &conf, &len, NULL);

  if (!FcConfigParseAndLoadFromMemory (config, (const FcChar8 *) conf, true))
    pb_error ("Failed to parse fontconfig configuration");

  pb_free (conf);
  pb_free (path);

  FcConfigAppFontAddDir (config, (const FcChar8 *) dir);
  pango_fc_font_map_set_config (PANGO_FC_FONT_MAP (map), config);
  FcConfigDestroy (config);

  pb_free (dir);

  return map;
}

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/serialize/attr-list", test_serialize_attr_list);
  pango_test_add_func ("/serialize/tab-array", test_serialize_tab_array);
  pango_test_add_func ("/serialize/font", test_serialize_font);
  pango_test_add_func ("/serialize/layout/minimal", test_serialize_layout_minimal);
  pango_test_add_func ("/serialize/layout/valid", test_serialize_layout_valid);
  pango_test_add_func ("/serialize/layout/context", test_serialize_layout_context);
  pango_test_add_func ("/serialize/layout/invalid", test_serialize_layout_invalid);
  pango_test_add_func ("/serialize/layout/shape-flags", test_serialize_shape_flags);

  return pango_test_run ();
}
