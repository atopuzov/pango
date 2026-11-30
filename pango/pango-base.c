/* Pango
 * pango-base.c: Internal utility layer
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

#include "config.h"

#include <errno.h>
#include <limits.h>
#include <sys/stat.h>

#include <locale.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <pwd.h>
#endif

#ifdef __APPLE__
#include <xlocale.h>
#endif

#ifdef __ANDROID__
#include <android/log.h>
#endif

#include "pango-base-private.h"

#ifdef _WIN32
#define getpid_compat() GetCurrentProcessId ()
#else
#define getpid_compat() getpid ()
#endif

/* A small lock for the short sections that use the tables. Phase 5 gives
 * a general mutex, but this layer must not need it.
 */
static volatile int base_lock;

static void
base_lock_acquire (void)
{
  int expected = 0;

  while (!pb_atomic_int_compare_and_exchange (&base_lock, &expected, 1))
    expected = 0;
}

static void
base_lock_release (void)
{
  pb_atomic_int_set (&base_lock, 0);
}

/* ------------------------------------------------------------------ */
/* Memory                                                              */
/* ------------------------------------------------------------------ */

static PB_NORETURN void
out_of_memory (size_t n_bytes)
{
  fprintf (stderr, "Pango: cannot allocate %zu bytes\n", n_bytes);
  abort ();
}

void *
pb_malloc (size_t n_bytes)
{
  void *mem;

  if (n_bytes == 0)
    return NULL;

  mem = malloc (n_bytes);
  if (!mem)
    out_of_memory (n_bytes);

  return mem;
}

void *
pb_malloc0 (size_t n_bytes)
{
  void *mem;

  if (n_bytes == 0)
    return NULL;

  mem = calloc (1, n_bytes);
  if (!mem)
    out_of_memory (n_bytes);

  return mem;
}

void *
pb_realloc (void *mem, size_t n_bytes)
{
  void *new_mem;

  if (n_bytes == 0)
    {
      free (mem);
      return NULL;
    }

  new_mem = realloc (mem, n_bytes);
  if (!new_mem)
    out_of_memory (n_bytes);

  return new_mem;
}

void *
pb_malloc_n (size_t n_blocks, size_t n_block_bytes)
{
  if (n_block_bytes != 0 && n_blocks > SIZE_MAX / n_block_bytes)
    out_of_memory (SIZE_MAX);

  return pb_malloc (n_blocks * n_block_bytes);
}

void *
pb_malloc0_n (size_t n_blocks, size_t n_block_bytes)
{
  if (n_block_bytes != 0 && n_blocks > SIZE_MAX / n_block_bytes)
    out_of_memory (SIZE_MAX);

  return pb_malloc0 (n_blocks * n_block_bytes);
}

void *
pb_realloc_n (void *mem, size_t n_blocks, size_t n_block_bytes)
{
  if (n_block_bytes != 0 && n_blocks > SIZE_MAX / n_block_bytes)
    out_of_memory (SIZE_MAX);

  return pb_realloc (mem, n_blocks * n_block_bytes);
}

void
pb_free (void *mem)
{
  free (mem);
}

void *
pb_memdup (const void *mem, size_t byte_size)
{
  void *new_mem;

  if (!mem || byte_size == 0)
    return NULL;

  new_mem = pb_malloc (byte_size);
  memcpy (new_mem, mem, byte_size);

  return new_mem;
}

/* ------------------------------------------------------------------ */
/* Logging                                                             */
/* ------------------------------------------------------------------ */

static PangoLogFunc log_func;
static void *log_data;

void
pango_set_log_handler (PangoLogFunc func,
                       void        *user_data)
{
  log_func = func;
  log_data = user_data;
}

static void
default_log_handler (PangoLogLevel level, const char *message)
{
#ifdef __ANDROID__
  static const int priorities[] = {
    ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN,
    ANDROID_LOG_ERROR, ANDROID_LOG_FATAL
  };

  __android_log_print (priorities[level], "Pango", "%s", message);
#else
  static const char *const names[] = {
    "DEBUG", "MESSAGE", "WARNING", "CRITICAL", "ERROR"
  };

  /* Debug messages are only shown if the user asks for them. */
  if (level == PANGO_LOG_DEBUG && !getenv ("PANGO_DEBUG_LOG"))
    return;

  fprintf (stderr, "Pango-%s **: %s\n", names[level], message);
#endif
}

void
pb_logv (PangoLogLevel level, const char *format, va_list args)
{
  char *message = pb_strdup_vprintf (format, args);

  if (log_func)
    log_func (level, message, log_data);
  else
    default_log_handler (level, message);

  pb_free (message);

  if (level == PANGO_LOG_ERROR)
    abort ();
}

void
pb_log (PangoLogLevel level, const char *format, ...)
{
  va_list args;

  va_start (args, format);
  pb_logv (level, format, args);
  va_end (args);
}

void
pb_print (const char *format, ...)
{
  va_list args;

  va_start (args, format);
  vfprintf (stdout, format, args);
  va_end (args);
}

void
pb_printerr (const char *format, ...)
{
  va_list args;

  va_start (args, format);
  vfprintf (stderr, format, args);
  va_end (args);
}

void
pb_assertion_failed (const char *file, int line, const char *func, const char *expr)
{
  if (expr)
    pb_log (PANGO_LOG_ERROR, "%s:%d (%s): assertion failed: (%s)", file, line, func, expr);
  else
    pb_log (PANGO_LOG_ERROR, "%s:%d (%s): code should not be reached", file, line, func);

  abort ();
}

void
pb_critical_check_failed (const char *file, int line, const char *func, const char *expr)
{
  if (expr)
    pb_log (PANGO_LOG_CRITICAL, "%s:%d: %s: assertion '%s' failed", file, line, func, expr);
  else
    pb_log (PANGO_LOG_CRITICAL, "%s:%d: %s: should not be reached", file, line, func);
}

/* ------------------------------------------------------------------ */
/* Strings                                                             */
/* ------------------------------------------------------------------ */

char *
pb_strdup (const char *str)
{
  size_t len;

  if (!str)
    return NULL;

  len = strlen (str) + 1;
  return pb_memdup (str, len);
}

char *
pb_strndup (const char *str, size_t n)
{
  char *new_str;

  if (!str)
    return NULL;

  new_str = pb_malloc (n + 1);
  strncpy (new_str, str, n);
  new_str[n] = '\0';

  return new_str;
}

char *
pb_strdup_vprintf (const char *format, va_list args)
{
  va_list args2;
  int n;
  char *result;

  va_copy (args2, args);
  n = vsnprintf (NULL, 0, format, args2);
  va_end (args2);

  if (n < 0)
    return NULL;

  result = pb_malloc ((size_t) n + 1);
  vsnprintf (result, (size_t) n + 1, format, args);

  return result;
}

char *
pb_strdup_printf (const char *format, ...)
{
  va_list args;
  char *result;

  va_start (args, format);
  result = pb_strdup_vprintf (format, args);
  va_end (args);

  return result;
}

char *
pb_strconcat (const char *first, ...)
{
  va_list args;
  size_t len;
  const char *s;
  char *result, *p;

  if (!first)
    return NULL;

  len = strlen (first) + 1;
  va_start (args, first);
  while ((s = va_arg (args, const char *)))
    len += strlen (s);
  va_end (args);

  result = pb_malloc (len);
  strcpy (result, first);
  p = result + strlen (first);
  va_start (args, first);
  while ((s = va_arg (args, const char *)))
    {
      strcpy (p, s);
      p += strlen (s);
    }
  va_end (args);

  return result;
}

char **
pb_strsplit (const char *string, const char *delimiter, int max_tokens)
{
  PbPtrArray *tokens;
  size_t dlen;
  const char *remainder;
  const char *s;

  pb_return_val_if_fail (string != NULL, NULL);
  pb_return_val_if_fail (delimiter != NULL, NULL);
  pb_return_val_if_fail (delimiter[0] != '\0', NULL);

  if (max_tokens < 1)
    max_tokens = INT_MAX;

  tokens = pb_ptr_array_new ();
  dlen = strlen (delimiter);
  remainder = string;
  s = strstr (remainder, delimiter);
  if (s)
    {
      while (--max_tokens && s)
        {
          size_t len = (size_t) (s - remainder);

          pb_ptr_array_add (tokens, pb_strndup (remainder, len));
          remainder = s + dlen;
          s = strstr (remainder, delimiter);
        }
    }
  if (*string)
    {
      pb_ptr_array_add (tokens, pb_strdup (remainder));
    }

  pb_ptr_array_add (tokens, NULL);

  return (char **) pb_ptr_array_free (tokens, false);
}

void
pb_strfreev (char **str_array)
{
  if (str_array)
    {
      for (size_t i = 0; str_array[i]; i++)
        pb_free (str_array[i]);
      pb_free (str_array);
    }
}

char *
pb_strjoinv (const char *separator, char **str_array)
{
  size_t len = 1;
  size_t seplen;
  char *result, *p;

  if (!separator)
    separator = "";
  seplen = strlen (separator);

  if (!str_array || !str_array[0])
    return pb_strdup ("");

  for (size_t i = 0; str_array[i]; i++)
    len += strlen (str_array[i]) + (i ? seplen : 0);

  result = pb_malloc (len);
  strcpy (result, str_array[0]);
  p = result + strlen (str_array[0]);
  for (size_t i = 1; str_array[i]; i++)
    {
      strcpy (p, separator);
      p += seplen;
      strcpy (p, str_array[i]);
      p += strlen (str_array[i]);
    }

  return result;
}

