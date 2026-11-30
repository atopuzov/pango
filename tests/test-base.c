/* Tests for the internal utility layer (pango-base-private.h).
 * The layer is compiled into this test. The test uses GLib only as the
 * test framework and as the reference for the functions that it replaces.
 */

#include <glib.h>
#include <locale.h>
#include <math.h>

#include "pango-base-private.h"

static int destroy_count;

static void
count_destroy (void *data)
{
  destroy_count++;
  pb_free (data);
}

static void
test_memory (void)
{
  char *p = pb_malloc (10);
  char *q;

  g_assert_nonnull (p);
  strcpy (p, "123456789");
  p = pb_realloc (p, 100);
  g_assert_cmpstr (p, ==, "123456789");
  q = pb_memdup (p, 10);
  g_assert_cmpstr (q, ==, "123456789");
  pb_free (q);

  q = pb_malloc0 (16);
  for (int i = 0; i < 16; i++)
    g_assert_cmpint (q[i], ==, 0);
  pb_free (q);

  int *ints = pb_new0 (int, 5);
  ints = pb_renew (int, ints, 10);
  ints[9] = 3;
  pb_free (ints);

  q = pb_strdup ("x");
  char *r = q;
  char *s = pb_steal_pointer (&q);
  g_assert_null (q);
  g_assert_true (s == r);
  pb_clear_pointer (&s, pb_free);
  g_assert_null (s);

  g_assert_null (pb_malloc (0));
  g_assert_null (pb_memdup (NULL, 4));
}

static void
test_strings (void)
{
  char *s;
  char **v;

  s = pb_strdup_printf ("%s-%d", "ab", 12);
  g_assert_cmpstr (s, ==, "ab-12");
  pb_free (s);

  s = pb_strconcat ("a", "bc", "def", NULL);
  g_assert_cmpstr (s, ==, "abcdef");
  pb_free (s);

  s = pb_strndup ("abcdef", 3);
  g_assert_cmpstr (s, ==, "abc");
  pb_free (s);

  g_assert_true (pb_str_has_prefix ("foobar", "foo"));
  g_assert_false (pb_str_has_prefix ("foobar", "bar"));
  g_assert_cmpint (pb_strcmp0 (NULL, NULL), ==, 0);
  g_assert_cmpint (pb_strcmp0 (NULL, "a"), <, 0);
  g_assert_cmpint (pb_strcmp0 ("a", NULL), >, 0);
  g_assert_cmpint (pb_strcmp0 ("a", "b"), <, 0);

  const char *inputs[] = { "a,b,c", ",a,,b,", "abc", "", "a,b,c,d" };
  int limits[] = { 0, 0, 0, 0, 2 };

  for (guint i = 0; i < G_N_ELEMENTS (inputs); i++)
    {
      char **v1 = pb_strsplit (inputs[i], ",", limits[i]);
      char **v2 = g_strsplit (inputs[i], ",", limits[i]);

      g_assert_cmpuint (g_strv_length (v1), ==, g_strv_length (v2));
      for (guint j = 0; v2[j]; j++)
        g_assert_cmpstr (v1[j], ==, v2[j]);
      pb_strfreev (v1);
      g_strfreev (v2);
    }

  v = pb_strsplit ("a--b--c", "--", 0);
  s = pb_strjoinv ("+", v);
  g_assert_cmpstr (s, ==, "a+b+c");
  pb_free (s);
  pb_strfreev (v);

  s = pb_strdup ("  hello \t\n");
  pb_strstrip (s);
  g_assert_cmpstr (s, ==, "hello");
  pb_free (s);

  const char *esc[] = { "plain", "tab\there\n", "quote\"back\\slash", "\x01\x7f\xc3\xa9" };

  for (guint i = 0; i < G_N_ELEMENTS (esc); i++)
    {
      char *e1 = pb_strescape (esc[i], NULL);
      char *e2 = g_strescape (esc[i], NULL);
      char *c1 = pb_strcompress (e1);

      g_assert_cmpstr (e1, ==, e2);
      g_assert_cmpstr (c1, ==, esc[i]);
      pb_free (e1);
      g_free (e2);
      pb_free (c1);
    }

  g_assert_cmpstr (pb_strrstr ("abcabc", "bc"), ==, "bc");
  g_assert_true (pb_strrstr ("abcabc", "bc") == g_strrstr ("abcabc", "bc"));
  g_assert_null (pb_strrstr ("abc", "x"));

  g_assert_cmpint (pb_ascii_strcasecmp ("HeLLo", "hello"), ==, 0);
  g_assert_cmpint (pb_ascii_strcasecmp ("a", "B"), <, 0);
  g_assert_cmpint (pb_ascii_strncasecmp ("HELLO", "help", 3), ==, 0);
  g_assert_cmpint (pb_ascii_strncasecmp ("HELLO", "help", 4), <, 0);
  s = pb_ascii_strdown ("ABC xyz 123", -1);
  g_assert_cmpstr (s, ==, "abc xyz 123");
  pb_free (s);
  g_assert_cmpint (pb_ascii_xdigit_value ('f'), ==, 15);
  g_assert_cmpint (pb_ascii_xdigit_value ('G'), ==, -1);
  g_assert_true (pb_ascii_isspace (' '));
  g_assert_false (pb_ascii_isspace ('x'));
  g_assert_true (pb_ascii_isalnum ('z'));
  g_assert_false (pb_ascii_isalnum ('-'));

  g_assert_cmpuint (pb_str_hash ("abc"), ==, g_str_hash ("abc"));
}

