/* Pango
 * testboundaries.c: Test text boundary algorithms
 *
 * Copyright (C) 1999-2000 Red Hat Software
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

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "pango-test.h"
#include <pango/pango.h>
#include "test-error.h"

#ifndef _WIN32
#include <unistd.h>
#endif

#define CHFORMAT "%0#6x"

/* FIXME for now this just tests that the breaking of some sample
 * text conforms to certain rules and invariants. But eventually
 * we should also have test-result pairs, i.e. a string and some
 * encoding of the correct way to break the string, to check
 * more precisely that things worked
 */


static int offset = 0;
static int line = 0;
static uint32_t current_wc = 0;
static const char *line_start = NULL;
static const char *line_end = NULL;

typedef void (* CharForeachFunc) (uint32_t      wc,
				  uint32_t      prev_wc,
				  uint32_t      next_wc,
				  PbUnicodeType  type,
				  PbUnicodeType  prev_type,
				  PbUnicodeType  next_type,
				  PangoLogAttr *attr,
				  PangoLogAttr *prev_attr,
				  PangoLogAttr *next_attr,
				  void *      data);

static void
log_attr_foreach (const char     *text,
		  PangoLogAttr   *attrs,
		  CharForeachFunc func,
		  void *        data)
{
  const char *next = text;
  int length = strlen (text);
  const char *end = text + length;
  int i = 0;
  uint32_t prev_wc;
  uint32_t next_wc;
  PbUnicodeType prev_type;
  PbUnicodeType next_type;

  if (next == end)
    return;

  offset = 0;
  line = 1;

  prev_type = (PbUnicodeType) -1;
  prev_wc = 0;

  next_wc = pb_utf8_get_char (next);
  next_type = pb_unichar_type (next_wc);

  line_start = text;
  line_end = text;

  while (next_wc != 0)
    {
      PbUnicodeType type;
      uint32_t wc;

      wc = next_wc;
      type = next_type;

      current_wc = wc;

      next = pb_utf8_next_char (next);
      line_end = next;

      if (next >= end)
	next_wc = 0;
      else
	next_wc = pb_utf8_get_char (next);

      if (next_wc)
	next_type = pb_unichar_type (next_wc);

      (* func) (wc, prev_wc, next_wc,
		type, prev_type, next_type,
		&attrs[i],
		i != 0 ? &attrs[i-1] : NULL,
		next_wc != 0 ? &attrs[i+1] : NULL,
		data);

      prev_type = type;
      prev_wc = wc;
      ++i;
      ++offset;
      if (wc == '\n')
	{
	  ++line;
	  offset = 0;
	  line_start = next;
	  line_end = next;
	}
    }
}

