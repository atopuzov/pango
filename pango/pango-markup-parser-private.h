/* Pango
 * pango-markup-parser-private.h: A parser for the markup language of Pango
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

/* This is a parser for the subset of XML that Pango markup uses. It does
 * the same as GMarkupParseContext for this subset:
 *
 * - elements, with attributes in single or double quotes
 * - the five predefined entities and decimal and hex character references
 * - comments, processing instructions, CDATA sections and directives are
 *   read and then ignored
 * - text that is not valid UTF-8 is an error
 * - an error for an element that is not closed or that closes the wrong
 *   element, and for text after the last element
 *
 * The functions have the same names and arguments as the ones of
 * GMarkupParseContext, with the prefix pb_ instead of g_.
 */

#pragma once

#include "pango-base-private.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _PangoMarkupParser PbMarkupParseContext;

typedef struct
{
  /* attribute_names and attribute_values end with NULL */
  void (*start_element) (PbMarkupParseContext  *context,
                         const char            *element_name,
                         const char           **attribute_names,
                         const char           **attribute_values,
                         void                  *user_data,
                         PangoError           **error);

  void (*end_element)   (PbMarkupParseContext  *context,
                         const char            *element_name,
                         void                  *user_data,
                         PangoError           **error);

  /* The text is UTF-8 and ends with a null byte. It has no entities. */
  void (*text)          (PbMarkupParseContext  *context,
                         const char            *text,
                         size_t                 text_len,
                         void                  *user_data,
                         PangoError           **error);
} PbMarkupCallbacks;

enum {
  PANGO_MARKUP_ERROR_BAD_UTF8 = 1,
  PANGO_MARKUP_ERROR_EMPTY,
  PANGO_MARKUP_ERROR_PARSE,
  PANGO_MARKUP_ERROR_UNKNOWN_ELEMENT,
  PANGO_MARKUP_ERROR_UNKNOWN_ATTRIBUTE,
  PANGO_MARKUP_ERROR_INVALID_CONTENT,
  PANGO_MARKUP_ERROR_MISSING_ATTRIBUTE
};

PB_PRIVATE PbMarkupParseContext *pb_markup_parse_context_new       (const PbMarkupCallbacks *parser,
                                                                     void                 *user_data,
                                                                     PbDestroyNotify       user_data_dnotify);
PB_PRIVATE void                  pb_markup_parse_context_free      (PbMarkupParseContext *context);
PB_PRIVATE bool                  pb_markup_parse_context_parse     (PbMarkupParseContext *context,
                                                                     const char           *text,
                                                                     ptrdiff_t             text_len,
                                                                     PangoError          **error);
PB_PRIVATE bool                  pb_markup_parse_context_end_parse (PbMarkupParseContext *context,
                                                                     PangoError          **error);
PB_PRIVATE void                 *pb_markup_parse_context_get_user_data (PbMarkupParseContext *context);
PB_PRIVATE void                  pb_markup_parse_context_get_position  (PbMarkupParseContext *context,
                                                                         int                  *line_number,
                                                                         int                  *char_number);

#ifdef __cplusplus
}
#endif
