/* Pango
 * break-latin.c:
 *
 * Copyright (C) 2021 Jordi Mas i Hernàndez <jmas@softcatala.org>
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
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301 USA
 */

#include "config.h"
#include "pango-base-private.h"

#include "pango-break.h"
#include "pango-impl-utils.h"
#include "pango-unicode-private.h"

static void
break_latin (const char          *text,
             int                  length,
             const PangoAnalysis *analysis,
             PangoLogAttr        *attrs,
             int                  attrs_len PB_UNUSED)
{
  int i;
  const char *p, *next;
  uint32_t wc, prev_wc;

  if (!analysis || !analysis->language ||
      pb_ascii_strncasecmp (pango_language_to_string (analysis->language), "ca-", 3) != 0)
    return;

  for (p = text, i = 0, prev_wc = 0;
       p < text + length;
       p = next, i++, prev_wc = wc)
    {
      wc = pb_utf8_get_char (p);
      next = pb_utf8_next_char (p);

      /* Catalan middle dot does not break words */
      if (wc == 0x00b7)
        {
          uint32_t middle_next = pb_utf8_get_char (next);
          if (pb_unichar_tolower (middle_next) == 'l' && pb_unichar_tolower (prev_wc) == 'l')
            {
              attrs[i].is_word_end = false;
              attrs[i+1].is_word_start = false;
            }
        }
    }
}
