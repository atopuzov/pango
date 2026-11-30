/* Pango
 * testmisc.c: Test program for miscellaneous things
 *
 * Copyright (C) 2021 Benjamin Otte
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

#include <locale.h>
#include <pango/pangocairo.h>

#define N_SENTENCES 20

static char **ltr_words;
static size_t n_ltr_words;
static char **rtl_words;
static size_t n_rtl_words;

static const char *
random_word (PangoDirection dir)
{
  switch (dir)
    {
      case PANGO_DIRECTION_LTR:
        return ltr_words[pango_test_rand_int_range (0, n_ltr_words)];
      case PANGO_DIRECTION_RTL:
        return rtl_words[pango_test_rand_int_range (0, n_rtl_words)];
      case PANGO_DIRECTION_TTB_LTR:
      case PANGO_DIRECTION_TTB_RTL:
      case PANGO_DIRECTION_WEAK_LTR:
      case PANGO_DIRECTION_WEAK_RTL:
      case PANGO_DIRECTION_NEUTRAL:
      default:
        return random_word (pango_test_rand_bit () ? PANGO_DIRECTION_LTR : PANGO_DIRECTION_RTL);
    }
}

static char *
create_random_sentence (PangoDirection dir)
{
  PbString *string = pb_string_new (NULL);
  size_t i, n_words;

  n_words = pango_test_rand_int_range (0, 15);
  for (i = 0; i < n_words; i++)
    {
      if (i > 0)
        {
          if (pango_test_rand_int_range (0, 10) == 0)
            pb_string_append_c (string, ',');
          pb_string_append_c (string, ' ');
        }
      pb_string_append (string, random_word (dir));
    }

  i = pango_test_rand_int_range(0, 4);
  if (i > 0)
    pb_string_append_c (string, "!.?"[i - 1]);

  return pb_string_free (string, false);
}

typedef struct
{
  int set_width;
  int width;
  int height;
} Size;

static int
compare_size (const void * a,
              const void * b)
{
  return ((const Size *) a)->set_width - ((const Size *) b)->set_width;
}

static void
layout_check_size (PangoLayout *layout,
                   int          width,
                   Size        *out_size)
{
  out_size->set_width = width;
  pango_layout_set_width (layout, width);
  pango_layout_get_size (layout, &out_size->width, &out_size->height);
}

static void
test_wrap_char (const void * data)
{
  PangoDirection dir = PB_PTR_TO_UINT (data);
  PangoFontDescription *desc;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *layout;
  char *sentence;
  Size min, max;
  Size sizes[100];
  size_t i, j;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  desc = pango_font_description_from_string ("Sans 10");
  layout = pango_layout_new (context);
  pango_layout_set_font_description (layout, desc);
  pango_font_description_free (desc);
  pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);

  for (j = 0; j < N_SENTENCES; j++)
    {
      sentence = create_random_sentence (dir);
      pango_layout_set_text (layout, sentence, -1);
      pango_test_message ("%s", sentence);
      pb_free (sentence);

      layout_check_size (layout, -1, &max);
      layout_check_size (layout, 0, &min);
      pango_assert_cmpint (min.width, <=, max.width);
      pango_assert_cmpint (min.height, >=, max.height);

      for (i = 0; i < PB_N_ELEMENTS (sizes); i++)
        {
          layout_check_size (layout, pango_test_rand_int_range (0, min.width + max.width + 1), &sizes[i]);
        }

      qsort (sizes, PB_N_ELEMENTS (sizes), sizeof (Size), compare_size);

      pango_assert_cmpint (sizes[0].width, >=, min.width);
      pango_assert_cmpint (sizes[0].height, <=, min.height);

      for (i = 1; i < PB_N_ELEMENTS (sizes); i++)
        {
          pango_test_message ("widths %u, %u", sizes[i-1].set_width, sizes[i].set_width);
          pango_assert_cmpint (sizes[i-1].set_width, <=, sizes[i].set_width);
          pango_assert_cmpint (sizes[i-1].width, <=, sizes[i].width);
          pango_assert_cmpint (sizes[i-1].height, >=, sizes[i].height);
          if (sizes[i-1].width == sizes[i].width &&
              /* need to make sure we're over the min size, otherwise "ll W"
               * might be broken to "l- l W" or not depending on set width */
              sizes[i-1].set_width >= min.width)
            pango_assert_cmpint (sizes[i-1].height, ==, sizes[i].height);
        }

      if (sizes[i-1].set_width >= max.width)
        {
          pango_assert_cmpint (sizes[i-1].width, ==, max.width);
          pango_assert_cmpint (sizes[i-1].height, ==, max.height);
        }
      else
        {
          pango_assert_cmpint (sizes[i-1].width, <, max.width);
          pango_assert_cmpint (sizes[i-1].height, >, max.height);
        }
    }

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

