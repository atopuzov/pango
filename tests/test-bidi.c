/* Pango
 * test-bidi.c: Test bidi apis
 *
 * Copyright (C) 2021 Red Hat, Inc.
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
#include <locale.h>
#include <pango/pango.h>
#include <pango/pangocairo.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
static void
test_mirror_char (void)
{
  /* just some samples */
  struct {
    uint32_t a;
    uint32_t b;
  } tests[] = {
    { '(', ')' },
    { '<', '>' },
    { '[', ']' },
    { '{', '}' },
    { 0x00ab, 0x00bb },
    { 0x2045, 0x2046 },
    { 0x226e, 0x226f },
  };

  for (int i = 0; i < PB_N_ELEMENTS (tests); i++)
    {
      bool ret;
      uint32_t ch;

      ret = pango_get_mirror_char (tests[i].a, &ch);
      pango_assert_true (ret);
      pango_assert_true (ch == tests[i].b);
      ret = pango_get_mirror_char (tests[i].b, &ch);
      pango_assert_true (ret);
      pango_assert_true (ch == tests[i].a);
    }
}

static void
test_bidi_type_for_unichar (void)
{
  /* one representative from each class we support */
  pango_assert_true (pango_bidi_type_for_unichar ('a') == PANGO_BIDI_TYPE_L);
  pango_assert_true (pango_bidi_type_for_unichar (0x202a) == PANGO_BIDI_TYPE_LRE);
  pango_assert_true (pango_bidi_type_for_unichar (0x202d) == PANGO_BIDI_TYPE_LRO);
  pango_assert_true (pango_bidi_type_for_unichar (0x05d0) == PANGO_BIDI_TYPE_R);
  pango_assert_true (pango_bidi_type_for_unichar (0x0627) == PANGO_BIDI_TYPE_AL);
  pango_assert_true (pango_bidi_type_for_unichar (0x202b) == PANGO_BIDI_TYPE_RLE);
  pango_assert_true (pango_bidi_type_for_unichar (0x202e) == PANGO_BIDI_TYPE_RLO);
  pango_assert_true (pango_bidi_type_for_unichar (0x202c) == PANGO_BIDI_TYPE_PDF);
  pango_assert_true (pango_bidi_type_for_unichar ('0') == PANGO_BIDI_TYPE_EN);
  pango_assert_true (pango_bidi_type_for_unichar ('+') == PANGO_BIDI_TYPE_ES);
  pango_assert_true (pango_bidi_type_for_unichar ('#') == PANGO_BIDI_TYPE_ET);
  pango_assert_true (pango_bidi_type_for_unichar (0x601) == PANGO_BIDI_TYPE_AN);
  pango_assert_true (pango_bidi_type_for_unichar (',') == PANGO_BIDI_TYPE_CS);
  pango_assert_true (pango_bidi_type_for_unichar (0x0301) == PANGO_BIDI_TYPE_NSM);
  pango_assert_true (pango_bidi_type_for_unichar (0x200d) == PANGO_BIDI_TYPE_BN);
  pango_assert_true (pango_bidi_type_for_unichar (0x2029) == PANGO_BIDI_TYPE_B);
  pango_assert_true (pango_bidi_type_for_unichar (0x000b) == PANGO_BIDI_TYPE_S);
  pango_assert_true (pango_bidi_type_for_unichar (' ') == PANGO_BIDI_TYPE_WS);
  pango_assert_true (pango_bidi_type_for_unichar ('!') == PANGO_BIDI_TYPE_ON);
  /* these are new */
  pango_assert_true (pango_bidi_type_for_unichar (0x2066) == PANGO_BIDI_TYPE_LRI);
  pango_assert_true (pango_bidi_type_for_unichar (0x2067) == PANGO_BIDI_TYPE_RLI);
  pango_assert_true (pango_bidi_type_for_unichar (0x2068) == PANGO_BIDI_TYPE_FSI);
  pango_assert_true (pango_bidi_type_for_unichar (0x2069) == PANGO_BIDI_TYPE_PDI);
}

