/* Pango
 * pango-test.c: A small test harness with TAP output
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

#include "pango-test.h"

#include <errno.h>
#include <time.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#else
#include <dirent.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

typedef struct
{
  char              *path;
  PangoTestFunc      func;
  PangoTestDataFunc  data_func;
  void              *data;
  PangoDestroyNotify destroy;
} TestCase;

static PbPtrArray *cases;
static bool verbose;
static bool nonfatal;
static const char *path_filter;

/* State of the test that runs now. */
static bool current_failed;
static const char *current_skip;
static char *current_skip_text;
static bool current_todo;
static const char *current_path;
static int current_number;

void
pango_test_init (int *argc, char ***argv)
{
  int out = 1;

  cases = pb_ptr_array_new ();

  for (int i = 1; i < *argc; i++)
    {
      const char *a = (*argv)[i];

      if (strcmp (a, "-k") == 0 || strcmp (a, "--tap") == 0 || strcmp (a, "--keep-going") == 0)
        continue;
      if (strcmp (a, "--verbose") == 0)
        {
          verbose = true;
          continue;
        }
      if (strcmp (a, "-p") == 0 && i + 1 < *argc)
        {
          path_filter = (*argv)[++i];
          continue;
        }
      (*argv)[out++] = (*argv)[i];
    }
  *argc = out;
  (*argv)[out] = NULL;

  if (pb_getenv ("PANGO_TEST_VERBOSE"))
    verbose = true;

  srand ((unsigned int) time (NULL));
  if (pb_getenv ("PANGO_TEST_SEED"))
    srand ((unsigned int) atoi (pb_getenv ("PANGO_TEST_SEED")));

  /* The size must be at least 2 with the Microsoft C library (0 is an invalid parameter and
   * stops the program). Windows has no line buffering: it uses full buffering. */
  setvbuf (stdout, NULL, _IOLBF, 4096);
}

void
pango_test_add_data_func_full (const char *path, void *data, PangoTestDataFunc func,
                               PangoDestroyNotify destroy)
{
  TestCase *c = pb_new0 (TestCase, 1);

  c->path = pb_strdup (path);
  c->data_func = func;
  c->data = data;
  c->destroy = destroy;
  pb_ptr_array_add (cases, c);
}

void
pango_test_add_data_func (const char *path, const void *data, PangoTestDataFunc func)
{
  pango_test_add_data_func_full (path, (void *) data, func, NULL);
}

void
pango_test_add_func (const char *path, PangoTestFunc func)
{
  TestCase *c = pb_new0 (TestCase, 1);

  c->path = pb_strdup (path);
  c->func = func;
  pb_ptr_array_add (cases, c);
}

bool
pango_test_verbose (void)
{
  return verbose;
}

void
pango_test_message (const char *format, ...)
{
  va_list args;
  char *s;

  va_start (args, format);
  s = pb_strdup_vprintf (format, args);
  va_end (args);

  printf ("# %s\n", s);
  pb_free (s);
}

void
pango_test_skip (const char *message)
{
  pb_free (current_skip_text);
  current_skip_text = pb_strdup (message);
  current_skip = current_skip_text;
}

void
pango_test_incomplete (const char *message)
{
  pango_test_skip (message);
  current_todo = true;
}

void
pango_test_incomplete_printf (const char *format, ...)
{
  va_list args;
  char *s;

  va_start (args, format);
  s = pb_strdup_vprintf (format, args);
  va_end (args);

  pango_test_incomplete (s);
  pb_free (s);
}

void
pango_test_fail (void)
{
  current_failed = true;
}

void
pango_test_fail_printf (const char *format, ...)
{
  va_list args;
  char *s;

  va_start (args, format);
  s = pb_strdup_vprintf (format, args);
  va_end (args);

  printf ("# %s\n", s);
  pb_free (s);
  current_failed = true;
}

void
pango_test_set_nonfatal_assertions (void)
{
  nonfatal = true;
}

void
pango_test_assertion_failed (const char *file, int line, const char *func, const char *format, ...)
{
  va_list args;
  char *s;

  va_start (args, format);
  s = pb_strdup_vprintf (format, args);
  va_end (args);

  printf ("# %s:%d:%s: %s\n", file, line, func, s);
  pb_free (s);
  current_failed = true;

  if (!nonfatal)
    {
      printf ("not ok %d %s\nBail out! assertion failed\n", current_number, current_path ? current_path : "");
      fflush (stdout);
      abort ();
    }
}

static const char *
dir_for (PangoTestFileType type)
{
  const char *d = pb_getenv (type == PANGO_TEST_DIST ? "PANGO_TEST_SRCDIR" : "PANGO_TEST_BUILDDIR");

  return d ? d : ".";
}

static char *
build_filename_v (PangoTestFileType type, va_list args)
{
  PbString *s = pb_string_new (dir_for (type));
  const char *e;

  while ((e = va_arg (args, const char *)))
    {
      pb_string_append_c (s, PB_DIR_SEPARATOR);
      pb_string_append (s, e);
    }

  return pb_string_free (s, false);
}