static void
test_numbers (void)
{
  char buf[PB_ASCII_DTOSTR_BUF_SIZE];
  char *end;
  const char *saved = setlocale (LC_ALL, NULL);
  const char *loc = setlocale (LC_ALL, "de_DE.UTF-8");

  if (!loc)
    g_test_message ("de_DE.UTF-8 is not available");

  /* In a German locale the plain functions use a comma. Ours must not. */
  g_assert_cmpfloat (pb_ascii_strtod ("1.5", &end), ==, 1.5);
  g_assert_cmpstr (end, ==, "");
  g_assert_cmpfloat (pb_ascii_strtod ("-2.25e3xyz", &end), ==, -2250.0);
  g_assert_cmpstr (end, ==, "xyz");
  g_assert_cmpfloat (pb_ascii_strtod ("1,5", &end), ==, 1.0);
  g_assert_cmpstr (end, ==, ",5");

  pb_ascii_formatd (buf, sizeof buf, "%.2f", 1.5);
  g_assert_cmpstr (buf, ==, "1.50");
  pb_ascii_dtostr (buf, sizeof buf, 0.25);
  g_assert_cmpstr (buf, ==, "0.25");
  pb_ascii_dtostr (buf, sizeof buf, 100000);
  g_assert_cmpstr (buf, ==, "100000");

  g_assert_cmpint (pb_ascii_strtoll ("-1234", &end, 10), ==, -1234);
  g_assert_cmpint (pb_ascii_strtoll ("ff", &end, 16), ==, 255);

  setlocale (LC_ALL, saved);
}

