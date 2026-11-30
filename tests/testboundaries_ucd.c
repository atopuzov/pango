/* Pango
 * testboundaries_ucd.c: Test text boundary algorithms with test data from
 *                       Unicode Character Database.
 *
 * Copyright (C) 2003 Noah Levitt
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include "pango-test.h"
#include "config.h"
#include <pango/pango.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

/* #define ENABLE_UNICODE_ZERO_CODE_POINT_TEST_CASE 1 */

static bool failed = false;

/* PangoLogAttr has to be the same size as unsigned int or this hack breaks */
typedef union
{
  PangoLogAttr attr;
  unsigned int bits;
}
AttrBits;

/* counts the number of multiplication and divison signs up to the first
 * '#' or null character */
static int
count_attrs (char *line)
{
  uint32_t ch;
  char *p = line;
  int count = 0;

  for (;;)
    {
      ch = pb_utf8_get_char (p);

      switch (ch)
        {
        /* MULTIPLICATION SIGN, DIVISION SIGN */
        case 0x00d7: case 0x00f7:
          count++;
          break;

        /* null char, NUMBER SIGN */
        case 0x0000: case 0x0023:
          return count;

        default:
          break;
        }

      p = pb_utf8_next_char (p);
    }
  /* not reached */
}

static bool
parse_line (char *line,
            AttrBits bits,
            char **str_return,
            int *num_chars,
            PangoLogAttr **attr_return,
            int *num_attrs)
{
  PbString *gs;
  uint32_t ch, character;
  char *p, *q;
  int i;
  AttrBits temp_attr;

  *num_attrs = count_attrs (line);
  *attr_return = pb_new (PangoLogAttr, *num_attrs);

  p = line;
  i = 0;
  gs = pb_string_new (NULL);

  for (;;)
    {
      temp_attr.bits = 0;

      /* skip white space */
      do
        {
          ch = pb_utf8_get_char (p);
          p = pb_utf8_next_char (p);
        }
      while (pango_test_unichar_isspace (ch));

      switch (ch)
        {
        case 0x00f7: /* DIVISION SIGN: boundary here */
          temp_attr.bits |= bits.bits;
          PB_FALLTHROUGH;

        case 0x00d7: /* MULTIPLICATION SIGN: no boundary here */
          break;

        case 0x0000:
        case 0x0023: 
          *str_return = pb_string_free (gs, false);
          return true;

        default: /* unexpected character */
          pb_free (*attr_return);
          return false;
        }

      (*attr_return)[i] = temp_attr.attr;

      /* skip white space */
      do
        {
          ch = pb_utf8_get_char (p);
          p = pb_utf8_next_char (p);
        }
      while (pango_test_unichar_isspace (ch));
      p = pb_utf8_prev_char (p);

      if (ch == 0x0023 || ch == 0x0000)
        {
          *num_chars = gs->len;
          *str_return = pb_string_free (gs, false);
          return true;
        }

      character = strtoul (p, &q, 16);
      if (q < p + 4 || q > p + 6 || character > 0x10ffff)
        {
          pb_free (*attr_return);
          return false;
        }

#ifndef ENABLE_UNICODE_ZERO_CODE_POINT_TEST_CASE
      if (character == 0x0000)
        {
          *num_attrs = 0;
          *num_chars = gs->len;
          *str_return = pb_string_free (gs, false);
          return true;
	}
#endif

      p = q;

      gs = pb_string_append_unichar (gs, character);

      i++;
    }
}

static bool
attrs_equal (PangoLogAttr *attrs1,
             PangoLogAttr *attrs2,
             int len,
             AttrBits bits)
{
  AttrBits a, b;
  int i;

  for (i = 0;  i < len;  i++)
    {
      a.bits = 0;
      a.attr = attrs1[i];

      b.bits = 0;
      b.attr = attrs2[i];

      /* can't do a straight comparison because the bitmask may have
       * multiple bits set, and as long as attr&bitmask is not zero, it
       * counts as being set */
      if (((a.bits & bits.bits) && !(b.bits & bits.bits)) ||
          (!(a.bits & bits.bits) && (b.bits & bits.bits)))
        return false;
    }

  return true;
}

static char *
make_test_string (char *string, 
                  PangoLogAttr *attrs, 
                  AttrBits bits)
{
  PbString *gs = pb_string_new (NULL);
  int i = 0;
  AttrBits a;
  char *p = string;
  uint32_t ch;

  for (;;)
    {
      a.bits = 0;
      a.attr = attrs[i];
      if ((a.bits & bits.bits) != 0)
        gs = pb_string_append_unichar (gs, 0x00f7);
      else
        gs = pb_string_append_unichar (gs, 0x00d7);

      pb_string_append_c (gs, ' ');

      if (*p == '\0')
        break;

      ch = pb_utf8_get_char (p);
      pb_string_append_printf (gs, "%04X ", ch);

      p = pb_utf8_next_char (p);
      i++;
    }

  return pb_string_free (gs, false);
}

