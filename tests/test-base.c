/* Tests for the internal utility layer (pango-base-private.h).
 * The layer is compiled into this test.
 */

#include "pango-test.h"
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

  pango_assert_nonnull (p);
  strcpy (p, "123456789");
  p = pb_realloc (p, 100);
  pango_assert_cmpstr (p, ==, "123456789");
  q = pb_memdup (p, 10);
  pango_assert_cmpstr (q, ==, "123456789");
  pb_free (q);

  q = pb_malloc0 (16);
  for (int i = 0; i < 16; i++)
    pango_assert_cmpint (q[i], ==, 0);
  pb_free (q);

  int *ints = pb_new0 (int, 5);
  ints = pb_renew (int, ints, 10);
  ints[9] = 3;
  pb_free (ints);

  q = pb_strdup ("x");
  char *r = q;
  char *s = pb_steal_pointer (&q);
  pango_assert_null (q);
  pango_assert_true (s == r);
  pb_clear_pointer (&s, pb_free);
  pango_assert_null (s);

  pango_assert_null (pb_malloc (0));
  pango_assert_null (pb_memdup (NULL, 4));
}

static void
test_strings (void)
{
  char *s;
  char **v;

  s = pb_strdup_printf ("%s-%d", "ab", 12);
  pango_assert_cmpstr (s, ==, "ab-12");
  pb_free (s);

  s = pb_strconcat ("a", "bc", "def", NULL);
  pango_assert_cmpstr (s, ==, "abcdef");
  pb_free (s);

  s = pb_strndup ("abcdef", 3);
  pango_assert_cmpstr (s, ==, "abc");
  pb_free (s);

  pango_assert_true (pb_str_has_prefix ("foobar", "foo"));
  pango_assert_false (pb_str_has_prefix ("foobar", "bar"));
  pango_assert_cmpint (pb_strcmp0 (NULL, NULL), ==, 0);
  pango_assert_cmpint (pb_strcmp0 (NULL, "a"), <, 0);
  pango_assert_cmpint (pb_strcmp0 ("a", NULL), >, 0);
  pango_assert_cmpint (pb_strcmp0 ("a", "b"), <, 0);

  static const struct { const char *input; int limit; unsigned int n; const char *joined; } splits[] = {
    { "a,b,c", 0, 3, "a|b|c" },
    { ",a,,b,", 0, 5, "|a||b|" },
    { "abc", 0, 1, "abc" },
    { "", 0, 0, "" },
    { "a,b,c,d", 2, 2, "a|b,c,d" },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (splits); i++)
    {
      char **v1 = pb_strsplit (splits[i].input, ",", splits[i].limit);
      unsigned int n = 0;
      char *joined;

      while (v1[n])
        n++;
      pango_assert_cmpuint (n, ==, splits[i].n);
      joined = pb_strjoinv ("|", v1);
      pango_assert_cmpstr (joined, ==, splits[i].joined);
      pb_free (joined);
      pb_strfreev (v1);
    }

  v = pb_strsplit ("a--b--c", "--", 0);
  s = pb_strjoinv ("+", v);
  pango_assert_cmpstr (s, ==, "a+b+c");
  pb_free (s);
  pb_strfreev (v);

  s = pb_strdup ("  hello \t\n");
  pb_strstrip (s);
  pango_assert_cmpstr (s, ==, "hello");
  pb_free (s);

  static const struct { const char *plain, *escaped; } esc[] = {
    { "plain", "plain" },
    { "tab\there\n", "tab\\there\\n" },
    { "quote\"back\\slash", "quote\\\"back\\\\slash" },
    { "\x01\x7f\xc3\xa9", "\\001\\177\\303\\251" },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (esc); i++)
    {
      char *e1 = pb_strescape (esc[i].plain, NULL);
      char *c1 = pb_strcompress (e1);

      pango_assert_cmpstr (e1, ==, esc[i].escaped);
      pango_assert_cmpstr (c1, ==, esc[i].plain);
      pb_free (e1);
      pb_free (c1);
    }

  pango_assert_cmpstr (pb_strrstr ("abcabc", "bc"), ==, "bc");
  pango_assert_true (pb_strrstr ("abcabc", "bc") == pb_strrstr ("abcabc", "bc"));
  pango_assert_null (pb_strrstr ("abc", "x"));

  pango_assert_cmpint (pb_ascii_strcasecmp ("HeLLo", "hello"), ==, 0);
  pango_assert_cmpint (pb_ascii_strcasecmp ("a", "B"), <, 0);
  pango_assert_cmpint (pb_ascii_strncasecmp ("HELLO", "help", 3), ==, 0);
  pango_assert_cmpint (pb_ascii_strncasecmp ("HELLO", "help", 4), <, 0);
  s = pb_ascii_strdown ("ABC xyz 123", -1);
  pango_assert_cmpstr (s, ==, "abc xyz 123");
  pb_free (s);
  pango_assert_cmpint (pb_ascii_xdigit_value ('f'), ==, 15);
  pango_assert_cmpint (pb_ascii_xdigit_value ('G'), ==, -1);
  pango_assert_true (pb_ascii_isspace (' '));
  pango_assert_false (pb_ascii_isspace ('x'));
  pango_assert_true (pb_ascii_isalnum ('z'));
  pango_assert_false (pb_ascii_isalnum ('-'));

  pango_assert_cmpuint (pb_str_hash ("abc"), ==, pb_str_hash ("abc"));
}