char *
pango_test_build_filename (PangoTestFileType type, ...)
{
  va_list args;
  char *s;

  va_start (args, type);
  s = build_filename_v (type, args);
  va_end (args);

  return s;
}

const char *
pango_test_get_filename (PangoTestFileType type, ...)
{
  va_list args;
  char *s;

  va_start (args, type);
  s = build_filename_v (type, args);
  va_end (args);

  /* Kept until the end of the program. */
  return s;
}

int
pango_test_rand_int_range (int begin, int end)
{
  return begin + rand () % (end - begin);
}

bool
pango_test_rand_bit (void)
{
  return (rand () & 1) != 0;
}

void
pango_test_setenv (const char *name, const char *value)
{
#ifdef _WIN32
  _putenv_s (name, value);
#else
  setenv (name, value, 1);
#endif
}

void
pango_test_usleep (unsigned long microseconds)
{
#ifdef _WIN32
  Sleep ((DWORD) (microseconds / 1000));
#else
  struct timespec ts;

  ts.tv_sec = (time_t) (microseconds / 1000000);
  ts.tv_nsec = (long) (microseconds % 1000000) * 1000;
  nanosleep (&ts, NULL);
#endif
}

int
pango_test_run (void)
{
  int total = 0, failed = 0, number = 0;

  for (unsigned int i = 0; i < cases->len; i++)
    {
      TestCase *c = pb_ptr_array_index (cases, i);

      if (!path_filter || pb_str_has_prefix (c->path, path_filter))
        total++;
    }

  printf ("TAP version 14\n1..%d\n", total);

  for (unsigned int i = 0; i < cases->len; i++)
    {
      TestCase *c = pb_ptr_array_index (cases, i);

      if (path_filter && !pb_str_has_prefix (c->path, path_filter))
        continue;

      number++;
      current_number = number;
      current_path = c->path;
      current_failed = false;
      current_skip = NULL;
      current_todo = false;

      if (c->func)
        c->func ();
      else
        c->data_func (c->data);

      if (current_failed)
        {
          failed++;
          printf ("not ok %d %s\n", number, c->path);
        }
      else if (current_skip && current_todo)
        printf ("not ok %d %s # TODO %s\n", number, c->path, current_skip);
      else if (current_skip)
        printf ("ok %d %s # SKIP %s\n", number, c->path, current_skip);
      else
        printf ("ok %d %s\n", number, c->path);
      fflush (stdout);

      if (c->destroy)
        c->destroy (c->data);
    }

  printf ("# End of tests\n");

  return failed ? 1 : 0;
}

/* Files and directories. */

/* Make an error for a file name and the text of errno. */
static PangoError *
make_error (int code, const char *what, const char *name)
{
  PangoError *e = NULL;

  pb_set_error (&e, PANGO_ERROR_DOMAIN_FILE, code, "%s '%s': %s", what, name, strerror (errno));

  return e;
}