char *
pb_strchug (char *string)
{
  unsigned char *start;

  pb_return_val_if_fail (string != NULL, NULL);

  for (start = (unsigned char *) string; *start && pb_ascii_isspace ((char) *start); start++)
    ;

  memmove (string, start, strlen ((char *) start) + 1);

  return string;
}

char *
pb_strchomp (char *string)
{
  size_t len;

  pb_return_val_if_fail (string != NULL, NULL);

  len = strlen (string);
  while (len--)
    {
      if (pb_ascii_isspace (string[len]))
        string[len] = '\0';
      else
        break;
    }

  return string;
}

char *
pb_strescape (const char *source, const char *exceptions)
{
  const unsigned char *p;
  char *dest, *q;
  unsigned char excmap[256];

  pb_return_val_if_fail (source != NULL, NULL);

  p = (const unsigned char *) source;
  q = dest = pb_malloc (strlen (source) * 4 + 1);

  memset (excmap, 0, 256);
  if (exceptions)
    {
      const unsigned char *e = (const unsigned char *) exceptions;

      while (*e)
        {
          excmap[*e] = 1;
          e++;
        }
    }

  while (*p)
    {
      if (excmap[*p])
        *q++ = (char) *p;
      else
        {
          switch (*p)
            {
            case '\b':
              *q++ = '\\';
              *q++ = 'b';
              break;
            case '\f':
              *q++ = '\\';
              *q++ = 'f';
              break;
            case '\n':
              *q++ = '\\';
              *q++ = 'n';
              break;
            case '\r':
              *q++ = '\\';
              *q++ = 'r';
              break;
            case '\t':
              *q++ = '\\';
              *q++ = 't';
              break;
            case '\v':
              *q++ = '\\';
              *q++ = 'v';
              break;
            case '\\':
              *q++ = '\\';
              *q++ = '\\';
              break;
            case '"':
              *q++ = '\\';
              *q++ = '"';
              break;
            default:
              if ((*p < ' ') || (*p >= 0177))
                {
                  *q++ = '\\';
                  *q++ = '0' + (char) (((*p) >> 6) & 07);
                  *q++ = '0' + (char) (((*p) >> 3) & 07);
                  *q++ = '0' + (char) ((*p) & 07);
                }
              else
                *q++ = (char) *p;
              break;
            }
        }
      p++;
    }
  *q = 0;

  return dest;
}

char *
pb_strcompress (const char *source)
{
  const char *p = source, *octal;
  char *dest;
  char *q;

  pb_return_val_if_fail (source != NULL, NULL);

  dest = pb_malloc (strlen (source) + 1);
  q = dest;

  while (*p)
    {
      if (*p == '\\')
        {
          p++;
          switch (*p)
            {
            case '\0':
              pb_warning ("pb_strcompress: trailing \\");
              goto out;
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7':
              *q = 0;
              octal = p;
              while ((p < octal + 3) && (*p >= '0') && (*p <= '7'))
                {
                  *q = (char) ((*q * 8) + (*p - '0'));
                  p++;
                }
              q++;
              p--;
              break;
            case 'b':
              *q++ = '\b';
              break;
            case 'f':
              *q++ = '\f';
              break;
            case 'n':
              *q++ = '\n';
              break;
            case 'r':
              *q++ = '\r';
              break;
            case 't':
              *q++ = '\t';
              break;
            case 'v':
              *q++ = '\v';
              break;
            default:
              *q++ = *p;
              break;
            }
        }
      else
        *q++ = *p;
      p++;
    }
out:
  *q = 0;

  return dest;
}

char *
pb_strrstr (const char *haystack, const char *needle)
{
  size_t needle_len, haystack_len;
  const char *p;

  pb_return_val_if_fail (haystack != NULL, NULL);
  pb_return_val_if_fail (needle != NULL, NULL);

  needle_len = strlen (needle);
  haystack_len = strlen (haystack);

  if (needle_len == 0)
    return (char *) haystack;
  if (haystack_len < needle_len)
    return NULL;

  p = haystack + haystack_len - needle_len;
  while (p >= haystack)
    {
      if (strncmp (p, needle, needle_len) == 0)
        return (char *) p;
      p--;
    }

  return NULL;
}

bool
pb_str_has_prefix (const char *str, const char *prefix)
{
  pb_return_val_if_fail (str != NULL, false);
  pb_return_val_if_fail (prefix != NULL, false);

  return strncmp (str, prefix, strlen (prefix)) == 0;
}

int
pb_strcmp0 (const char *str1, const char *str2)
{
  if (!str1)
    return -(str1 != str2);
  if (!str2)
    return str1 != str2;

  return strcmp (str1, str2);
}

int
pb_snprintf (char *string, size_t n, const char *format, ...)
{
  va_list args;
  int result;

  va_start (args, format);
  result = vsnprintf (string, n, format, args);
  va_end (args);

  return result;
}

const char *
pb_strerror (int errnum)
{
  return strerror (errnum);
}

unsigned int
pb_str_hash (const void *v)
{
  const signed char *p;
  uint32_t h = 5381;

  for (p = v; *p != '\0'; p++)
    h = (h << 5) + h + (uint32_t) *p;

  return h;
}

bool
pb_str_equal (const void *a, const void *b)
{
  return strcmp (a, b) == 0;
}

unsigned int
pb_direct_hash (const void *v)
{
  return PB_PTR_TO_UINT (v);
}

bool
pb_direct_equal (const void *a, const void *b)
{
  return a == b;
}

unsigned int
pb_int_hash (const void *v)
{
  return *(const int *) v;
}

bool
pb_int_equal (const void *a, const void *b)
{
  return *(const int *) a == *(const int *) b;
}

/* ------------------------------------------------------------------ */
/* ASCII functions                                                     */
/* ------------------------------------------------------------------ */

char
pb_ascii_tolower (char c)
{
  return (c >= 'A' && c <= 'Z') ? (char) (c - 'A' + 'a') : c;
}

int
pb_ascii_strcasecmp (const char *s1, const char *s2)
{
  int c1, c2;

  pb_return_val_if_fail (s1 != NULL, 0);
  pb_return_val_if_fail (s2 != NULL, 0);

  while (*s1 && *s2)
    {
      c1 = (unsigned char) pb_ascii_tolower (*s1);
      c2 = (unsigned char) pb_ascii_tolower (*s2);
      if (c1 != c2)
        return c1 - c2;
      s1++;
      s2++;
    }

  return ((int) (unsigned char) *s1) - ((int) (unsigned char) *s2);
}

int
pb_ascii_strncasecmp (const char *s1, const char *s2, size_t n)
{
  int c1, c2;

  pb_return_val_if_fail (s1 != NULL, 0);
  pb_return_val_if_fail (s2 != NULL, 0);

  while (n && *s1 && *s2)
    {
      n -= 1;
      c1 = (unsigned char) pb_ascii_tolower (*s1);
      c2 = (unsigned char) pb_ascii_tolower (*s2);
      if (c1 != c2)
        return c1 - c2;
      s1++;
      s2++;
    }

  if (n)
    return ((int) (unsigned char) *s1) - ((int) (unsigned char) *s2);

  return 0;
}

char *
pb_ascii_strdown (const char *str, ptrdiff_t len)
{
  char *result;
  size_t n;

  pb_return_val_if_fail (str != NULL, NULL);

  n = len < 0 ? strlen (str) : (size_t) len;
  result = pb_strndup (str, n);
  for (size_t i = 0; i < n; i++)
    result[i] = pb_ascii_tolower (result[i]);

  return result;
}

