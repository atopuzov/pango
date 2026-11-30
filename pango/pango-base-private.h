/* Pango
 * pango-base-private.h: Internal utility layer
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

/* This header replaces the parts of GLib that Pango uses.  The names are
 * the GLib names with the prefix g_ changed to pb_ (functions) or G changed
 * to Pb (types).  The arguments and the results are the same as in GLib.
 * No installed header includes this file.
 */

#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pango-object.h"

#include "pango-error.h"
#include "pango-log.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Exported from libpango because libpangoft2 and libpangocairo use them.
 * No installed header declares them.
 */
#ifndef PB_PRIVATE
#if defined(_WIN32)
/* Works with GCC and with MSVC. */
#define PB_PRIVATE __declspec (dllexport)
#elif defined(__GNUC__)
#define PB_PRIVATE __attribute__ ((visibility ("default")))
#else
#define PB_PRIVATE
#endif
#endif

#if defined(__GNUC__)
#define PB_LIKELY(x) (__builtin_expect (!!(x), 1))
#define PB_UNLIKELY(x) (__builtin_expect (!!(x), 0))
#define PB_UNUSED __attribute__ ((unused))
#define PB_PRINTF(f, a) __attribute__ ((format (printf, f, a)))
#define PB_NORETURN __attribute__ ((noreturn))
#define PB_FALLTHROUGH __attribute__ ((fallthrough))
#define PB_NULL_TERMINATED __attribute__ ((sentinel))
#define PB_CONST __attribute__ ((const))
#else
#define PB_LIKELY(x) (x)
#define PB_UNLIKELY(x) (x)
#define PB_UNUSED
#define PB_PRINTF(f, a)
#define PB_NORETURN
#define PB_FALLTHROUGH
#define PB_NULL_TERMINATED
#define PB_CONST
#endif

#define PB_N_ELEMENTS(a) (sizeof (a) / sizeof ((a)[0]))
#define PB_STRINGIFY_INNER(x) #x
#define PB_STRINGIFY(x) PB_STRINGIFY_INNER (x)
#define PB_STRLOC __FILE__ ":" PB_STRINGIFY (__LINE__)
#define PB_STRUCT_OFFSET(type, member) offsetof (type, member)
#define PB_PTR_TO_UINT(p) ((unsigned int) (uintptr_t) (p))
#define PB_UINT_TO_PTR(u) ((void *) (uintptr_t) (u))
#define PB_PTR_TO_INT(p) ((int) (intptr_t) (p))
#define PB_INT_TO_PTR(i) ((void *) (intptr_t) (i))

#define PB_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define PB_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define PB_ABS(a) (((a) < 0) ? -(a) : (a))
#define PB_CLAMP(x, low, high) (((x) > (high)) ? (high) : (((x) < (low)) ? (low) : (x)))

#define PB_PI   3.14159265358979323846
#define PB_PI_2 1.57079632679489661923

#define PB_INT64_FORMAT PRId64
#define PB_SIZE_FORMAT "zu"

#ifdef __cplusplus
#define PB_STATIC_ASSERT(expr) static_assert (expr, #expr)
#else
#define PB_STATIC_ASSERT(expr) _Static_assert (expr, #expr)
#endif

#define PB_STRUCT_MEMBER_P(struct_p, struct_offset) \
  ((void *) ((uint8_t *) (struct_p) + (long) (struct_offset)))

#define PB_STMT_START do
#define PB_STMT_END while (0)

typedef void (*PbDestroyNotify) (void *data);
typedef void (*PbFunc) (void *data, void *user_data);
typedef void (*PbHFunc) (void *key, void *value, void *user_data);
typedef bool (*PbHRFunc) (void *key, void *value, void *user_data);
typedef unsigned int (*PbHashFunc) (const void *key);
typedef bool (*PbEqualFunc) (const void *a, const void *b);
typedef int (*PbCompareFunc) (const void *a, const void *b);
typedef void *(*PbCopyFunc) (const void *src, void *user_data);

/* ------------------------------------------------------------------ */
/* Memory.  These abort if memory is not available.                    */
/* ------------------------------------------------------------------ */

PB_PRIVATE void *pb_malloc      (size_t n_bytes);
PB_PRIVATE void *pb_malloc0     (size_t n_bytes);
PB_PRIVATE void *pb_realloc     (void *mem, size_t n_bytes);
PB_PRIVATE void *pb_malloc_n    (size_t n_blocks, size_t n_block_bytes);
PB_PRIVATE void *pb_malloc0_n   (size_t n_blocks, size_t n_block_bytes);
PB_PRIVATE void *pb_realloc_n   (void *mem, size_t n_blocks, size_t n_block_bytes);
PB_PRIVATE void  pb_free        (void *mem);
PB_PRIVATE void *pb_memdup      (const void *mem, size_t byte_size);

