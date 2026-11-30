/* Render sample texts to PNG files with the pangocairo API only.
 *
 * Usage: golden-render <fc|coretext> <fonts-dir> <out-dir> <input>...
 *
 * An input that ends in ".markup" is parsed as Pango markup. Any other
 * input is plain text. The output file is <out-dir>/<basename>.png.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pango/pangocairo.h>
#ifdef GOLDEN_HAVE_FC
#include <pango/pangocairo-fc.h>
#include <pango/pangofc-fontmap.h>
#endif

#define WIDTH 600

static char *
read_file (const char *path, size_t *len)
{
  FILE *f = fopen (path, "rb");
  char *buf;
  long size;

  if (!f)
    return NULL;
  fseek (f, 0, SEEK_END);
  size = ftell (f);
  fseek (f, 0, SEEK_SET);
  buf = malloc (size + 1);
  if (fread (buf, 1, size, f) != (size_t) size)
    {
      free (buf);
      fclose (f);
      return NULL;
    }
  buf[size] = 0;
  fclose (f);
  *len = size;
  return buf;
}

static PangoFontMap *
make_fontmap (const char *backend, const char *fonts_dir, const char **family)
{
  if (strcmp (backend, "coretext") == 0)
    {
      *family = "Helvetica 14";
      return pango_cairo_font_map_new_for_font_type (CAIRO_FONT_TYPE_QUARTZ);
    }
#ifdef GOLDEN_HAVE_FC
  if (strcmp (backend, "fc") == 0)
    {
      PangoFontMap *map = pango_cairo_font_map_new_for_font_type (CAIRO_FONT_TYPE_FT);
      FcConfig *config = FcConfigCreate ();
      char path[4096];
      size_t len;
      char *conf;

      snprintf (path, sizeof path, "%s/fonts.conf", fonts_dir);
      conf = read_file (path, &len);
      if (!conf || !FcConfigParseAndLoadFromMemory (config, (const FcChar8 *) conf, FcTrue))
        {
          fprintf (stderr, "cannot load %s\n", path);
          exit (1);
        }
      free (conf);
      FcConfigAppFontAddDir (config, (const FcChar8 *) fonts_dir);
      pango_fc_font_map_set_config (PANGO_FC_FONT_MAP (map), config);
      FcConfigDestroy (config);
      *family = "DejaVu Sans 14";
      return map;
    }
#endif
  fprintf (stderr, "unknown or unavailable backend: %s\n", backend);
  exit (1);
}

static const char *
base_name (const char *path)
{
  const char *s = strrchr (path, '/');
  return s ? s + 1 : path;
}

static int
render (PangoContext *context, const char *font, const char *input, const char *out_dir)
{
  PangoLayout *layout;
  PangoFontDescription *desc;
  cairo_surface_t *surface;
  cairo_t *cr;
  char out[4096];
  char *text;
  size_t len;
  int height;
  size_t n = strlen (input);
  int is_markup = n > 7 && strcmp (input + n - 7, ".markup") == 0;

  text = read_file (input, &len);
  if (!text)
    {
      fprintf (stderr, "cannot read %s\n", input);
      return 1;
    }

  layout = pango_layout_new (context);
  desc = pango_font_description_from_string (font);
  pango_layout_set_font_description (layout, desc);
  pango_font_description_free (desc);
  pango_layout_set_width (layout, WIDTH * PANGO_SCALE);
  if (is_markup)
    pango_layout_set_markup (layout, text, -1);
  else
    pango_layout_set_text (layout, text, -1);
  free (text);

  pango_layout_get_pixel_size (layout, NULL, &height);
  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, WIDTH, height > 0 ? height : 1);
  cr = cairo_create (surface);
  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_paint (cr);
  cairo_set_source_rgb (cr, 0, 0, 0);
  pango_cairo_show_layout (cr, layout);
  cairo_destroy (cr);

  snprintf (out, sizeof out, "%s/%s.png", out_dir, base_name (input));
  if (cairo_surface_write_to_png (surface, out) != CAIRO_STATUS_SUCCESS)
    {
      fprintf (stderr, "cannot write %s\n", out);
      return 1;
    }
  cairo_surface_destroy (surface);
  pango_object_unref (layout);
  return 0;
}

int
main (int argc, char **argv)
{
  const char *font;
  PangoFontMap *map;
  PangoContext *context;
  int i, failed = 0;

  if (argc < 5)
    {
      fprintf (stderr, "usage: %s <fc|coretext> <fonts-dir> <out-dir> <input>...\n", argv[0]);
      return 2;
    }

  map = make_fontmap (argv[1], argv[2], &font);
  context = pango_font_map_create_context (map);
  for (i = 4; i < argc; i++)
    failed |= render (context, font, argv[i], argv[3]);
  pango_object_unref (context);
  pango_object_unref (map);
  return failed;
}
