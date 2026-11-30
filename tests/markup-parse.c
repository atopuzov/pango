/* Pango
 * markup-parse.c: Test Pango markup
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

#include "pango-test.h"
#include <string.h>

#ifdef _WIN32
# include <io.h>
#else
# include <unistd.h>
#endif

#include <locale.h>

#include <pango/pangocairo.h>
#include "test-common.h"

static void
test_file (const char *filename, PbString *string)
{
  char *contents;
  size_t  length;
  PangoError *error = NULL;
  char *text;
  PangoAttrList *attrs;
  PangoAttrIterator *iter;
  PangoFontDescription *desc;
  PangoLanguage *lang;
  bool ret;
  char *str;
  int start, end;
  uint32_t accel = 0;

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  ret = pango_parse_markup (contents, length, '_', &attrs, &text, &accel, &error);

  if (ret)
    {
      pango_assert_no_error (error);
      pb_string_append (string, text);
      pb_string_append (string, "\n\n---\n\n");
      print_attr_list (attrs, string);
      pb_string_append (string, "\n\n---\n\n");
      desc = pango_font_description_new ();
      iter = pango_attr_list_get_iterator (attrs);
      do {
        pango_attr_iterator_range (iter, &start, &end);
        pango_attr_iterator_get_font (iter, desc, &lang, NULL);
        str = pango_font_description_to_string (desc);
        pb_string_append_printf (string, "[%d:%d] %s %s\n", start, end, (char *)lang, str);
        pb_free (str);
      } while (pango_attr_iterator_next (iter));
      pango_attr_iterator_destroy (iter);
      pango_attr_list_unref (attrs);
      pango_font_description_free (desc);
      pb_free (text);

      if (accel)
        {
          pb_string_append (string, "\n\n---\n\n");
          pb_string_append_unichar (string, accel);
        }

      /* Check that all optional arguments can be NULL */
      ret = pango_parse_markup (contents, length, '_', NULL, NULL, NULL, NULL);
      pango_assert_true (ret);
    }
  else
    {
      pb_string_append_printf (string, "ERROR: %s", error->message);
      pango_error_free (error);
    }

  pb_free (contents);
}

static char *
get_expected_filename (const char *filename)
{
  char *f, *p, *expected;

  f = pb_strdup (filename);
  p = strstr (f, ".markup");
  if (p)
    *p = 0;
  expected = pb_strconcat (f, ".expected", NULL);

  pb_free (f);

  return expected;
}

static void
test_parse (const void * d)
{
  const char *filename = d;
  char *expected_file;
  PangoError *error = NULL;
  PbString *string;
  char *diff;

  expected_file = get_expected_filename (filename);

  string = pb_string_sized_new (0);

  test_file (filename, string);

  diff = diff_with_file (expected_file, string->str, string->len, &error);
  if (pango_error_matches (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_NOENT))
    {
      pango_test_skip ("diff binary not found");

      pb_string_free (string, true);
      pb_free (expected_file);

      return;
    }

  pango_assert_no_error (error);

  if (diff && diff[0])
    {
      pango_test_message ("Resulting output doesn't match reference:\n%s", diff);
      pango_test_fail ();
    }
  pb_free (diff);

  pb_string_free (string, true);
  pb_free (expected_file);
}

