/* Pango
 * viewer-util.h: Helpers for the Pango tools: options, child processes, files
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

#ifndef __VIEWER_UTIL_H__
#define __VIEWER_UTIL_H__

#include <stdbool.h>
#include <stddef.h>
#include <assert.h>
#include <stdio.h>

#include <pango/pango.h>

#include "pango-base-private.h"
#include "pango-unicode-private.h"
#include "pango-enum-tables-private.h"

/* Command line options. This is a small replacement for GOption. The
 * options are --name, --name=value or --name value. A short option is
 * -x, -x value or -xvalue. Short boolean options can be combined. The
 * arguments that are not options stay in argv. "--" ends the options. */

#define PV_OPTION_ERROR 2000

enum {
  PV_OPTION_ERROR_UNKNOWN_OPTION = 1,
  PV_OPTION_ERROR_BAD_VALUE,
  PV_OPTION_ERROR_FAILED
};

typedef enum {
  PV_OPTION_ARG_NONE,
  PV_OPTION_ARG_STRING,
  PV_OPTION_ARG_FILENAME,
  PV_OPTION_ARG_INT,
  PV_OPTION_ARG_DOUBLE,
  PV_OPTION_ARG_CALLBACK
} PvOptionArg;

enum {
  PV_OPTION_FLAG_HIDDEN  = 1 << 0,
  PV_OPTION_FLAG_REVERSE = 1 << 1,  /* A boolean option that sets false. */
  PV_OPTION_FLAG_NO_ARG  = 1 << 2   /* A callback option without a value. */
};

typedef bool (*PvOptionCallback) (const char *option_name,
                                  const char *value,
                                  void       *data,
                                  PangoError **error);

typedef struct
{
  const char  *long_name;
  char         short_name;
  int          flags;
  PvOptionArg  arg;
  void        *arg_data;         /* The variable, or the callback. */
  const char  *description;
  const char  *arg_description;
} PvOptionEntry;

typedef struct _PvOptionGroup   PvOptionGroup;
typedef struct _PvOptionContext PvOptionContext;

PvOptionGroup   *pv_option_group_new          (const char          *name,
                                               const char          *description,
                                               const char          *help_description);
void             pv_option_group_add_entries  (PvOptionGroup       *group,
                                               const PvOptionEntry *entries);

PvOptionContext *pv_option_context_new        (const char          *parameter_string);
void             pv_option_context_set_description (PvOptionContext *context,
                                               const char          *description);
void             pv_option_context_add_main_entries (PvOptionContext *context,
                                               const PvOptionEntry *entries);
void             pv_option_context_add_group  (PvOptionContext     *context,
                                               PvOptionGroup       *group);
bool             pv_option_context_parse      (PvOptionContext     *context,
                                               int                 *argc,
                                               char              ***argv,
                                               PangoError         **error);
void             pv_option_context_free       (PvOptionContext     *context);

/* Parse a Pango enumeration by its nick. If the nick is not valid, set
 * an error that names the possible values. */
bool pv_parse_enum (const PbEnumTable *table,
                    int               *value,
                    const char        *name,
                    const char        *arg,
                    PangoError       **error);

/* Start a program. Its standard input is a pipe. The standard output and
 * the standard error go to /dev/null. Return the write end of the pipe. */
bool pv_spawn_with_stdin (const char *const *argv,
                          long              *pid,
                          int               *fd,
                          PangoError       **error);

/* Wait until the program ends. */
void pv_wait_for_child   (long pid);

/* Read a file. The caller frees the contents with pb_free(). */
bool pv_get_file_contents (const char  *filename,
                           char       **contents,
                           size_t      *length,
                           PangoError **error);

/* True for the characters that GLib calls graphic: not a control,
 * format, surrogate, unassigned or space character. */
static inline bool
pv_unichar_isgraph (uint32_t c)
{
  PbUnicodeType t = pb_unichar_type (c);

  return !(t == PB_UNICODE_CONTROL || t == PB_UNICODE_FORMAT ||
           t == PB_UNICODE_SURROGATE || t == PB_UNICODE_UNASSIGNED ||
           t == PB_UNICODE_SPACE_SEPARATOR || t == PB_UNICODE_LINE_SEPARATOR ||
           t == PB_UNICODE_PARAGRAPH_SEPARATOR);
}

#endif /* __VIEWER_UTIL_H__ */
