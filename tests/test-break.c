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
#include "validate-log-attrs.h"


static bool opt_hex_chars;

static bool
test_file (const char *filename, PbString *string)
{
  char *contents;
  size_t  length;
  PangoError *error = NULL;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLogAttr *attrs;
  const PangoLogAttr *attrs2;
  int len;
  int len2;
  char *p;
  int i;
  PbString *s1, *s2, *s3, *s4, *s5, *s6;
  int m;
  char *test;
  char *text;
  PangoAttrList *attributes;
  PangoLayout *layout;
  PangoLayout *layout2;

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  test = contents;

  /* Skip initial comments */
  while (test[0] == '#')
    test = strchr (test, '\n') + 1;

  length = strlen (test);
  len = pb_utf8_strlen (test, -1) + 1;

  pango_parse_markup (test, -1, 0, &attributes, &text, NULL, &error);
  pango_assert_no_error (error);

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_new (context);
  pango_layout_set_text (layout, text, length);
  pango_layout_set_attributes (layout, attributes);

#if 0
  if (pango_layout_get_unknown_glyphs_count (layout) > 0)
    {
      char *msg = pb_strdup_printf ("Missing glyphs - skipping %s. Maybe fonts are missing?", filename);
      pango_test_skip (msg);
      pb_free (msg);
      pb_free (contents);
      pango_object_unref (layout);
      pango_attr_list_unref (attributes);
      pb_free (text);
      pango_object_unref (context);
      pango_object_unref (fontmap);
      return false;
    }
#endif

  pango_layout_get_log_attrs (layout, &attrs, &len);
  attrs2 = pango_layout_get_log_attrs_readonly (layout, &len2);

  pango_assert_cmpint (len, ==, len2);
  pango_assert_true (memcmp (attrs, attrs2, sizeof (PangoLogAttr) * len) == 0);
  {
    PangoError *gerror = NULL;

    if (!pango_validate_log_attrs (text, length, attrs, len, &gerror))
      pb_warning ("%s: Log attrs invalid: %s", filename, gerror->message);
    pango_clear_error (&gerror);
  }
  if (false)
    {
//      pango_assert_not_reached ();
    }

  layout2 = pango_layout_copy (layout);
  attrs2 = pango_layout_get_log_attrs_readonly (layout2, &len2);

  pango_assert_cmpint (len, ==, len2);
  pango_assert_true (memcmp (attrs, attrs2, sizeof (PangoLogAttr) * len) == 0);

  pango_object_unref (layout2);

  s1 = pb_string_new ("Breaks: ");
  s2 = pb_string_new ("Whitespace: ");
  s3 = pb_string_new ("Sentences:");
  s4 = pb_string_new ("Words:");
  s5 = pb_string_new ("Graphemes:");
  s6 = pb_string_new ("Hyphens:");

  pb_string_append (string, "Text: ");

  m = PB_MAX (PB_MAX (PB_MAX (s1->len, s2->len), PB_MAX (s3->len, s4->len)), s5->len);

  pb_string_append_printf (s1, "%*s", (int)(m - s1->len), "");
  pb_string_append_printf (s2, "%*s", (int)(m - s2->len), "");
  pb_string_append_printf (s3, "%*s", (int)(m - s3->len), "");
  pb_string_append_printf (s4, "%*s", (int)(m - s4->len), "");
  pb_string_append_printf (s5, "%*s", (int)(m - s5->len), "");
  pb_string_append_printf (s6, "%*s", (int)(m - s6->len), "");
  pb_string_append_printf (string, "%*s", (int)(m - strlen ("Text: ")), "");

  for (i = 0, p = text; i < len; i++, p = pb_utf8_next_char (p))
    {
      PangoLogAttr log = attrs[i];
      int b = 0;
      int w = 0;
      int o = 0;
      int s = 0;
      int g = 0;
      int h = 0;

      if (log.is_mandatory_break)
        {
          pb_string_append (s1, "L");
          b++;
        }
      else if (log.is_line_break)
        {
          pb_string_append (s1, "l");
          b++;
        }
      if (log.is_char_break)
        {
          pb_string_append (s1, "c");
          b++;
        }

      if (log.is_expandable_space)
        {
          pb_string_append (s2, "x");
          w++;
        }
      else if (log.is_white)
        {
          pb_string_append (s2, "w");
          w++;
        }

      if (log.is_sentence_boundary)
        {
          pb_string_append (s3, "b");
          s++;
        }
      if (log.is_sentence_start)
        {
          pb_string_append (s3, "s");
          s++;
        }
      if (log.is_sentence_end)
        {
          pb_string_append (s3, "e");
          s++;
        }

      if (log.is_word_boundary)
        {
          pb_string_append (s4, "b");
          o++;
        }
      if (log.is_word_start)
        {
          pb_string_append (s4, "s");
          o++;
        }
      if (log.is_word_end)
        {
          pb_string_append (s4, "e");
          o++;
        }

      if (log.is_cursor_position)
        {
          pb_string_append (s5, "b");
          g++;
        }

      if (log.break_removes_preceding)
        {
          pb_string_append (s6, "r");
          h++;
        }
      if (log.break_inserts_hyphen)
        {
          pb_string_append (s6, "i");
          h++;
        }

      m = PB_MAX (PB_MAX (PB_MAX (b, w), PB_MAX (o, s)), PB_MAX (g, h));

      pb_string_append_printf (string, "%*s", m, "");
      pb_string_append_printf (s1, "%*s", m - b, "");
      pb_string_append_printf (s2, "%*s", m - w, "");
      pb_string_append_printf (s3, "%*s", m - s, "");
      pb_string_append_printf (s4, "%*s", m - o, "");
      pb_string_append_printf (s5, "%*s", m - g, "");
      pb_string_append_printf (s6, "%*s", m - h, "");

      if (i < len - 1)
        {
          uint32_t ch = pb_utf8_get_char (p);
          if (ch == 0x20)
            {
              pb_string_append (string, "[ ]");
              pb_string_append (s1, "   ");
              pb_string_append (s2, "   ");
              pb_string_append (s3, "   ");
              pb_string_append (s4, "   ");
              pb_string_append (s5, "   ");
              pb_string_append (s6, "   ");
            }
          else if (!opt_hex_chars &&
                   pango_test_unichar_isgraph (ch) &&
                   !(pb_unichar_type (ch) == PB_UNICODE_LINE_SEPARATOR ||
                     pb_unichar_type (ch) == PB_UNICODE_PARAGRAPH_SEPARATOR))
            {
              pb_string_append_unichar (string, 0x2066); // LRI
              pb_string_append_unichar (string, ch);
              pb_string_append_unichar (string, 0x2069); // PDI
              pb_string_append (s1, " ");
              pb_string_append (s2, " ");
              pb_string_append (s3, " ");
              pb_string_append (s4, " ");
              pb_string_append (s5, " ");
              pb_string_append (s6, " ");
            }
          else
            {
              char *str = pb_strdup_printf ("[%#04x]", ch);
              pb_string_append (string, str);
              pb_string_append_printf (s1, "%*s", (int)strlen (str), "");
              pb_string_append_printf (s2, "%*s", (int)strlen (str), "");
              pb_string_append_printf (s3, "%*s", (int)strlen (str), "");
              pb_string_append_printf (s4, "%*s", (int)strlen (str), "");
              pb_string_append_printf (s5, "%*s", (int)strlen (str), "");
              pb_string_append_printf (s6, "%*s", (int)strlen (str), "");
              pb_free (str);
            }
        }
    }
  pb_string_append (string, "\n");
  pb_string_append_len (string, s1->str, s1->len);
  pb_string_append (string, "\n");
  pb_string_append_len (string, s2->str, s2->len);
  pb_string_append (string, "\n");
  pb_string_append_len (string, s3->str, s3->len);
  pb_string_append (string, "\n");
  pb_string_append_len (string, s4->str, s4->len);
  pb_string_append (string, "\n");
  pb_string_append_len (string, s5->str, s5->len);
  pb_string_append (string, "\n");
  pb_string_append_len (string, s6->str, s6->len);
  pb_string_append (string, "\n");

  pb_string_free (s1, true);
  pb_string_free (s2, true);
  pb_string_free (s3, true);
  pb_string_free (s4, true);
  pb_string_free (s5, true);
  pb_string_free (s6, true);

  pango_object_unref (layout);
  pb_free (attrs);
  pb_free (contents);
  pb_free (text);
  pango_attr_list_unref (attributes);
  pango_object_unref (context);
  pango_object_unref (fontmap);

  return true;
}