static void
check_line_char (uint32_t      wc,
		 uint32_t      prev_wc,
		 uint32_t      next_wc,
		 PbUnicodeType  type,
		 PbUnicodeType  prev_type,
		 PbUnicodeType  next_type,
		 PangoLogAttr *attr,
		 PangoLogAttr *prev_attr,
		 PangoLogAttr *next_attr,
		 void *      data)
{
  PbUnicodeBreakType break_type;
  PbUnicodeBreakType prev_break_type;

  break_type = pb_unichar_break_type (wc);
  if (prev_wc)
    prev_break_type = pb_unichar_break_type (prev_wc);
  else
    prev_break_type = PB_UNICODE_BREAK_UNKNOWN;

  if (wc == '\n')
    {
      if (prev_wc == '\r')
	{
          if (pango_test_verbose ()) if (pango_test_verbose ()) pango_test_message ("Do not line break between \\r and \\n");
          pango_assert_false (attr->is_line_break);
	}

      if (next_attr != NULL)
        {
          if (pango_test_verbose ()) pango_test_message ("Line break after \\n");
          pango_assert_true (next_attr->is_line_break);
	}
    }

  if (attr->is_line_break)
    {
      if (pango_test_verbose ()) pango_test_message ("first char in string should not be marked as a line break");
      pango_assert_false (prev_wc == 0);
    }

  if (break_type == PB_UNICODE_BREAK_SPACE)
    {
      if (pango_test_verbose ()) pango_test_message ("can't break lines before a space unless a mandatory break char precedes it or a combining mark follows; prev char was: " CHFORMAT, prev_wc);
      pango_assert_false (attr->is_line_break && prev_attr != NULL &&
                      !attr->is_mandatory_break &&
                      !(next_wc && pb_unichar_break_type (next_wc) == PB_UNICODE_BREAK_COMBINING_MARK));
    }

  if (attr->is_mandatory_break)
    {
      if (pango_test_verbose ()) pango_test_message ("mandatory breaks must also be marked as regular breaks");
      pango_assert_true (attr->is_line_break);
    }


  /* FIXME use the break tables from break.c to automatically
   * check invariants for each cell in the table. Shouldn't
   * be that hard to do.
   */

  if (pango_test_verbose ()) pango_test_message ("can't break between two open punctuation chars");
  pango_assert_false (break_type == PB_UNICODE_BREAK_OPEN_PUNCTUATION &&
                  prev_break_type == PB_UNICODE_BREAK_OPEN_PUNCTUATION &&
                  attr->is_line_break &&
                  !attr->is_mandatory_break);

  if (pango_test_verbose ()) pango_test_message ("can't break between two close punctuation chars");
  pango_assert_false (break_type == PB_UNICODE_BREAK_CLOSE_PUNCTUATION &&
                  prev_break_type == PB_UNICODE_BREAK_CLOSE_PUNCTUATION &&
                  attr->is_line_break &&
                  !attr->is_mandatory_break);

  if (pango_test_verbose ()) pango_test_message ("can't break letter-quotemark sequence");
  pango_assert_false (break_type == PB_UNICODE_BREAK_QUOTATION &&
                  prev_break_type == PB_UNICODE_BREAK_ALPHABETIC &&
                  attr->is_line_break &&
                  !attr->is_mandatory_break);
}

static void
check_line_invariants (const char   *text,
		       PangoLogAttr *attrs)
{
  log_attr_foreach (text, attrs, check_line_char, NULL);
}

static void
check_word_invariants (const char   *text,
		       PangoLogAttr *attrs)
{


}

static void
check_sentence_invariants (const char   *text,
			   PangoLogAttr *attrs)
{


}

static void
check_grapheme_invariants (const char   *text,
			   PangoLogAttr *attrs)
{


}

#if 0
static void print_sentences (const char   *text,
			     PangoLogAttr *attrs);
static void
print_sentences (const char   *text,
		 PangoLogAttr *attrs)
{
  const char *p;
  const char *last;
  int i = 0;

  last = text;
  p = text;

  while (*p)
    {
      if (attrs[i].is_sentence_boundary)
	{
	  char *s = pb_strndup (last, p - last);
	  printf ("%s\n", s);
	  pb_free (s);
	  last = p;
	}

      p = pb_utf8_next_char (p);
      ++i;
    }
}
#endif

static void
check_invariants (const char *text)
{
  int len;
  PangoLogAttr *attrs;

  pango_assert_true (pb_utf8_validate (text, -1, NULL));

  len = pb_utf8_strlen (text, -1);
  attrs = pb_new0 (PangoLogAttr, len + 1);

  pango_get_log_attrs (text,
		       -1,
		       0,
		       pango_language_from_string ("C"),
		       attrs,
		       len + 1);

  check_line_invariants (text, attrs);
  check_sentence_invariants (text, attrs);
  check_grapheme_invariants (text, attrs);
  check_word_invariants (text, attrs);

#if 0
  print_sentences (text, attrs);
#endif

  pb_free (attrs);
}

static void
test_boundaries (void)
{
  const char *filename;
  PangoError *error = NULL;
  char *text;

  filename = pango_test_get_filename (PANGO_TEST_DIST, "boundaries.utf8", NULL);

  if (pango_test_verbose ()) pango_test_message ("sample file: %s\n", filename);

  pango_test_get_file_contents (filename, &text, NULL, &error);
  pango_assert_no_error (error);

  check_invariants (text);

  pb_free (text);
}

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/text/boundaries", test_boundaries);

  return pango_test_run ();
}