static void
test_string (void)
{
  PbString *s = pb_string_new ("abc");

  g_assert_cmpstr (s->str, ==, "abc");
  g_assert_cmpuint (s->len, ==, 3);
  pb_string_append (s, "def");
  pb_string_append_c (s, 'g');
  pb_string_append_len (s, "hijklm", 3);
  g_assert_cmpstr (s->str, ==, "abcdefghij");
  pb_string_append_printf (s, "-%d-%s", 5, "x");
  g_assert_cmpstr (s->str, ==, "abcdefghij-5-x");
  pb_string_truncate (s, 3);
  g_assert_cmpstr (s->str, ==, "abc");
  pb_string_append_unichar (s, 0xe9);
  pb_string_append_unichar (s, 0x1f600);
  g_assert_cmpstr (s->str, ==, "abc\xc3\xa9\xf0\x9f\x98\x80");
  pb_string_assign (s, "new");
  g_assert_cmpstr (s->str, ==, "new");

  for (int i = 0; i < 1000; i++)
    pb_string_append_c (s, 'x');
  g_assert_cmpuint (s->len, ==, 1003);
  g_assert_cmpuint (strlen (s->str), ==, 1003);

  char *data = pb_string_free (s, false);
  g_assert_cmpuint (strlen (data), ==, 1003);
  pb_free (data);

  s = pb_string_new (NULL);
  g_assert_cmpstr (s->str, ==, "");
  pb_string_free (s, true);
}

static int
int_compare (const void *a, const void *b)
{
  return *(const int *) a - *(const int *) b;
}

static int
ptr_compare (const void *a, const void *b)
{
  return strcmp (*(char *const *) a, *(char *const *) b);
}

static void
test_arrays (void)
{
  PbArray *a = pb_array_new (false, false, sizeof (int));

  for (int i = 0; i < 100; i++)
    {
      int v = 100 - i;

      pb_array_append_val (a, v);
    }
  g_assert_cmpuint (a->len, ==, 100);
  g_assert_cmpint (pb_array_index (a, int, 0), ==, 100);
  pb_array_sort (a, int_compare);
  g_assert_cmpint (pb_array_index (a, int, 0), ==, 1);
  g_assert_cmpint (pb_array_index (a, int, 99), ==, 100);
  g_assert_cmpuint (pb_array_get_element_size (a), ==, sizeof (int));
  pb_array_set_size (a, 10);
  g_assert_cmpuint (a->len, ==, 10);
  pb_array_unref (a);

  a = pb_array_new (true, true, 1);
  pb_array_append_vals (a, "abc", 3);
  g_assert_cmpstr (a->data, ==, "abc");
  g_assert_cmpuint (a->len, ==, 3);
  char *seg = pb_array_free (a, false);
  g_assert_cmpstr (seg, ==, "abc");
  pb_free (seg);

  destroy_count = 0;
  PbPtrArray *p = pb_ptr_array_new_with_free_func (count_destroy);

  for (int i = 0; i < 20; i++)
    pb_ptr_array_add (p, pb_strdup_printf ("%02d", 19 - i));
  g_assert_cmpuint (p->len, ==, 20);
  pb_ptr_array_sort (p, ptr_compare);
  g_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "00");
  g_assert_cmpstr (pb_ptr_array_index (p, 19), ==, "19");
  pb_ptr_array_insert (p, 0, pb_strdup ("first"));
  g_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "first");
  g_assert_cmpstr (pb_ptr_array_index (p, 1), ==, "00");
  pb_ptr_array_remove_index (p, 0);
  g_assert_cmpint (destroy_count, ==, 1);
  g_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "00");
  pb_ptr_array_set_size (p, 5);
  g_assert_cmpuint (p->len, ==, 5);
  g_assert_cmpint (destroy_count, ==, 16);

  PbPtrArray *c = pb_ptr_array_copy (p, NULL, NULL);
  g_assert_cmpuint (c->len, ==, 5);
  size_t n;
  void **stolen = pb_ptr_array_steal (c, &n);
  g_assert_cmpuint (n, ==, 5);
  pb_free (stolen);
  pb_ptr_array_unref (c);

  pb_ptr_array_unref (p);
  g_assert_cmpint (destroy_count, ==, 21);

  p = pb_ptr_array_new ();
  pb_ptr_array_add (p, "x");
  pb_ptr_array_add (p, NULL);
  void **segment = pb_ptr_array_free (p, false);
  g_assert_cmpstr (segment[0], ==, "x");
  pb_free (segment);
}

