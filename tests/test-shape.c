/* Pango
 * test-shape.c: Test Pango shaping
 *
 * Copyright (C) 2019 Red Hat, Inc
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

#include <hb-ot.h>

#ifndef _WIN32
#include <unistd.h>
#endif

#include <pango/pangocairo.h>
#include "test-common.h"


bool opt_hex_chars;

static void
append_text (PbString    *s,
             const char *text,
             int         len)
{
  const char *p;

  for (p = text; p < text + len; p = pb_utf8_next_char (p))
    {
      uint32_t ch = pb_utf8_get_char (p);
      if (ch == ' ')
        pb_string_append (s, "[ ]");
      else if (opt_hex_chars)
        pb_string_append_printf (s, "[%#04x]", ch);
      else if (ch == 0x0A || ch == 0x2028 || !pango_test_unichar_isprint (ch))
        pb_string_append_printf (s, "[%#04x]", ch);
      else
        pb_string_append_unichar (s, ch);
    }
}

static bool
affects_itemization (PangoAttribute *attr,
                     void *        data)
{
  switch ((int)attr->klass->type)
    {
    /* These affect font selection */
    case PANGO_ATTR_LANGUAGE:
    case PANGO_ATTR_FAMILY:
    case PANGO_ATTR_STYLE:
    case PANGO_ATTR_WEIGHT:
    case PANGO_ATTR_VARIANT:
    case PANGO_ATTR_STRETCH:
    case PANGO_ATTR_SIZE:
    case PANGO_ATTR_FONT_DESC:
    case PANGO_ATTR_SCALE:
    case PANGO_ATTR_FALLBACK:
    case PANGO_ATTR_ABSOLUTE_SIZE:
    case PANGO_ATTR_GRAVITY:
    case PANGO_ATTR_GRAVITY_HINT:
    /* These are part of ItemProperties, so need to break runs */
    case PANGO_ATTR_SHAPE:
    case PANGO_ATTR_RISE:
    case PANGO_ATTR_UNDERLINE:
    case PANGO_ATTR_STRIKETHROUGH:
    case PANGO_ATTR_LETTER_SPACING:
      return true;
    default:
      return false;
    }
}

static bool
affects_break_or_shape (PangoAttribute *attr,
                        void *        data)
{
  switch ((int)attr->klass->type)
    {
    /* Affects breaks */
    case PANGO_ATTR_ALLOW_BREAKS:
    /* Affects shaping */
    case PANGO_ATTR_INSERT_HYPHENS:
    case PANGO_ATTR_FONT_FEATURES:
    case PANGO_ATTR_SHOW:
      return true;
    default:
      return false;
    }
}

static void
apply_attributes_to_items (PangoList         *items,
                           PangoAttrList *attrs)
{
  PangoList *l;
  PangoAttrIterator *iter;

  if (!attrs)
    return;

  iter = pango_attr_list_get_iterator (attrs);

  for (l = items; l; l = l->next)
    {
      PangoItem *item = l->data;
      pango_item_apply_attrs (item, iter);
    }

  pango_attr_iterator_destroy (iter);
}