static void
test_unichar_direction (void)
{
  struct {
    uint32_t ch;
    PangoDirection dir;
  } tests[] = {
    { 'a', PANGO_DIRECTION_LTR },
    { '0', PANGO_DIRECTION_NEUTRAL },
    { '.', PANGO_DIRECTION_NEUTRAL },
    { '(', PANGO_DIRECTION_NEUTRAL },
    { 0x05d0, PANGO_DIRECTION_RTL },
  };

  for (int i = 0; i < PB_N_ELEMENTS (tests); i++)
    {
      pango_assert_true (pango_unichar_direction (tests[i].ch) == tests[i].dir);
    }
}
#pragma GCC diagnostic pop
static void
test_bidi_embedding_levels (void)
{
  PangoFontMap *fontmap;
  PangoContext *context;

  /* Examples taken from https://www.w3.org/International/articles/inline-bidi-markup/uba-basics */
  struct {
    const char *text;
    PangoDirection dir;
    const char *levels;
    PangoDirection out_dir;
  } tests[] = {
    { "bahrain مصر kuwait", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\1\1\1\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR },
    { "bahrain مصر kuwait", PANGO_DIRECTION_WEAK_LTR, "\0\0\0\0\0\0\0\0\1\1\1\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR },
    { "bahrain مصر kuwait", PANGO_DIRECTION_RTL, "\2\2\2\2\2\2\2\1\1\1\1\1\2\2\2\2\2\2", PANGO_DIRECTION_RTL },
    { "bahrain مصر kuwait", PANGO_DIRECTION_WEAK_RTL, "\0\0\0\0\0\0\0\0\1\1\1\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR },
    { "The title is مفتاح معايير الويب in Arabic.", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\0\0\0\0\0\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\0\0\0\0\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR },
    { "The title is مفتاح معايير الويب, in Arabic.", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\0\0\0\0\0\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\0\0\0\0\0\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR },
    { "The title is مفتاح معايير الويب⁧!⁩ in Arabic.", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\0\0\0\0\0\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\1\0\1\0\0\0\0\0\0\0\0\0\0\0", PANGO_DIRECTION_LTR }, // FIXME 
    { "one two ثلاثة 1234 خمسة", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\1\1\1\1\1\1\2\2\2\2\1\1\1\1\1", PANGO_DIRECTION_LTR },
    { "one two ثلاثة ١٢٣٤ خمسة", PANGO_DIRECTION_LTR, "\0\0\0\0\0\0\0\0\1\1\1\1\1\1\2\2\2\2\1\1\1\1\1", PANGO_DIRECTION_LTR },
    { "abאב12cd", PANGO_DIRECTION_LTR, "\0\0\1\1\2\2\0\0" },
    { "abאב‪xy‬cd", PANGO_DIRECTION_LTR, "\0\0\1\1\1\2\2\2\0\0" },

  };

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);

  for (int i = 0; i < PB_N_ELEMENTS (tests); i++)
    {
      const char *text = tests[i].text;
      PangoDirection dir = tests[i].dir;
      uint8_t *levels;
      size_t len = pb_utf8_strlen (text, -1);
      int ranges[][2] = { { 0, len }, { len / 2, len - 1 }, { len - 1, len }, { len, len } };

      levels = pango_log2vis_get_embedding_levels (text, -1, &dir);

      if (memcmp (levels, tests[i].levels, sizeof (uint8_t) * len) != 0)
        {
        for (int j = 0; j < len; j++)
          pb_print ("\\%d", levels[j]);
        pb_print ("\n");
        }
      pango_assert_true (memcmp (levels, tests[i].levels, sizeof (uint8_t) * len) == 0);
      pango_assert_true (dir == tests[i].out_dir);

      for (unsigned int range = 0; range < PB_N_ELEMENTS (ranges); range++)
        {
          int start = ranges[range][0];
          int end = ranges[range][1];
          const char *begin = pb_utf8_offset_to_pointer (text, start);
          const char *limit = pb_utf8_offset_to_pointer (text, end);
          int covered = begin - text;
          int character = start;
          PangoList *items;

          items = pango_itemize_with_base_dir_and_embedding_levels (context, dir,
                                                                    text, covered, limit - begin,
                                                                    NULL, NULL, levels, len);
          for (PangoList *l = items; l; l = l->next)
            {
              PangoItem *item = l->data;

              pango_assert_cmpint (item->offset, ==, covered);
              for (int j = 0; j < item->num_chars; j++, character++)
                {
                  pango_assert_cmpint (character, <, end);
                  pango_assert_cmpuint (item->analysis.level, ==, levels[character]);
                }
              covered += item->length;
            }
          pango_assert_cmpint (covered, ==, limit - text);
          pango_assert_cmpint (character, ==, end);
          pango_list_free_full (items, (PangoDestroyNotify) pango_item_free);
        }

      pb_free (levels);
    }

  pango_object_unref (context);
  pango_object_unref (fontmap);
}

/* Some basic tests for pango_layout_move_cursor_visually inside
 * a single PangoLayoutLine:
 * - check that we actually move the cursor in the right direction
 * - check that we get through the line with at most n steps
 * - check that we don't skip legitimate cursor positions
 */
static void
test_move_cursor_line (void)
{
  const char *tests[] = {
    "abc😂️def",
    "abcאבגdef",
    "אבabcב",
    "aאב12b",
    "pa­ra­graph", // soft hyphens
  };
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *layout;
  bool fail = false;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_new (context);

  for (int i = 0; i < PB_N_ELEMENTS (tests); i++)
    {
      const char *text;
      size_t n_chars;
      int index;
      int start_index;
      int trailing;
      PangoRectangle s_pos, old_s_pos;
      PangoRectangle w_pos, old_w_pos;
      PangoLayoutLine *line;
      struct {
        int direction;
        bool strong;
      } params[] = {
        { 1, true },
        { 1, false },
        { -1, true },
        { -1, false },
      };
      int *strong_cursor;
      int *weak_cursor;
      bool *met_cursor;
      const PangoLogAttr *attrs;
      int n_attrs;
      int j;
      const char *p;

      pango_layout_set_text (layout, tests[i], -1);

      text = pango_layout_get_text (layout);
      line = pango_layout_get_line_readonly (layout, 0);

      n_chars = pb_utf8_strlen (text, -1);

      attrs = pango_layout_get_log_attrs_readonly (layout, &n_attrs);
      strong_cursor = pb_new (int, n_attrs);
      weak_cursor = pb_new (int, n_attrs);
      met_cursor = pb_new (bool, n_attrs);
      for (j = 0, p = text; j < n_attrs; j++, p = pb_utf8_next_char (p))
        {
          if (attrs[j].is_cursor_position)
            {
              pango_layout_get_cursor_pos (layout, p - text, &s_pos, &w_pos);
              strong_cursor[j] = s_pos.x;
              weak_cursor[j] = w_pos.x;
            }
          else
            strong_cursor[j] = weak_cursor[j] = -1;
        }

      for (j = 0; j < PB_N_ELEMENTS (params); j++)
        {
          bool ok;

          if (pango_test_verbose ())
            pb_print ("'%s' %s %s :\t",
                     text,
                     params[j].direction > 0 ? "->" : "<-",
                     params[j].strong ? "strong" : "weak");

          if ((pango_layout_line_get_resolved_direction (line) == PANGO_DIRECTION_LTR) == (params[j].direction > 0))
            start_index = 0;
          else
            start_index = strlen (text);

          index = start_index;

          memset (met_cursor, 0, sizeof (bool) * n_attrs);

          pango_layout_get_cursor_pos (layout, index, &s_pos, &w_pos);
          for (int l = 0; l < n_attrs; l++)
            {
              if ((params[j].strong && strong_cursor[l] == s_pos.x) ||
                  (!params[j].strong && weak_cursor[l] == w_pos.x))
                met_cursor[l] = true;
            }

          ok = true;

          for (int k = 0; k <= n_chars; k++)
            {
              old_s_pos = s_pos;
              old_w_pos = w_pos;
              pango_layout_move_cursor_visually (layout, params[j].strong,
                                                 index, 0,
                                                 params[j].direction,
                                                 &index, &trailing);

              while (trailing--)
                index = pb_utf8_next_char (text + index) - text;

              pango_assert_true (index == -1 || index == INT_MAX ||
                             (0 <= index && index <= strlen (tests[i])));

              if (index == -1 || index == INT_MAX)
                break;

              pango_layout_get_cursor_pos (layout, index, &s_pos, &w_pos);
              for (int l = 0; l < n_attrs; l++)
                {
                  if ((params[j].strong && strong_cursor[l] == s_pos.x) ||
                      (!params[j].strong && weak_cursor[l] == w_pos.x))
                    met_cursor[l] = true;
                }

              if ((params[j].direction > 0 && params[j].strong && old_s_pos.x >= s_pos.x) ||
                  (params[j].direction < 0 && params[j].strong && old_s_pos.x <= s_pos.x) ||
                  (params[j].direction > 0 && !params[j].strong && old_w_pos.x >= w_pos.x) ||
                  (params[j].direction < 0 && !params[j].strong && old_w_pos.x <= w_pos.x))
                {
                  if (pango_test_verbose ())
                    pb_print ("(wrong move)\t");
                  ok = false;
                  break;
                }
            }

          if (ok)
            for (int l = 0; l < n_attrs; l++)
              {
                if (!(met_cursor[l] ||
                      (params[j].strong && strong_cursor[l] == -1) ||
                      (!params[j].strong && weak_cursor[l] == -1)))
                  {
                    if (pango_test_verbose ())
                      pb_print ("(missed cursor)\t");
                    ok = false;
                  }
              }

          if (ok)
            if (!(index >= strlen (text) || index <= 0))
              {
                if (pango_test_verbose ())
                  pb_print ("(got stuck)\t");
                ok = false;
              }

          if (pango_test_verbose ())
            pb_print ("%s\n", ok ? "ok": "not ok");

          fail = fail || !ok;
        }

       pb_free (strong_cursor);
       pb_free (weak_cursor);
       pb_free (met_cursor);
    }

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);

  if (fail)
    pango_test_fail ();
}

static void
test_move_cursor_para (void)
{
  struct {
    const char *text;
    int width;
  } tests[] = {
    { "This paragraph should ac­tual­ly have multiple lines, unlike all the other wannabe äöü pa­ra­graph tests in this ugh test-case. Grow some lines!\n", 188 },
    { "你好 Hello שלום Γειά σας", 40 },
    { "你好 Hello שלום Γειά σας", 60 },
    { "你好 Hello שלום Γειά σας", 80 },
    { "line 1 line 2 line 3\nline 4\r\nline 5", -1 }, // various separators
    { "some text, some more text,\n\n even more text", 60 },
    { "long word", 40 },
    { "זוהי השורה הראשונה" "\n" "זוהי השורה השנייה" "\n" "זוהי השורה השלישית" , 200 },
  };
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *layout;
  PangoRectangle pos, old_pos;
  int index;
  int trailing;
  const char *text;
  int line_no;
  PangoLayoutLine *line;
  PangoRectangle ext;
  PangoLayoutIter *iter;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_new (context);

  for (int i = 0; i < PB_N_ELEMENTS (tests); i++)
    {
      pango_layout_set_text (layout, tests[i].text, -1);
      text = pango_layout_get_text (layout);
      if (tests[i].width > 0)
        pango_layout_set_width (layout, tests[i].width * PANGO_SCALE);
      else
        pango_layout_set_width (layout, -1);

      index = 0;
      pango_layout_get_cursor_pos (layout, index, &pos, NULL);

      while (index < INT_MAX)
        {
          old_pos = pos;

          pango_layout_index_to_line_x (layout, index, false, &line_no, NULL);
          line = pango_layout_get_line (layout, line_no);
          iter = pango_layout_get_iter (layout);
          while (pango_layout_iter_get_line (iter) != line)
            pango_layout_iter_next_line (iter);
          pango_layout_iter_get_line_extents (iter, NULL, &ext);
          pango_layout_iter_free (iter);

          pango_layout_move_cursor_visually (layout, true,
                                             index, 0,
                                             1,
                                             &index, &trailing);
          while (trailing--)
            index = pb_utf8_next_char (text + index) - text;

          pango_assert_true (index == -1 || index == INT_MAX ||
                         (0 <= index && index <= strlen (tests[i].text)));

          if (index == -1 || index == INT_MAX)
            break;

          if (index >= strlen (tests[i].text) - 1)
            continue;

          pango_layout_get_cursor_pos (layout, index, &pos, NULL);

          // assert that we are either moving to the right
          // or jumping to the next line
          pango_assert_true (pos.y >= ext.y + ext.height || pos.x > old_pos.x);
          // no invisible cursors, please
          pango_assert_true (pos.height > 1024);
        }

      /* and now backwards */
      index = strlen (text);
      pango_layout_get_cursor_pos (layout, index, &pos, NULL);

      while (index > -1)
        {
          old_pos = pos;

          pango_layout_index_to_line_x (layout, index, false, &line_no, NULL);
          line = pango_layout_get_line (layout, line_no);
          iter = pango_layout_get_iter (layout);
          while (pango_layout_iter_get_line (iter) != line)
            pango_layout_iter_next_line (iter);
          pango_layout_iter_get_line_extents (iter, NULL, &ext);
          pango_layout_iter_free (iter);

          pango_layout_move_cursor_visually (layout, true,
                                             index, 0,
                                             -1,
                                             &index, &trailing);
          while (trailing--)
            index = pb_utf8_next_char (text + index) - text;

          pango_assert_true (index == -1 || index == INT_MAX ||
                         (0 <= index && index <= strlen (tests[i].text)));

          if (index == -1 || index == INT_MAX)
            break;

          pango_layout_get_cursor_pos (layout, index, &pos, NULL);

          // assert that we are either moving to the left
          // or jumping to the previous line
          pango_assert_true (pos.y < ext.y || pos.x < old_pos.x);
          // no invisible cursors, please
          pango_assert_true (pos.height > 1024);
        }
    }

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static void
test_sinhala_cursor (void)
{
  const char *text = "ර් á ";
  PangoFontMap *fontmap;
  PangoContext *context;
  PangoLayout *layout;
  const char *p;
  const PangoLogAttr *attrs;
  int n, i;

  fontmap = pango_cairo_font_map_new ();
  context = pango_font_map_create_context (fontmap);
  layout = pango_layout_new (context);

  pango_layout_set_text (layout, text, -1);

  if (pango_layout_get_unknown_glyphs_count (layout) > 0)
    {
      pango_object_unref (layout);
      pango_object_unref (context);
      pango_object_unref (fontmap);
      pango_test_skip ("missing Sinhala fonts");
      return;
    }

  attrs = pango_layout_get_log_attrs_readonly (layout, &n);

  for (i = 0, p = text; *p; i++, p = pb_utf8_next_char (p))
    {
      int index = p - text;
      PangoRectangle strong, weak;

      if (!attrs[i].is_cursor_position)
        continue;

      pango_assert_true (pango_layout_get_direction (layout, index) == PANGO_DIRECTION_LTR);

      pango_layout_get_cursor_pos (layout, index, &strong, &weak);
      pango_assert_true (strong.x == weak.x);
      pango_assert_true (strong.width == weak.width);
    }

  pango_object_unref (layout);
  pango_object_unref (context);
  pango_object_unref (fontmap);
}

static struct
{
  const char *text;
  int chars[20];
  int n_chars;
  int n_runs;
  int offsets[20];
  int levels[20];
  PbUnicodeScript scripts[20];
} nested_tests[] = {
  {
    /* The example from docs/pango_bidi.md */
    .text = "abאב12αβ",
    .chars = { 0, 1, 4, 5, 3, 2, 6, 7, -1, },
    .n_chars = 8,
    .n_runs = 5,
    .offsets = { 0, 4, 2, 6, -1, },
    .levels = { 0, 2, 1, 0, -1, },
    .scripts = {
      PB_UNICODE_SCRIPT_LATIN,  /* ab */
      PB_UNICODE_SCRIPT_HEBREW, /* 12 */
      PB_UNICODE_SCRIPT_HEBREW, /* אב */
      PB_UNICODE_SCRIPT_GREEK,  /* αβ */
      -1,                      /* NULL run */
    },
  },
  {
    /* https://gitlab.gnome.org/GNOME/pango/-/issues/794 */
    .text = "abאב12",
    .chars = { 0, 1, 4, 5, 3, 2, -1, },
    .n_chars = 6,
    .n_runs = 4,
    .offsets = { 0, 4, 2, -1, },
    .levels = { 0, 2, 1, -1, },
    .scripts = {
      PB_UNICODE_SCRIPT_LATIN,  /* ab */
      PB_UNICODE_SCRIPT_HEBREW, /* 12 */
      PB_UNICODE_SCRIPT_HEBREW, /* אב */
      -1,                      /* NULL run */
    },
  },
};

static void
test_bidi_nested (void)
{
  for (int i = 0; i < PB_N_ELEMENTS (nested_tests); i++)
    {
      const char *text = nested_tests[i].text;
      uint32_t *codes;
      long n_chars;
      PangoFontMap *fontmap;
      PangoContext *context;
      PangoLayout *layout;
      PangoLayoutIter *iter;

      n_chars = pb_utf8_strlen (text, -1);
      codes = pb_new (uint32_t, n_chars + 1);
      {
        const char *q = text;

        for (long k = 0; k < n_chars; k++, q = pb_utf8_next_char (q))
          codes[k] = pb_utf8_get_char (q);
        codes[n_chars] = 0;
      }
      pango_assert_nonnull (codes);
      pango_assert_true (n_chars == nested_tests[i].n_chars);

      fontmap = pango_cairo_font_map_new ();
      context = pango_font_map_create_context (fontmap);
      layout = pango_layout_new (context);
      pango_layout_set_text (layout, text, -1);

      if (pango_layout_get_unknown_glyphs_count (layout) > 0)
        {
          pango_object_unref (layout);
          pango_object_unref (context);
          pango_object_unref (fontmap);
          pango_test_skip ("missing fonts");
          return;
        }

      /* Iterate chars in visual order */
      iter = pango_layout_get_iter (layout);
      for (int j = 0; j < nested_tests[i].n_chars; j++)
        {
          int index = pango_layout_iter_get_index (iter);
          int offset = pb_utf8_pointer_to_offset (text, text + index);
          bool moved = pango_layout_iter_next_char (iter);

          pango_assert_true (offset == nested_tests[i].chars[j]);
          pango_assert_true (moved == (j + 1 < n_chars));
        }
      pango_layout_iter_free (iter);

      /* Iterate runs in visual order */
      iter = pango_layout_get_iter (layout);
      for (int j = 0; j < nested_tests[i].n_runs; j++)
        {
          PangoLayoutRun *run = pango_layout_iter_get_run_readonly (iter);
          bool moved = pango_layout_iter_next_run (iter);

          if (j + 1 < nested_tests[i].n_runs)
            {
              int offset;

              pango_assert_nonnull (run);

              offset = pb_utf8_pointer_to_offset (text, text + run->item->offset);
              pango_assert_true (offset == nested_tests[i].offsets[j]);
              pango_assert_true (offset == pango_item_get_char_offset (run->item));
              pango_assert_true (run->item->analysis.level == nested_tests[i].levels[j]);
              pango_assert_true (run->item->analysis.script == nested_tests[i].scripts[j]);
              pango_assert_true (moved == (j + 1 < nested_tests[i].n_runs));

              pango_assert_true (moved);
            }
          else
            {
              pango_assert_null (run);

              pango_assert_false (moved);
            }
        }
      pango_layout_iter_free (iter);

      /* Lines */
      iter = pango_layout_get_iter (layout);
      pango_assert_true (pango_layout_iter_at_last_line (iter));
      pango_assert_false (pango_layout_iter_next_line (iter));
      pango_layout_iter_free (iter);

      pango_object_unref (layout);
      pango_object_unref (context);
      pango_object_unref (fontmap);

      pb_free (codes);
    }
}

int
main (int argc, char *argv[])
{
  setlocale (LC_ALL, "");

  pango_test_init (&argc, &argv);

  pango_test_add_func ("/bidi/mirror-char", test_mirror_char);
  pango_test_add_func ("/bidi/type-for-unichar", test_bidi_type_for_unichar);
  pango_test_add_func ("/bidi/unichar-direction", test_unichar_direction);
  pango_test_add_func ("/bidi/embedding-levels", test_bidi_embedding_levels);
  pango_test_add_func ("/bidi/move-cursor-line", test_move_cursor_line);
  pango_test_add_func ("/bidi/move-cursor-para", test_move_cursor_para);
  pango_test_add_func ("/bidi/sinhala-cursor", test_sinhala_cursor);
  pango_test_add_func ("/bidi/nested", test_bidi_nested);

  return pango_test_run ();
}