#define pb_new(type, n)   ((type *) pb_malloc_n ((n), sizeof (type)))
#define pb_new0(type, n)  ((type *) pb_malloc0_n ((n), sizeof (type)))
#define pb_renew(type, mem, n) ((type *) pb_realloc_n ((mem), (n), sizeof (type)))
#if defined(_MSC_VER) && !defined(__clang__)
/* MSVC has no __typeof__ and no statement expressions in C mode. */
#include <malloc.h>
#define pb_newa(type, n)  ((type *) _alloca (sizeof (type) * (n)))
#define pb_alloca(size)   _alloca (size)

#define pb_clear_pointer(pp, destroy)                                     \
  PB_STMT_START {                                                         \
    void *_pb_old = *(pp);                                                \
    *(pp) = NULL;                                                         \
    if (_pb_old)                                                          \
      destroy (_pb_old);                                                  \
  } PB_STMT_END

static inline void *
pb_steal_pointer_ (void *pp)
{
  void *p = *(void **) pp;

  *(void **) pp = NULL;

  return p;
}

#define pb_steal_pointer(pp) pb_steal_pointer_ (pp)
#else
#define pb_newa(type, n)  ((type *) __builtin_alloca (sizeof (type) * (n)))
#define pb_alloca(size)   __builtin_alloca (size)

#define pb_clear_pointer(pp, destroy)                                     \
  PB_STMT_START {                                                         \
    __typeof__ (*(pp)) _pb_old = *(pp);                                   \
    *(pp) = NULL;                                                         \
    if (_pb_old)                                                          \
      destroy (_pb_old);                                                  \
  } PB_STMT_END

#define pb_steal_pointer(pp)                                              \
  ({ __typeof__ (*(pp)) _pb_p = *(pp); *(pp) = NULL; _pb_p; })
#endif

/* ------------------------------------------------------------------ */
/* Logging and checks                                                  */
/* ------------------------------------------------------------------ */

typedef PangoLogLevel PbLogLevel;

PB_PRIVATE void pb_log      (PbLogLevel level, const char *format, ...) PB_PRINTF (2, 3);
PB_PRIVATE void pb_logv     (PbLogLevel level, const char *format, va_list args) PB_PRINTF (2, 0);
PB_PRIVATE void pb_print    (const char *format, ...) PB_PRINTF (1, 2);
PB_PRIVATE void pb_printerr (const char *format, ...) PB_PRINTF (1, 2);
PB_PRIVATE PB_NORETURN void pb_assertion_failed (const char *file, int line, const char *func, const char *expr);
PB_PRIVATE void pb_critical_check_failed (const char *file, int line, const char *func, const char *expr);

#define pb_debug(...)    pb_log (PANGO_LOG_DEBUG, __VA_ARGS__)
#define pb_message(...)  pb_log (PANGO_LOG_MESSAGE, __VA_ARGS__)
#define pb_warning(...)  pb_log (PANGO_LOG_WARNING, __VA_ARGS__)
#define pb_critical(...) pb_log (PANGO_LOG_CRITICAL, __VA_ARGS__)
#define pb_error(...)    pb_log (PANGO_LOG_ERROR, __VA_ARGS__)

