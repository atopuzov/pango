/* Pango
 * pango-unicode.c: Unicode property lookups
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdlib.h>
#include <string.h>

#include "pango-unicode-private.h"
#include "pango-unicode-tables.h"

_Static_assert (PB_UNICODE_BREAK_UNAMBIGUOUS_HYPHEN == 48, "break type order");
_Static_assert (PB_UNICODE_BREAK_CLOSE_PARENTHESIS == 36, "break type order");

#define TYPE_BIT(t) (1u << (t))

#define IS_ALPHA_TYPE(t) ((TYPE_BIT (t) & \
  (TYPE_BIT (PB_UNICODE_LOWERCASE_LETTER) | TYPE_BIT (PB_UNICODE_UPPERCASE_LETTER) | \
   TYPE_BIT (PB_UNICODE_TITLECASE_LETTER) | TYPE_BIT (PB_UNICODE_MODIFIER_LETTER) | \
   TYPE_BIT (PB_UNICODE_OTHER_LETTER))) != 0)

#define IS_ALNUM_TYPE(t) (IS_ALPHA_TYPE (t) || ((TYPE_BIT (t) & \
  (TYPE_BIT (PB_UNICODE_DECIMAL_NUMBER) | TYPE_BIT (PB_UNICODE_LETTER_NUMBER) | \
   TYPE_BIT (PB_UNICODE_OTHER_NUMBER))) != 0))

#define IS_MARK_TYPE(t) ((TYPE_BIT (t) & \
  (TYPE_BIT (PB_UNICODE_NON_SPACING_MARK) | TYPE_BIT (PB_UNICODE_SPACING_MARK) | \
   TYPE_BIT (PB_UNICODE_ENCLOSING_MARK))) != 0)

PbUnicodeType
pb_unichar_type (uint32_t ch)
{
  if (ch > PB_UNICODE_LAST_CHAR)
    return PB_UNICODE_UNASSIGNED;

  return (PbUnicodeType) pb_type_page_data[pb_type_page_index[ch >> 8]][ch & 0xff];
}

PbUnicodeBreakType
pb_unichar_break_type (uint32_t ch)
{
  if (ch > PB_UNICODE_LAST_CHAR)
    return PB_UNICODE_BREAK_UNKNOWN;

  return (PbUnicodeBreakType) pb_break_page_data[pb_break_page_index[ch >> 8]][ch & 0xff];
}

static int
script_tag_compare (const void *key, const void *elt)
{
  uint32_t tag = *(const uint32_t *) key;
  const struct PbUnicodeScriptTag *e = elt;

  if (tag < e->tag)
    return -1;
  if (tag > e->tag)
    return 1;
  return 0;
}

#define MAKE_TAG(a, b, c, d) \
  ((uint32_t) (((uint8_t) (a) << 24) | ((uint8_t) (b) << 16) | ((uint8_t) (c) << 8) | (uint8_t) (d)))

uint32_t
pb_script_to_iso15924 (int script)
{
  const char *t;

  if (script == PB_UNICODE_SCRIPT_INVALID_CODE)
    return 0;

  if (script < 0 || script >= PB_UNICODE_N_SCRIPTS)
    return 0x5A7A7A7A; /* Zzzz */

  t = pb_script_tags[script];
  return MAKE_TAG (t[0], t[1], t[2], t[3]);
}

int
pb_script_from_iso15924 (uint32_t iso15924)
{
  const struct PbUnicodeScriptTag *e;

  if (!iso15924)
    return PB_UNICODE_SCRIPT_INVALID_CODE;

  e = bsearch (&iso15924, pb_script_by_tag, PB_UNICODE_N_SCRIPTS,
               sizeof (struct PbUnicodeScriptTag), script_tag_compare);
  return e ? e->script : PB_UNICODE_SCRIPT_UNKNOWN;
}

int
pb_unichar_get_script (uint32_t ch)
{
  if (ch > PB_UNICODE_LAST_CHAR)
    return PB_UNICODE_SCRIPT_UNKNOWN;

  return pb_script_page_data[pb_script_page_index[ch >> 8]][ch & 0xff];
}