int
pb_ascii_xdigit_value (char c)
{
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

/* Number conversion that does not depend on the locale. */

#if defined(_WIN32)
static _locale_t
get_c_locale (void)
{
  static void *volatile c_locale;
  _locale_t l = (_locale_t) pb_atomic_pointer_get ((void *const volatile *) &c_locale);

  if (!l)
    {
      _locale_t created = _create_locale (LC_ALL, "C");

      if (pb_atomic_pointer_compare_and_exchange (&c_locale, NULL, created))
        l = created;
      else
        {
          _free_locale (created);
          l = (_locale_t) pb_atomic_pointer_get ((void *const volatile *) &c_locale);
        }
    }
  return l;
}
#elif !defined(__EMSCRIPTEN__)
static locale_t
get_c_locale (void)
{
  static void *volatile c_locale;
  locale_t l = (locale_t) pb_atomic_pointer_get ((void *const volatile *) &c_locale);

  if (!l)
    {
      locale_t created = newlocale (LC_ALL_MASK, "C", (locale_t) 0);

      if (pb_atomic_pointer_compare_and_exchange (&c_locale, NULL, created))
        l = created;
      else
        {
          freelocale (created);
          l = (locale_t) pb_atomic_pointer_get ((void *const volatile *) &c_locale);
        }
    }
  return l;
}
#endif

double
pb_ascii_strtod (const char *nptr, char **endptr)
{
  pb_return_val_if_fail (nptr != NULL, 0);

#if defined(_WIN32)
  return _strtod_l (nptr, endptr, get_c_locale ());
#elif defined(__EMSCRIPTEN__)
  /* Only the C locale exists. */
  return strtod (nptr, endptr);
#elif defined(__APPLE__)
  return strtod_l (nptr, endptr, get_c_locale ());
#else
  locale_t old = uselocale (get_c_locale ());
  double d = strtod (nptr, endptr);

  uselocale (old);
  return d;
#endif
}

int64_t
pb_ascii_strtoll (const char *nptr, char **endptr, unsigned int base)
{
  /* strtoll does not depend on the locale for the digits of the C locale. */
  return strtoll (nptr, endptr, (int) base);
}

#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif

char *
pb_ascii_formatd (char *buffer, int buf_len, const char *format, double d)
{
  pb_return_val_if_fail (buffer != NULL, NULL);
  pb_return_val_if_fail (format[0] == '%', NULL);

#if defined(_WIN32)
  _snprintf_l (buffer, (size_t) buf_len, format, get_c_locale (), d);
#elif defined(__EMSCRIPTEN__)
  snprintf (buffer, (size_t) buf_len, format, d);
#elif defined(__APPLE__)
  snprintf_l (buffer, (size_t) buf_len, get_c_locale (), format, d);
#else
  locale_t old = uselocale (get_c_locale ());

  snprintf (buffer, (size_t) buf_len, format, d);
  uselocale (old);
#endif

  return buffer;
}

#if defined(__clang__) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

char *
pb_ascii_dtostr (char *buffer, int buf_len, double d)
{
  return pb_ascii_formatd (buffer, buf_len, "%.17g", d);
}

/* ------------------------------------------------------------------ */
/* PbString                                                            */
/* ------------------------------------------------------------------ */

static void
string_maybe_expand (PbString *string, size_t len)
{
  if (string->len + len >= string->allocated_len)
    {
      size_t alloc = string->allocated_len ? string->allocated_len : 16;

      while (alloc <= string->len + len)
        alloc *= 2;
      string->str = pb_realloc (string->str, alloc);
      string->allocated_len = alloc;
    }
}

PbString *
pb_string_sized_new (size_t dfl_size)
{
  PbString *string = pb_new (PbString, 1);

  string->str = NULL;
  string->len = 0;
  string->allocated_len = 0;

  string_maybe_expand (string, PB_MAX (dfl_size, 2));
  string->str[0] = 0;

  return string;
}

PbString *
pb_string_new_len (const char *init, ptrdiff_t len)
{
  PbString *string;

  if (len < 0)
    return pb_string_new (init);

  string = pb_string_sized_new (len);
  if (init)
    pb_string_append_len (string, init, len);

  return string;
}

PbString *
pb_string_new (const char *init)
{
  PbString *string;

  if (!init || !*init)
    return pb_string_sized_new (2);

  string = pb_string_sized_new (strlen (init));
  pb_string_append (string, init);

  return string;
}

char *
pb_string_free (PbString *string, bool free_segment)
{
  char *segment;

  pb_return_val_if_fail (string != NULL, NULL);

  if (free_segment)
    {
      pb_free (string->str);
      segment = NULL;
    }
  else
    segment = string->str;

  pb_free (string);

  return segment;
}

PbString *
pb_string_assign (PbString *string, const char *rval)
{
  pb_return_val_if_fail (string != NULL, NULL);
  pb_return_val_if_fail (rval != NULL, string);

  if (string->str != rval)
    {
      pb_string_truncate (string, 0);
      pb_string_append (string, rval);
    }

  return string;
}

PbString *
pb_string_truncate (PbString *string, size_t len)
{
  pb_return_val_if_fail (string != NULL, NULL);

  string->len = PB_MIN (len, string->len);
  string->str[string->len] = 0;

  return string;
}

PbString *
pb_string_set_size (PbString *string, size_t len)
{
  pb_return_val_if_fail (string != NULL, NULL);

  if (len >= string->allocated_len)
    string_maybe_expand (string, len - string->len);

  string->len = len;
  string->str[len] = 0;

  return string;
}

PbString *
pb_string_append_len (PbString *string, const char *val, ptrdiff_t len)
{
  pb_return_val_if_fail (string != NULL, NULL);
  pb_return_val_if_fail (len == 0 || val != NULL, string);

  if (len < 0)
    len = (ptrdiff_t) strlen (val);

  string_maybe_expand (string, (size_t) len);
  if (len)
    memmove (string->str + string->len, val, (size_t) len);
  string->len += (size_t) len;
  string->str[string->len] = 0;

  return string;
}

PbString *
pb_string_append (PbString *string, const char *val)
{
  pb_return_val_if_fail (string != NULL, NULL);
  pb_return_val_if_fail (val != NULL, string);

  return pb_string_append_len (string, val, -1);
}

PbString *
pb_string_append_c (PbString *string, char c)
{
  pb_return_val_if_fail (string != NULL, NULL);

  string_maybe_expand (string, 1);
  string->str[string->len++] = c;
  string->str[string->len] = 0;

  return string;
}

PbString *
pb_string_append_unichar (PbString *string, uint32_t wc)
{
  char buf[PB_UTF8_MAX_LEN];
  int n;

  pb_return_val_if_fail (string != NULL, NULL);

  n = pb_unichar_to_utf8 (wc, buf);

  return pb_string_append_len (string, buf, n);
}

PbString *
pb_string_append_vprintf (PbString *string, const char *format, va_list args)
{
  char *buf;

  pb_return_val_if_fail (string != NULL, NULL);
  pb_return_val_if_fail (format != NULL, string);

  buf = pb_strdup_vprintf (format, args);
  if (buf)
    {
      pb_string_append (string, buf);
      pb_free (buf);
    }

  return string;
}

PbString *
pb_string_append_printf (PbString *string, const char *format, ...)
{
  va_list args;

  va_start (args, format);
  pb_string_append_vprintf (string, format, args);
  va_end (args);

  return string;
}

void
pb_string_printf (PbString *string, const char *format, ...)
{
  va_list args;

  pb_string_truncate (string, 0);

  va_start (args, format);
  pb_string_append_vprintf (string, format, args);
  va_end (args);
}

/* ------------------------------------------------------------------ */
/* PbArray and PbPtrArray                                              */
/* ------------------------------------------------------------------ */

typedef struct
{
  PbArray      array;
  unsigned int elt_size;
  unsigned int alloc;
  unsigned int zero_terminated : 1;
  unsigned int clear : 1;
  int          ref_count;
} PbRealArray;

#define ARRAY_ELT_SIZE(a) (((PbRealArray *) (a))->elt_size)

PbArray *
pb_array_new (bool zero_terminated, bool clear, unsigned int element_size)
{
  PbRealArray *array = pb_new0 (PbRealArray, 1);

  pb_return_val_if_fail (element_size > 0, NULL);

  array->elt_size = element_size;
  array->zero_terminated = zero_terminated;
  array->clear = clear;
  array->ref_count = 1;

  return (PbArray *) array;
}

static void
array_maybe_expand (PbRealArray *array, unsigned int len)
{
  size_t want = (size_t) (array->array.len + len + (array->zero_terminated ? 1 : 0)) * array->elt_size;

  if (want > array->alloc)
    {
      size_t alloc = array->alloc ? array->alloc : 16;

      while (alloc < want)
        alloc *= 2;
      array->array.data = pb_realloc (array->array.data, alloc);
      if (array->clear)
        memset (array->array.data + array->alloc, 0, alloc - array->alloc);
      array->alloc = (unsigned int) alloc;
    }
}

static void
array_zero_terminate (PbRealArray *array)
{
  if (array->zero_terminated)
    memset (array->array.data + (size_t) array->array.len * array->elt_size, 0, array->elt_size);
}

PbArray *
pb_array_append_vals (PbArray *farray, const void *data, unsigned int len)
{
  PbRealArray *array = (PbRealArray *) farray;

  array_maybe_expand (array, len);
  if (len)
    memcpy (array->array.data + (size_t) array->array.len * array->elt_size, data,
            (size_t) len * array->elt_size);
  array->array.len += len;
  array_zero_terminate (array);

  return farray;
}

PbArray *
pb_array_set_size (PbArray *farray, unsigned int length)
{
  PbRealArray *array = (PbRealArray *) farray;

  if (length > array->array.len)
    {
      array_maybe_expand (array, length - array->array.len);
      if (array->clear)
        memset (array->array.data + (size_t) array->array.len * array->elt_size, 0,
                (size_t) (length - array->array.len) * array->elt_size);
    }
  array->array.len = length;
  array_zero_terminate (array);

  return farray;
}

unsigned int
pb_array_get_element_size (PbArray *array)
{
  return ARRAY_ELT_SIZE (array);
}

void
pb_array_sort (PbArray *array, PbCompareFunc compare_func)
{
  if (array->len > 1)
    qsort (array->data, array->len, ARRAY_ELT_SIZE (array), compare_func);
}

PbArray *
pb_array_ref (PbArray *array)
{
  ((PbRealArray *) array)->ref_count++;
  return array;
}

char *
pb_array_free (PbArray *farray, bool free_segment)
{
  PbRealArray *array = (PbRealArray *) farray;
  char *segment;

  if (free_segment)
    {
      pb_free (array->array.data);
      segment = NULL;
    }
  else
    segment = array->array.data;

  pb_free (array);

  return segment;
}

void
pb_array_unref (PbArray *farray)
{
  PbRealArray *array = (PbRealArray *) farray;

  if (--array->ref_count == 0)
    pb_array_free (farray, true);
}

typedef struct
{
  PbPtrArray      array;
  unsigned int    alloc;
  int             ref_count;
  PbDestroyNotify element_free_func;
} PbRealPtrArray;

PbPtrArray *
pb_ptr_array_new_with_free_func (PbDestroyNotify element_free_func)
{
  PbRealPtrArray *array = pb_new0 (PbRealPtrArray, 1);

  array->ref_count = 1;
  array->element_free_func = element_free_func;

  return (PbPtrArray *) array;
}

PbPtrArray *
pb_ptr_array_new (void)
{
  return pb_ptr_array_new_with_free_func (NULL);
}

static void
ptr_array_maybe_expand (PbRealPtrArray *array, unsigned int len)
{
  if (array->array.len + len > array->alloc)
    {
      unsigned int alloc = array->alloc ? array->alloc : 8;

      while (alloc < array->array.len + len)
        alloc *= 2;
      array->array.pdata = pb_renew (void *, array->array.pdata, alloc);
      array->alloc = alloc;
    }
}

PbPtrArray *
pb_ptr_array_ref (PbPtrArray *array)
{
  ((PbRealPtrArray *) array)->ref_count++;
  return array;
}

void **
pb_ptr_array_free (PbPtrArray *farray, bool free_seg)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;
  void **segment;

  if (free_seg)
    {
      if (array->element_free_func)
        for (unsigned int i = 0; i < array->array.len; i++)
          array->element_free_func (array->array.pdata[i]);
      pb_free (array->array.pdata);
      segment = NULL;
    }
  else
    segment = array->array.pdata;

  pb_free (array);

  return segment;
}

