/* Pango
 * test-break.c: Test Pango line breaking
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

#ifndef _WIN32
#include <unistd.h>
#endif

#include <pango/pangocairo.h>
#include "test-common.h"

#include "pango/pango-item-private.h"


static void
append_text (PbString    *s,
             const char *text,
             int         len)
{
  const char *p;

  for (p = text; p < text + len; p = pb_utf8_next_char (p))
    {
      uint32_t ch = pb_utf8_get_char (p);
      if (ch == 0x0A || ch == 0x2028 || !pango_test_unichar_isprint (ch))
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
    case PANGO_ATTR_FONT_SCALE:
    /* These are part of ItemProperties, so need to break runs */
    case PANGO_ATTR_LETTER_SPACING:
    case PANGO_ATTR_SHAPE:
    case PANGO_ATTR_RISE:
    case PANGO_ATTR_BASELINE_SHIFT:
    case PANGO_ATTR_LINE_HEIGHT:
    case PANGO_ATTR_ABSOLUTE_LINE_HEIGHT:
    case PANGO_ATTR_TEXT_TRANSFORM:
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

static int
get_item_char_offset (PangoItem *item)
{
  if (item->analysis.flags & PANGO_ANALYSIS_FLAG_HAS_CHAR_OFFSET)
    return ((PangoItemPrivate *)item)->char_offset;

  return -1;
}

