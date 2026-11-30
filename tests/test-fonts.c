#include "pango-test.h"
#include <string.h>
#include <locale.h>

#include <pango/pango.h>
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

static bool
append_one (PangoFontset *fonts,
            PangoFont    *font,
            void *      data)
{
  PangoFontDescription *desc;
  PbString *str = data;
  char *s;

  desc = pango_font_describe (font);
  s = pango_font_description_to_string (desc);

  pb_string_append_printf (str, "%s\n", s);

  pb_free (s);
  pango_font_description_free (desc);

  return false;
}

static char *
list_fonts (PangoFontMap *fontmap, const char *contents)
{
  const char *p;
  char *s;
  PangoFontDescription *desc;
  PangoContext *context;
  PangoFontset *fonts;
  PbString *str;

  p = strchr (contents, '\n');
  if (p)
    s = pb_strndup (contents, p - contents);
  else
    s = pb_strdup (contents);

  desc = pango_font_description_from_string (s);

  context = pango_font_map_create_context (fontmap);
  fonts = pango_context_load_fontset (context, desc, pango_language_get_default ());

  str = pb_string_new (s);
  pb_string_append (str, "\n\n");

  pango_fontset_foreach (fonts, append_one, str);

  pango_object_unref (fonts);
  pango_object_unref (context);
  pango_font_description_free (desc);

  pb_free (s);

  return pb_string_free (str, false);
}

static void
test_fontset (const void * d)
{
  const char *filename = d;
  PangoFontMap *fontmap;
  PangoError *error = NULL;
  char *diff;
  hb_blob_t *bytes;
  char *contents;
  size_t length;
  char *s;
  hb_blob_t *orig;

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

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  s = list_fonts (fontmap, contents);

  orig = hb_blob_create (contents, length, HB_MEMORY_MODE_WRITABLE, contents, pb_free);
  bytes = hb_blob_create (s, strlen (s), HB_MEMORY_MODE_WRITABLE, s, pb_free);

  diff = diff_bytes (orig, bytes, &error);
  pango_assert_no_error (error);

  hb_blob_destroy (bytes);
  hb_blob_destroy (orig);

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
  pango_object_unref (fontmap);
}

static void
generate_expected_output (const char *path)
{
  PangoFontMap *fontmap;
  char *contents;
  size_t length;
  PangoError *error = NULL;
  char *s;

  fontmap = generate_font_map();

  pango_test_get_file_contents (path, &contents, &length, &error);
  pango_assert_no_error (error);

  s = list_fonts (fontmap, contents);

  pb_print ("%s", s);

  pb_free (s);
  pb_free (contents);
  pango_object_unref (fontmap);
}

int
main (int argc, char *argv[])
{
  int res = 0;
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

  path = pango_test_build_filename (PANGO_TEST_DIST, "fontsets", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);
  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      path = pb_strdup_printf ("/fontsets/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "fontsets", name, NULL),
                                 test_fontset, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  res = pango_test_run ();

  pb_free (opt_fonts);

  return res;
}