static void
do_test (const char *filename,
         AttrBits bits)
{
  char *contents = NULL;
  const char *cursor;
  char *line;
  size_t length;
  PangoError *error;
  char *string;
  int num_chars = 0;
  PangoLogAttr *expected_attrs;
  int num_attrs;
  int i;

  error = NULL;
  pango_test_get_file_contents (filename, &contents, &length, &error);
  if (pango_error_matches (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_NOENT))
    {
      pango_test_skip ("Test file not found");
      pango_error_free (error);
      return;
    }

  pango_assert_no_error (error);

  if (pango_test_verbose ()) pango_test_message ("Filename: %s", filename);

  cursor = contents;
  i = 1;
  for (;;)
    {
      const char *eol;

      if (*cursor == '\0')
        goto done;

      eol = strchr (cursor, '\n');
      length = eol ? (size_t) (eol - cursor) : strlen (cursor);
      line = pb_strndup (cursor, length);
      cursor += length + (eol ? 1 : 0);

      if (pango_test_verbose ()) pango_test_message ("Parsing line: %s", line);
      pango_assert_true (parse_line (line, bits, &string, &num_chars, &expected_attrs, &num_attrs));

      if (num_attrs > 0)
        {
          PangoLogAttr *attrs = pb_new0 (PangoLogAttr, num_attrs);
#ifdef ENABLE_UNICODE_ZERO_CODE_POINT_TEST_CASE
          pango_get_log_attrs (string, num_chars, 0, pango_language_from_string ("C"), attrs, num_attrs);
#else
          pango_get_log_attrs (string, -1, 0, pango_language_from_string ("C"), attrs, num_attrs);
#endif

          if (! attrs_equal (attrs, expected_attrs, num_attrs, bits))
            {
              char *str = make_test_string (string, attrs, bits);
              char *comments = strchr (line, '#');
              if (comments) /* don't print the # comment in the error message.  print it separately */
	        {
		  *comments = '\0';
		  comments++;
		}
	      else
	        {
		  comments = (char *)"";
		}

              if (pango_test_verbose ()) pango_test_message ("%s: line %d failed", filename, i);
              if (pango_test_verbose ()) pango_test_message ("   expected: %s", line);
              if (pango_test_verbose ()) pango_test_message ("   returned: %s", str);
              if (pango_test_verbose ()) pango_test_message ("   comments: %s", comments);

              pb_free (str);
              failed = true;
            }
          pb_free (attrs);
        }
      pb_free (string);
      pb_free (expected_attrs);
      pb_free (line);

      i++;
    }

done:
  pb_free (contents);
  if (error)
    pango_error_free (error);

  pango_assert_true (!failed);
}

static void
test_grapheme_break (void)
{
  const char *filename;
  AttrBits bits;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "GraphemeBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_cursor_position = 1;
  do_test (filename, bits);
}

static void
test_emoji_break (void)
{
  const char *filename;
  AttrBits bits;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "EmojiBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_cursor_position = 1;
  do_test (filename, bits);
}

static void
test_char_break (void)
{
  const char *filename;
  AttrBits bits;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "CharBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_char_break = 1;
  do_test (filename, bits);
}

static void
test_word_break (void)
{
  const char *filename;
  AttrBits bits;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "WordBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_word_boundary = 1;
  do_test (filename, bits);
}

static void
test_sentence_break (void)
{
  const char *filename;
  AttrBits bits;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "SentenceBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_sentence_boundary = 1;
  do_test (filename, bits);
}

static void
test_line_break (void)
{
  const char *filename;
  AttrBits bits;

#ifdef HAVE_LIBTHAI
  pango_test_skip ("Compiled with libthai, skip the line break test.");
  return;
#endif

  filename = pango_test_get_filename (PANGO_TEST_DIST, "LineBreakTest.txt", NULL);
  bits.bits = 0;
  bits.attr.is_line_break = 1;
  bits.attr.is_mandatory_break = 1;

  do_test (filename, bits);
}


int
main (int argc,
      char **argv)
{
  setlocale (LC_ALL, "");

  pango_test_init (&argc, &argv);
  pango_test_set_nonfatal_assertions ();

  pango_test_add_func ("/text/break/grapheme", test_grapheme_break);
  pango_test_add_func ("/text/break/word", test_word_break);
  pango_test_add_func ("/text/break/sentence", test_sentence_break);
  pango_test_add_func ("/text/break/line", test_line_break);
  pango_test_add_func ("/text/break/emoji", test_emoji_break);
  pango_test_add_func ("/text/break/char", test_char_break);

  return pango_test_run ();
}