void
pb_ptr_array_unref (PbPtrArray *farray)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;

  if (--array->ref_count == 0)
    pb_ptr_array_free (farray, true);
}

void
pb_ptr_array_add (PbPtrArray *farray, void *data)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;

  ptr_array_maybe_expand (array, 1);
  array->array.pdata[array->array.len++] = data;
}

void
pb_ptr_array_insert (PbPtrArray *farray, int index, void *data)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;

  ptr_array_maybe_expand (array, 1);
  if (index < 0 || (unsigned int) index >= array->array.len)
    index = (int) array->array.len;
  else
    memmove (&array->array.pdata[index + 1], &array->array.pdata[index],
             (array->array.len - (unsigned int) index) * sizeof (void *));
  array->array.pdata[index] = data;
  array->array.len++;
}

void *
pb_ptr_array_remove_index (PbPtrArray *farray, unsigned int index)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;
  void *result;

  pb_return_val_if_fail (index < array->array.len, NULL);

  result = array->array.pdata[index];
  if (array->element_free_func)
    array->element_free_func (result);
  if (index != array->array.len - 1)
    memmove (&array->array.pdata[index], &array->array.pdata[index + 1],
             (array->array.len - index - 1) * sizeof (void *));
  array->array.len--;

  return result;
}

void
pb_ptr_array_set_size (PbPtrArray *farray, int length)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;
  unsigned int len = (unsigned int) length;

  if (len > array->array.len)
    {
      ptr_array_maybe_expand (array, len - array->array.len);
      memset (&array->array.pdata[array->array.len], 0, (len - array->array.len) * sizeof (void *));
    }
  else if (len < array->array.len && array->element_free_func)
    {
      for (unsigned int i = len; i < array->array.len; i++)
        array->element_free_func (array->array.pdata[i]);
    }
  array->array.len = len;
}

void **
pb_ptr_array_steal (PbPtrArray *farray, size_t *len)
{
  PbRealPtrArray *array = (PbRealPtrArray *) farray;
  void **segment = array->array.pdata;

  if (len)
    *len = array->array.len;
  array->array.pdata = NULL;
  array->array.len = 0;
  array->alloc = 0;

  return segment;
}

PbPtrArray *
pb_ptr_array_copy (PbPtrArray *array, PbCopyFunc func, void *user_data)
{
  PbPtrArray *new_array = pb_ptr_array_new_with_free_func (((PbRealPtrArray *) array)->element_free_func);

  for (unsigned int i = 0; i < array->len; i++)
    pb_ptr_array_add (new_array, func ? func (array->pdata[i], user_data) : array->pdata[i]);

  return new_array;
}

void
pb_ptr_array_sort (PbPtrArray *array, PbCompareFunc compare_func)
{
  /* The compare function gets pointers to the elements, as in pb_ptr_array_sort(). */
  if (array->len > 1)
    qsort (array->pdata, array->len, sizeof (void *), compare_func);
}

/* ------------------------------------------------------------------ */
/* PbHashTable                                                         */
/* ------------------------------------------------------------------ */

typedef struct _PbHashNode PbHashNode;
struct _PbHashNode
{
  void         *key;
  void         *value;
  unsigned int  hash;
  PbHashNode   *chain;  /* next in the bucket */
  PbHashNode   *prev;   /* order of insertion */
  PbHashNode   *next;
};

struct _PbHashTable
{
  PbHashFunc       hash_func;
  PbEqualFunc      key_equal_func;
  PbDestroyNotify  key_destroy_func;
  PbDestroyNotify  value_destroy_func;
  PbHashNode     **buckets;
  size_t           n_buckets;
  unsigned int     n_nodes;
  PbHashNode      *first;
  PbHashNode      *last;
};

PbHashTable *
pb_hash_table_new_full (PbHashFunc hash_func, PbEqualFunc key_equal_func,
                        PbDestroyNotify key_destroy_func, PbDestroyNotify value_destroy_func)
{
  PbHashTable *table = pb_new0 (PbHashTable, 1);

  table->hash_func = hash_func ? hash_func : pb_direct_hash;
  table->key_equal_func = key_equal_func;
  table->key_destroy_func = key_destroy_func;
  table->value_destroy_func = value_destroy_func;
  table->n_buckets = 8;
  table->buckets = pb_new0 (PbHashNode *, table->n_buckets);

  return table;
}

PbHashTable *
pb_hash_table_new (PbHashFunc hash_func, PbEqualFunc key_equal_func)
{
  return pb_hash_table_new_full (hash_func, key_equal_func, NULL, NULL);
}

static inline bool
keys_equal (PbHashTable *table, const void *a, const void *b)
{
  return table->key_equal_func ? table->key_equal_func (a, b) : a == b;
}

static PbHashNode *
hash_table_find (PbHashTable *table, const void *key, unsigned int hash)
{
  PbHashNode *node = table->buckets[hash & (table->n_buckets - 1)];

  while (node)
    {
      if (node->hash == hash && keys_equal (table, node->key, key))
        return node;
      node = node->chain;
    }

  return NULL;
}

static void
hash_table_resize (PbHashTable *table)
{
  size_t n = table->n_buckets * 2;
  PbHashNode **buckets = pb_new0 (PbHashNode *, n);

  for (PbHashNode *node = table->first; node; node = node->next)
    {
      size_t i = node->hash & (n - 1);

      node->chain = buckets[i];
      buckets[i] = node;
    }

  pb_free (table->buckets);
  table->buckets = buckets;
  table->n_buckets = n;
}

static void
hash_table_unlink (PbHashTable *table, PbHashNode *node)
{
  size_t i = node->hash & (table->n_buckets - 1);
  PbHashNode **p = &table->buckets[i];

  while (*p != node)
    p = &(*p)->chain;
  *p = node->chain;

  if (node->prev)
    node->prev->next = node->next;
  else
    table->first = node->next;
  if (node->next)
    node->next->prev = node->prev;
  else
    table->last = node->prev;

  table->n_nodes--;
}

static void
hash_table_free_node (PbHashTable *table, PbHashNode *node, bool notify)
{
  if (notify)
    {
      if (table->key_destroy_func)
        table->key_destroy_func (node->key);
      if (table->value_destroy_func)
        table->value_destroy_func (node->value);
    }
  pb_free (node);
}

static bool
hash_table_insert (PbHashTable *table, void *key, void *value, bool keep_new_key)
{
  unsigned int hash = table->hash_func (key);
  PbHashNode *node = hash_table_find (table, key, hash);

  if (node)
    {
      if (table->key_destroy_func && !keep_new_key)
        {
          /* Keep the old key. Free the new one. */
          table->key_destroy_func (key);
        }
      else
        {
          if (table->key_destroy_func)
            table->key_destroy_func (node->key);
          node->key = key;
        }
      if (table->value_destroy_func)
        table->value_destroy_func (node->value);
      node->value = value;
      return false;
    }

  if (table->n_nodes + 1 > table->n_buckets * 3 / 4)
    hash_table_resize (table);

  node = pb_new0 (PbHashNode, 1);
  node->key = key;
  node->value = value;
  node->hash = hash;
  node->chain = table->buckets[hash & (table->n_buckets - 1)];
  table->buckets[hash & (table->n_buckets - 1)] = node;
  node->prev = table->last;
  if (table->last)
    table->last->next = node;
  else
    table->first = node;
  table->last = node;
  table->n_nodes++;

  return true;
}