#define pb_assert(expr)                                                   \
  PB_STMT_START {                                                         \
    if (PB_UNLIKELY (!(expr)))                                            \
      pb_assertion_failed (__FILE__, __LINE__, __func__, #expr);          \
  } PB_STMT_END

#define pb_assert_not_reached()                                           \
  pb_assertion_failed (__FILE__, __LINE__, __func__, NULL)

#ifdef PANGO_DISABLE_CHECKS

#define pb_return_if_fail(expr) PB_STMT_START { (void) 0; } PB_STMT_END
#define pb_return_val_if_fail(expr, val) PB_STMT_START { (void) 0; } PB_STMT_END
#define pb_return_if_reached() return
#define pb_return_val_if_reached(val) return (val)

#else

#define pb_return_if_fail(expr)                                           \
  PB_STMT_START {                                                         \
    if (PB_LIKELY (expr)) { }                                             \
    else                                                                  \
      {                                                                   \
        pb_critical_check_failed (__FILE__, __LINE__, __func__, #expr);   \
        return;                                                           \
      }                                                                   \
  } PB_STMT_END

#define pb_return_val_if_fail(expr, val)                                  \
  PB_STMT_START {                                                         \
    if (PB_LIKELY (expr)) { }                                             \
    else                                                                  \
      {                                                                   \
        pb_critical_check_failed (__FILE__, __LINE__, __func__, #expr);   \
        return (val);                                                     \
      }                                                                   \
  } PB_STMT_END

#define pb_return_if_reached()                                            \
  PB_STMT_START {                                                         \
    pb_critical_check_failed (__FILE__, __LINE__, __func__, NULL);        \
    return;                                                               \
  } PB_STMT_END

#define pb_return_val_if_reached(val)                                     \
  PB_STMT_START {                                                         \
    pb_critical_check_failed (__FILE__, __LINE__, __func__, NULL);        \
    return (val);                                                         \
  } PB_STMT_END

#endif

/* ------------------------------------------------------------------ */
/* Strings                                                             */
/* ------------------------------------------------------------------ */

PB_PRIVATE char   *pb_strdup         (const char *str);
PB_PRIVATE char   *pb_strndup        (const char *str, size_t n);
PB_PRIVATE char   *pb_strdup_printf  (const char *format, ...) PB_PRINTF (1, 2);
PB_PRIVATE char   *pb_strdup_vprintf (const char *format, va_list args) PB_PRINTF (1, 0);
PB_PRIVATE char   *pb_strconcat      (const char *first, ...) PB_NULL_TERMINATED;
PB_PRIVATE char  **pb_strsplit       (const char *string, const char *delimiter, int max_tokens);
PB_PRIVATE void    pb_strfreev       (char **str_array);
PB_PRIVATE char   *pb_strjoinv       (const char *separator, char **str_array);
PB_PRIVATE char   *pb_strchug        (char *string);
PB_PRIVATE char   *pb_strchomp       (char *string);
#define pb_strstrip(string) pb_strchomp (pb_strchug (string))
PB_PRIVATE char   *pb_strescape      (const char *source, const char *exceptions);
PB_PRIVATE char   *pb_strcompress    (const char *source);
PB_PRIVATE char   *pb_strrstr        (const char *haystack, const char *needle);
PB_PRIVATE bool    pb_str_has_prefix (const char *str, const char *prefix);
PB_PRIVATE int     pb_strcmp0        (const char *str1, const char *str2);
PB_PRIVATE int     pb_snprintf       (char *string, size_t n, const char *format, ...) PB_PRINTF (3, 4);
PB_PRIVATE const char *pb_strerror   (int errnum);

PB_PRIVATE unsigned int pb_str_hash    (const void *v);
PB_PRIVATE bool         pb_str_equal   (const void *a, const void *b);
PB_PRIVATE unsigned int pb_direct_hash (const void *v);
PB_PRIVATE bool         pb_direct_equal (const void *a, const void *b);
PB_PRIVATE unsigned int pb_int_hash    (const void *v);
PB_PRIVATE bool         pb_int_equal   (const void *a, const void *b);

/* ASCII only functions.  They do not depend on the locale. */
PB_PRIVATE int     pb_ascii_strcasecmp   (const char *s1, const char *s2);
PB_PRIVATE int     pb_ascii_strncasecmp  (const char *s1, const char *s2, size_t n);
PB_PRIVATE char   *pb_ascii_strdown      (const char *str, ptrdiff_t len);
PB_PRIVATE char    pb_ascii_tolower      (char c);
PB_PRIVATE int     pb_ascii_xdigit_value (char c);
PB_PRIVATE double  pb_ascii_strtod       (const char *nptr, char **endptr);
PB_PRIVATE int64_t pb_ascii_strtoll      (const char *nptr, char **endptr, unsigned int base);
PB_PRIVATE char   *pb_ascii_formatd      (char *buffer, int buf_len, const char *format, double d);
PB_PRIVATE char   *pb_ascii_dtostr       (char *buffer, int buf_len, double d);

#define PB_ASCII_DTOSTR_BUF_SIZE (29 + 10)

static inline bool pb_ascii_isspace  (char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static inline bool pb_ascii_isdigit  (char c) { return c >= '0' && c <= '9'; }
static inline bool pb_ascii_isxdigit (char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
static inline bool pb_ascii_isalpha  (char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static inline bool pb_ascii_isalnum  (char c) { return pb_ascii_isalpha (c) || pb_ascii_isdigit (c); }

/* ------------------------------------------------------------------ */
/* PbString                                                            */
/* ------------------------------------------------------------------ */

typedef struct _PbString PbString;
struct _PbString
{
  char   *str;
  size_t  len;
  size_t  allocated_len;
};

PB_PRIVATE PbString *pb_string_new           (const char *init);
PB_PRIVATE PbString *pb_string_new_len       (const char *init, ptrdiff_t len);
PB_PRIVATE PbString *pb_string_sized_new     (size_t dfl_size);
PB_PRIVATE char     *pb_string_free          (PbString *string, bool free_segment);
PB_PRIVATE PbString *pb_string_assign        (PbString *string, const char *rval);
PB_PRIVATE PbString *pb_string_truncate      (PbString *string, size_t len);
PB_PRIVATE PbString *pb_string_set_size      (PbString *string, size_t len);
PB_PRIVATE PbString *pb_string_append        (PbString *string, const char *val);
PB_PRIVATE PbString *pb_string_append_len    (PbString *string, const char *val, ptrdiff_t len);
PB_PRIVATE PbString *pb_string_append_c      (PbString *string, char c);
PB_PRIVATE PbString *pb_string_append_unichar (PbString *string, uint32_t wc);
PB_PRIVATE PbString *pb_string_append_printf (PbString *string, const char *format, ...) PB_PRINTF (2, 3);
PB_PRIVATE PbString *pb_string_append_vprintf (PbString *string, const char *format, va_list args) PB_PRINTF (2, 0);
PB_PRIVATE void      pb_string_printf        (PbString *string, const char *format, ...) PB_PRINTF (2, 3);

/* ------------------------------------------------------------------ */
/* PbArray and PbPtrArray                                              */
/* ------------------------------------------------------------------ */

typedef struct _PbArray PbArray;
struct _PbArray
{
  char        *data;
  unsigned int len;
};

PB_PRIVATE PbArray *pb_array_new          (bool zero_terminated, bool clear, unsigned int element_size);
PB_PRIVATE char    *pb_array_free         (PbArray *array, bool free_segment);
PB_PRIVATE PbArray *pb_array_ref          (PbArray *array);
PB_PRIVATE void     pb_array_unref        (PbArray *array);
PB_PRIVATE unsigned int pb_array_get_element_size (PbArray *array);
PB_PRIVATE PbArray *pb_array_append_vals  (PbArray *array, const void *data, unsigned int len);
PB_PRIVATE PbArray *pb_array_set_size     (PbArray *array, unsigned int length);
PB_PRIVATE void     pb_array_sort         (PbArray *array, PbCompareFunc compare_func);

#define pb_array_append_val(a, v) pb_array_append_vals (a, &(v), 1)
#define pb_array_index(a, t, i)   (((t *) (void *) (a)->data)[(i)])

typedef struct _PbPtrArray PbPtrArray;
struct _PbPtrArray
{
  void       **pdata;
  unsigned int len;
};

PB_PRIVATE PbPtrArray *pb_ptr_array_new                (void);
PB_PRIVATE PbPtrArray *pb_ptr_array_new_with_free_func (PbDestroyNotify element_free_func);
PB_PRIVATE void      **pb_ptr_array_free               (PbPtrArray *array, bool free_seg);
PB_PRIVATE PbPtrArray *pb_ptr_array_ref                (PbPtrArray *array);
PB_PRIVATE void        pb_ptr_array_unref              (PbPtrArray *array);
PB_PRIVATE void        pb_ptr_array_add                (PbPtrArray *array, void *data);
PB_PRIVATE void        pb_ptr_array_insert             (PbPtrArray *array, int index, void *data);
PB_PRIVATE void       *pb_ptr_array_remove_index       (PbPtrArray *array, unsigned int index);
PB_PRIVATE void        pb_ptr_array_set_size           (PbPtrArray *array, int length);
PB_PRIVATE void      **pb_ptr_array_steal              (PbPtrArray *array, size_t *len);
PB_PRIVATE PbPtrArray *pb_ptr_array_copy               (PbPtrArray *array, PbCopyFunc func, void *user_data);
PB_PRIVATE void        pb_ptr_array_sort               (PbPtrArray *array, PbCompareFunc compare_func);

#define pb_ptr_array_index(array, index) ((array)->pdata)[index]

/* ------------------------------------------------------------------ */
/* PbHashTable                                                         */
/* ------------------------------------------------------------------ */

/* The functions that visit all entries visit them in the order in which
 * the keys were added.  This does not depend on the hash function.
 */
typedef struct _PbHashTable PbHashTable;

PB_PRIVATE PbHashTable *pb_hash_table_new      (PbHashFunc hash_func, PbEqualFunc key_equal_func);
PB_PRIVATE PbHashTable *pb_hash_table_new_full (PbHashFunc hash_func, PbEqualFunc key_equal_func,
                                                PbDestroyNotify key_destroy_func,
                                                PbDestroyNotify value_destroy_func);
PB_PRIVATE void         pb_hash_table_destroy  (PbHashTable *hash_table);
PB_PRIVATE bool         pb_hash_table_insert   (PbHashTable *hash_table, void *key, void *value);
PB_PRIVATE bool         pb_hash_table_replace  (PbHashTable *hash_table, void *key, void *value);
PB_PRIVATE void        *pb_hash_table_lookup   (PbHashTable *hash_table, const void *key);
PB_PRIVATE bool         pb_hash_table_lookup_extended (PbHashTable *hash_table, const void *lookup_key,
                                                       void **orig_key, void **value);
PB_PRIVATE bool         pb_hash_table_remove   (PbHashTable *hash_table, const void *key);
PB_PRIVATE bool         pb_hash_table_steal    (PbHashTable *hash_table, const void *key);
PB_PRIVATE void         pb_hash_table_remove_all (PbHashTable *hash_table);
PB_PRIVATE unsigned int pb_hash_table_size     (PbHashTable *hash_table);
PB_PRIVATE void         pb_hash_table_foreach  (PbHashTable *hash_table, PbHFunc func, void *user_data);
PB_PRIVATE unsigned int pb_hash_table_foreach_remove (PbHashTable *hash_table, PbHRFunc func, void *user_data);
PB_PRIVATE PbPtrArray  *pb_hash_table_get_values_as_ptr_array (PbHashTable *hash_table);

/* ------------------------------------------------------------------ */
/* Lists.  The structs are the same as the ones in GLib for now.       */
/* ------------------------------------------------------------------ */

PB_PRIVATE PangoSList *pb_slist_prepend     (PangoSList *list, void *data);
PB_PRIVATE PangoSList *pb_slist_append      (PangoSList *list, void *data);
PB_PRIVATE PangoSList *pb_slist_concat      (PangoSList *list1, PangoSList *list2);
PB_PRIVATE PangoSList *pb_slist_reverse     (PangoSList *list);
PB_PRIVATE PangoSList *pb_slist_copy        (PangoSList *list);
PB_PRIVATE PangoSList *pb_slist_remove      (PangoSList *list, const void *data);
PB_PRIVATE PangoSList *pb_slist_delete_link (PangoSList *list, PangoSList *link_);
PB_PRIVATE PangoSList *pb_slist_nth         (PangoSList *list, unsigned int n);
PB_PRIVATE PangoSList *pb_slist_last        (PangoSList *list);
PB_PRIVATE PangoSList *pb_slist_find_custom (PangoSList *list, const void *data, PbCompareFunc func);
PB_PRIVATE unsigned int pb_slist_length     (PangoSList *list);
PB_PRIVATE void        pb_slist_foreach     (PangoSList *list, PbFunc func, void *user_data);
PB_PRIVATE void        pb_slist_free        (PangoSList *list);
PB_PRIVATE void        pb_slist_free_1      (PangoSList *list);
PB_PRIVATE void        pb_slist_free_full   (PangoSList *list, PbDestroyNotify free_func);
#define pb_slist_next(slist) ((slist) ? (((PangoSList *) (slist))->next) : NULL)

PB_PRIVATE PangoList  *pb_list_prepend      (PangoList *list, void *data);
PB_PRIVATE PangoList  *pb_list_append       (PangoList *list, void *data);
PB_PRIVATE PangoList  *pb_list_concat       (PangoList *list1, PangoList *list2);
PB_PRIVATE PangoList  *pb_list_reverse      (PangoList *list);
PB_PRIVATE PangoList  *pb_list_remove       (PangoList *list, const void *data);
PB_PRIVATE PangoList  *pb_list_remove_link  (PangoList *list, PangoList *llink);
PB_PRIVATE PangoList  *pb_list_delete_link  (PangoList *list, PangoList *link_);
PB_PRIVATE PangoList  *pb_list_insert_before (PangoList *list, PangoList *sibling, void *data);
PB_PRIVATE unsigned int pb_list_length      (PangoList *list);
PB_PRIVATE void        pb_list_foreach      (PangoList *list, PbFunc func, void *user_data);
PB_PRIVATE void        pb_list_free         (PangoList *list);
PB_PRIVATE void        pb_list_free_1       (PangoList *list);
PB_PRIVATE void        pb_list_free_full    (PangoList *list, PbDestroyNotify free_func);

typedef struct _PbQueue PbQueue;
struct _PbQueue
{
  PangoList   *head;
  PangoList   *tail;
  unsigned int length;
};

PB_PRIVATE PbQueue    *pb_queue_new            (void);
PB_PRIVATE void        pb_queue_free           (PbQueue *queue);
PB_PRIVATE void        pb_queue_push_head      (PbQueue *queue, void *data);
PB_PRIVATE void        pb_queue_push_head_link (PbQueue *queue, PangoList *link_);
PB_PRIVATE void       *pb_queue_pop_tail       (PbQueue *queue);
PB_PRIVATE PangoList  *pb_queue_find           (PbQueue *queue, const void *data);
PB_PRIVATE void        pb_queue_delete_link    (PbQueue *queue, PangoList *link_);

/* ------------------------------------------------------------------ */
/* Quarks and interned strings                                         */
/* ------------------------------------------------------------------ */

typedef uint32_t PbQuark;

PB_PRIVATE PbQuark     pb_quark_from_static_string (const char *string);
PB_PRIVATE PbQuark     pb_quark_from_string        (const char *string);
PB_PRIVATE const char *pb_quark_to_string          (PbQuark quark);
PB_PRIVATE const char *pb_intern_string            (const char *string);
PB_PRIVATE const char *pb_intern_static_string     (const char *string);

/* ------------------------------------------------------------------ */
/* Errors                                                              */
/* ------------------------------------------------------------------ */

PB_PRIVATE void pb_set_error     (PangoError **err, uint32_t domain, int code, const char *format, ...) PB_PRINTF (4, 5);
PB_PRIVATE void pb_set_error_literal (PangoError **err, uint32_t domain, int code, const char *message);
PB_PRIVATE PangoError *pb_error_new_valist (uint32_t domain, int code, const char *format, va_list args) PB_PRINTF (3, 0);
PB_PRIVATE void pb_error_free    (PangoError *error);
PB_PRIVATE bool pb_error_matches (const PangoError *error, uint32_t domain, int code);
PB_PRIVATE void pb_propagate_error (PangoError **dest, PangoError *src);
PB_PRIVATE void pb_clear_error   (PangoError **err);

/* ------------------------------------------------------------------ */
/* UTF-8 and UTF-16                                                    */
/* ------------------------------------------------------------------ */

/* The number of bytes of the character that starts with the byte c (1 for a byte that
 * is not valid at the start of a character). A function and not a table: a data symbol
 * that is exported from a DLL needs dllimport in the users on Windows (MSVC). */
static inline int
pb_utf8_char_len (unsigned char c)
{
  return c < 0xc0 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : c < 0xf8 ? 4 : c < 0xfc ? 5 : c < 0xfe ? 6 : 1;
}

#define pb_utf8_next_char(p) ((char *) ((p) + pb_utf8_char_len (*(const unsigned char *) (p))))

PB_PRIVATE uint32_t pb_utf8_get_char           (const char *p);
PB_PRIVATE uint32_t pb_utf8_get_char_validated (const char *p, ptrdiff_t max_len);
PB_PRIVATE char    *pb_utf8_prev_char          (const char *p);
PB_PRIVATE long     pb_utf8_strlen             (const char *p, ptrdiff_t max);
PB_PRIVATE char    *pb_utf8_offset_to_pointer  (const char *str, long offset);
PB_PRIVATE long     pb_utf8_pointer_to_offset  (const char *str, const char *pos);
PB_PRIVATE bool     pb_utf8_validate           (const char *str, ptrdiff_t max_len, const char **end);
PB_PRIVATE int      pb_unichar_to_utf8         (uint32_t c, char *outbuf);
PB_PRIVATE uint16_t *pb_utf8_to_utf16        (const char *str, long len, long *items_read,
                                                long *items_written, PangoError **error);
PB_PRIVATE char    *pb_utf16_to_utf8           (const uint16_t *str, long len, long *items_read,
                                                long *items_written, PangoError **error);

#define PB_UTF8_INVALID_CHAR ((uint32_t) -1)
#define PB_UTF8_INCOMPLETE_CHAR ((uint32_t) -2)
#define PB_UTF8_MAX_LEN 6

/* ------------------------------------------------------------------ */
/* Environment, files and checksums                                    */
/* ------------------------------------------------------------------ */

PB_PRIVATE const char *pb_getenv         (const char *variable);
PB_PRIVATE const char *pb_get_home_dir   (void);
PB_PRIVATE const char *pb_get_prgname    (void);
PB_PRIVATE void        pb_set_prgname    (const char *name);
PB_PRIVATE char       *pb_build_filename (const char *first_element, ...) PB_NULL_TERMINATED;
PB_PRIVATE bool        pb_file_exists    (const char *filename);
PB_PRIVATE bool        pb_file_set_contents (const char *filename, const char *contents,
                                             ptrdiff_t length, PangoError **error);

#ifdef _WIN32
/* Text of a Windows error code, as UTF-8. Free it with pb_free(). */
PB_PRIVATE char *pb_win32_error_message (int error);
/* Convert text in the current ANSI code page to UTF-8. */
PB_PRIVATE char *pb_locale_to_utf8      (const char *str);
#endif

/* The result is a new string of 64 hex digits. */
PB_PRIVATE char       *pb_compute_sha256_hex (const uint8_t *data, size_t length);

/* ------------------------------------------------------------------ */
/* Atomic operations                                                   */
/* ------------------------------------------------------------------ */

#if defined(_MSC_VER) && !defined(__clang__)

/* MSVC has no GCC atomic builtins in C mode. Use the Interlocked functions. */
#include <intrin.h>

static inline int
pb_atomic_int_get (const volatile int *atomic)
{
  _ReadWriteBarrier ();
  return *atomic;
}

static inline void
pb_atomic_int_set (volatile int *atomic, int value)
{
  _InterlockedExchange ((volatile long *) atomic, value);
}

static inline void
pb_atomic_int_inc (volatile int *atomic)
{
  _InterlockedIncrement ((volatile long *) atomic);
}

static inline bool
pb_atomic_int_dec_and_test (volatile int *atomic)
{
  return _InterlockedDecrement ((volatile long *) atomic) == 0;
}

static inline int
pb_atomic_int_add (volatile int *atomic, int val)
{
  return _InterlockedExchangeAdd ((volatile long *) atomic, val);
}

static inline void *
pb_atomic_pointer_get (void *const volatile *atomic)
{
  _ReadWriteBarrier ();
  return *atomic;
}

static inline void
pb_atomic_pointer_set (void *volatile *atomic, void *value)
{
  _InterlockedExchangePointer (atomic, value);
}

static inline bool
pb_atomic_pointer_compare_and_exchange (void *volatile *atomic, void *oldval, void *newval)
{
  return _InterlockedCompareExchangePointer (atomic, newval, oldval) == oldval;
}

/* If the value is *expected, set it to desired and return true. If not,
 * put the value in *expected and return false. */
static inline bool
pb_atomic_int_compare_and_exchange (volatile int *atomic, int *expected, int desired)
{
  int old = (int) _InterlockedCompareExchange ((volatile long *) atomic, desired, *expected);
  bool ok = old == *expected;

  *expected = old;

  return ok;
}

#else

#define pb_atomic_int_get(atomic)        __atomic_load_n ((atomic), __ATOMIC_SEQ_CST)
#define pb_atomic_int_set(atomic, value) __atomic_store_n ((atomic), (value), __ATOMIC_SEQ_CST)
#define pb_atomic_int_inc(atomic)        ((void) __atomic_fetch_add ((atomic), 1, __ATOMIC_SEQ_CST))
#define pb_atomic_int_dec_and_test(atomic) (__atomic_fetch_sub ((atomic), 1, __ATOMIC_SEQ_CST) == 1)
#define pb_atomic_int_add(atomic, val)   __atomic_fetch_add ((atomic), (val), __ATOMIC_SEQ_CST)
#define pb_atomic_pointer_get(atomic)    __atomic_load_n ((atomic), __ATOMIC_SEQ_CST)
#define pb_atomic_pointer_set(atomic, value) __atomic_store_n ((atomic), (value), __ATOMIC_SEQ_CST)
#define pb_atomic_int_compare_and_exchange(atomic, expected, desired) \
  __atomic_compare_exchange_n ((atomic), (expected), (desired), false, \
                               __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define pb_atomic_pointer_compare_and_exchange(atomic, oldval, newval) \
  ({ void *_old = (oldval);                                            \
     __atomic_compare_exchange_n ((atomic), &_old, (newval), false,    \
                                  __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); })

#endif

/* A block of memory with an atomic reference count. */
PB_PRIVATE void *pb_atomic_rc_box_alloc0   (size_t block_size);
PB_PRIVATE void *pb_atomic_rc_box_acquire  (void *mem_block);
PB_PRIVATE void  pb_atomic_rc_box_release_full (void *mem_block, PbDestroyNotify clear_func);

#define pb_atomic_rc_box_new0(type) ((type *) pb_atomic_rc_box_alloc0 (sizeof (type)))

/* ------------------------------------------------------------------ */
/* Threads. The platform is chosen by the build: PANGO_THREADS_POSIX,   */
/* PANGO_THREADS_WIN32 or PANGO_THREADS_NONE (no threads, for example   */
/* in emscripten without -pthread).                                     */
/* ------------------------------------------------------------------ */

#if !defined(PANGO_THREADS_POSIX) && !defined(PANGO_THREADS_WIN32) && !defined(PANGO_THREADS_NONE)
#error "No thread platform: define one of PANGO_THREADS_POSIX, PANGO_THREADS_WIN32, PANGO_THREADS_NONE"
#endif

/* All of these can be initialized with zeros, for example as static
 * variables.
 */

typedef struct { void * volatile impl; } PbMutex;
typedef struct { void * volatile impl; } PbRecMutex;
typedef struct { void * volatile impl; } PbCond;

PB_PRIVATE void pb_mutex_init    (PbMutex *mutex);
PB_PRIVATE void pb_mutex_clear   (PbMutex *mutex);
PB_PRIVATE void pb_mutex_lock    (PbMutex *mutex);
PB_PRIVATE bool pb_mutex_trylock (PbMutex *mutex);
PB_PRIVATE void pb_mutex_unlock  (PbMutex *mutex);

PB_PRIVATE void pb_rec_mutex_init    (PbRecMutex *mutex);
PB_PRIVATE void pb_rec_mutex_clear   (PbRecMutex *mutex);
PB_PRIVATE void pb_rec_mutex_lock    (PbRecMutex *mutex);
PB_PRIVATE bool pb_rec_mutex_trylock (PbRecMutex *mutex);
PB_PRIVATE void pb_rec_mutex_unlock  (PbRecMutex *mutex);

PB_PRIVATE void pb_cond_init      (PbCond *cond);
PB_PRIVATE void pb_cond_clear     (PbCond *cond);
PB_PRIVATE void pb_cond_wait      (PbCond *cond, PbMutex *mutex);
PB_PRIVATE void pb_cond_signal    (PbCond *cond);
PB_PRIVATE void pb_cond_broadcast (PbCond *cond);

#define PB_LOCK_DEFINE_STATIC(name) static PbMutex pb__##name##_lock
#define PB_LOCK(name)    pb_mutex_lock (&pb__##name##_lock)
#define PB_UNLOCK(name)  pb_mutex_unlock (&pb__##name##_lock)
#define PB_TRYLOCK(name) pb_mutex_trylock (&pb__##name##_lock)

/* Run an initialization once.
 *
 *   static MyType *value;
 *   if (pb_once_init_enter (&value))
 *     {
 *       ...
 *       pb_once_init_leave (&value, new_value);
 *     }
 *
 * The location must be as large as a pointer. A result of 0 is not allowed.
 */
PB_PRIVATE bool pb_once_init_enter_impl (volatile void *location);
PB_PRIVATE void pb_once_init_leave_impl (volatile void *location, size_t result);

#define PB_ASSERT_POINTER_SIZED(location) \
  ((void) sizeof (char[(sizeof (*(location)) == sizeof (void *)) ? 1 : -1]))

#define pb_once_init_enter(location)                                           \
  (PB_ASSERT_POINTER_SIZED (location),                                         \
   (pb_atomic_pointer_get ((void * const volatile *) (location)) == NULL      \
    && pb_once_init_enter_impl ((volatile void *) (location))))

#define pb_once_init_leave(location, result)                                   \
  (PB_ASSERT_POINTER_SIZED (location),                                         \
   pb_once_init_leave_impl ((volatile void *) (location), (size_t) (result)))

/* A per-thread value. The notify function is called when a thread ends
 * and its value is not NULL.
 */
typedef struct
{
  void * volatile  p;       /* the key, created on first use */
  PbDestroyNotify  notify;
  void            *future1; /* reserved */
} PbPrivate;

#define PB_PRIVATE_INIT(notify) { NULL, (notify), NULL }

PB_PRIVATE void *pb_private_get     (PbPrivate *key);
PB_PRIVATE void  pb_private_set     (PbPrivate *key, void *value);
PB_PRIVATE void  pb_private_replace (PbPrivate *key, void *value);

typedef struct _PbThread PbThread;
typedef void *(*PbThreadFunc) (void *data);

/* Not available with PANGO_THREADS_NONE: pb_thread_new() returns NULL. */
PB_PRIVATE PbThread *pb_thread_new   (const char *name, PbThreadFunc func, void *data);
PB_PRIVATE void      pb_thread_unref (PbThread *thread);

typedef struct _PbAsyncQueue PbAsyncQueue;

PB_PRIVATE PbAsyncQueue *pb_async_queue_new   (void);
PB_PRIVATE PbAsyncQueue *pb_async_queue_ref   (PbAsyncQueue *queue);
PB_PRIVATE void          pb_async_queue_unref (PbAsyncQueue *queue);
PB_PRIVATE void          pb_async_queue_push  (PbAsyncQueue *queue, void *data);
PB_PRIVATE void         *pb_async_queue_pop   (PbAsyncQueue *queue);

#ifdef _WIN32
#define PB_DIR_SEPARATOR '\\'
#define PB_DIR_SEPARATOR_S "\\"
#define PB_SEARCHPATH_SEPARATOR ';'
#else
#define PB_DIR_SEPARATOR '/'
#define PB_DIR_SEPARATOR_S "/"
#define PB_SEARCHPATH_SEPARATOR ':'
#endif

#ifdef __cplusplus
}
#endif
