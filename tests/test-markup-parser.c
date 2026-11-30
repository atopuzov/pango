/* Tests for the markup parser. The parser is compiled into this test. The
 * test compares it with GMarkupParseContext: both must report the same
 * events, the same positions, and the same failures.
 */

#include <glib.h>

#include "pango-markup-parser-private.h"

typedef struct
{
  GString *log;
} Log;

/* The log has one line for each event. */

static void
pb_start (PbMarkupParseContext *ctx, const char *name, const char **names,
          const char **values, void *data, PangoError **error)
{
  Log *l = data;
  int line, chars;

  pb_markup_parse_context_get_position (ctx, &line, &chars);
  g_string_append_printf (l->log, "start %s", name);
  for (int i = 0; names[i]; i++)
    g_string_append_printf (l->log, " %s=[%s]", names[i], values[i]);
  g_string_append_printf (l->log, " @%d:%d\n", line, chars);
}

static void
pb_end (PbMarkupParseContext *ctx, const char *name, void *data, PangoError **error)
{
  Log *l = data;
  int line, chars;

  pb_markup_parse_context_get_position (ctx, &line, &chars);
  g_string_append_printf (l->log, "end %s @%d:%d\n", name, line, chars);
}

static void
pb_text (PbMarkupParseContext *ctx, const char *text, size_t len, void *data, PangoError **error)
{
  Log *l = data;

  g_assert_cmpuint (strlen (text), ==, len);
  g_string_append_printf (l->log, "text [%s]\n", text);
}

static const PbMarkupCallbacks pb_callbacks = { pb_start, pb_end, pb_text };

static void
g_start (GMarkupParseContext *ctx, const char *name, const char **names,
         const char **values, gpointer data, GError **error)
{
  Log *l = data;
  gint line, chars;

  g_markup_parse_context_get_position (ctx, &line, &chars);
  g_string_append_printf (l->log, "start %s", name);
  for (int i = 0; names[i]; i++)
    g_string_append_printf (l->log, " %s=[%s]", names[i], values[i]);
  g_string_append_printf (l->log, " @%d:%d\n", line, chars);
}

static void
g_end (GMarkupParseContext *ctx, const char *name, gpointer data, GError **error)
{
  Log *l = data;
  gint line, chars;

  g_markup_parse_context_get_position (ctx, &line, &chars);
  g_string_append_printf (l->log, "end %s @%d:%d\n", name, line, chars);
}

static void
g_text (GMarkupParseContext *ctx, const char *text, gsize len, gpointer data, GError **error)
{
  Log *l = data;

  g_string_append_printf (l->log, "text [%s]\n", text);
}

static const GMarkupParser g_callbacks = { g_start, g_end, g_text, NULL, NULL };

/* Parse in chunks of the given size (0 means in one piece). Return TRUE if all was accepted. */

static gboolean
run_pb (const char *input, size_t chunk, GString *out)
{
  Log l = { out };
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  PangoError *error = NULL;
  size_t len = strlen (input);
  gboolean ok = TRUE;

  if (chunk == 0)
    chunk = len ? len : 1;
  for (size_t i = 0; i < len && ok; i += chunk)
    ok = pb_markup_parse_context_parse (ctx, input + i, MIN (chunk, len - i), &error);
  if (ok)
    ok = pb_markup_parse_context_end_parse (ctx, &error);
  if (!ok)
    {
      g_assert_nonnull (error);
      g_string_append (out, "error\n");
      pb_clear_error (&error);
    }
  pb_markup_parse_context_free (ctx);

  return ok;
}

static gboolean
run_g (const char *input, size_t chunk, GString *out)
{
  Log l = { out };
  GMarkupParseContext *ctx = g_markup_parse_context_new (&g_callbacks, 0, &l, NULL);
  GError *error = NULL;
  size_t len = strlen (input);
  gboolean ok = TRUE;

  if (chunk == 0)
    chunk = len ? len : 1;
  for (size_t i = 0; i < len && ok; i += chunk)
    ok = g_markup_parse_context_parse (ctx, input + i, MIN (chunk, len - i), &error);
  if (ok)
    ok = g_markup_parse_context_end_parse (ctx, &error);
  if (!ok)
    {
      g_assert_nonnull (error);
      g_string_append (out, "error\n");
      g_clear_error (&error);
    }
  g_markup_parse_context_free (ctx);

  return ok;
}

static void
compare (const char *input)
{
  size_t chunks[] = { 0, 1, 2, 3, 7 };

  for (guint i = 0; i < G_N_ELEMENTS (chunks); i++)
    {
      GString *a = g_string_new (NULL);
      GString *b = g_string_new (NULL);
      gboolean ok_a = run_pb (input, chunks[i], a);
      gboolean ok_b = run_g (input, chunks[i], b);

      if (strcmp (a->str, b->str) != 0 || ok_a != ok_b)
        g_error ("Different results for %s (chunk size %zu):\n--- ours\n%s--- GLib\n%s",
                 input, chunks[i], a->str, b->str);
      g_string_free (a, TRUE);
      g_string_free (b, TRUE);
    }
}