static void
test_numbers (void)
{
  char buf[PB_ASCII_DTOSTR_BUF_SIZE];
  char *end;
  /* A later setlocale call can overwrite the string: copy it. */
  char *saved = pb_strdup (setlocale (LC_ALL, NULL));
  const char *loc = setlocale (LC_ALL, "de_DE.UTF-8");

  if (!loc)
    pango_test_message ("de_DE.UTF-8 is not available");

  /* In a German locale the plain functions use a comma. Ours must not. */
  pango_assert_cmpfloat (pb_ascii_strtod ("1.5", &end), ==, 1.5);
  pango_assert_cmpstr (end, ==, "");
  pango_assert_cmpfloat (pb_ascii_strtod ("-2.25e3xyz", &end), ==, -2250.0);
  pango_assert_cmpstr (end, ==, "xyz");
  pango_assert_cmpfloat (pb_ascii_strtod ("1,5", &end), ==, 1.0);
  pango_assert_cmpstr (end, ==, ",5");

  pb_ascii_formatd (buf, sizeof buf, "%.2f", 1.5);
  pango_assert_cmpstr (buf, ==, "1.50");
  pb_ascii_dtostr (buf, sizeof buf, 0.25);
  pango_assert_cmpstr (buf, ==, "0.25");
  pb_ascii_dtostr (buf, sizeof buf, 100000);
  pango_assert_cmpstr (buf, ==, "100000");

  pango_assert_cmpint (pb_ascii_strtoll ("-1234", &end, 10), ==, -1234);
  pango_assert_cmpint (pb_ascii_strtoll ("ff", &end, 16), ==, 255);

  setlocale (LC_ALL, saved);
  pb_free (saved);
}

