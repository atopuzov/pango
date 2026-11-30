/* Pango
 * pango-markup.h: Parser for attributed text
 *
 * Copyright (C) 2000 Red Hat Software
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

#ifndef __PANGO_MARKUP_H__
#define __PANGO_MARKUP_H__

#include <pango/pango-version-macros.h>

#include <pango/pango-attributes.h>

PANGO_BEGIN_DECLS


typedef struct _PangoMarkupParser PangoMarkupParser;

PANGO_AVAILABLE_IN_1_32
PangoMarkupParser * pango_markup_parser_new    (uint32_t               accel_marker);

PANGO_AVAILABLE_IN_ALL
bool            pango_markup_parser_feed   (PangoMarkupParser     *parser,
                                                const char            *text,
                                                ptrdiff_t                 length,
                                                PangoError               **error);

PANGO_AVAILABLE_IN_1_32
bool            pango_markup_parser_finish (PangoMarkupParser     *parser,
                                                PangoAttrList        **attr_list,
                                                char                 **text,
                                                uint32_t              *accel_char,
                                                PangoError               **error);

PANGO_AVAILABLE_IN_ALL
void                pango_markup_parser_free   (PangoMarkupParser     *parser);

PANGO_AVAILABLE_IN_ALL
bool               pango_parse_markup        (const char            *markup_text,
                                                  int                    length,
                                                  uint32_t               accel_marker,
                                                  PangoAttrList        **attr_list,
                                                  char                 **text,
                                                  uint32_t              *accel_char,
                                                  PangoError               **error);


PANGO_END_DECLS

#endif /* __PANGO_MARKUP_H__ */