bool
pango_test_get_file_contents (const char *filename, char **contents, size_t *length, PangoError **error)
{
  FILE *f = fopen (filename, "rb");
  size_t cap = 4096, len = 0;
  char *buf;

  if (!f)
    {
      int code = errno == ENOENT ? PANGO_FILE_ERROR_NOENT : PANGO_FILE_ERROR_FAILED;
      PangoError *e = make_error (code, "Failed to open file", filename);

      if (error)
        *error = e;
      else
        pango_error_free (e);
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
  fclose (f);
  buf[len] = 0;

  *contents = buf;
  if (length)
    *length = len;

  return true;
}

int
pango_test_open_tmp (char **name, PangoError **error)
{
#ifdef _WIN32
  const char *tmp = pb_getenv ("TEMP");
  char *template;
  int fd = -1;

  if (!tmp)
    tmp = pb_getenv ("TMP");
  template = pb_strdup_printf ("%s\\pango-test-XXXXXX", tmp ? tmp : ".");
  if (_mktemp_s (template, strlen (template) + 1) == 0)
    fd = _open (template, _O_CREAT | _O_EXCL | _O_RDWR | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
  const char *tmp = pb_getenv ("TMPDIR");
  char *template = pb_strdup_printf ("%s/pango-test-XXXXXX", tmp ? tmp : "/tmp");
  int fd = mkstemp (template);
#endif

  if (fd < 0)
    {
      PangoError *e = make_error (PANGO_FILE_ERROR_FAILED, "Failed to create", template);

      if (error)
        *error = e;
      else
        pango_error_free (e);
      pb_free (template);
      return -1;
    }

  *name = template;
  return fd;
}

static int
compare_names (const void *a, const void *b)
{
  return strcmp (*(char *const *) a, *(char *const *) b);
}

char **
pango_test_list_dir (const char *path, PangoError **error)
{
  PbPtrArray *names;

#ifdef _WIN32
  WIN32_FIND_DATAA data;
  char *pattern = pb_strconcat (path, "\\*", NULL);
  HANDLE h = FindFirstFileA (pattern, &data);

  pb_free (pattern);
  if (h == INVALID_HANDLE_VALUE)
    {
      DWORD code = GetLastError ();
      PangoError *err = make_error ((code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND)
                                    ? PANGO_FILE_ERROR_NOENT : PANGO_FILE_ERROR_FAILED,
                                    "Failed to open directory", path);

      if (error)
        *error = err;
      else
        pango_error_free (err);
      return NULL;
    }

  names = pb_ptr_array_new ();
  do
    {
      if (strcmp (data.cFileName, ".") == 0 || strcmp (data.cFileName, "..") == 0)
        continue;
      pb_ptr_array_add (names, pb_strdup (data.cFileName));
    }
  while (FindNextFileA (h, &data));
  FindClose (h);
#else
  DIR *d = opendir (path);
  struct dirent *e;

  if (!d)
    {
      PangoError *err = make_error (errno == ENOENT ? PANGO_FILE_ERROR_NOENT : PANGO_FILE_ERROR_FAILED, "Failed to open directory", path);

      if (error)
        *error = err;
      else
        pango_error_free (err);
      return NULL;
    }

  names = pb_ptr_array_new ();
  while ((e = readdir (d)))
    {
      if (strcmp (e->d_name, ".") == 0 || strcmp (e->d_name, "..") == 0)
        continue;
      pb_ptr_array_add (names, pb_strdup (e->d_name));
    }
  closedir (d);
#endif

  pb_ptr_array_sort (names, compare_names);
  pb_ptr_array_add (names, NULL);

  return (char **) pb_ptr_array_free (names, false);
}

char *
pango_test_run_command (const char *const *argv, PangoError **error)
{
  PbString *cmd = pb_string_new (NULL);
  PbString *out = pb_string_new (NULL);
  FILE *p;
  char buf[4096];
  size_t n;
  int status;
  bool not_found;

#ifdef _WIN32
  /* cmd.exe: quote each argument with double quotes. The whole command
   * has one more pair of quotes. */
  pb_string_append_c (cmd, '"');
  for (int i = 0; argv[i]; i++)
    {
      if (i)
        pb_string_append_c (cmd, ' ');
      pb_string_append_c (cmd, '"');
      pb_string_append (cmd, argv[i]);
      pb_string_append_c (cmd, '"');
    }
  pb_string_append_c (cmd, '"');
#else
  for (int i = 0; argv[i]; i++)
    {
      if (i)
        pb_string_append_c (cmd, ' ');
      pb_string_append_c (cmd, '\'');
      for (const char *s = argv[i]; *s; s++)
        {
          if (*s == '\'')
            pb_string_append (cmd, "'\\''");
          else
            pb_string_append_c (cmd, *s);
        }
      pb_string_append_c (cmd, '\'');
    }
#endif

#ifdef _WIN32
  p = _popen (cmd->str, "r");
#else
  p = popen (cmd->str, "r");
#endif
  pb_string_free (cmd, true);
  if (!p)
    {
      PangoError *e = make_error (PANGO_FILE_ERROR_FAILED, "Failed to run", argv[0]);

      if (error)
        *error = e;
      else
        pango_error_free (e);
      pb_string_free (out, true);
      return NULL;
    }

  while ((n = fread (buf, 1, sizeof buf, p)) > 0)
    pb_string_append_len (out, buf, (ptrdiff_t) n);
#ifdef _WIN32
  status = _pclose (p);
  /* cmd.exe gives the exit status 1 and no output for a command that it
   * does not find. diff has output when it gives the status 1. */
  not_found = (status == 1 && out->len == 0);
#else
  status = pclose (p);
  /* The shell uses the exit status 127 for a command that it does not find. */
  not_found = (status != -1 && WIFEXITED (status) && WEXITSTATUS (status) == 127);
#endif
  if (not_found)
    {
      PangoError *e = NULL;

      pb_set_error (&e, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_NOENT,
                    "Command '%s' not found", argv[0]);
      if (error)
        *error = e;
      else
        pango_error_free (e);
      pb_string_free (out, true);
      return NULL;
    }

  return pb_string_free (out, false);
}

void
pango_test_parse_options (int *argc, char ***argv, const PangoTestOption *options)
{
  int out = 1;

  for (int i = 1; i < *argc; i++)
    {
      const char *a = (*argv)[i];
      bool used = false;

      if (a[0] == '-' && a[1] == '-')
        {
          for (const PangoTestOption *o = options; o->name; o++)
            {
              size_t n = strlen (o->name);

              if (strncmp (a + 2, o->name, n) != 0)
                continue;
              if (o->kind == PANGO_TEST_OPT_BOOL && a[2 + n] == 0)
                {
                  *(bool *) o->arg = true;
                  used = true;
                }
              else if (o->kind == PANGO_TEST_OPT_STRING)
                {
                  if (a[2 + n] == '=')
                    {
                      *(char **) o->arg = pb_strdup (a + 3 + n);
                      used = true;
                    }
                  else if (a[2 + n] == 0 && i + 1 < *argc)
                    {
                      *(char **) o->arg = pb_strdup ((*argv)[++i]);
                      used = true;
                    }
                }
              if (used)
                break;
            }
        }
      if (!used)
        (*argv)[out++] = (*argv)[i];
    }
  *argc = out;
  (*argv)[out] = NULL;
}