#if 0
static void
test_wrap_char_min_width (const void * data)
{
  PangoDirection dir = PB_PTR_TO_UINT (data);
  PangoFontDescription *desc;
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *test_layout, *ref_layout;
  char *sentence, *s;
  PbString *ref_string;
  size_t j;
  int test_width, ref_width;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  desc = pango_font_description_from_string ("Sans 10");
  ref_layout = pango_layout_new (context);
  pango_layout_set_font_description (ref_layout, desc);
  test_layout = pango_layout_new (context);
  pango_layout_set_font_description (test_layout, desc);
  pango_layout_set_wrap (test_layout, PANGO_WRAP_WORD_CHAR);
  pango_layout_set_width (test_layout, 0);
  pango_font_description_free (desc);

  for (j = 0; j < N_SENTENCES; j++)
    {
      sentence = create_random_sentence (dir);
      pango_layout_set_text (test_layout, sentence, -1);
      pango_test_message ("%s", sentence);
      ref_string = pb_string_new ("");
      for (s = sentence; *s; s = pb_utf8_next_char (s))
        {
          pb_string_append_unichar (ref_string, pb_utf8_get_char (s));
          pb_string_append_unichar (ref_string, pango_test_rand_bit () ? 0x2010 : '-');
          pb_string_append_c (ref_string, '\n');
        }
      pango_layout_set_text (ref_layout, ref_string->str, ref_string->len);
      pb_string_free (ref_string, true);
      pb_free (sentence);

      pango_layout_get_size (test_layout, &test_width, NULL);
      pango_layout_get_size (ref_layout, &ref_width, NULL);

      pango_assert_cmpint (test_width, <=, ref_width);
    }

  pango_object_unref (test_layout);
  pango_object_unref (ref_layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}
#endif

static size_t
pb_strv_len (char **v)
{
  size_t n = 0;

  while (v[n])
    n++;

  return n;
}

static char **
load_hunspell_words (const char  *language)
{
  char *path;
  char *contents = NULL;
  char **words;
  size_t i;

  path = pb_strdup_printf ("/usr/share/myspell/%s.dic", language);
  if (!pango_test_get_file_contents (path, &contents, NULL, NULL))
    {
      pb_free (path);
      return NULL;
    }
  pb_free (path);

  words = pb_strsplit (contents, "\n", -1);
  pb_free (contents);

  if (words == NULL || words[0] == NULL)
    {
      pb_free (words);
      return NULL;
    }

  for (i = 1; words[i]; i++)
    {
      char *slash = strchr (words[i], '/');
      if (slash)
        *slash = 0;
    }

  return words;
}

static char **
init_ltr_words (void)
{
  char *contents = NULL;
  char **result;

  result = load_hunspell_words ("en_US");
  if (result)
    return result;

  if (pango_test_get_file_contents ("/usr/share/dict/words", &contents, NULL, NULL))
    {
      result = pb_strsplit (contents, "\n", -1);
      pb_free (contents);
      return result;
    }

  return pb_strsplit ("lorem ipsum dolor sit amet consectetur adipisci elit sed eiusmod tempor incidunt labore et dolore magna aliqua ut enim ad minim veniam quis nostrud exercitation ullamco laboris nisi ut aliquid ex ea commodi consequat", " ", -1);
}

static char **
init_rtl_words (void)
{
  char **result;

  result = load_hunspell_words ("he_IL");
  if (result)
    return result;

  return pb_strsplit ("לורם איפסום דולור סיט אמט קונסקטטור אדיפיסינג אלית קולורס מונפרד אדנדום סילקוף מרגשי ומרגשח עמחליף לפרומי בלוף קינץ תתיח לרעח לת צשחמי צש בליא מנסוטו צמלח לביקו ננבי צמוקו בלוקריה שיצמה ברורק להאמית קרהשק סכעיט דז מא מנכם למטכין נשואי מנורךגולר מונפרר סוברט לורם שבצק יהול לכנוץ בעריר גק ליץ ושבעגט ושבעגט לבם סולגק בראיט ולחת צורק מונחף בגורמי מגמש תרבנך וסתעד לכנו סתשם השמה - לתכי מורגם בורק? לתיג ישבעס", " ", -1);
}

int
main (int argc, char *argv[])
{
  int result;

  pango_test_init (&argc, &argv);
  setlocale (LC_ALL, "");

  ltr_words = init_ltr_words ();
  n_ltr_words = pb_strv_len (ltr_words);
  rtl_words = init_rtl_words ();
  n_rtl_words = pb_strv_len (rtl_words);

#if 0
  pango_test_add_data_func ("/layout/ltr/wrap-char", PB_UINT_TO_PTR (PANGO_DIRECTION_LTR), test_wrap_char);
  pango_test_add_data_func ("/layout/rtl/wrap-char", PB_UINT_TO_PTR (PANGO_DIRECTION_RTL), test_wrap_char);
  pango_test_add_data_func ("/layout/any/wrap-char", PB_UINT_TO_PTR (PANGO_DIRECTION_NEUTRAL), test_wrap_char);
  pango_test_add_data_func ("/layout/ltr/wrap-char-min-width", PB_UINT_TO_PTR (PANGO_DIRECTION_LTR), test_wrap_char_min_width);
  pango_test_add_data_func ("/layout/rtl/wrap-char-min-width", PB_UINT_TO_PTR (PANGO_DIRECTION_RTL), test_wrap_char_min_width);
  pango_test_add_data_func ("/layout/any/wrap-char-min-width", PB_UINT_TO_PTR (PANGO_DIRECTION_NEUTRAL), test_wrap_char_min_width);
#endif

  result = pango_test_run ();

  pb_strfreev (ltr_words);
  pb_strfreev (rtl_words);

  return result;
}