static void
count_foreach (void *key, void *value, void *data)
{
  int *sum = data;

  *sum += PB_PTR_TO_INT (value);
}

static bool
remove_odd (void *key, void *value, void *data)
{
  return PB_PTR_TO_INT (key) % 2 == 1;
}

static void
test_hash_table (void)
{
  PbHashTable *t = pb_hash_table_new_full (pb_str_hash, pb_str_equal, count_destroy, NULL);
  void *k, *v;

  destroy_count = 0;
  g_assert_true (pb_hash_table_insert (t, pb_strdup ("a"), PB_INT_TO_PTR (1)));
  g_assert_true (pb_hash_table_insert (t, pb_strdup ("b"), PB_INT_TO_PTR (2)));
  g_assert_cmpuint (pb_hash_table_size (t), ==, 2);
  g_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, "a")), ==, 1);
  g_assert_null (pb_hash_table_lookup (t, "zzz"));

  /* Insert of an existing key frees the new key and keeps the old one. */
  g_assert_false (pb_hash_table_insert (t, pb_strdup ("a"), PB_INT_TO_PTR (10)));
  g_assert_cmpint (destroy_count, ==, 1);
  g_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, "a")), ==, 10);

  g_assert_true (pb_hash_table_lookup_extended (t, "b", &k, &v));
  g_assert_cmpstr (k, ==, "b");
  g_assert_cmpint (PB_PTR_TO_INT (v), ==, 2);
  g_assert_false (pb_hash_table_lookup_extended (t, "c", &k, &v));

  g_assert_true (pb_hash_table_remove (t, "b"));
  g_assert_false (pb_hash_table_remove (t, "b"));
  g_assert_cmpint (destroy_count, ==, 2);
  g_assert_cmpuint (pb_hash_table_size (t), ==, 1);

  pb_hash_table_remove_all (t);
  g_assert_cmpint (destroy_count, ==, 3);
  g_assert_cmpuint (pb_hash_table_size (t), ==, 0);
  pb_hash_table_destroy (t);

  /* Many entries: resize, order of visit, foreach_remove. */
  t = pb_hash_table_new (pb_direct_hash, pb_direct_equal);
  for (int i = 1; i <= 10000; i++)
    pb_hash_table_insert (t, PB_INT_TO_PTR (i), PB_INT_TO_PTR (i));
  g_assert_cmpuint (pb_hash_table_size (t), ==, 10000);
  for (int i = 1; i <= 10000; i++)
    g_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, PB_INT_TO_PTR (i))), ==, i);

  int sum = 0;

  pb_hash_table_foreach (t, count_foreach, &sum);
  g_assert_cmpint (sum, ==, 10000 * 10001 / 2);

  PbPtrArray *values = pb_hash_table_get_values_as_ptr_array (t);
  g_assert_cmpuint (values->len, ==, 10000);
  g_assert_cmpint (PB_PTR_TO_INT (pb_ptr_array_index (values, 0)), ==, 1);
  g_assert_cmpint (PB_PTR_TO_INT (pb_ptr_array_index (values, 9999)), ==, 10000);
  pb_ptr_array_unref (values);

  g_assert_cmpuint (pb_hash_table_foreach_remove (t, remove_odd, NULL), ==, 5000);
  g_assert_cmpuint (pb_hash_table_size (t), ==, 5000);
  g_assert_null (pb_hash_table_lookup (t, PB_INT_TO_PTR (1)));
  g_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, PB_INT_TO_PTR (2))), ==, 2);
  g_assert_true (pb_hash_table_steal (t, PB_INT_TO_PTR (2)));
  pb_hash_table_destroy (t);
}

static int
cmp_ptr (const void *a, const void *b)
{
  return a == b ? 0 : 1;
}