static void
test_string (void)
{
  PbString *s = pb_string_new ("abc");

  pango_assert_cmpstr (s->str, ==, "abc");
  pango_assert_cmpuint (s->len, ==, 3);
  pb_string_append (s, "def");
  pb_string_append_c (s, 'g');
  pb_string_append_len (s, "hijklm", 3);
  pango_assert_cmpstr (s->str, ==, "abcdefghij");
  pb_string_append_printf (s, "-%d-%s", 5, "x");
  pango_assert_cmpstr (s->str, ==, "abcdefghij-5-x");
  pb_string_truncate (s, 3);
  pango_assert_cmpstr (s->str, ==, "abc");
  pb_string_append_unichar (s, 0xe9);
  pb_string_append_unichar (s, 0x1f600);
  pango_assert_cmpstr (s->str, ==, "abc\xc3\xa9\xf0\x9f\x98\x80");
  pb_string_assign (s, "new");
  pango_assert_cmpstr (s->str, ==, "new");

  for (int i = 0; i < 1000; i++)
    pb_string_append_c (s, 'x');
  pango_assert_cmpuint (s->len, ==, 1003);
  pango_assert_cmpuint (strlen (s->str), ==, 1003);

  char *data = pb_string_free (s, false);
  pango_assert_cmpuint (strlen (data), ==, 1003);
  pb_free (data);

  s = pb_string_new (NULL);
  pango_assert_cmpstr (s->str, ==, "");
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
  pango_assert_cmpuint (a->len, ==, 100);
  pango_assert_cmpint (pb_array_index (a, int, 0), ==, 100);
  pb_array_sort (a, int_compare);
  pango_assert_cmpint (pb_array_index (a, int, 0), ==, 1);
  pango_assert_cmpint (pb_array_index (a, int, 99), ==, 100);
  pango_assert_cmpuint (pb_array_get_element_size (a), ==, sizeof (int));
  pb_array_set_size (a, 10);
  pango_assert_cmpuint (a->len, ==, 10);
  pb_array_unref (a);

  a = pb_array_new (true, true, 1);
  pb_array_append_vals (a, "abc", 3);
  pango_assert_cmpstr (a->data, ==, "abc");
  pango_assert_cmpuint (a->len, ==, 3);
  char *seg = pb_array_free (a, false);
  pango_assert_cmpstr (seg, ==, "abc");
  pb_free (seg);

  destroy_count = 0;
  PbPtrArray *p = pb_ptr_array_new_with_free_func (count_destroy);

  for (int i = 0; i < 20; i++)
    pb_ptr_array_add (p, pb_strdup_printf ("%02d", 19 - i));
  pango_assert_cmpuint (p->len, ==, 20);
  pb_ptr_array_sort (p, ptr_compare);
  pango_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "00");
  pango_assert_cmpstr (pb_ptr_array_index (p, 19), ==, "19");
  pb_ptr_array_insert (p, 0, pb_strdup ("first"));
  pango_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "first");
  pango_assert_cmpstr (pb_ptr_array_index (p, 1), ==, "00");
  pb_ptr_array_remove_index (p, 0);
  pango_assert_cmpint (destroy_count, ==, 1);
  pango_assert_cmpstr (pb_ptr_array_index (p, 0), ==, "00");
  pb_ptr_array_set_size (p, 5);
  pango_assert_cmpuint (p->len, ==, 5);
  pango_assert_cmpint (destroy_count, ==, 16);

  PbPtrArray *c = pb_ptr_array_copy (p, NULL, NULL);
  pango_assert_cmpuint (c->len, ==, 5);
  size_t n;
  void **stolen = pb_ptr_array_steal (c, &n);
  pango_assert_cmpuint (n, ==, 5);
  pb_free (stolen);
  pb_ptr_array_unref (c);

  pb_ptr_array_unref (p);
  pango_assert_cmpint (destroy_count, ==, 21);

  p = pb_ptr_array_new ();
  pb_ptr_array_add (p, (char *) "x");
  pb_ptr_array_add (p, NULL);
  void **segment = pb_ptr_array_free (p, false);
  pango_assert_cmpstr (segment[0], ==, "x");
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
  pango_assert_true (pb_hash_table_insert (t, pb_strdup ("a"), PB_INT_TO_PTR (1)));
  pango_assert_true (pb_hash_table_insert (t, pb_strdup ("b"), PB_INT_TO_PTR (2)));
  pango_assert_cmpuint (pb_hash_table_size (t), ==, 2);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, "a")), ==, 1);
  pango_assert_null (pb_hash_table_lookup (t, "zzz"));

  /* Insert of an existing key frees the new key and keeps the old one. */
  pango_assert_false (pb_hash_table_insert (t, pb_strdup ("a"), PB_INT_TO_PTR (10)));
  pango_assert_cmpint (destroy_count, ==, 1);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, "a")), ==, 10);

  pango_assert_true (pb_hash_table_lookup_extended (t, "b", &k, &v));
  pango_assert_cmpstr (k, ==, "b");
  pango_assert_cmpint (PB_PTR_TO_INT (v), ==, 2);
  pango_assert_false (pb_hash_table_lookup_extended (t, "c", &k, &v));

  pango_assert_true (pb_hash_table_remove (t, "b"));
  pango_assert_false (pb_hash_table_remove (t, "b"));
  pango_assert_cmpint (destroy_count, ==, 2);
  pango_assert_cmpuint (pb_hash_table_size (t), ==, 1);

  pb_hash_table_remove_all (t);
  pango_assert_cmpint (destroy_count, ==, 3);
  pango_assert_cmpuint (pb_hash_table_size (t), ==, 0);
  pb_hash_table_destroy (t);

  /* Many entries: resize, order of visit, foreach_remove. */
  t = pb_hash_table_new (pb_direct_hash, pb_direct_equal);
  for (int i = 1; i <= 10000; i++)
    pb_hash_table_insert (t, PB_INT_TO_PTR (i), PB_INT_TO_PTR (i));
  pango_assert_cmpuint (pb_hash_table_size (t), ==, 10000);
  for (int i = 1; i <= 10000; i++)
    pango_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, PB_INT_TO_PTR (i))), ==, i);

  int sum = 0;

  pb_hash_table_foreach (t, count_foreach, &sum);
  pango_assert_cmpint (sum, ==, 10000 * 10001 / 2);

  PbPtrArray *values = pb_hash_table_get_values_as_ptr_array (t);
  pango_assert_cmpuint (values->len, ==, 10000);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_ptr_array_index (values, 0)), ==, 1);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_ptr_array_index (values, 9999)), ==, 10000);
  pb_ptr_array_unref (values);

  pango_assert_cmpuint (pb_hash_table_foreach_remove (t, remove_odd, NULL), ==, 5000);
  pango_assert_cmpuint (pb_hash_table_size (t), ==, 5000);
  pango_assert_null (pb_hash_table_lookup (t, PB_INT_TO_PTR (1)));
  pango_assert_cmpint (PB_PTR_TO_INT (pb_hash_table_lookup (t, PB_INT_TO_PTR (2))), ==, 2);
  pango_assert_true (pb_hash_table_steal (t, PB_INT_TO_PTR (2)));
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
  pango_assert_cmpuint (pb_slist_length (l), ==, 3);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_slist_last (l)->data), ==, 3);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_slist_nth (l, 1)->data), ==, 2);
  l = pb_slist_reverse (l);
  pango_assert_cmpint (PB_PTR_TO_INT (l->data), ==, 3);

  PangoSList *copy = pb_slist_copy (l);
  pango_assert_cmpuint (pb_slist_length (copy), ==, 3);
  l = pb_slist_concat (l, copy);
  pango_assert_cmpuint (pb_slist_length (l), ==, 6);
  l = pb_slist_remove (l, PB_INT_TO_PTR (2));
  pango_assert_cmpuint (pb_slist_length (l), ==, 5);
  PangoSList *found = pb_slist_find_custom (l, PB_INT_TO_PTR (1), cmp_ptr);
  pango_assert_nonnull (found);
  l = pb_slist_delete_link (l, found);
  pango_assert_cmpuint (pb_slist_length (l), ==, 4);
  pb_slist_free (l);

  destroy_count = 0;
  l = pb_slist_prepend (NULL, pb_strdup ("a"));
  l = pb_slist_prepend (l, pb_strdup ("b"));
  pb_slist_free_full (l, count_destroy);
  pango_assert_cmpint (destroy_count, ==, 2);

  PangoList *d = NULL;

  d = pb_list_append (d, PB_INT_TO_PTR (1));
  d = pb_list_append (d, PB_INT_TO_PTR (3));
  d = pb_list_prepend (d, PB_INT_TO_PTR (0));
  d = pb_list_insert_before (d, d->next->next, PB_INT_TO_PTR (2));
  pango_assert_cmpuint (pb_list_length (d), ==, 4);
  for (int i = 0; i < 4; i++)
    {
      PangoList *nth = d;

      for (int k = 0; k < i; k++)
        nth = nth->next;
      pango_assert_cmpint (PB_PTR_TO_INT (nth->data), ==, i);
    }
  d = pb_list_reverse (d);
  pango_assert_cmpint (PB_PTR_TO_INT (d->data), ==, 3);
  pango_assert_null (d->prev);
  d = pb_list_remove (d, PB_INT_TO_PTR (3));
  pango_assert_cmpuint (pb_list_length (d), ==, 3);
  PangoList *link_ = d->next;
  d = pb_list_remove_link (d, link_);
  pb_list_free_1 (link_);
  d = pb_list_concat (d, pb_list_append (NULL, PB_INT_TO_PTR (9)));
  pango_assert_cmpuint (pb_list_length (d), ==, 3);
  pb_list_free (d);

  PbQueue *q = pb_queue_new ();

  for (int i = 0; i < 5; i++)
    pb_queue_push_head (q, PB_INT_TO_PTR (i + 1));
  pango_assert_cmpuint (q->length, ==, 5);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 1);
  PangoList *f = pb_queue_find (q, PB_INT_TO_PTR (3));
  pango_assert_nonnull (f);
  pb_queue_delete_link (q, f);
  pango_assert_cmpuint (q->length, ==, 3);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 2);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 4);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_queue_pop_tail (q)), ==, 5);
  pango_assert_null (pb_queue_pop_tail (q));
  pb_queue_free (q);
}

