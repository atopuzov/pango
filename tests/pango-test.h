/* Pango
 * pango-test.h: A small test harness with TAP output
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

#pragma once

#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pango/pango.h>

#include "pango-base-private.h"
#include "pango-unicode-private.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The harness accepts -k and --tap (meson uses them), -p PATH (run the tests
 * whose path starts with PATH), and --verbose. Other arguments stay in argv.
 */
void  pango_test_init   (int *argc, char ***argv);
int   pango_test_run    (void);

typedef void (*PangoTestFunc)     (void);
typedef void (*PangoTestDataFunc) (const void *data);

void  pango_test_add_func            (const char *path, PangoTestFunc func);
void  pango_test_add_data_func       (const char *path, const void *data, PangoTestDataFunc func);
void  pango_test_add_data_func_full  (const char *path, void *data, PangoTestDataFunc func,
                                      PangoDestroyNotify destroy);

/* Messages are printed as TAP comments. */
void  pango_test_message  (const char *format, ...) PB_PRINTF (1, 2);
bool  pango_test_verbose  (void);

/* The current test ends as skipped, as failed, or as not complete. The test
 * must return after the call. */
void  pango_test_skip             (const char *message);
void  pango_test_incomplete       (const char *message);
void  pango_test_incomplete_printf (const char *format, ...) PB_PRINTF (1, 2);
void  pango_test_fail             (void);
void  pango_test_fail_printf      (const char *format, ...) PB_PRINTF (1, 2);

/* After a failed assertion the test continues. The test is failed. */
void  pango_test_set_nonfatal_assertions (void);

/* Paths of the files of the tests. The base is the directory of the sources
 * (PANGO_TEST_SRCDIR) for PANGO_TEST_DIST, and the build directory
 * (PANGO_TEST_BUILDDIR) for PANGO_TEST_BUILT. The result must be freed. */
typedef enum { PANGO_TEST_DIST, PANGO_TEST_BUILT } PangoTestFileType;

char *pango_test_build_filename (PangoTestFileType type, ...) PB_NULL_TERMINATED;
const char *pango_test_get_filename (PangoTestFileType type, ...) PB_NULL_TERMINATED;

int   pango_test_rand_int_range (int begin, int end);
bool  pango_test_rand_bit       (void);

/* For the assertions. */
void  pango_test_assertion_failed (const char *file, int line, const char *func,
                                   const char *format, ...) PB_PRINTF (4, 5);

