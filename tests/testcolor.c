/* Pango
 * test-color.c: Test program for pango_color_parse()
 *
 * Copyright (C) 2002 Matthias Clasen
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

#include <pango/pango.h>
#include "pango-test.h"

typedef struct _ColorSpec {
  const char *spec;
  bool valid;
  int color_or_alpha;
  uint16_t red;
  uint16_t green;
  uint16_t blue;
  uint16_t alpha;
} ColorSpec;

#define COLOR 1
#define ALPHA 2
#define BOTH  3

static void
test_one_color (ColorSpec *spec)
{
  PangoColor color;
  bool accepted;
  uint16_t alpha;

  if (spec->color_or_alpha & COLOR)
    {
      accepted = pango_color_parse (&color, spec->spec);

      if (!spec->valid)
        {
          pango_assert_false (accepted);
        }
      else
        {
          pango_assert_true (accepted);
          pango_assert_cmpuint (color.red, ==, spec->red);
          pango_assert_cmpuint (color.green, ==, spec->green);
          pango_assert_cmpuint (color.blue, ==, spec->blue);
        }
    }

  if (spec->color_or_alpha & ALPHA)
    {
      accepted = pango_color_parse_with_alpha (&color, &alpha, spec->spec);

      if (!spec->valid)
        {
          pango_assert_false (accepted);
        }
      else
        {
          pango_assert_true (accepted);
          pango_assert_cmpuint (color.red, ==, spec->red);
          pango_assert_cmpuint (color.green, ==, spec->green);
          pango_assert_cmpuint (color.blue, ==, spec->blue);
          pango_assert_cmpuint (alpha, ==, spec->alpha);
        }
    }
}

ColorSpec specs [] = {
  { "#abc",          1, BOTH, 0xaaaa, 0xbbbb, 0xcccc, 0xffff },
  { "#aabbcc",       1, BOTH, 0xaaaa, 0xbbbb, 0xcccc, 0xffff },
  { "#aaabbbccc",    1, BOTH, 0xaaaa, 0xbbbb, 0xcccc, 0xffff },
  { "#100100100",    1, BOTH, 0x1001, 0x1001, 0x1001, 0xffff },
  { "#aaaabbbbcccc", 1, COLOR, 0xaaaa, 0xbbbb, 0xcccc, 0xffff },
  { "#fff",          1, BOTH, 0xffff, 0xffff, 0xffff, 0xffff },
  { "#ffffff",       1, BOTH, 0xffff, 0xffff, 0xffff, 0xffff },
  { "#fffffffff",    1, BOTH, 0xffff, 0xffff, 0xffff, 0xffff },
  { "#ffffffffffff", 1, COLOR, 0xffff, 0xffff, 0xffff, 0xffff },
  { "#000",          1, BOTH, 0x0000, 0x0000, 0x0000, 0xffff },
  { "#000000",       1, BOTH, 0x0000, 0x0000, 0x0000, 0xffff },
  { "#000000000",    1, BOTH, 0x0000, 0x0000, 0x0000, 0xffff },
  { "#000000000000", 1, COLOR, 0x0000, 0x0000, 0x0000, 0xffff },
  { "#AAAABBBBCCCC", 1, COLOR, 0xaaaa, 0xbbbb, 0xcccc, 0xffff },
  { "#aa bb cc ",    0, BOTH, 0, 0, 0, 0 },
  { "#aa bb ccc",    0, BOTH, 0, 0, 0, 0 },
  { "#ab",           0, BOTH, 0, 0, 0, 0 },
  { "#aabb",         0, COLOR, 0, 0, 0, 0 },
  { "#aaabb",        0, BOTH, 0, 0, 0, 0 },
  { "aaabb",         0, BOTH, 0, 0, 0, 0 },
  { "",              0, BOTH, 0, 0, 0, 0 },
  { "#",             0, BOTH, 0, 0, 0, 0 },
  { "##fff",         0, BOTH, 0, 0, 0, 0 },
  { "#0000ff+",      0, BOTH, 0, 0, 0, 0 },
  { "#0000f+",       0, BOTH, 0, 0, 0, 0 },
  { "#0x00x10x2",    0, BOTH, 0, 0, 0, 0 },
  { "#abcd",         1, ALPHA, 0xaaaa, 0xbbbb, 0xcccc, 0xdddd },
  { "#aabbccdd",     1, ALPHA, 0xaaaa, 0xbbbb, 0xcccc, 0xdddd },
  { "#aaaabbbbccccdddd",
                     1, ALPHA, 0xaaaa, 0xbbbb, 0xcccc, 0xdddd },
  { NULL,            0, BOTH, 0, 0, 0, 0 }
};

static void
test_color (void)
{
  ColorSpec *spec;

  for (spec = specs; spec->spec; spec++)
    test_one_color (spec);
}

static void
test_color_copy (void)
{
  PangoColor orig = { 0, 200, 5000 };
  PangoColor *copy;

  copy = pango_color_copy (&orig);

  pango_assert_cmpint (orig.red, ==, copy->red);
  pango_assert_cmpint (orig.green, ==, copy->green);
  pango_assert_cmpint (orig.blue, ==, copy->blue);

  pango_color_free (copy);
}

static void
test_color_serialize (void)
{
  PangoColor orig = { 0, 200, 5000 };
  char *string;

  string = pango_color_to_string (&orig);

  pango_assert_cmpstr (string, ==, "#000000c81388");

  pb_free (string);
}

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/color/parse", test_color);
  pango_test_add_func ("/color/copy", test_color_copy);
  pango_test_add_func ("/color/serialize", test_color_serialize);

  return pango_test_run ();
}
