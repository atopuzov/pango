/* Pango
 * viewer-util.c: Helpers for the Pango tools: options, child processes, files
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

#include "config.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "viewer-util.h"

/* Options */

struct _PvOptionGroup
{
  char          *name;
  char          *description;
  char          *help_description;
  PvOptionEntry *entries;
  unsigned int   n_entries;
};

struct _PvOptionContext
{
  char            *parameter_string;
  char            *description;
  PvOptionGroup   *main_group;
  PvOptionGroup  **groups;
  unsigned int     n_groups;
};

PvOptionGroup *
pv_option_group_new (const char *name,
                     const char *description,
                     const char *help_description)
{
  PvOptionGroup *group = pb_new0 (PvOptionGroup, 1);

  group->name = pb_strdup (name);
  group->description = pb_strdup (description);
  group->help_description = pb_strdup (help_description);

  return group;
}

void
pv_option_group_add_entries (PvOptionGroup       *group,
                             const PvOptionEntry *entries)
{
  unsigned int n = 0;

  while (entries[n].long_name)
    n++;

  group->entries = pb_realloc (group->entries, (group->n_entries + n) * sizeof (PvOptionEntry));
  memcpy (group->entries + group->n_entries, entries, n * sizeof (PvOptionEntry));
  group->n_entries += n;
}

static void
group_free (PvOptionGroup *group)
{
  pb_free (group->name);
  pb_free (group->description);
  pb_free (group->help_description);
  pb_free (group->entries);
  pb_free (group);
}

PvOptionContext *
pv_option_context_new (const char *parameter_string)
{
  PvOptionContext *context = pb_new0 (PvOptionContext, 1);

  context->parameter_string = pb_strdup (parameter_string);
  context->main_group = pv_option_group_new (NULL, NULL, NULL);

  return context;
}

void
pv_option_context_set_description (PvOptionContext *context,
                                   const char      *description)
{
  pb_free (context->description);
  context->description = pb_strdup (description);
}

void
pv_option_context_add_main_entries (PvOptionContext     *context,
                                    const PvOptionEntry *entries)
{
  pv_option_group_add_entries (context->main_group, entries);
}

void
pv_option_context_add_group (PvOptionContext *context,
                             PvOptionGroup   *group)
{
  context->groups = pb_realloc (context->groups, (context->n_groups + 1) * sizeof (PvOptionGroup *));
  context->groups[context->n_groups++] = group;
}

void
pv_option_context_free (PvOptionContext *context)
{
  for (unsigned int i = 0; i < context->n_groups; i++)
    group_free (context->groups[i]);
  pb_free (context->groups);
  group_free (context->main_group);
  pb_free (context->parameter_string);
  pb_free (context->description);
  pb_free (context);
}

static void
print_group_help (const PvOptionGroup *group, const char *title)
{
  bool any = false;

  for (unsigned int i = 0; i < group->n_entries; i++)
    if (!(group->entries[i].flags & PV_OPTION_FLAG_HIDDEN))
      any = true;
  if (!any)
    return;

  printf ("%s\n", title);
  for (unsigned int i = 0; i < group->n_entries; i++)
    {
      const PvOptionEntry *e = &group->entries[i];
      char left[200];
      int n;

      if (e->flags & PV_OPTION_FLAG_HIDDEN)
        continue;

      n = 0;
      if (e->short_name)
        n = pb_snprintf (left, sizeof left, "-%c, ", e->short_name);
      n += pb_snprintf (left + n, sizeof left - n, "--%s", e->long_name);
      if (e->arg != PV_OPTION_ARG_NONE && !(e->flags & PV_OPTION_FLAG_NO_ARG))
        pb_snprintf (left + n, sizeof left - n, "=%s", e->arg_description ? e->arg_description : "VALUE");

      printf ("  %-30s %s\n", left, e->description ? e->description : "");
    }
  printf ("\n");
}

static void
print_help (PvOptionContext *context)
{
  const char *prgname = pb_get_prgname ();

  printf ("Usage:\n  %s [OPTION...] %s\n\n", prgname ? prgname : "program",
          context->parameter_string ? context->parameter_string : "");
  printf ("Help Options:\n  %-30s %s\n\n", "-h, --help", "Show help options");

  for (unsigned int i = 0; i < context->n_groups; i++)
    {
      PvOptionGroup *g = context->groups[i];
      char *title = pb_strdup_printf ("%s", g->description ? g->description : g->name);

      print_group_help (g, title);
      pb_free (title);
    }
  print_group_help (context->main_group, "Application Options:");

  if (context->description)
    printf ("%s\n", context->description);
}