static void
test_quarks (void)
{
  PbQuark a = pb_quark_from_string ("alpha");
  PbQuark b = pb_quark_from_static_string ("beta");
  char *copy = pb_strdup ("alpha");

  pango_assert_cmpuint (a, !=, 0);
  pango_assert_cmpuint (a, !=, b);
  pango_assert_cmpuint (pb_quark_from_string (copy), ==, a);
  pango_assert_cmpuint (pb_quark_from_string ("beta"), ==, b);
  pango_assert_cmpstr (pb_quark_to_string (a), ==, "alpha");
  pango_assert_cmpuint (pb_quark_from_string (NULL), ==, 0);
  pb_free (copy);

  const char *i1 = pb_intern_string ("interned");
  char *c = pb_strdup ("interned");
  const char *i2 = pb_intern_string (c);

  pango_assert_true (i1 == i2);
  pango_assert_true (pb_intern_static_string ("interned") == i1);
  pb_free (c);
}

static void
test_errors (void)
{
  PangoError *error = NULL;
  PbQuark domain = pb_quark_from_static_string ("test-error");

  pb_set_error (&error, domain, 7, "bad %s %d", "thing", 3);
  pango_assert_nonnull (error);
  pango_assert_cmpstr (error->message, ==, "bad thing 3");
  pango_assert_true (pb_error_matches (error, domain, 7));
  pango_assert_false (pb_error_matches (error, domain, 8));
  pb_clear_error (&error);
  pango_assert_null (error);

  pb_set_error (NULL, domain, 1, "ignored");
}