bool
pb_hash_table_insert (PbHashTable *table, void *key, void *value)
{
  pb_return_val_if_fail (table != NULL, false);
  return hash_table_insert (table, key, value, false);
}

bool
pb_hash_table_replace (PbHashTable *table, void *key, void *value)
{
  pb_return_val_if_fail (table != NULL, false);
  return hash_table_insert (table, key, value, true);
}

void *
pb_hash_table_lookup (PbHashTable *table, const void *key)
{
  PbHashNode *node;

  pb_return_val_if_fail (table != NULL, NULL);

  node = hash_table_find (table, key, table->hash_func (key));

  return node ? node->value : NULL;
}

bool
pb_hash_table_lookup_extended (PbHashTable *table, const void *lookup_key,
                               void **orig_key, void **value)
{
  PbHashNode *node;

  pb_return_val_if_fail (table != NULL, false);

  node = hash_table_find (table, lookup_key, table->hash_func (lookup_key));
  if (!node)
    {
      if (orig_key)
        *orig_key = NULL;
      if (value)
        *value = NULL;
      return false;
    }

  if (orig_key)
    *orig_key = node->key;
  if (value)
    *value = node->value;

  return true;
}

static bool
hash_table_remove (PbHashTable *table, const void *key, bool notify)
{
  PbHashNode *node;

  pb_return_val_if_fail (table != NULL, false);

  node = hash_table_find (table, key, table->hash_func (key));
  if (!node)
    return false;

  hash_table_unlink (table, node);
  hash_table_free_node (table, node, notify);

  return true;
}

bool
pb_hash_table_remove (PbHashTable *table, const void *key)
{
  return hash_table_remove (table, key, true);
}

bool
pb_hash_table_steal (PbHashTable *table, const void *key)
{
  return hash_table_remove (table, key, false);
}

void
pb_hash_table_remove_all (PbHashTable *table)
{
  PbHashNode *node;

  pb_return_if_fail (table != NULL);

  node = table->first;
  memset (table->buckets, 0, table->n_buckets * sizeof (PbHashNode *));
  table->first = table->last = NULL;
  table->n_nodes = 0;

  while (node)
    {
      PbHashNode *next = node->next;

      hash_table_free_node (table, node, true);
      node = next;
    }
}

void
pb_hash_table_destroy (PbHashTable *table)
{
  if (!table)
    return;

  pb_hash_table_remove_all (table);
  pb_free (table->buckets);
  pb_free (table);
}

unsigned int
pb_hash_table_size (PbHashTable *table)
{
  pb_return_val_if_fail (table != NULL, 0);

  return table->n_nodes;
}

void
pb_hash_table_foreach (PbHashTable *table, PbHFunc func, void *user_data)
{
  pb_return_if_fail (table != NULL);
  pb_return_if_fail (func != NULL);

  for (PbHashNode *node = table->first; node;)
    {
      PbHashNode *next = node->next;

      func (node->key, node->value, user_data);
      node = next;
    }
}

unsigned int
pb_hash_table_foreach_remove (PbHashTable *table, PbHRFunc func, void *user_data)
{
  unsigned int deleted = 0;

  pb_return_val_if_fail (table != NULL, 0);
  pb_return_val_if_fail (func != NULL, 0);

  for (PbHashNode *node = table->first; node;)
    {
      PbHashNode *next = node->next;

      if (func (node->key, node->value, user_data))
        {
          hash_table_unlink (table, node);
          hash_table_free_node (table, node, true);
          deleted++;
        }
      node = next;
    }

  return deleted;
}

PbPtrArray *
pb_hash_table_get_values_as_ptr_array (PbHashTable *table)
{
  PbPtrArray *array;

  pb_return_val_if_fail (table != NULL, NULL);

  array = pb_ptr_array_new_with_free_func (table->value_destroy_func);
  for (PbHashNode *node = table->first; node; node = node->next)
    pb_ptr_array_add (array, node->value);

  return array;
}

/* ------------------------------------------------------------------ */
/* Lists                                                               */
/* ------------------------------------------------------------------ */

static PangoSList *
slist_new (void *data)
{
  PangoSList *l = pb_new (PangoSList, 1);

  l->data = data;
  l->next = NULL;

  return l;
}

PangoSList *
pb_slist_prepend (PangoSList *list, void *data)
{
  PangoSList *l = slist_new (data);

  l->next = list;

  return l;
}

PangoSList *
pb_slist_last (PangoSList *list)
{
  if (list)
    while (list->next)
      list = list->next;

  return list;
}

PangoSList *
pb_slist_append (PangoSList *list, void *data)
{
  PangoSList *l = slist_new (data);

  if (!list)
    return l;

  pb_slist_last (list)->next = l;

  return list;
}

PangoSList *
pb_slist_concat (PangoSList *list1, PangoSList *list2)
{
  if (list2)
    {
      if (list1)
        pb_slist_last (list1)->next = list2;
      else
        list1 = list2;
    }

  return list1;
}

PangoSList *
pb_slist_reverse (PangoSList *list)
{
  PangoSList *prev = NULL;

  while (list)
    {
      PangoSList *next = list->next;

      list->next = prev;
      prev = list;
      list = next;
    }

  return prev;
}

PangoSList *
pb_slist_copy (PangoSList *list)
{
  PangoSList *new_list = NULL;
  PangoSList *last = NULL;

  for (; list; list = list->next)
    {
      PangoSList *l = slist_new (list->data);

      if (last)
        last->next = l;
      else
        new_list = l;
      last = l;
    }

  return new_list;
}

PangoSList *
pb_slist_remove (PangoSList *list, const void *data)
{
  PangoSList *prev = NULL;
  PangoSList *tmp = list;

  while (tmp)
    {
      if (tmp->data == data)
        {
          if (prev)
            prev->next = tmp->next;
          else
            list = tmp->next;
          pb_free (tmp);
          break;
        }
      prev = tmp;
      tmp = tmp->next;
    }

  return list;
}

PangoSList *
pb_slist_delete_link (PangoSList *list, PangoSList *link_)
{
  PangoSList *prev = NULL;
  PangoSList *tmp = list;

  while (tmp)
    {
      if (tmp == link_)
        {
          if (prev)
            prev->next = tmp->next;
          else
            list = tmp->next;
          pb_free (tmp);
          break;
        }
      prev = tmp;
      tmp = tmp->next;
    }

  return list;
}

PangoSList *
pb_slist_nth (PangoSList *list, unsigned int n)
{
  while (n-- > 0 && list)
    list = list->next;

  return list;
}

PangoSList *
pb_slist_find_custom (PangoSList *list, const void *data, PbCompareFunc func)
{
  pb_return_val_if_fail (func != NULL, list);

  while (list)
    {
      if (!func (list->data, data))
        return list;
      list = list->next;
    }

  return NULL;
}

unsigned int
pb_slist_length (PangoSList *list)
{
  unsigned int length = 0;

  while (list)
    {
      length++;
      list = list->next;
    }

  return length;
}

void
pb_slist_foreach (PangoSList *list, PbFunc func, void *user_data)
{
  while (list)
    {
      PangoSList *next = list->next;

      func (list->data, user_data);
      list = next;
    }
}

void
pb_slist_free (PangoSList *list)
{
  while (list)
    {
      PangoSList *next = list->next;

      pb_free (list);
      list = next;
    }
}

void
pb_slist_free_1 (PangoSList *list)
{
  pb_free (list);
}

void
pb_slist_free_full (PangoSList *list, PbDestroyNotify free_func)
{
  PangoSList *l;

  /* free_func takes one argument: call it with the right type. */
  for (l = list; l; l = l->next)
    free_func (l->data);
  pb_slist_free (list);
}

static PangoList *
list_new (void *data)
{
  PangoList *l = pb_new (PangoList, 1);

  l->data = data;
  l->next = NULL;
  l->prev = NULL;

  return l;
}

static PangoList *
list_last (PangoList *list)
{
  if (list)
    while (list->next)
      list = list->next;

  return list;
}

PangoList *
pb_list_prepend (PangoList *list, void *data)
{
  PangoList *l = list_new (data);

  l->next = list;
  if (list)
    list->prev = l;

  return l;
}

PangoList *
pb_list_append (PangoList *list, void *data)
{
  PangoList *l = list_new (data);

  if (list)
    {
      PangoList *last = list_last (list);

      last->next = l;
      l->prev = last;
      return list;
    }

  return l;
}

PangoList *
pb_list_concat (PangoList *list1, PangoList *list2)
{
  if (list2)
    {
      PangoList *last = list_last (list1);

      if (last)
        last->next = list2;
      else
        list1 = list2;
      list2->prev = last;
    }

  return list1;
}

PangoList *
pb_list_reverse (PangoList *list)
{
  PangoList *last = NULL;

  while (list)
    {
      last = list;
      list = last->next;
      last->next = last->prev;
      last->prev = list;
    }

  return last;
}

PangoList *
pb_list_remove_link (PangoList *list, PangoList *link_)
{
  if (link_)
    {
      if (link_->prev)
        link_->prev->next = link_->next;
      if (link_->next)
        link_->next->prev = link_->prev;
      if (link_ == list)
        list = list->next;
      link_->next = NULL;
      link_->prev = NULL;
    }

  return list;
}