bool
pb_unichar_decompose (uint32_t ch, uint32_t *a, uint32_t *b)
{
  hb_codepoint_t ra, rb;

  if (!hb_unicode_decompose (hb_unicode_funcs_get_default (), ch, &ra, &rb))
    return false;

  *a = ra;
  *b = rb;
  return true;
}

static const struct PbUnicodeInterval pb_default_wide_blocks[] = {
  { 0x3400, 0x4dbf },
  { 0x4e00, 0x9fff },
  { 0xf900, 0xfaff },
  { 0x20000, 0x2fffd },
  { 0x30000, 0x3fffd }
};

static int
interval_compare (const void *key, const void *elt)
{
  uint32_t c = *(const uint32_t *) key;
  const struct PbUnicodeInterval *interval = elt;

  if (c < interval->start)
    return -1;
  if (c > interval->end)
    return 1;
  return 0;
}

bool
pb_unichar_iswide (uint32_t ch)
{
  if (ch < pb_unicode_wide[0].start)
    return false;

  if (bsearch (&ch, pb_unicode_wide, sizeof pb_unicode_wide / sizeof pb_unicode_wide[0],
               sizeof pb_unicode_wide[0], interval_compare))
    return true;

  if (pb_unichar_type (ch) == PB_UNICODE_UNASSIGNED &&
      bsearch (&ch, pb_default_wide_blocks,
               sizeof pb_default_wide_blocks / sizeof pb_default_wide_blocks[0],
               sizeof pb_default_wide_blocks[0], interval_compare))
    return true;

  return false;
}

bool
pb_unichar_iszerowidth (uint32_t ch)
{
  PbUnicodeType t;

  if (ch == 0x00AD)
    return false;

  t = pb_unichar_type (ch);
  if (t == PB_UNICODE_NON_SPACING_MARK ||
      t == PB_UNICODE_ENCLOSING_MARK ||
      t == PB_UNICODE_FORMAT)
    return true;

  /* Jamo medial vowels and final consonants, and the zero-width space. */
  if ((ch >= 0x1160 && ch < 0x1200) ||
      (ch >= 0xD7B0 && ch < 0xD800) ||
      ch == 0x200B)
    return true;

  return false;
}

bool
pb_unichar_isalnum (uint32_t ch)
{
  return IS_ALNUM_TYPE (pb_unichar_type (ch));
}

bool
pb_unichar_isalpha (uint32_t ch)
{
  return IS_ALPHA_TYPE (pb_unichar_type (ch));
}

bool
pb_unichar_islower (uint32_t ch)
{
  return pb_unichar_type (ch) == PB_UNICODE_LOWERCASE_LETTER;
}

static int
map_compare (const void *key, const void *elt)
{
  uint32_t c = *(const uint32_t *) key;
  const struct PbUnicodeMap *m = elt;

  if (c < m->from)
    return -1;
  if (c > m->from)
    return 1;
  return 0;
}

static uint32_t
map_lookup (const struct PbUnicodeMap *table, size_t n, uint32_t ch)
{
  const struct PbUnicodeMap *m = bsearch (&ch, table, n, sizeof (struct PbUnicodeMap), map_compare);

  return m ? m->to : 0;
}

#define N_ELEMENTS(a) (sizeof (a) / sizeof ((a)[0]))

bool
pb_unichar_get_mirror_char (uint32_t ch, uint32_t *mirrored_ch)
{
  uint32_t mirrored = map_lookup (pb_mirror, N_ELEMENTS (pb_mirror), ch);

  if (!mirrored)
    mirrored = ch;

  if (mirrored_ch)
    *mirrored_ch = mirrored;

  return mirrored != ch;
}