static void
test_lists (void)
{
  PangoSList *l = NULL;

  l = pb_slist_prepend (l, PB_INT_TO_PTR (2));
  l = pb_slist_prepend (l, PB_INT_TO_PTR (1));
  l = pb_slist_append (l, PB_INT_TO_PTR (3));
  g_assert_cmpuint (pb_slist_length (l), ==, 3);
  g_assert_cmpint (PB_PTR_TO_INT (pb_slist_last (l)->data), ==, 3);
  g_assert_cmpint (PB_PTR_TO_INT (pb_slist_nth (l, 1)->data), ==, 2);
  l = pb_slist_reverse (l);
  g_assert_cmpint (PB_PTR_TO_INT (l->data), ==, 3);

  PangoSList *copy = pb_slist_copy (l);
  g_assert_cmpuint (pb_slist_length (copy), ==, 3);
  l = pb_slist_concat (l, copy);
  g_assert_cmpuint (pb_slist_length (l), ==, 6);
  l = pb_slist_remove (l, PB_INT_TO_PTR (2));
  g_assert_cmpuint (pb_slist_length (l), ==, 5);
  PangoSList *found = pb_slist_find_custom (l, PB_INT_TO_PTR (1), cmp_ptr);
  g_assert_nonnull (found);
  l = pb_slist_delete_link (l, found);
  g_assert_cmpuint (pb_slist_length (l), ==, 4);
  pb_slist_free (l);

  destroy_count = 0;
  l = pb_slist_prepend (NULL, pb_strdup ("a"));
  l = pb_slist_prepend (l, pb_strdup ("b"));
  pb_slist_free_full (l, count_destroy);
  g_assert_cmpint (destroy_count, ==, 2);

  PangoList *d = NULL;

  d = pb_list_append (d, PB_INT_TO_PTR (1));
  d = pb_list_append (d, PB_INT_TO_PTR (3));
  d = pb_list_prepend (d, PB_INT_TO_PTR (0));
  d = pb_list_insert_before (d, d->next->next, PB_INT_TO_PTR (2));
  g_assert_cmpuint (pb_list_length (d), ==, 4);
  for (int i = 0; i < 4; i++)
    {
      PangoList *nth = d;

      for (int k = 0; k < i; k++)
        nth = nth->next;
      g_assert_cmpint (PB_PTR_TO_INT (nth->data), ==, i);
    }
  d = pb_list_reverse (d);
  g_assert_cmpint (PB_PTR_TO_INT (d->data), ==, 3);
  g_assert_null (d->prev);
  d = pb_list_remove (d, PB_INT_TO_PTR (3));
  g_assert_cmpuint (pb_list_length (d), ==, 3);
  PangoList *link_ = d->next;
  d = pb_list_remove_link (d, link_);
  pb_list_free_1 (link_);
  d = pb_list_concat (d, pb_list_append (NULL, PB_INT_TO_PTR (9)));
  g_assert_cmpuint (pb_list_length (d), ==, 3);
  pb_list_free (d);

  PbQueue *q = pb_queue_new ();

  for (int i = 0; i < 5; i++)
    pb_queue_push_head (q, PB_INT_TO_PTR (i + 1));
  g_assert_cmpuint (q->length, ==, 5);
  g_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 1);
  PangoList *f = pb_queue_find (q, PB_INT_TO_PTR (3));
  g_assert_nonnull (f);
  pb_queue_delete_link (q, f);
  g_assert_cmpuint (q->length, ==, 3);
  g_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 2);
  g_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 4);
  g_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 5);
  g_assert_null (pb_queue_pop_tail (q));
  pb_queue_free (q);
}