static void
test_file (const char *filename, PbString *string)
{
  char *contents;
  size_t  length;
  PangoError *error = NULL;
  PbString *s1, *s2, *s3, *s4, *s5, *s6, *s7;
  char *test;
  char *text;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoAttrList *attrs;
  PangoAttrList *itemize_attrs;
  PangoList *items, *l;
  const char *sep = "";

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  test = contents;

  /* Skip initial comments */
  while (test[0] == '#')
    test = strchr (test, '\n') + 1;

  pango_parse_markup (test, -1, 0, &attrs, &text, NULL, &error);
  pango_assert_no_error (error);

  s1 = pb_string_new ("Items:  ");
  s2 = pb_string_new ("Font:   ");
  s3 = pb_string_new ("Script: ");
  s4 = pb_string_new ("Lang:   ");
  s5 = pb_string_new ("Bidi:   ");
  s6 = pb_string_new ("Attrs:  ");
  s7 = pb_string_new ("Chars:  ");

  length = strlen (text);
  if (text[length - 1] == '\n')
    length--;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  pango_context_set_language (context, pango_language_from_string ("en-us"));

  itemize_attrs = pango_attr_list_filter (attrs, affects_itemization, NULL);
  items = pango_itemize (context, text, 0, length, itemize_attrs, NULL);

  apply_attributes_to_items (items, attrs);
  pango_attr_list_unref (itemize_attrs);

  for (l = items; l; l = l->next)
    {
      PangoItem *item = l->data;
      PangoFontDescription *desc;
      char *font;
      int m;
      PangoSList *a;

      desc = pango_font_describe (item->analysis.font);
      font = pango_font_description_to_string (desc);

      if (l != items)
        sep = "|";
      pb_string_append (s1, sep);
      append_text (s1, text + item->offset, item->length);

      pb_string_append_printf (s2, "%s%s", sep, font);
      pb_string_append_printf (s3, "%s%s", sep, get_script_name (item->analysis.script));
      pb_string_append_printf (s4, "%s%s", sep, pango_language_to_string (item->analysis.language));
      pb_string_append_printf (s5, "%s%d", sep, item->analysis.level);
      pb_string_append_printf (s6, "%s", sep);
      pb_string_append_printf (s7, "%s%d(%d)", sep, item->num_chars, get_item_char_offset (item));
      for (a = item->analysis.extra_attrs; a; a = a->next)
        {
          PangoAttribute *attr = a->data;
          if (a != item->analysis.extra_attrs)
            pb_string_append (s6, ",");
          print_attribute (attr, s6);
        }

      pb_free (font);
      pango_font_description_free (desc);

      m = PB_MAX (PB_MAX (PB_MAX (s1->len, s2->len),
                    PB_MAX (s3->len, s4->len)),
               PB_MAX (s5->len, s6->len));

      pb_string_append_printf (s1, "%*s", (int)(m - s1->len), "");
      pb_string_append_printf (s2, "%*s", (int)(m - s2->len), "");
      pb_string_append_printf (s3, "%*s", (int)(m - s3->len), "");
      pb_string_append_printf (s4, "%*s", (int)(m - s4->len), "");
      pb_string_append_printf (s5, "%*s", (int)(m - s5->len), "");
      pb_string_append_printf (s6, "%*s", (int)(m - s6->len), "");
      pb_string_append_printf (s7, "%*s", (int)(m - s7->len), "");
    }

  pb_string_append_printf (string, "%s\n", test);
  pb_string_append_printf (string, "%s\n", s1->str);
  pb_string_append_printf (string, "%s\n", s7->str);
  pb_string_append_printf (string, "%s\n", s2->str);
  pb_string_append_printf (string, "%s\n", s3->str);
  pb_string_append_printf (string, "%s\n", s4->str);
  pb_string_append_printf (string, "%s\n", s5->str);
  pb_string_append_printf (string, "%s\n", s6->str);

  pb_string_free (s1, true);
  pb_string_free (s2, true);
  pb_string_free (s3, true);
  pb_string_free (s4, true);
  pb_string_free (s5, true);
  pb_string_free (s6, true);
  pb_string_free (s7, true);

  pango_list_free_full (items, (PangoDestroyNotify)pango_item_free);
  pango_attr_list_unref (attrs);
  pb_free (text);
  pb_free (contents);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static char *
get_expected_filename (const char *filename)
{
  char *f, *p, *expected;

  f = pb_strdup (filename);
  p = strstr (f, ".items");
  if (p)
    *p = 0;
  expected = pb_strconcat (f, ".expected", NULL);

  pb_free (f);

  return expected;
}

static void
test_itemize (const void * d)
{
  const char *filename = d;
  char *expected_file;
  PangoError *error = NULL;
  PbString *dump;
  char *diff;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoFontFamily **families;
  int n_families;
  bool found_cantarell;

  char *old_locale = pb_strdup (setlocale (LC_ALL, NULL));
  setlocale (LC_ALL, "en_US.UTF-8");
  if (strstr (setlocale (LC_ALL, NULL), "en_US") == NULL)
    {
      char *msg = pb_strdup_printf ("Locale en_US.UTF-8 not available, skipping itemization %s", filename);
      pango_test_skip (msg);
      pb_free (msg);
      pb_free (old_locale);
      return;
    }

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  pango_context_set_language (context, pango_language_from_string ("en-us"));

  found_cantarell = false;
  pango_context_list_families (context, &families, &n_families);
  for (int i = 0; i < n_families; i++)
    {
      if (strcmp (pango_font_family_get_name (families[i]), "Cantarell") == 0)
        {
          found_cantarell = true;
          break;
        }
    }
  pb_free (families);
  pango_object_clear (&context);
  pango_object_clear (&fontmap);

  if (!found_cantarell)
    {
      char *msg = pb_strdup_printf ("Cantarell font not available, skipping itemization %s", filename);
      pango_test_skip (msg);
      pb_free (msg);
      pb_free (old_locale);
      return;
    }

  expected_file = get_expected_filename (filename);

  dump = pb_string_sized_new (0);

  test_file (filename, dump);

  diff = diff_with_file (expected_file, dump->str, dump->len, &error);
  pango_assert_no_error (error);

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

  /* allow to easily generate expected output for new test cases */
  if (argc > 1 && argv[1][0] != '-')
    {
      PbString *string;

      string = pb_string_sized_new (0);
      test_file (argv[1], string);
      printf ("%s", string->str);

      return 0;
    }

  pango_test_init (&argc, &argv);

  path = pango_test_build_filename (PANGO_TEST_DIST, "itemize", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);
  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      if (!strstr (name, "items"))
        continue;

      path = pb_strdup_printf ("/itemize/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "itemize", name, NULL),
                                 test_itemize, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  return pango_test_run ();
}