uint32_t
pb_unichar_toupper (uint32_t c)
{
  PbUnicodeType t = pb_unichar_type (c);

  if (t == PB_UNICODE_LOWERCASE_LETTER)
    {
      uint32_t val = map_lookup (pb_simple_upper, N_ELEMENTS (pb_simple_upper), c);

      return val ? val : c;
    }
  else if (t == PB_UNICODE_TITLECASE_LETTER)
    {
      for (size_t i = 0; i < N_ELEMENTS (pb_title_table); i++)
        {
          if (pb_title_table[i][0] == c)
            return pb_title_table[i][1] ? pb_title_table[i][1] : c;
        }
    }

  return c;
}

uint32_t
pb_unichar_tolower (uint32_t c)
{
  PbUnicodeType t = pb_unichar_type (c);

  if (t == PB_UNICODE_UPPERCASE_LETTER)
    {
      uint32_t val = map_lookup (pb_simple_lower, N_ELEMENTS (pb_simple_lower), c);

      return val ? val : c;
    }
  else if (t == PB_UNICODE_TITLECASE_LETTER)
    {
      for (size_t i = 0; i < N_ELEMENTS (pb_title_table); i++)
        {
          if (pb_title_table[i][0] == c)
            return pb_title_table[i][2];
        }
    }

  return c;
}

uint32_t
pb_unichar_totitle (uint32_t c)
{
  if (c == 0)
    return c;

  for (size_t i = 0; i < N_ELEMENTS (pb_title_table); i++)
    {
      if (pb_title_table[i][0] == c ||
          pb_title_table[i][1] == c ||
          pb_title_table[i][2] == c)
        return pb_title_table[i][0];
    }

  if (pb_unichar_type (c) == PB_UNICODE_LOWERCASE_LETTER)
    return pb_unichar_toupper (c);

  return c;
}

/* UTF-8 helpers. The text must be valid UTF-8. */

static const uint8_t utf8_skip[256] = {
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
  3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,5,5,5,5,6,6,1,1
};

static uint32_t
utf8_get_char (const char *p)
{
  const uint8_t *s = (const uint8_t *) p;
  uint32_t c = s[0];
  int len = utf8_skip[c];
  int i;

  if (len == 1)
    return c;

  c &= 0x7f >> len;
  for (i = 1; i < len; i++)
    c = (c << 6) | (s[i] & 0x3f);

  return c;
}

static const char *
utf8_next (const char *p)
{
  return p + utf8_skip[(uint8_t) *p];
}

typedef struct
{
  char  *data;
  size_t len;
  size_t alloc;
} Buffer;

static void
buffer_append (Buffer *b, const char *s, size_t n)
{
  if (b->len + n + 1 > b->alloc)
    {
      size_t alloc = b->alloc ? b->alloc : 16;

      while (alloc < b->len + n + 1)
        alloc *= 2;
      b->data = realloc (b->data, alloc);
      if (!b->data)
        abort ();
      b->alloc = alloc;
    }
  memcpy (b->data + b->len, s, n);
  b->len += n;
  b->data[b->len] = 0;
}

static void
buffer_append_char (Buffer *b, uint32_t c)
{
  char tmp[4];
  size_t n;

  if (c < 0x80)
    {
      tmp[0] = (char) c;
      n = 1;
    }
  else if (c < 0x800)
    {
      tmp[0] = (char) (0xc0 | (c >> 6));
      tmp[1] = (char) (0x80 | (c & 0x3f));
      n = 2;
    }
  else if (c < 0x10000)
    {
      char t3[4];

      t3[0] = (char) (0xe0 | (c >> 12));
      t3[1] = (char) (0x80 | ((c >> 6) & 0x3f));
      t3[2] = (char) (0x80 | (c & 0x3f));
      memcpy (tmp, t3, 3);
      n = 3;
    }
  else
    {
      char t4[4];

      t4[0] = (char) (0xf0 | (c >> 18));
      t4[1] = (char) (0x80 | ((c >> 12) & 0x3f));
      t4[2] = (char) (0x80 | ((c >> 6) & 0x3f));
      t4[3] = (char) (0x80 | (c & 0x3f));
      memcpy (tmp, t4, 4);
      n = 4;
    }

  buffer_append (b, tmp, n);
}

static char *
buffer_finish (Buffer *b)
{
  if (!b->data)
    {
      b->data = malloc (1);
      if (!b->data)
        abort ();
      b->data[0] = 0;
    }
  return b->data;
}

