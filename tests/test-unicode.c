/* Test the Unicode functions of the base layer.
 *
 * The expected values come from the Unicode 17.0.0 data. They were first
 * checked against GLib 2.90 for all code points. The test keeps a hash of
 * the results for all code points, so that a change in the tables is found.
 */

#include "pango-test.h"
#include "script-nicks.h"

#include <string.h>

/* FNV-1a, 64 bit. */
static uint64_t
hash_u32 (uint64_t h, uint32_t v)
{
  for (int i = 0; i < 4; i++)
    {
      h ^= (v >> (8 * i)) & 0xff;
      h *= 0x100000001b3ULL;
    }

  return h;
}

static uint64_t
hash_str (uint64_t h, const char *s)
{
  for (; *s; s++)
    {
      h ^= (unsigned char) *s;
      h *= 0x100000001b3ULL;
    }

  return hash_u32 (h, 0xffffffffu);
}

static void
test_all_code_points (void)
{
  uint64_t h_props = 0xcbf29ce484222325ULL;
  uint64_t h_case = 0xcbf29ce484222325ULL;

  for (uint32_t ch = 0; ch <= 0x10FFFF; ch++)
    {
      uint32_t m = 0, a = 0, b = 0;
      bool r;

      h_props = hash_u32 (h_props, (uint32_t) pb_unichar_type (ch));
      h_props = hash_u32 (h_props, (uint32_t) pb_unichar_break_type (ch));
      h_props = hash_u32 (h_props, (uint32_t) pb_unichar_get_script (ch));
      h_props = hash_u32 (h_props, pb_unichar_iswide (ch));
      h_props = hash_u32 (h_props, pb_unichar_iszerowidth (ch));
      h_props = hash_u32 (h_props, pb_unichar_isalnum (ch));
      h_props = hash_u32 (h_props, pb_unichar_isalpha (ch));
      h_props = hash_u32 (h_props, pb_unichar_islower (ch));
      h_props = hash_u32 (h_props, pb_unichar_toupper (ch));
      h_props = hash_u32 (h_props, pb_unichar_tolower (ch));
      h_props = hash_u32 (h_props, pb_unichar_totitle (ch));

      r = pb_unichar_get_mirror_char (ch, &m);
      h_props = hash_u32 (h_props, r);
      h_props = hash_u32 (h_props, m);

      r = pb_unichar_decompose (ch, &a, &b);
      h_props = hash_u32 (h_props, r);
      if (r)
        {
          h_props = hash_u32 (h_props, a);
          h_props = hash_u32 (h_props, b);
        }

      if (ch < 0xD800 || ch > 0xDFFF)
        {
          char buf[8];
          int n = pb_unichar_to_utf8 (ch, buf);
          char *s;

          buf[n] = 0;

          s = pb_utf8_casefold (buf, -1);
          h_case = hash_str (h_case, s);
          pb_free (s);

          s = pb_utf8_strdown (buf, -1);
          h_case = hash_str (h_case, s);
          pb_free (s);

          s = pb_utf8_strup (buf, -1);
          h_case = hash_str (h_case, s);
          pb_free (s);
        }
    }

  if (pango_test_verbose ())
    pango_test_message ("properties 0x%016llxULL, case 0x%016llxULL",
                        (unsigned long long) h_props, (unsigned long long) h_case);

  pango_assert_true (h_props == 0xa26b8071dc607e1eULL);
  pango_assert_true (h_case == 0x1c43dfac67016ec7ULL);
}

static void
test_scripts (void)
{
  pango_assert_cmpint ((int) PB_N_ELEMENTS (script_nicks), ==, PB_UNICODE_N_SCRIPTS);

  pango_assert_cmpstr (script_nicks[PB_UNICODE_SCRIPT_COMMON], ==, "common");
  pango_assert_cmpstr (script_nicks[PB_UNICODE_SCRIPT_LATIN], ==, "latin");
  pango_assert_cmpstr (script_nicks[PB_UNICODE_SCRIPT_HEBREW], ==, "hebrew");
  pango_assert_cmpstr (script_nicks[PB_UNICODE_SCRIPT_NKO], ==, "nko");
  pango_assert_cmpstr (script_nicks[PB_UNICODE_SCRIPT_OLD_ITALIC], ==, "old-italic");

  pango_assert_cmpuint (pb_script_to_iso15924 (PB_UNICODE_SCRIPT_LATIN), ==, 0x4c61746e);
  pango_assert_cmpuint (pb_script_to_iso15924 (PB_UNICODE_SCRIPT_COMMON), ==, 0x5a797979);
  pango_assert_cmpuint (pb_script_to_iso15924 (PB_UNICODE_SCRIPT_UNKNOWN), ==, 0x5a7a7a7a);

  for (int i = 0; i < PB_UNICODE_N_SCRIPTS; i++)
    pango_assert_cmpint (pb_script_from_iso15924 (pb_script_to_iso15924 (i)), ==, i);

  pango_assert_cmpint (pb_script_from_iso15924 (0), ==, PB_UNICODE_SCRIPT_INVALID_CODE);
  pango_assert_cmpint (pb_script_from_iso15924 (0x41424344), ==, PB_UNICODE_SCRIPT_UNKNOWN);
}

