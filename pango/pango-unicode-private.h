/* Pango
 * pango-unicode-private.h: Unicode property lookups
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

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <hb.h>

#ifndef PB_PRIVATE
#if defined(__GNUC__) && !defined(_WIN32)
#define PB_PRIVATE __attribute__ ((visibility ("hidden")))
#else
#define PB_PRIVATE
#endif
#endif

/* The enumerators have the same order as GUnicodeType. */
typedef enum {
  PB_UNICODE_CONTROL,
  PB_UNICODE_FORMAT,
  PB_UNICODE_UNASSIGNED,
  PB_UNICODE_PRIVATE_USE,
  PB_UNICODE_SURROGATE,
  PB_UNICODE_LOWERCASE_LETTER,
  PB_UNICODE_MODIFIER_LETTER,
  PB_UNICODE_OTHER_LETTER,
  PB_UNICODE_TITLECASE_LETTER,
  PB_UNICODE_UPPERCASE_LETTER,
  PB_UNICODE_SPACING_MARK,
  PB_UNICODE_ENCLOSING_MARK,
  PB_UNICODE_NON_SPACING_MARK,
  PB_UNICODE_DECIMAL_NUMBER,
  PB_UNICODE_LETTER_NUMBER,
  PB_UNICODE_OTHER_NUMBER,
  PB_UNICODE_CONNECT_PUNCTUATION,
  PB_UNICODE_DASH_PUNCTUATION,
  PB_UNICODE_CLOSE_PUNCTUATION,
  PB_UNICODE_FINAL_PUNCTUATION,
  PB_UNICODE_INITIAL_PUNCTUATION,
  PB_UNICODE_OTHER_PUNCTUATION,
  PB_UNICODE_OPEN_PUNCTUATION,
  PB_UNICODE_CURRENCY_SYMBOL,
  PB_UNICODE_MODIFIER_SYMBOL,
  PB_UNICODE_MATH_SYMBOL,
  PB_UNICODE_OTHER_SYMBOL,
  PB_UNICODE_LINE_SEPARATOR,
  PB_UNICODE_PARAGRAPH_SEPARATOR,
  PB_UNICODE_SPACE_SEPARATOR
} PbUnicodeType;

/* The enumerators have the same order as GUnicodeBreakType. */
typedef enum {
  PB_UNICODE_BREAK_MANDATORY,
  PB_UNICODE_BREAK_CARRIAGE_RETURN,
  PB_UNICODE_BREAK_LINE_FEED,
  PB_UNICODE_BREAK_COMBINING_MARK,
  PB_UNICODE_BREAK_SURROGATE,
  PB_UNICODE_BREAK_ZERO_WIDTH_SPACE,
  PB_UNICODE_BREAK_INSEPARABLE,
  PB_UNICODE_BREAK_NON_BREAKING_GLUE,
  PB_UNICODE_BREAK_CONTINGENT,
  PB_UNICODE_BREAK_SPACE,
  PB_UNICODE_BREAK_AFTER,
  PB_UNICODE_BREAK_BEFORE,
  PB_UNICODE_BREAK_BEFORE_AND_AFTER,
  PB_UNICODE_BREAK_HYPHEN,
  PB_UNICODE_BREAK_NON_STARTER,
  PB_UNICODE_BREAK_OPEN_PUNCTUATION,
  PB_UNICODE_BREAK_CLOSE_PUNCTUATION,
  PB_UNICODE_BREAK_QUOTATION,
  PB_UNICODE_BREAK_EXCLAMATION,
  PB_UNICODE_BREAK_IDEOGRAPHIC,
  PB_UNICODE_BREAK_NUMERIC,
  PB_UNICODE_BREAK_INFIX_SEPARATOR,
  PB_UNICODE_BREAK_SYMBOL,
  PB_UNICODE_BREAK_ALPHABETIC,
  PB_UNICODE_BREAK_PREFIX,
  PB_UNICODE_BREAK_POSTFIX,
  PB_UNICODE_BREAK_COMPLEX_CONTEXT,
  PB_UNICODE_BREAK_AMBIGUOUS,
  PB_UNICODE_BREAK_UNKNOWN,
  PB_UNICODE_BREAK_NEXT_LINE,
  PB_UNICODE_BREAK_WORD_JOINER,
  PB_UNICODE_BREAK_HANGUL_L_JAMO,
  PB_UNICODE_BREAK_HANGUL_V_JAMO,
  PB_UNICODE_BREAK_HANGUL_T_JAMO,
  PB_UNICODE_BREAK_HANGUL_LV_SYLLABLE,
  PB_UNICODE_BREAK_HANGUL_LVT_SYLLABLE,
  PB_UNICODE_BREAK_CLOSE_PARENTHESIS,
  PB_UNICODE_BREAK_CONDITIONAL_JAPANESE_STARTER,
  PB_UNICODE_BREAK_HEBREW_LETTER,
  PB_UNICODE_BREAK_REGIONAL_INDICATOR,
  PB_UNICODE_BREAK_EMOJI_BASE,
  PB_UNICODE_BREAK_EMOJI_MODIFIER,
  PB_UNICODE_BREAK_ZERO_WIDTH_JOINER,
  PB_UNICODE_BREAK_AKSARA,
  PB_UNICODE_BREAK_AKSARA_PRE_BASE,
  PB_UNICODE_BREAK_AKSARA_START,
  PB_UNICODE_BREAK_VIRAMA_FINAL,
  PB_UNICODE_BREAK_VIRAMA,
  PB_UNICODE_BREAK_UNAMBIGUOUS_HYPHEN
} PbUnicodeBreakType;