static const PvOptionEntry *
find_long (PvOptionContext *context, const char *name, size_t len)
{
  for (unsigned int g = 0; g <= context->n_groups; g++)
    {
      const PvOptionGroup *group = g ? context->groups[g - 1] : context->main_group;

      for (unsigned int i = 0; i < group->n_entries; i++)
        {
          const PvOptionEntry *e = &group->entries[i];

          if (strlen (e->long_name) == len && strncmp (e->long_name, name, len) == 0)
            return e;
        }
    }

  return NULL;
}

static const PvOptionEntry *
find_short (PvOptionContext *context, char c)
{
  for (unsigned int g = 0; g <= context->n_groups; g++)
    {
      const PvOptionGroup *group = g ? context->groups[g - 1] : context->main_group;

      for (unsigned int i = 0; i < group->n_entries; i++)
        if (group->entries[i].short_name == c)
          return &group->entries[i];
    }

  return NULL;
}

static bool
needs_value (const PvOptionEntry *e)
{
  if (e->arg == PV_OPTION_ARG_NONE)
    return false;
  if (e->arg == PV_OPTION_ARG_CALLBACK && (e->flags & PV_OPTION_FLAG_NO_ARG))
    return false;

  return true;
}

static bool
apply (const PvOptionEntry *e, const char *display_name, const char *value, PangoError **error)
{
  char *end;

  switch (e->arg)
    {
    case PV_OPTION_ARG_NONE:
      *(bool *) e->arg_data = !(e->flags & PV_OPTION_FLAG_REVERSE);
      return true;

    case PV_OPTION_ARG_STRING:
    case PV_OPTION_ARG_FILENAME:
      *(const char **) e->arg_data = pb_strdup (value);
      return true;

    case PV_OPTION_ARG_INT:
      {
        long v;

        errno = 0;
        v = strtol (value, &end, 0);
        if (*value == '\0' || *end != '\0' || errno == ERANGE || v > INT_MAX || v < INT_MIN)
          {
            pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                          "Cannot parse integer value '%s' for %s", value, display_name);
            return false;
          }
        *(int *) e->arg_data = (int) v;
        return true;
      }

    case PV_OPTION_ARG_DOUBLE:
      {
        double v;

        errno = 0;
        v = pb_ascii_strtod (value, &end);
        if (*value == '\0' || *end != '\0' || errno == ERANGE)
          {
            pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                          "Cannot parse double value '%s' for %s", value, display_name);
            return false;
          }
        *(double *) e->arg_data = v;
        return true;
      }

    case PV_OPTION_ARG_CALLBACK:
      return ((PvOptionCallback) e->arg_data) (display_name, value, NULL, error);

    default:
      break;
    }

  return false;
}

bool
pv_option_context_parse (PvOptionContext *context,
                         int             *argc,
                         char          ***argv,
                         PangoError     **error)
{
  char **args = *argv;
  int n = *argc, out = 1;
  bool done = false;

  for (int i = 1; i < n; i++)
    {
      const char *a = args[i];
      const PvOptionEntry *e;
      const char *value = NULL;
      char *display;

      if (done || a[0] != '-' || a[1] == '\0')
        {
          args[out++] = args[i];
          continue;
        }

      if (strcmp (a, "--") == 0)
        {
          done = true;
          continue;
        }

      if (strcmp (a, "--help") == 0 || strcmp (a, "-h") == 0 || strcmp (a, "-?") == 0)
        {
          print_help (context);
          exit (0);
        }

      if (a[1] == '-')
        {
          const char *eq = strchr (a + 2, '=');
          size_t len = eq ? (size_t) (eq - (a + 2)) : strlen (a + 2);

          e = find_long (context, a + 2, len);
          if (!e)
            {
              pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_UNKNOWN_OPTION,
                            "Unknown option %s", a);
              return false;
            }
          if (eq)
            value = eq + 1;
          display = pb_strdup_printf ("--%s", e->long_name);

          if (needs_value (e))
            {
              if (!value)
                {
                  if (i + 1 >= n)
                    {
                      pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                                    "Missing argument for %s", display);
                      pb_free (display);
                      return false;
                    }
                  value = args[++i];
                }
            }
          else if (value)
            {
              pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                            "Option %s does not take a value", display);
              pb_free (display);
              return false;
            }

          if (!apply (e, display, value, error))
            {
              pb_free (display);
              return false;
            }
          pb_free (display);
        }
      else
        {
          /* Short options, possibly several in one argument. */
          for (const char *p = a + 1; *p; p++)
            {
              e = find_short (context, *p);
              if (!e)
                {
                  pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_UNKNOWN_OPTION,
                                "Unknown option -%c", *p);
                  return false;
                }
              display = pb_strdup_printf ("-%c", *p);

              value = NULL;
              if (needs_value (e))
                {
                  if (p[1])
                    {
                      value = p + 1;
                      p += strlen (p) - 1;
                    }
                  else if (i + 1 < n)
                    value = args[++i];
                  else
                    {
                      pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                                    "Missing argument for %s", display);
                      pb_free (display);
                      return false;
                    }
                }

              if (!apply (e, display, value, error))
                {
                  pb_free (display);
                  return false;
                }
              pb_free (display);
            }
        }
    }

  *argc = out;
  args[out] = NULL;

  return true;
}