static void
test_quarks (void)
{
  PbQuark a = pb_quark_from_string ("alpha");
  PbQuark b = pb_quark_from_static_string ("beta");
  char *copy = pb_strdup ("alpha");

  g_assert_cmpuint (a, !=, 0);
  g_assert_cmpuint (a, !=, b);
  g_assert_cmpuint (pb_quark_from_string (copy), ==, a);
  g_assert_cmpuint (pb_quark_from_string ("beta"), ==, b);
  g_assert_cmpstr (pb_quark_to_string (a), ==, "alpha");
  g_assert_cmpuint (pb_quark_from_string (NULL), ==, 0);
  pb_free (copy);

  const char *i1 = pb_intern_string ("interned");
  char *c = pb_strdup ("interned");
  const char *i2 = pb_intern_string (c);

  g_assert_true (i1 == i2);
  g_assert_true (pb_intern_static_string ("interned") == i1);
  pb_free (c);
}

static void
test_errors (void)
{
  PangoError *error = NULL;
  PbQuark domain = pb_quark_from_static_string ("test-error");

  pb_set_error (&error, domain, 7, "bad %s %d", "thing", 3);
  g_assert_nonnull (error);
  g_assert_cmpstr (error->message, ==, "bad thing 3");
  g_assert_true (pb_error_matches (error, domain, 7));
  g_assert_false (pb_error_matches (error, domain, 8));
  pb_clear_error (&error);
  g_assert_null (error);

  pb_set_error (NULL, domain, 1, "ignored");
}

static void
test_utf8 (void)
{
  const char *strings[] = {
    "", "abc", "h\xc3\xa9llo", "\xe2\x82\xac uro", "\xf0\x9f\x98\x80 smile", "\xf4\x8f\xbf\xbf",
  };

  for (guint i = 0; i < G_N_ELEMENTS (strings); i++)
    {
      const char *s = strings[i];

      g_assert_cmpint (pb_utf8_strlen (s, -1), ==, g_utf8_strlen (s, -1));
      g_assert_cmpint (pb_utf8_strlen (s, 2), ==, g_utf8_strlen (s, 2));
      g_assert_true (pb_utf8_validate (s, -1, NULL));

      for (const char *p = s; *p; p = pb_utf8_next_char (p))
        {
          g_assert_true (pb_utf8_next_char (p) == g_utf8_next_char (p));
          g_assert_cmpuint (pb_utf8_get_char (p), ==, g_utf8_get_char (p));
          g_assert_cmpuint (pb_utf8_get_char_validated (p, -1), ==, g_utf8_get_char_validated (p, -1));
          g_assert_cmpint (pb_utf8_pointer_to_offset (s, p), ==, g_utf8_pointer_to_offset (s, p));
          g_assert_true (pb_utf8_offset_to_pointer (s, pb_utf8_pointer_to_offset (s, p)) == p);
          if (p > s)
            g_assert_true (pb_utf8_prev_char (p) == g_utf8_prev_char (p));
        }
    }

  /* Invalid sequences give the same answers as GLib. */
  const char *bad[] = {
    "\xc3", "\xc3\x28", "\xe2\x82", "\xf0\x9f\x98", "\xc0\x80", "\xed\xa0\x80",
    "\xf4\x90\x80\x80", "\xff", "\x80", "ok\xe2\x82",
  };

  for (guint i = 0; i < G_N_ELEMENTS (bad); i++)
    {
      const char *e1, *e2;
      gboolean r1 = pb_utf8_validate (bad[i], -1, &e1);
      gboolean r2 = g_utf8_validate (bad[i], -1, &e2);

      g_assert_cmpint (r1, ==, r2);
      g_assert_true (e1 == e2);
      g_assert_cmpuint (pb_utf8_get_char_validated (bad[i], strlen (bad[i])), ==,
                        g_utf8_get_char_validated (bad[i], strlen (bad[i])));
    }

  for (uint32_t ch = 0; ch < 0x110000; ch += 7)
    {
      char b1[8], b2[8];
      int n1 = pb_unichar_to_utf8 (ch, b1);
      int n2 = g_unichar_to_utf8 (ch, b2);

      g_assert_cmpint (n1, ==, n2);
      g_assert_cmpint (memcmp (b1, b2, n1), ==, 0);
    }

  uint16_t utf16[] = { 'a', 0xd83d, 0xde00, 0xe9, 0 };
  long read, written;
  char *u = pb_utf16_to_utf8 (utf16, -1, &read, &written, NULL);

  g_assert_cmpstr (u, ==, "a\xf0\x9f\x98\x80\xc3\xa9");
  g_assert_cmpint (read, ==, 4);
  g_assert_cmpint (written, ==, 7);
  pb_free (u);

  uint16_t broken[] = { 0xdc00, 0 };
  PangoError *error = NULL;

  u = pb_utf16_to_utf8 (broken, -1, NULL, NULL, &error);
  g_assert_null (u);
  g_assert_nonnull (error);
  pb_clear_error (&error);
}