static void
test_file (const char *filename, PbString *string)
{
  char *contents;
  size_t  length;
  PangoError *error = NULL;
  char *test;
  char *text;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoAttrList *attrs;
  PangoAttrList *itemize_attrs;
  PangoAttrList *shape_attrs;
  PangoList *items, *l;
  PbString *s1, *s2, *s3, *s4, *s5, *s6, *s7, *s8, *s9;
  char *p1;
  const char *sep = "";

  if (!pango_test_get_file_contents (filename, &contents, &length, &error))
    {
      fprintf (stderr, "%s\n", error->message);
      pango_error_free (error);
      return;
    }

  test = contents;

  /* Skip initial comments */
  while (test[0] == '#')
    test = strchr (test, '\n') + 1;

  if (!pango_parse_markup (test, -1, 0, &attrs, &text, NULL, &error))
    {
      fprintf (stderr, "%s\n", error->message);
      pango_error_free (error);
      return;
    }

  s1 = pb_string_new ("Text:      ");
  s2 = pb_string_new ("Glyphs:    ");
  s3 = pb_string_new ("Cluster:   ");
  s4 = pb_string_new ("Width:     ");
  s5 = pb_string_new ("Direction: ");
  s6 = pb_string_new ("Item:      ");
  s7 = pb_string_new ("Offset:    ");
  s8 = pb_string_new ("Class:     ");
  s9 = pb_string_new ("Color:     ");

  length = strlen (text);
  if (text[length - 1] == '\n')
    length--;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);

  itemize_attrs = pango_attr_list_filter (attrs, affects_itemization, NULL);
  shape_attrs = pango_attr_list_filter (attrs, affects_break_or_shape, NULL);

  items = pango_itemize (context, text, 0, length, itemize_attrs, NULL);
  apply_attributes_to_items (items, shape_attrs);

  pango_attr_list_unref (itemize_attrs);
  pango_attr_list_unref (shape_attrs);
  pango_object_unref (context);
  pango_object_unref (fontmap);

  for (l = items; l; l = l->next)
    {
      PangoItem *item = l->data;
      PangoGlyphString *glyphs;
      bool rtl = item->analysis.level % 2;
      PangoGlyphItem glyph_item;
      int i;

      glyphs = pango_glyph_string_new ();
      /* FIXME: get log attrs */
      pango_shape_item (item, text, length, NULL, glyphs, 0);

      glyph_item.item = item;
      glyph_item.glyphs = glyphs;
      pango_glyph_item_apply_attrs (&glyph_item, text, attrs);

      pb_string_append (s1, sep);
      pb_string_append (s2, sep);
      pb_string_append (s3, sep);
      pb_string_append (s4, sep);
      pb_string_append (s5, sep);
      pb_string_append (s6, sep);
      pb_string_append (s7, sep);
      pb_string_append (s8, sep);
      pb_string_append (s9, sep);
      sep = "|";

      pb_string_append_printf (s6, "%d(%d)", item->num_chars, item->length);
      pb_string_append (s5, rtl ? "<" : ">");

      for (i = 0; i < glyphs->num_glyphs; i++)
        {
          int len;
          PangoGlyphInfo *gi = &glyphs->glyphs[i];


          if (gi->attr.is_cluster_start && i > 0)
            {
              pb_string_append (s1, " ");
              pb_string_append (s2, "|");
              pb_string_append (s3, "|");
              pb_string_append (s4, "|");
              pb_string_append (s5, " ");
              pb_string_append (s6, " ");
              pb_string_append (s7, "|");
              pb_string_append (s8, "|");
              pb_string_append (s9, "|");
            }

          char *p;
          p = text + item->offset + glyphs->log_clusters[i];
          if (rtl)
            {
              if (i > 0)
                p1 = text + item->offset + glyphs->log_clusters[i - 1];
              else
                p1 = text + item->offset + item->length;
            }
          else
            {
              if (i + 1 < glyphs->num_glyphs)
                p1 = text + item->offset + glyphs->log_clusters[i + 1];
              else
                p1 = text + item->offset + item->length;
            }
          append_text (s1, p, p1 - p);
          if (gi->glyph & PANGO_GLYPH_UNKNOWN_FLAG)
            pb_string_append_printf (s2, "(%d)", gi->glyph & ~PANGO_GLYPH_UNKNOWN_FLAG);
          else
            pb_string_append_printf (s2, "[%d]", gi->glyph);
          pb_string_append_printf (s4, "%d ", gi->geometry.width);
          pb_string_append_printf (s7, "%d,%d ", gi->geometry.x_offset, gi->geometry.y_offset);
          if (gi->attr.is_cluster_start)
            pb_string_append_printf (s3, "%d ", item->offset + glyphs->log_clusters[i]);
          switch (hb_ot_layout_get_glyph_class (hb_font_get_face (pango_font_get_hb_font (item->analysis.font)), gi->glyph))
            {
            case HB_OT_LAYOUT_GLYPH_CLASS_UNCLASSIFIED:
              pb_string_append (s8, "u");
              break;
            case HB_OT_LAYOUT_GLYPH_CLASS_BASE_GLYPH:
              pb_string_append (s8, "b");
              break;
            case HB_OT_LAYOUT_GLYPH_CLASS_LIGATURE:
              pb_string_append (s8, "l");
              break;
            case HB_OT_LAYOUT_GLYPH_CLASS_MARK:
              pb_string_append (s8, "m");
              break;
            case HB_OT_LAYOUT_GLYPH_CLASS_COMPONENT:
              pb_string_append (s8, "c");
              break;
            default:
              pango_assert_not_reached ();
            }
          if (gi->attr.is_color)
            pb_string_append_printf (s9, "c");
          len = 0;
          len = PB_MAX (len, pb_utf8_strlen (s1->str, s1->len));
          len = PB_MAX (len, pb_utf8_strlen (s2->str, s2->len));
          len = PB_MAX (len, pb_utf8_strlen (s3->str, s3->len));
          len = PB_MAX (len, pb_utf8_strlen (s4->str, s4->len));
          len = PB_MAX (len, pb_utf8_strlen (s5->str, s5->len));
          len = PB_MAX (len, pb_utf8_strlen (s6->str, s6->len));
          len = PB_MAX (len, pb_utf8_strlen (s7->str, s7->len));
          len = PB_MAX (len, pb_utf8_strlen (s8->str, s8->len));
          len = PB_MAX (len, pb_utf8_strlen (s9->str, s9->len));
          pb_string_append_printf (s1, "%*s", len - (int)pb_utf8_strlen (s1->str, s1->len), "");
          pb_string_append_printf (s2, "%*s", len - (int)pb_utf8_strlen (s2->str, s2->len), "");
          pb_string_append_printf (s3, "%*s", len - (int)pb_utf8_strlen (s3->str, s3->len), "");
          pb_string_append_printf (s4, "%*s", len - (int)pb_utf8_strlen (s4->str, s4->len), "");
          pb_string_append_printf (s5, "%*s", len - (int)pb_utf8_strlen (s5->str, s5->len), "");
          pb_string_append_printf (s6, "%*s", len - (int)pb_utf8_strlen (s6->str, s6->len), "");
          pb_string_append_printf (s7, "%*s", len - (int)pb_utf8_strlen (s7->str, s7->len), "");
          pb_string_append_printf (s8, "%*s", len - (int)pb_utf8_strlen (s8->str, s8->len), "");
          pb_string_append_printf (s9, "%*s", len - (int)pb_utf8_strlen (s9->str, s9->len), "");
        }

      pango_glyph_string_free (glyphs);
    }

  pb_string_append_printf (string, "%s\n", test);
  pb_string_append_printf (string, "%s\n", s6->str);
  pb_string_append_printf (string, "%s\n", s1->str);
  pb_string_append_printf (string, "%s\n", s5->str);
  pb_string_append_printf (string, "%s\n", s3->str);
  pb_string_append_printf (string, "%s\n", s2->str);
  pb_string_append_printf (string, "%s\n", s8->str);
  pb_string_append_printf (string, "%s\n", s9->str);
  pb_string_append_printf (string, "%s\n", s4->str);
  pb_string_append_printf (string, "%s\n", s7->str);

  pb_string_free (s1, true);
  pb_string_free (s2, true);
  pb_string_free (s3, true);
  pb_string_free (s4, true);
  pb_string_free (s5, true);
  pb_string_free (s6, true);
  pb_string_free (s7, true);
  pb_string_free (s8, true);
  pb_string_free (s9, true);

  pango_list_free_full (items, (PangoDestroyNotify)pango_item_free);
  pb_free (contents);
  pb_free (text);

  pango_attr_list_unref (attrs);
}