bool
pv_parse_enum (const PbEnumTable *table,
               int               *value,
               const char        *name,
               const char        *arg,
               PangoError       **error)
{
  const PbEnumValue *v = arg ? pb_enum_get_value_by_nick (table, arg) : NULL;
  PbString *possible;

  if (v)
    {
      *value = v->value;
      return true;
    }

  possible = pb_string_new (NULL);
  for (unsigned int i = 0; i < table->n_values; i++)
    {
      if (i)
        pb_string_append_c (possible, '/');
      pb_string_append (possible, table->values[i].value_nick);
    }

  pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_BAD_VALUE,
                "Argument for %s must be one of %s", name, possible->str);
  pb_string_free (possible, true);

  return false;
}

/* Child processes */

bool
pv_spawn_with_stdin (const char *const *argv,
                     long              *pid,
                     int               *fd,
                     PangoError       **error)
{
#ifdef _WIN32
  pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_FAILED,
                "Starting %s is not supported on this system", argv[0]);
  return false;
#else
  int fds[2];
  pid_t child;

  if (pipe (fds) != 0)
    {
      pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_FAILED,
                    "Cannot create a pipe: %s", strerror (errno));
      return false;
    }

  child = fork ();
  if (child < 0)
    {
      pb_set_error (error, PV_OPTION_ERROR, PV_OPTION_ERROR_FAILED,
                    "Cannot start %s: %s", argv[0], strerror (errno));
      close (fds[0]);
      close (fds[1]);
      return false;
    }

  if (child == 0)
    {
      int null = open ("/dev/null", O_WRONLY);

      dup2 (fds[0], 0);
      if (null >= 0)
        {
          dup2 (null, 1);
          dup2 (null, 2);
        }
      close (fds[0]);
      close (fds[1]);
      execvp (argv[0], (char *const *) argv);
      _exit (127);
    }

  close (fds[0]);
  *pid = (long) child;
  *fd = fds[1];

  return true;
#endif
}

void
pv_wait_for_child (long pid)
{
#ifndef _WIN32
  if (pid)
    waitpid ((pid_t) pid, NULL, 0);
#else
  (void) pid;
#endif
}

/* Files */

bool
pv_get_file_contents (const char  *filename,
                      char       **contents,
                      size_t      *length,
                      PangoError **error)
{
  FILE *f = fopen (filename, "rb");
  size_t cap = 4096, len = 0;
  char *buf;

  if (!f)
    {
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE,
                    errno == ENOENT ? PANGO_FILE_ERROR_NOENT : PANGO_FILE_ERROR_FAILED,
                    "Failed to open file '%s': %s", filename, strerror (errno));
      return false;
    }

  buf = pb_malloc (cap + 1);
  for (;;)
    {
      size_t n = fread (buf + len, 1, cap - len, f);

      len += n;
      if (len < cap)
        break;
      cap *= 2;
      buf = pb_realloc (buf, cap + 1);
    }

  if (ferror (f))
    {
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED,
                    "Failed to read file '%s': %s", filename, strerror (errno));
      fclose (f);
      pb_free (buf);
      return false;
    }
  fclose (f);

  buf[len] = '\0';
  *contents = buf;
  if (length)
    *length = len;

  return true;
}
