/* Pango
 * pango-emoji-private.h: Emoji handling, private definitions
 *
 * Copyright (C) 2017 Google, Inc.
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

#ifndef __PANGO_EMOJI_PRIVATE_H__
#define __PANGO_EMOJI_PRIVATE_H__

#include <pango/pango-version-macros.h>

bool
_pango_Is_Emoji_Base_Character (uint32_t ch);

bool
_pango_Is_Emoji_Extended_Pictographic (uint32_t ch);

typedef struct _PangoEmojiIter PangoEmojiIter;

struct _PangoEmojiIter
{
  const char *text_start;
  const char *text_end;
  const char *start;
  const char *end;
  bool is_emoji;
  bool has_vs;

  unsigned char *types;
  unsigned char types_[64];
  unsigned int n_chars;
  unsigned int cursor;
};

PangoEmojiIter *
_pango_emoji_iter_init (PangoEmojiIter *iter,
                        const char     *text,
                        int             length,
                        unsigned int    n_chars);

bool
_pango_emoji_iter_next (PangoEmojiIter *iter);

void
_pango_emoji_iter_fini (PangoEmojiIter *iter);

#endif /* __PANGO_EMOJI_PRIVATE_H__ */