/* Script numbers are the values of PangoScript (the same as the values
 * of GUnicodeScript in GLib 2.90).  -1 means invalid, 61 means unknown.
 */
#define PB_UNICODE_SCRIPT_INVALID_CODE (-1)
#define PB_UNICODE_SCRIPT_UNKNOWN 61
#define PB_UNICODE_N_SCRIPTS 176

PB_PRIVATE PbUnicodeType       pb_unichar_type        (uint32_t ch);
PB_PRIVATE PbUnicodeBreakType  pb_unichar_break_type  (uint32_t ch);
PB_PRIVATE int                 pb_unichar_get_script  (uint32_t ch);
PB_PRIVATE uint32_t            pb_script_to_iso15924  (int script);
PB_PRIVATE int                 pb_script_from_iso15924 (uint32_t iso15924);

PB_PRIVATE bool                pb_unichar_get_mirror_char (uint32_t ch, uint32_t *mirrored_ch);
PB_PRIVATE bool                pb_unichar_decompose   (uint32_t ch, uint32_t *a, uint32_t *b);

PB_PRIVATE bool                pb_unichar_iswide      (uint32_t ch);
PB_PRIVATE bool                pb_unichar_iszerowidth (uint32_t ch);
PB_PRIVATE bool                pb_unichar_isalnum     (uint32_t ch);
PB_PRIVATE bool                pb_unichar_islower     (uint32_t ch);

PB_PRIVATE uint32_t            pb_unichar_toupper     (uint32_t ch);
PB_PRIVATE uint32_t            pb_unichar_tolower     (uint32_t ch);
PB_PRIVATE uint32_t            pb_unichar_totitle     (uint32_t ch);

/* These return a new string. Free it with free(). They abort if memory is
 * not available. Case mapping does not depend on the locale: Turkish and
 * Lithuanian rules are not used. len is in bytes, or -1 for a string that
 * ends with a null byte.
 */
PB_PRIVATE char *              pb_utf8_casefold       (const char *str, ptrdiff_t len);
PB_PRIVATE char *              pb_utf8_strdown        (const char *str, ptrdiff_t len);
PB_PRIVATE char *              pb_utf8_strup          (const char *str, ptrdiff_t len);
