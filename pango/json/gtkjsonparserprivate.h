/*
 * Copyright © 2021 Benjamin Otte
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
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */


#ifndef __GTK_JSON_PARSER_H__
#define __GTK_JSON_PARSER_H__

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <pango/pango-error.h>
#include <pango/pango-object.h>
#include <hb.h>

PANGO_BEGIN_DECLS

typedef enum {
  GTK_JSON_NONE,
  GTK_JSON_NULL,
  GTK_JSON_BOOLEAN,
  GTK_JSON_NUMBER,
  GTK_JSON_STRING,
  GTK_JSON_OBJECT,
  GTK_JSON_ARRAY
} GtkJsonNode;

typedef enum {
  GTK_JSON_ERROR_FAILED,
  GTK_JSON_ERROR_SYNTAX,
  GTK_JSON_ERROR_TYPE,
  GTK_JSON_ERROR_VALUE,
  GTK_JSON_ERROR_SCHEMA,
} GtkJsonError;

typedef struct _GtkJsonParser GtkJsonParser;

#define GTK_JSON_ERROR PANGO_ERROR_DOMAIN_JSON

GtkJsonParser *         gtk_json_parser_new_for_bytes           (hb_blob_t              *bytes);
GtkJsonParser *         gtk_json_parser_new_for_string          (const char             *string,
                                                                 ptrdiff_t                  size);

void                    gtk_json_parser_free                    (GtkJsonParser          *self);

bool                gtk_json_parser_next                    (GtkJsonParser          *self);
void                    gtk_json_parser_rewind                  (GtkJsonParser          *self);
size_t                   gtk_json_parser_get_depth               (GtkJsonParser          *self);
GtkJsonNode             gtk_json_parser_get_node                (GtkJsonParser          *self);
char *                  gtk_json_parser_get_member_name         (GtkJsonParser          *self);
bool                gtk_json_parser_has_member              (GtkJsonParser          *self,
                                                                 const char             *name);
bool                gtk_json_parser_find_member             (GtkJsonParser          *self,
                                                                 const char             *name);
ptrdiff_t                  gtk_json_parser_select_member           (GtkJsonParser          *self,
                                                                 const char * const     *options);

bool                gtk_json_parser_get_boolean             (GtkJsonParser          *self);
double                  gtk_json_parser_get_number              (GtkJsonParser          *self);
int                     gtk_json_parser_get_int                 (GtkJsonParser          *self);
unsigned int                   gtk_json_parser_get_uint                (GtkJsonParser          *self);
char *                  gtk_json_parser_get_string              (GtkJsonParser          *self);
ptrdiff_t                  gtk_json_parser_select_string           (GtkJsonParser          *self,
                                                                 const char * const     *options);

bool                gtk_json_parser_start_object            (GtkJsonParser          *self);
bool                gtk_json_parser_start_array             (GtkJsonParser          *self);
bool                gtk_json_parser_end                     (GtkJsonParser          *self);

const PangoError *      gtk_json_parser_get_error               (GtkJsonParser          *self) PANGO_GNUC_PURE;
void                    gtk_json_parser_get_error_offset        (GtkJsonParser          *self,
                                                                 size_t                  *start,
                                                                 size_t                  *end);
void                    gtk_json_parser_get_error_location      (GtkJsonParser          *self,
                                                                 size_t                  *start_line,
                                                                 size_t                  *start_line_bytes,
                                                                 size_t                  *end_line,
                                                                 size_t                  *end_line_bytes);
void                    gtk_json_parser_value_error             (GtkJsonParser          *self,
                                                                 const char             *format,
                                                                 ...) PANGO_GNUC_PRINTF(2, 3);
void                    gtk_json_parser_schema_error            (GtkJsonParser          *self,
                                                                 const char             *format,
                                                                 ...) PANGO_GNUC_PRINTF(2, 3);

PANGO_END_DECLS

#endif /* __GTK_JSON_PARSER_H__ */