#define pango_assert_true(expr) \
  do { if (!(expr)) pango_test_assertion_failed (__FILE__, __LINE__, __func__, "assertion failed: (%s)", #expr); } while (0)
#define pango_assert_false(expr) \
  do { if (expr) pango_test_assertion_failed (__FILE__, __LINE__, __func__, "assertion failed (expected false): (%s)", #expr); } while (0)
#define pango_assert_null(expr) \
  do { if ((expr) != NULL) pango_test_assertion_failed (__FILE__, __LINE__, __func__, "assertion failed (%s == NULL)", #expr); } while (0)
#define pango_assert_nonnull(expr) \
  do { if ((expr) == NULL) pango_test_assertion_failed (__FILE__, __LINE__, __func__, "assertion failed (%s != NULL)", #expr); } while (0)
#define pango_assert_not_reached() \
  pango_test_assertion_failed (__FILE__, __LINE__, __func__, "code should not be reached")

#define PANGO_ASSERT_CMP_(type, fmt, a, op, b)                                                  \
  do {                                                                                          \
    type _a = (a), _b = (b);                                                                    \
    if (!(_a op _b))                                                                            \
      pango_test_assertion_failed (__FILE__, __LINE__, __func__,                                \
                                   "assertion failed (%s " #op " %s): (" fmt " " #op " " fmt ")", \
                                   #a, #b, _a, _b);                                             \
  } while (0)

#define pango_assert_cmpint(a, op, b)   PANGO_ASSERT_CMP_ (long long, "%lld", a, op, b)
#define pango_assert_cmpuint(a, op, b)  PANGO_ASSERT_CMP_ (unsigned long long, "%llu", a, op, b)
#define pango_assert_cmphex(a, op, b)   PANGO_ASSERT_CMP_ (unsigned long long, "0x%llx", a, op, b)
#define pango_assert_cmpfloat(a, op, b) PANGO_ASSERT_CMP_ (long double, "%Lg", a, op, b)

#define pango_assert_cmpfloat_with_epsilon(a, b, epsilon)                                       \
  do {                                                                                          \
    double _a = (a), _b = (b), _e = (epsilon);                                                  \
    if (!(_a == _b) && !(fabs (_a - _b) < _e))                                                  \
      pango_test_assertion_failed (__FILE__, __LINE__, __func__,                                \
                                   "assertion failed (%s == %s (+/- %s)): (%g == %g (+/- %g))", \
                                   #a, #b, #epsilon, _a, _b, _e);                               \
  } while (0)

#define PANGO_APPROX_VALUE(a, b, epsilon) \
  (((a) > (b) ? (a) - (b) : (b) - (a)) < (epsilon))

#define pango_assert_cmpstr(a, op, b)                                                           \
  do {                                                                                          \
    const char *_a = (a), *_b = (b);                                                            \
    int _c = pb_strcmp0 (_a, _b);                                                               \
    if (!(_c op 0))                                                                             \
      pango_test_assertion_failed (__FILE__, __LINE__, __func__,                                \
                                   "assertion failed (%s " #op " %s): (\"%s\" " #op " \"%s\")", \
                                   #a, #b, _a ? _a : "(null)", _b ? _b : "(null)");             \
  } while (0)

#define pango_assert_no_error(err)                                                              \
  do {                                                                                          \
    if ((err) != NULL)                                                                          \
      pango_test_assertion_failed (__FILE__, __LINE__, __func__, "unexpected error: %s",        \
                                   (err)->message);                                             \
  } while (0)

#define pango_assert_error(err, dom, cod)                                                       \
  do {                                                                                          \
    if ((err) == NULL || (err)->domain != (uint32_t) (dom) || (err)->code != (cod))             \
      pango_test_assertion_failed (__FILE__, __LINE__, __func__, "wrong error: %s",             \
                                   (err) ? (err)->message : "none");                            \
  } while (0)

#define pango_error_matches(err, dom, cod) \
  ((err) != NULL && (err)->domain == (uint32_t) (dom) && (err)->code == (cod))

#define pango_clear_error(errp)        \
  do {                                 \
    if (*(errp))                       \
      {                                \
        pango_error_free (*(errp));    \
        *(errp) = NULL;                \
      }                                \
  } while (0)

/* Read a whole file. Free the contents with pb_free(). The contents have a
 * null byte after the last byte. */
bool  pango_test_get_file_contents (const char *filename, char **contents, size_t *length,
                                    PangoError **error);

/* Write text to a new temporary file. Returns a file descriptor, or -1. The name
 * is returned in name, to be freed with pb_free(). */
int   pango_test_open_tmp (char **name, PangoError **error);

/* A list of the entries of a directory, sorted. Free the names with pb_strfreev(). */
char **pango_test_list_dir (const char *path, PangoError **error);

/* Run a command and return what it printed (stdout). Returns NULL if it cannot run. */
char *pango_test_run_command (const char *const *argv, PangoError **error);

/* The options of the test programs. */
typedef enum { PANGO_TEST_OPT_BOOL, PANGO_TEST_OPT_STRING } PangoTestOptKind;
typedef struct { const char *name; PangoTestOptKind kind; void *arg; const char *help; } PangoTestOption;
/* The options start with --. A bool option has no value. A string option has
 * the value in the next argument or after "=". The options that are not in the
 * list stay in argv. */
void  pango_test_setenv (const char *name, const char *value);
void  pango_test_usleep (unsigned long microseconds);

void  pango_test_parse_options (int *argc, char ***argv, const PangoTestOption *options);

#ifdef __cplusplus
}
#endif

/* Character classes with the rules of GLib's g_unichar_isprint(), etc. */
static inline bool
pango_test_unichar_isprint (uint32_t c)
{
  PbUnicodeType t = pb_unichar_type (c);

  return !(t == PB_UNICODE_CONTROL || t == PB_UNICODE_FORMAT ||
           t == PB_UNICODE_UNASSIGNED || t == PB_UNICODE_SURROGATE);
}

static inline bool
pango_test_unichar_validate (uint32_t c)
{
  return c < 0x110000 && (c < 0xD800 || c > 0xDFFF);
}

static inline bool
pango_test_unichar_isspace (uint32_t c)
{
  PbUnicodeType t;

  switch (c)
    {
    case '\t': case '\n': case '\r': case '\f': case '\v':
      return true;
    default:
      break;
    }

  t = pb_unichar_type (c);
  return t == PB_UNICODE_SPACE_SEPARATOR || t == PB_UNICODE_LINE_SEPARATOR ||
         t == PB_UNICODE_PARAGRAPH_SEPARATOR;
}

static inline bool
pango_test_unichar_isgraph (uint32_t c)
{
  return pango_test_unichar_isprint (c) && !pango_test_unichar_isspace (c);
}