static void
test_strings (void)
{
  static const struct {
    const char *in, *fold, *down, *up;
  } strings[] = {
    { "", "", "", "" },
    { "abc", "abc", "abc", "ABC" },
    { "ABC", "abc", "abc", "ABC" },
    { "Stra\xc3""\x9f""e", "strasse", "stra\xc3""\x9f""e", "STRASSE" },
    { "\xce""\x91""\xce""\xa3""", "\xce""\xb1""\xcf""\x83""", "\xce""\xb1""\xcf""\x82""", "\xce""\x91""\xce""\xa3""" },
    { "\xce""\x91""\xce""\xa3"" \xce""\x92""", "\xce""\xb1""\xcf""\x83"" \xce""\xb2""", "\xce""\xb1""\xcf""\x82"" \xce""\xb2""", "\xce""\x91""\xce""\xa3"" \xce""\x92""" },
    { "\xce""\xa3""", "\xcf""\x83""", "\xcf""\x82""", "\xce""\xa3""" },
    { "\xce""\xa3""\xce""\x91""", "\xcf""\x83""\xce""\xb1""", "\xcf""\x83""\xce""\xb1""", "\xce""\xa3""\xce""\x91""" },
    { "\xc4""\xb0""stanbul", "i\xcc""\x87""stanbul", "i\xcc""\x87""stanbul", "\xc4""\xb0""STANBUL" },
    { "\xc7""\x85""", "\xc7""\x86""", "\xc7""\x86""", "\xc7""\x84""" },
    { "\xc5""\x89""", "\xca""\xbc""n", "\xc5""\x89""", "\xca""\xbc""N" },
    { "\xef""\xac""\x83""", "ffi", "\xef""\xac""\x83""", "FFI" },
    { "\xcd""\x85""", "\xce""\xb9""", "\xcd""\x85""", "\xce""\x99""" },
    { "\xcc""\x81""\xcd""\x85""a", "\xcc""\x81""\xce""\xb9""a", "\xcc""\x81""\xcd""\x85""a", "\xcc""\x81""\xce""\x99""A" },
    { "\xe1""\xbe""\x80""", "\xe1""\xbc""\x80""\xce""\xb9""", "\xe1""\xbe""\x80""", "\xe1""\xbc""\x88""\xce""\x99""" },
    { "Hello, World", "hello, world", "hello, world", "HELLO, WORLD" },
    { "\xce""\x8c""\xce""\xa3""\xce""\x9f""\xce""\xa3""", "\xcf""\x8c""\xcf""\x83""\xce""\xbf""\xcf""\x83""", "\xcf""\x8c""\xcf""\x83""\xce""\xbf""\xcf""\x82""", "\xce""\x8c""\xce""\xa3""\xce""\x9f""\xce""\xa3""" },
    { "\xc7""\x86""\xc7""\x88""", "\xc7""\x86""\xc7""\x89""", "\xc7""\x86""\xc7""\x89""", "\xc7""\x84""\xc7""\x87""" },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (strings); i++)
    {
      char *s;

      s = pb_utf8_casefold (strings[i].in, -1);
      pango_assert_cmpstr (s, ==, strings[i].fold);
      pb_free (s);

      s = pb_utf8_strdown (strings[i].in, -1);
      pango_assert_cmpstr (s, ==, strings[i].down);
      pb_free (s);

      s = pb_utf8_strup (strings[i].in, -1);
      pango_assert_cmpstr (s, ==, strings[i].up);
      pb_free (s);
    }
}

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/unicode/all-code-points", test_all_code_points);
  pango_test_add_func ("/unicode/scripts", test_scripts);
  pango_test_add_func ("/unicode/strings", test_strings);

  return pango_test_run ();
}
