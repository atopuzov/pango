#ifndef __TEST_ERROR_H__
#define __TEST_ERROR_H__

#include <glib.h>
#include <pango/pango.h>

/* Test helpers for errors. The errors are PangoError. */
#define pango_assert_no_error(err) \
  G_STMT_START { \
    if ((err) != NULL) \
      g_error ("%s:%d: unexpected error: %s", __FILE__, __LINE__, (err)->message); \
  } G_STMT_END

#define pango_assert_error(err, dom, cod) \
  G_STMT_START { \
    if ((err) == NULL || (err)->domain != (uint32_t) (dom) || (err)->code != (cod)) \
      g_error ("%s:%d: wrong error: %s", __FILE__, __LINE__, (err) ? (err)->message : "none"); \
  } G_STMT_END

#define pango_error_matches(err, dom, cod) \
  ((err) != NULL && (err)->domain == (uint32_t) (dom) && (err)->code == (cod))

#define pango_clear_error(errp) \
  G_STMT_START { \
    if (*(errp)) \
      { \
        pango_error_free (*(errp)); \
        *(errp) = NULL; \
      } \
  } G_STMT_END


/* Make a PangoError from a GError of GLib, and free the GError. */
static inline void
set_pango_error (PangoError **dst, GError *src)
{
  if (!src)
    return;

  if (dst)
    {
      PangoError *e = g_new0 (PangoError, 1);

      e->domain = src->domain;
      e->code = src->code;
      e->message = g_strdup (src->message);
      *dst = e;
    }
  g_error_free (src);
}

static inline bool
test_get_file_contents (const char  *filename,
                        char       **contents,
                        size_t      *length,
                        PangoError **error)
{
  GError *gerror = NULL;
  bool ok = g_file_get_contents (filename, contents, length, &gerror);

  set_pango_error (error, gerror);

  return ok;
}

/* The lists of Pango are not lists of GLib. */
static inline unsigned int
pango_test_slist_length (PangoSList *list)
{
  unsigned int n = 0;

  for (; list; list = list->next)
    n++;

  return n;
}

#define g_slist_length(list) pango_test_slist_length (list)

#endif /* __TEST_ERROR_H__ */