static char *
get_expected_filename (const char *filename)
{
  char *f, *p, *expected;

  f = pb_strdup (filename);
  p = strstr (f, ".break");
  if (p)
    *p = 0;
  expected = pb_strconcat (f, ".expected", NULL);

  pb_free (f);

  return expected;
}

static void
test_break (const void * d)
{
  const char *filename = d;
  char *expected_file;
  PangoError *error = NULL;
  PbString *dump;
  char *diff;

  char *old_locale = pb_strdup (setlocale (LC_ALL, NULL));
  setlocale (LC_ALL, "en_US.UTF-8");
  if (strstr (setlocale (LC_ALL, NULL), "en_US") == NULL)
    {
      char *msg = pb_strdup_printf ("Locale en_US.UTF-8 not available, skipping break %s", filename);
      pango_test_skip (msg);
      pb_free (msg);
      pb_free (old_locale);
      return;
    }

  dump = pb_string_sized_new (0);

  if (!test_file (filename, dump))
    {
      pb_free (old_locale);
      pb_string_free (dump, true);
      return;
    }

  expected_file = get_expected_filename (filename);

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
  bool opt_legend = 0;
  PangoTestOption entries[] = {
    { "hex-chars", PANGO_TEST_OPT_BOOL, &opt_hex_chars, "Print all chars in hex" },
    { "legend", PANGO_TEST_OPT_BOOL, &opt_legend, "Explain the output" },
    { NULL, PANGO_TEST_OPT_BOOL, NULL, NULL },
  };

  pango_test_parse_options (&argc, &argv, entries);

  setlocale (LC_ALL, "");

  if (opt_legend)
    {
      pb_print ("test-break uses the following symbols for log attrs\n\n");
      pb_print ("Breaks:                 Words:                  Graphemes:\n"
               " L - mandatory break     b - word boundary       b - grapheme boundary\n"
               " l - line break          s - word start\n"
               " c - char break          e - word end\n"
               "\n"
               "Whitespace:             Sentences:              Hyphens:\n"
               " x - expandable space    b - sentence boundary   i - insert hyphen\n"
               " w - whitespace          s - sentence start      r - remove preceding\n"
               "                         e - sentence end\n");
      return 0;
    }

  if (argc > 1 && argv[1][0] != '-')
    {
      PbString *string;

      string = pb_string_sized_new (0);
      test_file (argv[1], string);
      pb_print ("%s", string->str);

      pb_string_free (string, true);

      return 0;
    }

  pango_test_init (&argc, &argv);

  path = pango_test_build_filename (PANGO_TEST_DIST, "breaks", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);
  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      if (!strstr (name, "break"))
        continue;

#ifndef HAVE_LIBTHAI
      /* four.break involves Thai, so only test it when we have libthai */
      if (strstr (name, "four.break"))
        continue;
#endif

      path = pb_strdup_printf ("/break/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "breaks", name, NULL),
                                 test_break, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  return pango_test_run ();
}