static char *
get_expected_filename (const char *filename)
{
  char *f, *p, *expected;

  f = pb_strdup (filename);
  p = strstr (f, ".shape");
  if (p)
    *p = 0;
  expected = pb_strconcat (f, ".expected", NULL);

  pb_free (f);

  return expected;
}

static void
test_shape (const void * d)
{
  const char *filename = d;
  char *expected_file;
  PangoError *error = NULL;
  PbString *dump;
  char *diff;

  expected_file = get_expected_filename (filename);

  dump = pb_string_sized_new (0);

  test_file (filename, dump);

  diff = diff_with_file (expected_file, dump->str, dump->len, &error);
  pango_assert_no_error (error);

  if (diff && diff[0])
    {
      pango_test_message ("Contents don't match expected contents");
      pango_test_message ("%s", diff);
      pango_test_fail ();
      pb_free (diff);
    }

  pb_string_free (dump, true);
  pb_free (expected_file);
}

int
main (int argc, char *argv[])
{
  char **names;
  PangoError *error = NULL;
  const char *name;
  char *path;
  PangoTestOption entries[] = {
    { "hex-chars", PANGO_TEST_OPT_BOOL, &opt_hex_chars, "Print all chars in hex" },
    { NULL, PANGO_TEST_OPT_BOOL, NULL, NULL },
  };

  pango_test_parse_options (&argc, &argv, entries);

  setlocale (LC_ALL, "");

  pango_test_init (&argc, &argv);

  /* allow to easily generate expected output for new test cases */
  if (argc > 1)
    {
      PbString *string;

      string = pb_string_sized_new (0);
      test_file (argv[1], string);
      printf ("%s", string->str);

      return 0;
    }

  path = pango_test_build_filename (PANGO_TEST_DIST, "shape", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);

  if (pango_error_matches (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_NOENT))
    {
      pango_error_free (error);
      return 0;
    }

  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      if (!strstr (name, "items"))
        continue;

      path = pb_strdup_printf ("/shape/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "shape", name, NULL),
                                 test_shape, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  return pango_test_run ();
}