static void
test_utf8 (void)
{
  static const struct { const char *s; long len; long len2; } strings[] = {
    { "", 0, 0 },
    { "abc", 3, 2 },
    { "h\xc3\xa9llo", 5, 1 },
    { "\xe2\x82\xac uro", 5, 0 },
    { "\xf0\x9f\x98\x80 smile", 7, 0 },
    { "\xf4\x8f\xbf\xbf", 1, 0 },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (strings); i++)
    {
      const char *s = strings[i].s;
      const char *prev = NULL;
      long index = 0;

      pango_assert_cmpint (pb_utf8_strlen (s, -1), ==, strings[i].len);
      pango_assert_cmpint (pb_utf8_strlen (s, 2), ==, strings[i].len2);
      pango_assert_true (pb_utf8_validate (s, -1, NULL));

      for (const char *p = s; *p; p = pb_utf8_next_char (p), index++)
        {
          unsigned char lead = (unsigned char) *p;
          int n = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
          uint32_t want = n == 1 ? lead : lead & (0xff >> (n + 1));

          for (int k = 1; k < n; k++)
            want = (want << 6) | ((unsigned char) p[k] & 0x3f);

          pango_assert_true (pb_utf8_next_char (p) == p + n);
          pango_assert_cmpuint (pb_utf8_get_char (p), ==, want);
          pango_assert_cmpuint (pb_utf8_get_char_validated (p, -1), ==, want);
          pango_assert_cmpint (pb_utf8_pointer_to_offset (s, p), ==, index);
          pango_assert_true (pb_utf8_offset_to_pointer (s, pb_utf8_pointer_to_offset (s, p)) == p);
          if (prev)
            pango_assert_true (pb_utf8_prev_char (p) == prev);
          prev = p;
        }
    }

  /* Invalid sequences: the result, the end of the valid part and the
   * answer of pb_utf8_get_char_validated(). */
  static const struct { const char *s; bool valid; int end; int32_t validated; } bad[] = {
    { "\xc3", false, 0, -2 },
    { "\xc3\x28", false, 0, -1 },
    { "\xe2\x82", false, 0, -2 },
    { "\xf0\x9f\x98", false, 0, -2 },
    { "\xc0\x80", false, 0, -1 },
    { "\xed\xa0\x80", false, 0, -1 },
    { "\xf4\x90\x80\x80", false, 0, -1 },
    { "\xff", false, 0, -1 },
    { "\x80", false, 0, -1 },
    { "ok\xe2\x82", false, 2, 111 },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (bad); i++)
    {
      const char *e1;
      bool r1 = pb_utf8_validate (bad[i].s, -1, &e1);

      pango_assert_true (r1 == bad[i].valid);
      pango_assert_cmpint (e1 - bad[i].s, ==, bad[i].end);
      pango_assert_cmpint ((int32_t) pb_utf8_get_char_validated (bad[i].s, strlen (bad[i].s)), ==, bad[i].validated);
    }

  /* The encoding of all code points, with a second implementation. */
  for (uint32_t ch = 0; ch < 0x110000; ch += 7)
    {
      char b1[8];
      unsigned char b2[4];
      int n1 = pb_unichar_to_utf8 (ch, b1);
      int n2;

      if (ch < 0x80)
        {
          b2[0] = (unsigned char) ch;
          n2 = 1;
        }
      else if (ch < 0x800)
        {
          b2[0] = 0xc0 | (ch >> 6);
          b2[1] = 0x80 | (ch & 0x3f);
          n2 = 2;
        }
      else if (ch < 0x10000)
        {
          b2[0] = 0xe0 | (ch >> 12);
          b2[1] = 0x80 | ((ch >> 6) & 0x3f);
          b2[2] = 0x80 | (ch & 0x3f);
          n2 = 3;
        }
      else
        {
          b2[0] = 0xf0 | (ch >> 18);
          b2[1] = 0x80 | ((ch >> 12) & 0x3f);
          b2[2] = 0x80 | ((ch >> 6) & 0x3f);
          b2[3] = 0x80 | (ch & 0x3f);
          n2 = 4;
        }

      pango_assert_cmpint (n1, ==, n2);
      pango_assert_cmpint (memcmp (b1, b2, n1), ==, 0);
    }

  uint16_t utf16[] = { 'a', 0xd83d, 0xde00, 0xe9, 0 };
  long read, written;
  char *u = pb_utf16_to_utf8 (utf16, -1, &read, &written, NULL);

  pango_assert_cmpstr (u, ==, "a\xf0\x9f\x98\x80\xc3\xa9");
  pango_assert_cmpint (read, ==, 4);
  pango_assert_cmpint (written, ==, 7);
  pb_free (u);

  uint16_t broken[] = { 0xdc00, 0 };
  PangoError *error = NULL;

  u = pb_utf16_to_utf8 (broken, -1, NULL, NULL, &error);
  pango_assert_null (u);
  pango_assert_nonnull (error);
  pb_clear_error (&error);
}