static void
test_file_incrementally (const char *filename, PbString *string)
{
  char *contents;
  size_t  length;
  PangoError *error = NULL;
  char *text;
  PangoAttrList *attrs;
  PangoAttrIterator *iter;
  PangoFontDescription *desc;
  PangoLanguage *lang;
  bool ret;
  char *str;
  int start, end;
  uint32_t accel = 0;
  PangoMarkupParser *ctx;

  pango_test_get_file_contents (filename, &contents, &length, &error);
  pango_assert_no_error (error);

  ctx = pango_markup_parser_new ('_');

  ret = true;
  for (int i = 0; i < length; i++)
    {
      ret = pango_markup_parser_feed (ctx, &contents[i], 1, &error);
      if (!ret)
        break;
    }

  pb_free (contents);

  if (ret)
    {
      pango_markup_parser_finish (ctx, &attrs, &text, &accel, &error);

      pango_assert_no_error (error);
      pb_string_append (string, text);
      pb_string_append (string, "\n\n---\n\n");
      print_attr_list (attrs, string);
      pb_string_append (string, "\n\n---\n\n");
      desc = pango_font_description_new ();
      iter = pango_attr_list_get_iterator (attrs);
      do {
        pango_attr_iterator_range (iter, &start, &end);
        pango_attr_iterator_get_font (iter, desc, &lang, NULL);
        str = pango_font_description_to_string (desc);
        pb_string_append_printf (string, "[%d:%d] %s %s\n", start, end, (char *)lang, str);
        pb_free (str);
      } while (pango_attr_iterator_next (iter));
      pango_attr_iterator_destroy (iter);
      pango_attr_list_unref (attrs);
      pango_font_description_free (desc);
      pb_free (text);

      if (accel)
        {
          pb_string_append (string, "\n\n---\n\n");
          pb_string_append_unichar (string, accel);
        }
    }
  else
    {
      pb_string_append_printf (string, "ERROR: %s", error->message);
      pango_error_free (error);
    }

  pango_markup_parser_free (ctx);
}

static void
test_parse_incrementally (const void * d)
{
  const char *filename = d;
  char *expected_file;
  PangoError *error = NULL;
  PbString *string;
  char *diff;
  bool ret;

  expected_file = get_expected_filename (filename);

  string = pb_string_sized_new (0);

  test_file_incrementally (filename, string);

  /* incremental parsing can affect line numbers,
   * so avoid comparing the exact error strings
   */
  if (pb_str_has_prefix (string->str, "ERROR:"))
    {
      ret = file_has_prefix (expected_file, "ERROR:", &error);
      pango_assert_no_error (error);
      pango_assert_true (ret);
    }
  else
    {
      diff = diff_with_file (expected_file, string->str, string->len, &error);
      if (pango_error_matches (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_NOENT))
        {
          pango_test_skip ("diff binary not found");

          pb_string_free (string, true);
          pb_free (expected_file);

          return;
        }

      pango_assert_no_error (error);

      if (diff && diff[0])
        {
          pango_test_message ("Resulting output doesn't match reference:\n%s", diff);
          pango_test_fail ();
        }
      pb_free (diff);
    }

  pb_string_free (string, true);

  pb_free (expected_file);
}

int
main (int argc, char *argv[])
{
  char **names;
  PangoError *error = NULL;
  const char *name;
  char *path;

  pango_test_setenv ("LC_ALL", "en_US.UTF8");
  setlocale (LC_ALL, "");

  /* allow to easily generate expected output for new test cases */
  if (argc > 1 && argv[1][0] != '-')
    {
      PbString *string;

      string = pb_string_sized_new (0);
      test_file (argv[1], string);
      pb_print ("%s", string->str);

      return 0;
    }

  pango_test_init (&argc, &argv);

  path = pango_test_build_filename (PANGO_TEST_DIST, "markups", NULL);
  names = pango_test_list_dir (path, &error);
  pb_free (path);
  pango_assert_no_error (error);
  for (unsigned int ni = 0; (name = names[ni]) != NULL; ni++)
    {
      if (!strstr (name, "markup"))
        continue;

      path = pb_strdup_printf ("/markup/parse/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "markups", name, NULL),
                                 test_parse, pb_free);
      pb_free (path);

      path = pb_strdup_printf ("/markup/parse-incrementally/%s", name);
      pango_test_add_data_func_full (path, pango_test_build_filename (PANGO_TEST_DIST, "markups", name, NULL),
                                 test_parse_incrementally, pb_free);
      pb_free (path);
    }
  pb_strfreev (names);

  return pango_test_run ();
}