static void
test_misc (void)
{
  char *s;

  s = pb_build_filename ("a", "b", "c.txt", NULL);
  g_assert_cmpstr (s, ==, "a/b/c.txt");
  pb_free (s);
  s = pb_build_filename ("/a/", "/b/", "c", NULL);
  g_assert_cmpstr (s, ==, "/a/b/c");
  pb_free (s);
  s = pb_build_filename ("/", "x", NULL);
  g_assert_cmpstr (s, ==, "/x");
  pb_free (s);

  g_assert_true (pb_file_exists ("/"));
  g_assert_false (pb_file_exists ("/does/not/exist"));
  g_assert_nonnull (pb_get_home_dir ());
  g_assert_cmpstr (pb_getenv ("PATH"), ==, g_getenv ("PATH"));

  const char *data = "abc";
  s = pb_compute_sha256_hex ((const uint8_t *) data, 3);
  g_assert_cmpstr (s, ==, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  pb_free (s);

  /* Compare with GLib for lengths around the block size. */
  for (size_t n = 0; n < 200; n++)
    {
      guchar *buf = g_malloc (n + 1);
      char *a, *b;

      for (size_t i = 0; i < n; i++)
        buf[i] = (guchar) (i * 7 + 3);
      a = pb_compute_sha256_hex (buf, n);
      b = g_compute_checksum_for_data (G_CHECKSUM_SHA256, buf, n);
      g_assert_cmpstr (a, ==, b);
      pb_free (a);
      g_free (b);
      g_free (buf);
    }
}

static void
log_to_buffer (PangoLogLevel level, const char *message, void *user_data)
{
  PbString *str = user_data;

  pb_string_append_printf (str, "%d:%s;", (int) level, message);
}

static int
returns_after_check (int x)
{
  pb_return_val_if_fail (x > 0, -1);
  return x;
}

static void
test_logging (void)
{
  PbString *str = pb_string_new (NULL);

  pango_set_log_handler (log_to_buffer, str);
  pb_warning ("warn %d", 1);
  pb_message ("msg");
  g_assert_cmpint (returns_after_check (5), ==, 5);
  g_assert_cmpint (returns_after_check (-5), ==, -1);
  pango_set_log_handler (NULL, NULL);

  g_assert_true (strstr (str->str, "2:warn 1;1:msg;3:") == str->str);
  g_assert_nonnull (strstr (str->str, "assertion 'x > 0' failed"));
  pb_string_free (str, true);
}

int
main (int argc, char *argv[])
{
  setlocale (LC_ALL, "");
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/base/memory", test_memory);
  g_test_add_func ("/base/strings", test_strings);
  g_test_add_func ("/base/numbers", test_numbers);
  g_test_add_func ("/base/string", test_string);
  g_test_add_func ("/base/arrays", test_arrays);
  g_test_add_func ("/base/hash-table", test_hash_table);
  g_test_add_func ("/base/lists", test_lists);
  g_test_add_func ("/base/quarks", test_quarks);
  g_test_add_func ("/base/errors", test_errors);
  g_test_add_func ("/base/utf8", test_utf8);
  g_test_add_func ("/base/misc", test_misc);
  g_test_add_func ("/base/logging", test_logging);

  return g_test_run ();
}