static void
test_misc (void)
{
  char *s;

  s = pb_build_filename ("a", "b", "c.txt", NULL);
  pango_assert_cmpstr (s, ==, "a" PB_DIR_SEPARATOR_S "b" PB_DIR_SEPARATOR_S "c.txt");
  pb_free (s);
  /* "/" is a separator on all systems. The result has the separator of the system. */
  s = pb_build_filename ("/a/", "/b/", "c", NULL);
  pango_assert_cmpstr (s, ==, PB_DIR_SEPARATOR_S "a" PB_DIR_SEPARATOR_S "b" PB_DIR_SEPARATOR_S "c");
  pb_free (s);
  s = pb_build_filename ("/", "x", NULL);
  pango_assert_cmpstr (s, ==, PB_DIR_SEPARATOR_S "x");
  pb_free (s);

  pango_assert_true (pb_file_exists ("/"));
  pango_assert_false (pb_file_exists ("/does/not/exist"));
  pango_assert_nonnull (pb_get_home_dir ());
  pango_assert_cmpstr (pb_getenv ("PATH"), ==, pb_getenv ("PATH"));

  const char *data = "abc";
  s = pb_compute_sha256_hex ((const uint8_t *) data, 3);
  pango_assert_cmpstr (s, ==, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  pb_free (s);

  /* The digests for lengths around the block size. The expected value is
   * the SHA-256 of all hexadecimal digests, from an independent program. */
  {
    PbString *all = pb_string_new (NULL);
    char *chain;

    for (size_t n = 0; n < 200; n++)
      {
        uint8_t *buf = pb_malloc (n + 1);
        char *a;

        for (size_t i = 0; i < n; i++)
          buf[i] = (uint8_t) (i * 7 + 3);
        a = pb_compute_sha256_hex (buf, n);
        pb_string_append (all, a);
        pb_free (a);
        pb_free (buf);
      }

    chain = pb_compute_sha256_hex ((const uint8_t *) all->str, all->len);
    pango_assert_cmpstr (chain, ==, "466ee381bbc4a6de34133ad71e2d19bd7ac1efe7fbd78829b39564fb7a8e7d20");
    pb_free (chain);
    pb_string_free (all, true);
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
  pango_assert_cmpint (returns_after_check (5), ==, 5);
  pango_assert_cmpint (returns_after_check (-5), ==, -1);
  pango_set_log_handler (NULL, NULL);

  pango_assert_true (strstr (str->str, "2:warn 1;1:msg;3:") == str->str);
  pango_assert_nonnull (strstr (str->str, "assertion 'x > 0' failed"));
  pb_string_free (str, true);
}

int
main (int argc, char *argv[])
{
  setlocale (LC_ALL, "");
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/base/memory", test_memory);
  pango_test_add_func ("/base/strings", test_strings);
  pango_test_add_func ("/base/numbers", test_numbers);
  pango_test_add_func ("/base/string", test_string);
  pango_test_add_func ("/base/arrays", test_arrays);
  pango_test_add_func ("/base/hash-table", test_hash_table);
  pango_test_add_func ("/base/lists", test_lists);
  pango_test_add_func ("/base/quarks", test_quarks);
  pango_test_add_func ("/base/errors", test_errors);
  pango_test_add_func ("/base/utf8", test_utf8);
  pango_test_add_func ("/base/misc", test_misc);
  pango_test_add_func ("/base/logging", test_logging);

  return pango_test_run ();
}
