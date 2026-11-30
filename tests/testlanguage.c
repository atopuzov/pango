/* Pango
 * testlanguage.c: Test program for PangoLanguage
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

#include "pango-test.h"
#include <pango/pango.h>

static void
test_language_to_string (void)
{
  PangoLanguage *lang;

  lang = pango_language_from_string ("ja-jp");
  pango_assert_cmpstr (pango_language_to_string (lang), ==, "ja-jp");
  pango_assert_cmpstr ((pango_language_to_string) (lang), ==, "ja-jp");
}

static const char *self_path;

/* The test runs in a child process, because the language list is
 * computed once for each process. The child prints "ok". */
static void
test_language_env_child (void)
{
  PangoLanguage **preferred;

  pango_test_setenv ("PANGO_LANGUAGE", "de:ja");
  pango_test_setenv ("LANGUAGE", "fr");

  preferred = pango_language_get_preferred ();
  pango_assert_nonnull (preferred);
  pango_assert_true (preferred[0] == pango_language_from_string ("de"));
  pango_assert_true (preferred[1] == pango_language_from_string ("ja"));
  pango_assert_null (preferred[2]);

  printf ("ok\n");
}

static void
test_language_env (void)
{
  const char *argv[] = { self_path, "--language-env-child", NULL };
  char *output;

#ifdef __EMSCRIPTEN__
  pango_test_skip ("WebAssembly cannot start a process");
  return;
#endif

  output = pango_test_run_command (argv, NULL);
  pango_assert_nonnull (output);
  pango_assert_cmpstr (output, ==, "ok\n");
  pb_free (output);
}

static void
test_set_default (void)
{
  PangoLanguage *before = pango_language_get_default ();

  pango_language_set_default ("de-CH");
  pango_assert_true (pango_language_get_default () == pango_language_from_string ("de-ch"));
  pango_language_set_default ("fr");
  pango_assert_true (pango_language_get_default () == pango_language_from_string ("fr"));
  pango_language_set_default (NULL);
  pango_assert_true (pango_language_get_default () == before);
}

int
main (int argc, char *argv[])
{
  self_path = argv[0];

  if (argc > 1 && strcmp (argv[1], "--language-env-child") == 0)
    {
      test_language_env_child ();
      return 0;
    }

  pango_test_init (&argc, &argv);

  pango_test_add_func ("/language/to-string", test_language_to_string);
  pango_test_add_func ("/language/language-env", test_language_env);
  pango_test_add_func ("/language/set-default", test_set_default);

  return pango_test_run ();
}