static int
string_compare (const void *key, const void *elt)
{
  uint32_t c = *(const uint32_t *) key;
  const struct PbUnicodeString *s = elt;

  if (c < s->ch)
    return -1;
  if (c > s->ch)
    return 1;
  return 0;
}

static const char *
string_lookup (const struct PbUnicodeString *table, size_t n, uint32_t ch)
{
  const struct PbUnicodeString *s = bsearch (&ch, table, n, sizeof (struct PbUnicodeString), string_compare);

  return s ? s->str : NULL;
}

static bool
more_input (const char *p, const char *str, ptrdiff_t len)
{
  return (len < 0 || p < str + len) && *p;
}

/* Append the marks that follow, and skip combining dot above if asked. */
static const char *
append_marks (Buffer *b, const char *p, const char *str, ptrdiff_t len)
{
  while (more_input (p, str, len))
    {
      uint32_t c = utf8_get_char (p);

      if (!IS_MARK_TYPE (pb_unichar_type (c)))
        break;
      if (len >= 0 && utf8_next (p) > str + len)
        break;
      if (c != 0x307)
        buffer_append_char (b, c);
      p = utf8_next (p);
    }

  return p;
}

char *
pb_utf8_strup (const char *str, ptrdiff_t len)
{
  Buffer b = { NULL, 0, 0 };
  const char *p = str;

  while (more_input (p, str, len))
    {
      uint32_t c = utf8_get_char (p);
      PbUnicodeType t = pb_unichar_type (c);
      const char *last = p;

      p = utf8_next (p);

      if (c == 0x0345)
        {
          /* Move the iota subscript after the other marks. */
          p = append_marks (&b, p, str, len);
          buffer_append_char (&b, 0x399);
        }
      else if (t == PB_UNICODE_LOWERCASE_LETTER || t == PB_UNICODE_TITLECASE_LETTER)
        {
          const char *s = string_lookup (pb_special_upper, N_ELEMENTS (pb_special_upper), c);

          if (s)
            buffer_append (&b, s, strlen (s));
          else
            buffer_append_char (&b, pb_unichar_toupper (c));
        }
      else
        buffer_append (&b, last, (size_t) (p - last));
    }

  return buffer_finish (&b);
}

char *
pb_utf8_strdown (const char *str, ptrdiff_t len)
{
  Buffer b = { NULL, 0, 0 };
  const char *p = str;

  while (more_input (p, str, len))
    {
      uint32_t c = utf8_get_char (p);
      PbUnicodeType t = pb_unichar_type (c);
      const char *last = p;

      p = utf8_next (p);

      if (c == 0x03A3)
        {
          /* Final sigma, if no letter follows. */
          uint32_t val = 0x3c2;

          if (more_input (p, str, len) &&
              IS_ALPHA_TYPE (pb_unichar_type (utf8_get_char (p))))
            val = 0x3c3;
          buffer_append_char (&b, val);
        }
      else if (t == PB_UNICODE_UPPERCASE_LETTER || t == PB_UNICODE_TITLECASE_LETTER)
        {
          const char *s = string_lookup (pb_special_lower, N_ELEMENTS (pb_special_lower), c);

          if (s)
            buffer_append (&b, s, strlen (s));
          else
            buffer_append_char (&b, pb_unichar_tolower (c));
        }
      else
        buffer_append (&b, last, (size_t) (p - last));
    }

  return buffer_finish (&b);
}

char *
pb_utf8_casefold (const char *str, ptrdiff_t len)
{
  Buffer b = { NULL, 0, 0 };
  const char *p = str;

  while (more_input (p, str, len))
    {
      uint32_t c = utf8_get_char (p);
      const char *s = string_lookup (pb_casefold, N_ELEMENTS (pb_casefold), c);

      if (s)
        buffer_append (&b, s, strlen (s));
      else
        buffer_append_char (&b, pb_unichar_tolower (c));

      p = utf8_next (p);
    }

  return buffer_finish (&b);
}
