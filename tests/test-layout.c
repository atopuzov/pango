/* Pango
 * test-layout.c: Test Pango Layout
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

#ifndef _WIN32
#include <unistd.h>
#endif

#include <pango/pangocairo.h>
#include <pango/pangocairo-fc.h>
#include <pango/pangofc-fontmap.h>
#include "test-common.h"

static char *opt_fonts = NULL;

static PangoFontMap *
generate_font_map (void)
{
  FcConfig *config;
  PangoFontMap *map;
  char *path;
  size_t len;
  char *conf;

  map = pango_object_new (PANGO_TYPE_CAIRO_FC_FONT_MAP);

  config = FcConfigCreate ();

  path = pb_build_filename (opt_fonts, "fonts.conf", NULL);
  pango_test_get_file_contents (path, &conf, &len, NULL);

  if (!FcConfigParseAndLoadFromMemory (config, (const FcChar8 *) conf, true))
    pb_error ("Failed to parse fontconfig configuration");

  pb_free (conf);
  pb_free (path);

  FcConfigAppFontAddDir (config, (const FcChar8 *) opt_fonts);
  pango_fc_font_map_set_config (PANGO_FC_FONT_MAP (map), config);
  FcConfigDestroy (config);

  return map;
}

/* Remove the lines that match this regular expression (multi-line mode):
 * ^ *"unsafe-to-(break|concat)" : true,\n */
static hb_blob_t *
strip_shape_flags (hb_blob_t *bytes)
{
  const char *data;
  unsigned int size;
  PbString *filtered;
  unsigned int pos = 0;
  char *result;

  pango_assert_true (bytes != NULL);

  data = hb_blob_get_data (bytes, &size);
  filtered = pb_string_sized_new (size);

  while (pos < size)
    {
      const char *line = data + pos;
      const char *eol = memchr (line, '\n', size - pos);
      unsigned int line_len = eol ? (unsigned int) (eol - line) + 1 : size - pos;
      unsigned int k = 0;
      bool drop = false;

      /* The line must end with a newline, to match the regular expression. */
      if (eol)
        {
          static const char tail[] = "\" : true,\n";

          while (k < line_len && line[k] == ' ')
            k++;
          if (line_len - k > sizeof tail - 1 &&
              memcmp (line + line_len - (sizeof tail - 1), tail, sizeof tail - 1) == 0)
            {
              unsigned int name_len = line_len - k - (sizeof tail - 1);
              const char *name = line + k;

              drop = (name_len == strlen ("\"unsafe-to-break") &&
                      memcmp (name, "\"unsafe-to-break", name_len) == 0) ||
                     (name_len == strlen ("\"unsafe-to-concat") &&
                      memcmp (name, "\"unsafe-to-concat", name_len) == 0);
            }
        }

      if (!drop)
        pb_string_append_len (filtered, line, line_len);
      pos += line_len;
    }

  result = pb_string_free (filtered, false);

  return hb_blob_create (result, strlen (result), HB_MEMORY_MODE_WRITABLE, result, pb_free);
}