static void
test_valid (void)
{
  static const char *inputs[] = {
    "<a/>",
    "<a></a>",
    "<a>text</a>",
    "<a>one<b>two</b>three</a>",
    "<a x=\"1\" y='2'>t</a>",
    "<a x = \"1\"   y\n=\n'2'/>",
    "<a x=\"a&amp;b &lt;&gt; &quot;&apos;\">&amp;&lt;&gt;&quot;&apos;</a>",
    "<a>&#65;&#x42;&#x1F600;</a>",
    "  <a>x</a>  \n",
    "<?xml version=\"1.0\"?><a>x</a>",
    "<!-- comment --><a>x<!-- inner -->y</a>",
    "<!DOCTYPE a><a/>",
    "<a><![CDATA[ <ignored> ]]>x</a>",
    "<a>\n  <b>\n    text\n  </b>\n</a>",
    "<a x=\"\xc3\xa9\xe2\x82\xac\">\xf0\x9f\x98\x80</a>",
    "<a x=\"b > c\">y</a>",
    "<a><b/><c/><d/></a>",
    "<a-b.c_d:e>x</a-b.c_d:e>",
    "<a>x</a >",
    "<a x=\"1\"y=\"2\"/>",
    "<a b=\"1\" b=\"2\"/>",
    "<markup><span foreground=\"red\">hi</span> there</markup>",
  };

  for (guint i = 0; i < G_N_ELEMENTS (inputs); i++)
    compare (inputs[i]);
}

static void
test_invalid (void)
{
  static const char *inputs[] = {
    "",
    "   ",
    "text",
    "<a>",
    "<a><b></a>",
    "</a>",
    "<a></b>",
    "<a/>x",
    "<a/><b/>",
    "<a",
    "<a x",
    "<a x=",
    "<a x=\"",
    "<a x=\"1",
    "<a x=1/>",
    "<a x/>",
    "<a><",
    "<>",
    "< a/>",
    "<1a/>",
    "<a>&</a>",
    "<a>&foo;</a>",
    "<a>&;</a>",
    "<a>&#;</a>",
    "<a>&#0;</a>",
    "<a>&#xFFFFFFFF;</a>",
    "<a>&#12</a>",
    "<a x=\"&bogus;\"/>",
    "<a>\xff</a>",
    "<a>\xc3</a>",
    "<a x=\"\xc3\"/>",
    "<a><!-- unfinished",
    "<a></a",
    "<a x=\"1\"y/>z",
    "<a>\n\n  <b>\n</c>",
  };

  for (guint i = 0; i < G_N_ELEMENTS (inputs); i++)
    compare (inputs[i]);
}

static void
test_positions (void)
{
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, NULL, NULL);
  int line, chars;

  /* The callbacks get a Log. Use none here: only the position is of interest. */
  pb_markup_parse_context_get_position (ctx, &line, &chars);
  g_assert_cmpint (line, ==, 1);
  g_assert_cmpint (chars, ==, 1);
  pb_markup_parse_context_free (ctx);
}

static void
test_error_position (void)
{
  /* Pango reports "line 1 char 25" for an error in the start tag of this
   * text after <markup> has been fed. The position is after the '>'.
   */
  GString *out = g_string_new (NULL);
  Log l = { out };
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  PangoError *error = NULL;
  int line, chars;

  g_assert_true (pb_markup_parse_context_parse (ctx, "<markup>", -1, &error));
  g_assert_true (pb_markup_parse_context_parse (ctx, "<span foo=\"bar\">", -1, &error));
  pb_markup_parse_context_get_position (ctx, &line, &chars);
  g_assert_cmpint (line, ==, 1);
  g_assert_cmpint (chars, ==, 25);
  pb_markup_parse_context_free (ctx);
  g_string_free (out, TRUE);
}

static void
user_data_destroyed (void *data)
{
  (*(int *) data)++;
}

static void
fail_in_start (PbMarkupParseContext *ctx, const char *name, const char **names,
               const char **values, void *data, PangoError **error)
{
  pb_set_error (error, PANGO_ERROR_DOMAIN_MARKUP, PANGO_MARKUP_ERROR_UNKNOWN_ELEMENT,
                "Unknown tag '%s'", name);
}

static void
test_callback_error (void)
{
  PbMarkupCallbacks callbacks = { fail_in_start, NULL, NULL };
  int destroyed = 0;
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&callbacks, &destroyed, user_data_destroyed);
  PangoError *error = NULL;

  g_assert_false (pb_markup_parse_context_parse (ctx, "<boo>", -1, &error));
  g_assert_nonnull (error);
  g_assert_cmpstr (error->message, ==, "Unknown tag 'boo'");
  g_assert_true (pb_error_matches (error, PANGO_ERROR_DOMAIN_MARKUP, PANGO_MARKUP_ERROR_UNKNOWN_ELEMENT));
  pb_clear_error (&error);
  g_assert_cmpint (destroyed, ==, 0);
  pb_markup_parse_context_free (ctx);
  g_assert_cmpint (destroyed, ==, 1);
}

static void
test_error_messages (void)
{
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, NULL, NULL);
  PangoError *error = NULL;
  Log l = { g_string_new (NULL) };

  pb_markup_parse_context_free (ctx);
  ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  g_assert_false (pb_markup_parse_context_parse (ctx, "<a></b>", -1, &error));
  g_assert_cmpstr (error->message, ==,
                   "Error on line 1 char 8: Element \xe2\x80\x9c" "b\xe2\x80\x9d was closed, but the currently open element is \xe2\x80\x9c" "a\xe2\x80\x9d");
  pb_clear_error (&error);
  pb_markup_parse_context_free (ctx);
  g_string_free (l.log, TRUE);
}

int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/markup-parser/valid", test_valid);
  g_test_add_func ("/markup-parser/invalid", test_invalid);
  g_test_add_func ("/markup-parser/positions", test_positions);
  g_test_add_func ("/markup-parser/error-position", test_error_position);
  g_test_add_func ("/markup-parser/callback-error", test_callback_error);
  g_test_add_func ("/markup-parser/error-messages", test_error_messages);

  return g_test_run ();
}