PangoList *
pb_list_delete_link (PangoList *list, PangoList *link_)
{
  list = pb_list_remove_link (list, link_);
  pb_free (link_);

  return list;
}

PangoList *
pb_list_remove (PangoList *list, const void *data)
{
  PangoList *tmp = list;

  while (tmp)
    {
      if (tmp->data != data)
        tmp = tmp->next;
      else
        {
          list = pb_list_delete_link (list, tmp);
          break;
        }
    }

  return list;
}

PangoList *
pb_list_insert_before (PangoList *list, PangoList *sibling, void *data)
{
  if (!list)
    {
      list = list_new (data);
      pb_return_val_if_fail (sibling == NULL, list);
      return list;
    }
  else if (sibling)
    {
      PangoList *node = list_new (data);

      node->prev = sibling->prev;
      node->next = sibling;
      sibling->prev = node;
      if (node->prev)
        {
          node->prev->next = node;
          return list;
        }
      else
        {
          pb_return_val_if_fail (sibling == list, node);
          return node;
        }
    }
  else
    return pb_list_append (list, data);
}

unsigned int
pb_list_length (PangoList *list)
{
  unsigned int length = 0;

  while (list)
    {
      length++;
      list = list->next;
    }

  return length;
}

void
pb_list_foreach (PangoList *list, PbFunc func, void *user_data)
{
  while (list)
    {
      PangoList *next = list->next;

      func (list->data, user_data);
      list = next;
    }
}

void
pb_list_free (PangoList *list)
{
  while (list)
    {
      PangoList *next = list->next;

      pb_free (list);
      list = next;
    }
}

void
pb_list_free_1 (PangoList *list)
{
  pb_free (list);
}

void
pb_list_free_full (PangoList *list, PbDestroyNotify free_func)
{
  PangoList *l;

  for (l = list; l; l = l->next)
    free_func (l->data);
  pb_list_free (list);
}

PbQueue *
pb_queue_new (void)
{
  return pb_new0 (PbQueue, 1);
}

void
pb_queue_free (PbQueue *queue)
{
  if (!queue)
    return;

  pb_list_free (queue->head);
  pb_free (queue);
}

void
pb_queue_push_head_link (PbQueue *queue, PangoList *link_)
{
  link_->next = queue->head;
  link_->prev = NULL;
  if (queue->head)
    queue->head->prev = link_;
  else
    queue->tail = link_;
  queue->head = link_;
  queue->length++;
}

void
pb_queue_push_head (PbQueue *queue, void *data)
{
  pb_queue_push_head_link (queue, list_new (data));
}

void *
pb_queue_pop_tail (PbQueue *queue)
{
  if (queue->tail)
    {
      PangoList *node = queue->tail;
      void *data = node->data;

      queue->tail = node->prev;
      if (queue->tail)
        queue->tail->next = NULL;
      else
        queue->head = NULL;
      queue->length--;
      pb_free (node);

      return data;
    }

  return NULL;
}

PangoList *
pb_queue_find (PbQueue *queue, const void *data)
{
  for (PangoList *l = queue->head; l; l = l->next)
    if (l->data == data)
      return l;

  return NULL;
}

void
pb_queue_delete_link (PbQueue *queue, PangoList *link_)
{
  if (link_ == queue->tail)
    queue->tail = queue->tail->prev;

  queue->head = pb_list_remove_link (queue->head, link_);
  pb_free (link_);
  queue->length--;
}

/* ------------------------------------------------------------------ */
/* Quarks and interned strings                                         */
/* ------------------------------------------------------------------ */

static PbHashTable *quark_table;
static PbPtrArray *quark_strings;

static PbQuark
quark_lookup_or_add (const char *string, bool copy)
{
  void *value;
  PbQuark quark;

  if (!quark_table)
    {
      quark_table = pb_hash_table_new (pb_str_hash, pb_str_equal);
      quark_strings = pb_ptr_array_new ();
      pb_ptr_array_add (quark_strings, NULL); /* quark 0 is not used */
    }

  if (pb_hash_table_lookup_extended (quark_table, string, NULL, &value))
    return PB_PTR_TO_UINT (value);

  if (copy)
    string = pb_strdup (string);

  quark = quark_strings->len;
  pb_ptr_array_add (quark_strings, (void *) string);
  pb_hash_table_insert (quark_table, (void *) string, PB_UINT_TO_PTR (quark));

  return quark;
}

PbQuark
pb_quark_from_static_string (const char *string)
{
  PbQuark quark;

  if (!string)
    return 0;

  base_lock_acquire ();
  quark = quark_lookup_or_add (string, false);
  base_lock_release ();

  return quark;
}

PbQuark
pb_quark_from_string (const char *string)
{
  PbQuark quark;

  if (!string)
    return 0;

  base_lock_acquire ();
  quark = quark_lookup_or_add (string, true);
  base_lock_release ();

  return quark;
}

const char *
pb_quark_to_string (PbQuark quark)
{
  const char *s = NULL;

  base_lock_acquire ();
  if (quark_strings && quark < quark_strings->len)
    s = quark_strings->pdata[quark];
  base_lock_release ();

  return s;
}

const char *
pb_intern_string (const char *string)
{
  if (!string)
    return NULL;

  /* An interned string is the string of a quark. */
  return pb_quark_to_string (pb_quark_from_string (string));
}

const char *
pb_intern_static_string (const char *string)
{
  if (!string)
    return NULL;

  return pb_quark_to_string (pb_quark_from_static_string (string));
}

/* ------------------------------------------------------------------ */
/* Errors                                                              */
/* ------------------------------------------------------------------ */

PangoError *
pb_error_new_valist (uint32_t domain, int code, const char *format, va_list args)
{
  PangoError *error = pb_new (PangoError, 1);

  error->domain = domain;
  error->code = code;
  error->message = pb_strdup_vprintf (format, args);

  return error;
}

void
pb_set_error_literal (PangoError **err, uint32_t domain, int code, const char *message)
{
  PangoError *new_error;

  if (!err)
    return;

  new_error = pb_new (PangoError, 1);
  new_error->domain = domain;
  new_error->code = code;
  new_error->message = pb_strdup (message);

  pb_propagate_error (err, new_error);
}

void
pb_set_error (PangoError **err, uint32_t domain, int code, const char *format, ...)
{
  va_list args;
  PangoError *new_error;

  if (!err)
    return;

  va_start (args, format);
  new_error = pb_error_new_valist (domain, code, format, args);
  va_end (args);

  pb_propagate_error (err, new_error);
}

void
pb_error_free (PangoError *error)
{
  if (!error)
    return;

  pb_free (error->message);
  pb_free (error);
}

bool
pb_error_matches (const PangoError *error, uint32_t domain, int code)
{
  return error && error->domain == domain && error->code == code;
}

void
pb_propagate_error (PangoError **dest, PangoError *src)
{
  pb_return_if_fail (src != NULL);

  if (!dest)
    {
      pb_error_free (src);
      return;
    }

  if (*dest)
    {
      pb_warning ("PangoError set over the top of a previous PangoError or uninitialized memory: %s",
                  src->message);
      pb_error_free (src);
      return;
    }

  *dest = src;
}

void
pb_clear_error (PangoError **err)
{
  if (err && *err)
    {
      pb_error_free (*err);
      *err = NULL;
    }
}

/* ------------------------------------------------------------------ */
/* UTF-8 and UTF-16                                                    */
/* ------------------------------------------------------------------ */

const uint8_t pb_utf8_skip[256] = {
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
  2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
  3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,5,5,5,5,6,6,1,1
};

static int
utf8_len_and_mask (unsigned char c, int *mask)
{
  if (c < 128)
    {
      *mask = 0x7f;
      return 1;
    }
  if ((c & 0xe0) == 0xc0)
    {
      *mask = 0x1f;
      return 2;
    }
  if ((c & 0xf0) == 0xe0)
    {
      *mask = 0x0f;
      return 3;
    }
  if ((c & 0xf8) == 0xf0)
    {
      *mask = 0x07;
      return 4;
    }
  if ((c & 0xfc) == 0xf8)
    {
      *mask = 0x03;
      return 5;
    }
  if ((c & 0xfe) == 0xfc)
    {
      *mask = 0x01;
      return 6;
    }

  return -1;
}

uint32_t
pb_utf8_get_char (const char *p)
{
  int mask = 0;
  int len = utf8_len_and_mask ((unsigned char) *p, &mask);
  uint32_t result;

  if (len == -1)
    return (uint32_t) -1;

  result = (unsigned char) p[0] & (unsigned) mask;
  for (int i = 1; i < len; i++)
    {
      if (((unsigned char) p[i] & 0xc0) != 0x80)
        return (uint32_t) -1;
      result <<= 6;
      result |= ((unsigned char) p[i] & 0x3f);
    }

  return result;
}

