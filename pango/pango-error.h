/* Pango
 * pango-error.h: Error domains and codes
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

#ifndef __PANGO_ERROR_H__
#define __PANGO_ERROR_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * PANGO_ERROR_DOMAIN_FILE:
 *
 * The error domain of errors from files and fonts that cannot be loaded.
 * The codes are `PANGO_FILE_ERROR_*`.
 *
 * PANGO_ERROR_DOMAIN_CONVERT is the domain of errors from the conversion
 * of text, and PANGO_ERROR_DOMAIN_MARKUP is the domain of errors from the
 * markup parser.
 */
enum {
  PANGO_ERROR_DOMAIN_FILE = 1,
  PANGO_ERROR_DOMAIN_CONVERT,
  PANGO_ERROR_DOMAIN_MARKUP,
  PANGO_ERROR_DOMAIN_LAYOUT_DESERIALIZE,
  PANGO_ERROR_DOMAIN_JSON
};

enum {
  PANGO_FILE_ERROR_FAILED = 1,
  PANGO_FILE_ERROR_INVAL,
  PANGO_FILE_ERROR_NOENT,
  PANGO_FILE_ERROR_NOT_SUPPORTED
};

enum {
  PANGO_CONVERT_ERROR_ILLEGAL_SEQUENCE = 1,
  PANGO_CONVERT_ERROR_PARTIAL_INPUT
};

enum {
  PANGO_MARKUP_ERROR_BAD_UTF8 = 1,
  PANGO_MARKUP_ERROR_EMPTY,
  PANGO_MARKUP_ERROR_PARSE,
  PANGO_MARKUP_ERROR_UNKNOWN_ELEMENT,
  PANGO_MARKUP_ERROR_UNKNOWN_ATTRIBUTE,
  PANGO_MARKUP_ERROR_INVALID_CONTENT,
  PANGO_MARKUP_ERROR_MISSING_ATTRIBUTE
};

#ifdef __cplusplus
}
#endif

#endif /* __PANGO_ERROR_H__ */