static void
test_layout (const void * d)
{
  hb_blob_t *filtered_orig;
  hb_blob_t *filtered_bytes;
  const char *filename = d;
  PangoFontMap *fontmap;
  PangoError *error = NULL;
  char *diff;
  hb_blob_t *bytes;
  char *contents;
  size_t length;
  hb_blob_t *orig;
  PangoContext *context;
  PangoLayout *layout;

  fontmap = generate_font_map ();
  if (!PANGO_IS_FC_FONT_MAP (fontmap))
    {
      pango_test_skip ("Not an fc fontmap. Skipping...");
      pango_object_unref (fontmap);
      return;
    }

  char *old_locale = pb_strdup (setlocale (LC_ALL, NULL));
  setlocale (LC_ALL, "en_US.UTF-8");
  if (strstr (setlocale (LC_ALL, NULL), "en_US") == NULL)
    {
      char *msg = pb_strdup_printf ("Locale en_US.UTF-8 not available, skipping layout %s", filename);
      pango_test_skip (msg);
      pb_free (msg);
      pb_free (old_locale);
      pango_object_unref (fontmap);
      return;
    }

#ifdef __EMSCRIPTEN__
  /* The C library of emscripten has no en_US locale: set the language. */
  pango_language_set_default ("en-us");
#endif

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);
  orig = hb_blob_create (contents, length, HB_MEMORY_MODE_WRITABLE, contents, pb_free);

  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_deserialize (context, orig, PANGO_LAYOUT_DESERIALIZE_CONTEXT, &error);
  pango_assert_no_error (error);

  bytes = pango_layout_serialize (layout, PANGO_LAYOUT_SERIALIZE_CONTEXT | PANGO_LAYOUT_SERIALIZE_OUTPUT);

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);

  filtered_orig = strip_shape_flags (orig);
  filtered_bytes = strip_shape_flags (bytes);
  diff = diff_bytes (filtered_orig, filtered_bytes, &error);
  pango_assert_no_error (error);

  hb_blob_destroy (filtered_bytes);
  hb_blob_destroy (filtered_orig);
  hb_blob_destroy (bytes);
  hb_blob_destroy (orig);

#ifdef __EMSCRIPTEN__
  pango_language_set_default (NULL);
#endif
  setlocale (LC_ALL, old_locale);
  pb_free (old_locale);

  if (diff && diff[0])
    {
      char **lines = pb_strsplit (diff, "\n", -1);
      const char *line;
      int i = 0;

      pango_test_message ("Contents don't match expected contents");

      for (line = lines[0]; line != NULL; line = lines[++i])
        pango_test_message ("%s", line);

      pango_test_fail ();
      pb_strfreev (lines);
    }

  pb_free (diff);
}

static void
generate_expected_output (const char *path)
{
  PangoFontMap *fontmap;
  char *contents;
  size_t length;
  PangoError *error = NULL;
  hb_blob_t *orig;
  hb_blob_t *bytes;
  PangoContext *context;
  PangoLayout *layout;

  fontmap = generate_font_map ();

  pango_test_get_file_contents (path, &contents, &length, &error);
  pango_assert_no_error (error);
  orig = hb_blob_create (contents, length, HB_MEMORY_MODE_WRITABLE, contents, pb_free);
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_deserialize (context, orig, PANGO_LAYOUT_DESERIALIZE_CONTEXT, &error);
  pango_assert_no_error (error);

  bytes = pango_layout_serialize (layout, PANGO_LAYOUT_SERIALIZE_CONTEXT | PANGO_LAYOUT_SERIALIZE_OUTPUT);

  pango_object_unref (layout);
  pango_object_unref (context);

  pb_print ("%s", (const char *)hb_blob_get_data (bytes, NULL));

  hb_blob_destroy (bytes);
  hb_blob_destroy (orig);
  pango_object_unref (fontmap);
}

int
main (int argc, char *argv[])
{
  int result = 0;
  char **names;
  PangoError *error = NULL;
  const char *name;
  char *path;
  PangoTestOption entries[] = {
    { "fonts", PANGO_TEST_OPT_STRING, &opt_fonts, "Fonts to use" },
    { NULL, PANGO_TEST_OPT_BOOL, NULL, NULL },
  };

  setlocale (LC_ALL, "");
  pango_test_parse_options (&argc, &argv, entries);

  /* allow to easily generate expected output for new test cases */
  if (argc > 1 && argv[1][0] != '-')
    {
      generate_expected_output (argv[1]);
      return 0;
    }

  pango_test_init (&argc, &argv);

  if (!opt_fonts)
    opt_fonts = pango_test_build_filename (PANGO_TEST_DIST, "fonts", NULL);

  path = pango_test_build_filename (PANGO_TEST_DIST, "layouts", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);
  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      if ((strlen (name) < 7 || strcmp (name + strlen (name) - 7, ".layout") != 0))
        continue;

      path = pb_strdup_printf ("/layout/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "layouts", name, NULL),
                                 test_layout, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  result = pango_test_run ();

  pb_free (opt_fonts);

  return result;
}
