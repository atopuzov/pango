#include <glib.h>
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

  path = g_build_filename (opt_fonts, "fonts.conf", NULL);
  test_get_file_contents (path, &conf, &len, NULL);

  if (!FcConfigParseAndLoadFromMemory (config, (const FcChar8 *) conf, true))
    g_error ("Failed to parse fontconfig configuration");

  g_free (conf);
  g_free (path);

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
  GString *str = data;
  char *s;

  desc = pango_font_describe (font);
  s = pango_font_description_to_string (desc);

  g_string_append_printf (str, "%s\n", s);

  g_free (s);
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
  GString *str;

  p = strchr (contents, '\n');
  if (p)
    s = g_strndup (contents, p - contents);
  else
    s = g_strdup (contents);

  desc = pango_font_description_from_string (s);

  context = pango_font_map_create_context (fontmap);
  fonts = pango_context_load_fontset (context, desc, pango_language_get_default ());

  str = g_string_new (s);
  g_string_append (str, "\n\n");

  pango_fontset_foreach (fonts, append_one, str);

  pango_object_unref (fonts);
  pango_object_unref (context);
  pango_font_description_free (desc);

  g_free (s);

  return g_string_free (str, false);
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
      g_test_skip ("Not an fc fontmap. Skipping...");
      pango_object_unref (fontmap);
      return;
    }

  char *old_locale = g_strdup (setlocale (LC_ALL, NULL));
  setlocale (LC_ALL, "en_US.UTF-8");
  if (strstr (setlocale (LC_ALL, NULL), "en_US") == NULL)
    {
      char *msg = g_strdup_printf ("Locale en_US.UTF-8 not available, skipping layout %s", filename);
      g_test_skip (msg);
      g_free (msg);
      g_free (old_locale);
      pango_object_unref (fontmap);
      return;
    }

  test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  s = list_fonts (fontmap, contents);

  orig = hb_blob_create (contents, length, HB_MEMORY_MODE_WRITABLE, contents, g_free);
  bytes = hb_blob_create (s, strlen (s), HB_MEMORY_MODE_WRITABLE, s, g_free);

  diff = diff_bytes (orig, bytes, &error);
  pango_assert_no_error (error);

  hb_blob_destroy (bytes);
  hb_blob_destroy (orig);

  setlocale (LC_ALL, old_locale);
  g_free (old_locale);

  if (diff && diff[0])
    {
      char **lines = g_strsplit (diff, "\n", -1);
      const char *line;
      int i = 0;

      g_test_message ("Contents don't match expected contents");

      for (line = lines[0]; line != NULL; line = lines[++i])
        g_test_message ("%s", line);

      g_test_fail ();
      g_strfreev (lines);
    }

  g_free (diff);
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

  test_get_file_contents (path, &contents, &length, &error);
  pango_assert_no_error (error);

  s = list_fonts (fontmap, contents);

  g_print ("%s", s);

  g_free (s);
  g_free (contents);
  pango_object_unref (fontmap);
}

int
main (int argc, char *argv[])
{
  int res = 0;
  GDir *dir;
  PangoError *error = NULL;
  const char *name;
  char *path;
  GOptionContext *option_context;
  GOptionEntry entries[] = {
    { "fonts", 0, 0, G_OPTION_ARG_FILENAME, &opt_fonts, "Fonts to use", "DIR" },
    { NULL, 0 },
  };

  setlocale (LC_ALL, "");
  option_context = g_option_context_new ("");
  g_option_context_add_main_entries (option_context, entries, NULL);
  g_option_context_set_ignore_unknown_options (option_context, true);
  {
    GError *gerror = NULL;

    if (!g_option_context_parse (option_context, &argc, &argv, &gerror))
      {
        g_error ("failed to parse options: %s", gerror->message);
        return 1;
      }
  }
  g_option_context_free (option_context);

 /* allow to easily generate expected output for new test cases */
  if (argc > 1 && argv[1][0] != '-')
    {
      generate_expected_output (argv[1]);
      return 0;
    }

  g_test_init (&argc, &argv, NULL);

  if (!opt_fonts)
    opt_fonts = g_test_build_filename (G_TEST_DIST, "fonts", NULL);

  path = g_test_build_filename (G_TEST_DIST, "fontsets", NULL);
  dir = test_dir_open (path, &error);
  g_free (path);
  pango_assert_no_error (error);
  while ((name = g_dir_read_name (dir)) != NULL)
    {
      path = g_strdup_printf ("/fontsets/%s", name);
      g_test_add_data_func_full (path, g_test_build_filename (G_TEST_DIST, "fontsets", name, NULL),
                                 test_fontset, g_free);
      g_free (path);
    }
  g_dir_close (dir);

  res = g_test_run ();

  g_free (opt_fonts);

  return res;
}