static uint32_t
utf8_get_char_extended (const char *p, ptrdiff_t max_len)
{
  size_t len;
  uint32_t min_code;
  uint32_t wc = (unsigned char) *p;
  const uint32_t partial_sequence = (uint32_t) -2;
  const uint32_t malformed_sequence = (uint32_t) -1;

  if (wc < 0x80)
    return wc;
  else if (wc < 0xc0)
    return malformed_sequence;
  else if (wc < 0xe0)
    {
      len = 2;
      wc &= 0x1f;
      min_code = 1 << 7;
    }
  else if (wc < 0xf0)
    {
      len = 3;
      wc &= 0x0f;
      min_code = 1 << 11;
    }
  else if (wc < 0xf8)
    {
      len = 4;
      wc &= 0x07;
      min_code = 1 << 16;
    }
  else if (wc < 0xfc)
    {
      len = 5;
      wc &= 0x03;
      min_code = 1 << 21;
    }
  else if (wc < 0xfe)
    {
      len = 6;
      wc &= 0x01;
      min_code = 1 << 26;
    }
  else
    return malformed_sequence;

  if (max_len >= 0 && len > (size_t) max_len)
    {
      for (size_t i = 1; i < (size_t) max_len; i++)
        {
          if ((((unsigned char *) p)[i] & 0xc0) != 0x80)
            return malformed_sequence;
        }
      return partial_sequence;
    }

  for (size_t i = 1; i < len; ++i)
    {
      uint32_t ch = ((unsigned char *) p)[i];

      if ((ch & 0xc0) != 0x80)
        {
          if (ch)
            return malformed_sequence;
          else
            return partial_sequence;
        }

      wc <<= 6;
      wc |= (ch & 0x3f);
    }

  if (wc < min_code)
    return malformed_sequence;

  return wc;
}

uint32_t
pb_utf8_get_char_validated (const char *p, ptrdiff_t max_len)
{
  uint32_t result;

  if (max_len == 0)
    return (uint32_t) -2;

  result = utf8_get_char_extended (p, max_len);

  /* U+0000 is not allowed: it ends a string. */
  if (result == 0 && max_len > 0)
    return (uint32_t) -2;

  if (result & 0x80000000)
    return result;
  else if (result >= 0x110000 || (result & 0xFFFFF800) == 0xD800)
    return (uint32_t) -1;
  else
    return result;
}

char *
pb_utf8_prev_char (const char *p)
{
  while (true)
    {
      p--;
      if ((*p & 0xc0) != 0x80)
        return (char *) p;
    }
}

long
pb_utf8_strlen (const char *p, ptrdiff_t max)
{
  long len = 0;
  const char *start = p;

  pb_return_val_if_fail (p != NULL || max == 0, 0);

  if (max < 0)
    {
      while (*p)
        {
          p = pb_utf8_next_char (p);
          ++len;
        }
    }
  else
    {
      if (max == 0 || !*p)
        return 0;

      p = pb_utf8_next_char (p);

      while (p - start < max && *p)
        {
          ++len;
          p = pb_utf8_next_char (p);
        }

      /* Count the last character only if it is complete. */
      if (p - start <= max)
        ++len;
    }

  return len;
}

long
pb_utf8_pointer_to_offset (const char *str, const char *pos)
{
  const char *s = str;
  long offset = 0;

  if (pos < str)
    offset = -pb_utf8_pointer_to_offset (pos, str);
  else
    while (s < pos)
      {
        s = pb_utf8_next_char (s);
        offset++;
      }

  return offset;
}

char *
pb_utf8_offset_to_pointer (const char *str, long offset)
{
  const char *s = str;

  if (offset > 0)
    while (offset--)
      s = pb_utf8_next_char (s);
  else
    {
      const char *s1;

      while (offset)
        {
          s1 = s;
          s += offset;
          while ((*s & 0xc0) == 0x80)
            s--;

          offset += pb_utf8_pointer_to_offset (s, s1);
        }
    }

  return (char *) s;
}

#define IS_TAIL(b) (((b) & 0xc0) == 0x80)

bool
pb_utf8_validate (const char *str, ptrdiff_t max_len, const char **end)
{
  const unsigned char *s = (const unsigned char *) str;
  size_t len = max_len >= 0 ? (size_t) max_len : strlen (str);
  bool ok = true;

  while (len > 0)
    {
      unsigned char b = s[0];

      if (b == 0)
        {
          ok = false;
          break;
        }
      else if (b < 0x80)
        {
          s += 1;
          len -= 1;
        }
      else if (b >= 0xC2 && b <= 0xDF)
        {
          if (len < 2 || !IS_TAIL (s[1]))
            {
              ok = false;
              break;
            }
          s += 2;
          len -= 2;
        }
      else if (b >= 0xE0 && b <= 0xEF)
        {
          if (len < 3 || !IS_TAIL (s[1]) || !IS_TAIL (s[2]) ||
              (b == 0xE0 && s[1] < 0xA0) ||
              (b == 0xED && s[1] > 0x9F))
            {
              ok = false;
              break;
            }
          s += 3;
          len -= 3;
        }
      else if (b >= 0xF0 && b <= 0xF4)
        {
          if (len < 4 || !IS_TAIL (s[1]) || !IS_TAIL (s[2]) || !IS_TAIL (s[3]) ||
              (b == 0xF0 && s[1] < 0x90) ||
              (b == 0xF4 && s[1] > 0x8F))
            {
              ok = false;
              break;
            }
          s += 4;
          len -= 4;
        }
      else
        {
          ok = false;
          break;
        }
    }

  if (end)
    *end = (const char *) s;

  return ok;
}

int
pb_unichar_to_utf8 (uint32_t c, char *outbuf)
{
  size_t len;
  char first;

  if (c < 0x80)
    {
      first = 0;
      len = 1;
    }
  else if (c < 0x800)
    {
      first = (char) 0xc0;
      len = 2;
    }
  else if (c < 0x10000)
    {
      first = (char) 0xe0;
      len = 3;
    }
  else if (c < 0x200000)
    {
      first = (char) 0xf0;
      len = 4;
    }
  else if (c < 0x4000000)
    {
      first = (char) 0xf8;
      len = 5;
    }
  else
    {
      first = (char) 0xfc;
      len = 6;
    }

  if (outbuf)
    {
      for (size_t i = len - 1; i > 0; --i)
        {
          outbuf[i] = (char) ((c & 0x3f) | 0x80);
          c >>= 6;
        }
      outbuf[0] = (char) (c | (unsigned char) first);
    }

  return (int) len;
}

char *
pb_utf16_to_utf8 (const uint16_t *str, long len, long *items_read,
                  long *items_written, PangoError **error)
{
  const uint16_t *in;
  PbString *out;
  uint32_t high_surrogate = 0;
  char *result = NULL;

  pb_return_val_if_fail (str != NULL, NULL);

  out = pb_string_new (NULL);
  in = str;
  while ((len < 0 || in - str < len) && *in)
    {
      uint16_t c = *in;
      uint32_t wc;

      if (c >= 0xdc00 && c < 0xe000) /* low surrogate */
        {
          if (!high_surrogate)
            {
              pb_set_error_literal (error, PANGO_ERROR_DOMAIN_CONVERT, PANGO_CONVERT_ERROR_ILLEGAL_SEQUENCE, "Invalid sequence in conversion input");
              goto out;
            }
          wc = (((high_surrogate - 0xd800) << 10) | (c - 0xdc00)) + 0x10000;
          high_surrogate = 0;
        }
      else
        {
          if (high_surrogate)
            {
              pb_set_error_literal (error, PANGO_ERROR_DOMAIN_CONVERT, PANGO_CONVERT_ERROR_ILLEGAL_SEQUENCE, "Invalid sequence in conversion input");
              goto out;
            }

          if (c >= 0xd800 && c < 0xdc00) /* high surrogate */
            {
              high_surrogate = c;
              in++;
              continue;
            }
          wc = c;
        }

      pb_string_append_unichar (out, wc);
      in++;
    }

  if (high_surrogate && !items_read)
    {
      pb_set_error_literal (error, PANGO_ERROR_DOMAIN_CONVERT, PANGO_CONVERT_ERROR_PARTIAL_INPUT, "Partial character sequence at end of input");
      goto out;
    }

  if (items_written)
    *items_written = (long) out->len;
  result = pb_string_free (out, false);
  out = NULL;

out:
  if (items_read)
    *items_read = in - str;
  if (out)
    pb_string_free (out, true);

  return result;
}

uint16_t *
pb_utf8_to_utf16 (const char *str, long len, long *items_read,
                  long *items_written, PangoError **error)
{
  const char *p = str;
  uint16_t *result;
  size_t n_units = 0;
  size_t out = 0;

  pb_return_val_if_fail (str != NULL, NULL);

  /* First pass: check the text and count the units. */
  while ((len < 0 || p - str < len) && *p)
    {
      uint32_t wc = pb_utf8_get_char_validated (p, len < 0 ? -1 : len - (p - str));

      if (wc == (uint32_t) -1)
        {
          pb_set_error_literal (error, PANGO_ERROR_DOMAIN_CONVERT, PANGO_CONVERT_ERROR_ILLEGAL_SEQUENCE, "Invalid sequence in conversion input");
          if (items_read)
            *items_read = p - str;
          return NULL;
        }
      if (wc == (uint32_t) -2)
        {
          if (items_read)
            {
              *items_read = p - str;
              break;
            }
          pb_set_error_literal (error, PANGO_ERROR_DOMAIN_CONVERT, PANGO_CONVERT_ERROR_PARTIAL_INPUT, "Partial character sequence at end of input");
          return NULL;
        }
      n_units += wc >= 0x10000 ? 2 : 1;
      p = pb_utf8_next_char (p);
    }

  result = pb_new (uint16_t, n_units + 1);
  p = str;
  while (out < n_units)
    {
      uint32_t wc = pb_utf8_get_char (p);

      if (wc >= 0x10000)
        {
          wc -= 0x10000;
          result[out++] = (uint16_t) (0xd800 + (wc >> 10));
          result[out++] = (uint16_t) (0xdc00 + (wc & 0x3ff));
        }
      else
        result[out++] = (uint16_t) wc;
      p = pb_utf8_next_char (p);
    }
  result[out] = 0;

  if (items_read)
    *items_read = p - str;
  if (items_written)
    *items_written = (long) out;

  return result;
}

/* ------------------------------------------------------------------ */
/* Environment, files and checksums                                    */
/* ------------------------------------------------------------------ */

const char *
pb_getenv (const char *variable)
{
  return getenv (variable);
}

const char *
pb_get_home_dir (void)
{
  static char *home_dir;
  const char *dir;

  base_lock_acquire ();
  if (!home_dir)
    {
      dir = pb_getenv ("HOME");
#ifdef _WIN32
      if (!dir)
        dir = pb_getenv ("USERPROFILE");
#else
      if (!dir)
        {
          struct passwd *pw = getpwuid (getuid ());

          if (pw)
            dir = pw->pw_dir;
        }
#endif
      home_dir = pb_strdup (dir);
    }
  base_lock_release ();

  return home_dir;
}

static const char *prgname;

const char *
pb_get_prgname (void)
{
  if (!prgname)
    {
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__ANDROID__)
      /* Bionic declares it in stdlib.h. */
      extern const char *getprogname (void);
      prgname = getprogname ();
#elif defined(__linux__)
      /* errno.h declares it when _GNU_SOURCE is defined. */
      prgname = program_invocation_short_name;
#endif
    }

  return prgname;
}

/* The name is kept until the program ends. */
void
pb_set_prgname (const char *name)
{
  prgname = pb_strdup (name);
}

/* On Windows, "/" and "\\" are both separators. The result has "\\", as in GLib. */
static bool
is_dir_separator (char c)
{
#ifdef _WIN32
  return c == '/' || c == '\\';
#else
  return c == '/';
#endif
}

char *
pb_build_filename (const char *first_element, ...)
{
  PbString *result = pb_string_new (NULL);
  const char *element = first_element;
  va_list args;
  bool need_sep = false;

  va_start (args, first_element);
  while (element)
    {
      size_t len = strlen (element);
      const char *start = element;

      if (len > 0)
        {
          /* Skip leading separators, except for the first non-empty element. */
          if (need_sep)
            while (is_dir_separator (*start))
              start++;
          if (*start)
            {
              if (need_sep)
                pb_string_append_c (result, PB_DIR_SEPARATOR);
              for (; *start; start++)
                pb_string_append_c (result, is_dir_separator (*start) ? PB_DIR_SEPARATOR : *start);
              /* Remove trailing separators, but keep a single root separator. */
              while (result->len > 1 && result->str[result->len - 1] == PB_DIR_SEPARATOR)
                pb_string_truncate (result, result->len - 1);
              need_sep = !(result->len == 1 && result->str[0] == PB_DIR_SEPARATOR);
            }
        }
      element = va_arg (args, const char *);
    }
  va_end (args);

  return pb_string_free (result, false);
}

bool
pb_file_exists (const char *filename)
{
  struct stat st;

  return stat (filename, &st) == 0;
}

bool
pb_file_set_contents (const char *filename, const char *contents,
                      ptrdiff_t length, PangoError **error)
{
  char *tmp_name;
  FILE *f;
  size_t n = length < 0 ? strlen (contents) : (size_t) length;

  pb_return_val_if_fail (filename != NULL, false);
  pb_return_val_if_fail (contents != NULL || n == 0, false);

  /* Write to a new file and rename it, so that a reader never sees half a file. */
  tmp_name = pb_strdup_printf ("%s.tmp%ld", filename, (long) getpid_compat ());
  f = fopen (tmp_name, "wb");
  if (!f)
    {
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED, "Failed to create file '%s': %s", tmp_name, strerror (errno));
      pb_free (tmp_name);
      return false;
    }

  if ((n > 0 && fwrite (contents, 1, n, f) != n) || fflush (f) != 0)
    {
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED, "Failed to write file '%s': %s", tmp_name, strerror (errno));
      fclose (f);
      remove (tmp_name);
      pb_free (tmp_name);
      return false;
    }
  fclose (f);

#ifdef _WIN32
  remove (filename);
#endif
  if (rename (tmp_name, filename) != 0)
    {
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED, "Failed to rename file '%s' to '%s': %s",
                    tmp_name, filename, strerror (errno));
      remove (tmp_name);
      pb_free (tmp_name);
      return false;
    }

  pb_free (tmp_name);
  return true;
}

#ifdef _WIN32
char *
pb_win32_error_message (int error)
{
  WCHAR *msg = NULL;
  char *result;

  FormatMessageW (FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                  FORMAT_MESSAGE_IGNORE_INSERTS,
                  NULL, (DWORD) error, 0, (LPWSTR) &msg, 0, NULL);
  if (!msg)
    return pb_strdup_printf ("Windows error %d", error);

  result = pb_utf16_to_utf8 ((const uint16_t *) msg, -1, NULL, NULL, NULL);
  LocalFree (msg);

  return result ? result : pb_strdup_printf ("Windows error %d", error);
}

char *
pb_locale_to_utf8 (const char *str)
{
  int n = MultiByteToWideChar (CP_ACP, 0, str, -1, NULL, 0);
  WCHAR *wide;
  char *result;

  if (n <= 0)
    return NULL;
  wide = pb_new (WCHAR, n);
  MultiByteToWideChar (CP_ACP, 0, str, -1, wide, n);
  result = pb_utf16_to_utf8 ((const uint16_t *) wide, -1, NULL, NULL, NULL);
  pb_free (wide);

  return result;
}
#endif

/* SHA-256 */

typedef struct
{
  uint32_t state[8];
  uint64_t length;
  uint8_t  buffer[64];
  size_t   buffer_len;
} Sha256;

static const uint32_t sha256_k[64] = {
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void
sha256_block (Sha256 *s, const uint8_t *p)
{
  uint32_t w[64];
  uint32_t a, b, c, d, e, f, g, h;

  for (int i = 0; i < 16; i++)
    w[i] = ((uint32_t) p[i * 4] << 24) | ((uint32_t) p[i * 4 + 1] << 16) |
           ((uint32_t) p[i * 4 + 2] << 8) | (uint32_t) p[i * 4 + 3];
  for (int i = 16; i < 64; i++)
    {
      uint32_t s0 = ROR (w[i - 15], 7) ^ ROR (w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = ROR (w[i - 2], 17) ^ ROR (w[i - 2], 19) ^ (w[i - 2] >> 10);

      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

  a = s->state[0]; b = s->state[1]; c = s->state[2]; d = s->state[3];
  e = s->state[4]; f = s->state[5]; g = s->state[6]; h = s->state[7];

  for (int i = 0; i < 64; i++)
    {
      uint32_t S1 = ROR (e, 6) ^ ROR (e, 11) ^ ROR (e, 25);
      uint32_t ch = (e & f) ^ (~e & g);
      uint32_t t1 = h + S1 + ch + sha256_k[i] + w[i];
      uint32_t S0 = ROR (a, 2) ^ ROR (a, 13) ^ ROR (a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + maj;

      h = g; g = f; f = e; e = d + t1;
      d = c; c = b; b = a; a = t1 + t2;
    }

  s->state[0] += a; s->state[1] += b; s->state[2] += c; s->state[3] += d;
  s->state[4] += e; s->state[5] += f; s->state[6] += g; s->state[7] += h;
}

char *
pb_compute_sha256_hex (const uint8_t *data, size_t length)
{
  Sha256 s = {
    { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 },
    0, { 0 }, 0
  };
  uint8_t pad[128];
  size_t i = 0, pad_len;
  uint64_t bits = (uint64_t) length * 8;
  char *hex = pb_malloc (65);
  static const char digits[] = "0123456789abcdef";

  for (; i + 64 <= length; i += 64)
    sha256_block (&s, data + i);

  s.buffer_len = length - i;
  if (s.buffer_len)
    memcpy (s.buffer, data + i, s.buffer_len);

  memcpy (pad, s.buffer, s.buffer_len);
  pad[s.buffer_len] = 0x80;
  pad_len = s.buffer_len < 56 ? 64 : 128;
  memset (pad + s.buffer_len + 1, 0, pad_len - s.buffer_len - 1);
  for (int k = 0; k < 8; k++)
    pad[pad_len - 1 - k] = (uint8_t) (bits >> (8 * k));

  sha256_block (&s, pad);
  if (pad_len == 128)
    sha256_block (&s, pad + 64);

  for (int k = 0; k < 8; k++)
    for (int j = 0; j < 4; j++)
      {
        uint8_t byte = (uint8_t) (s.state[k] >> (24 - 8 * j));

        hex[k * 8 + j * 2] = digits[byte >> 4];
        hex[k * 8 + j * 2 + 1] = digits[byte & 15];
      }
  hex[64] = 0;

  return hex;
}
