/* Tests for the markup parser. The parser is compiled into this test. The
 * test parses many inputs in chunks of different sizes and checks a hash of
 * the events, the positions and the failures. The hashes come from
 * GMarkupParseContext of GLib 2.90: the parser must report the same.
 */

#include "pango-test.h"

#include "pango-markup-parser-private.h"

typedef struct
{
  PbString *log;
} Log;

/* The log has one line for each event. */

static void
pb_start (PbMarkupParseContext *ctx, const char *name, const char **names,
          const char **values, void *data, PangoError **error)
{
  Log *l = data;
  int line, chars;

  pb_markup_parse_context_get_position (ctx, &line, &chars);
  pb_string_append_printf (l->log, "start %s", name);
  for (int i = 0; names[i]; i++)
    pb_string_append_printf (l->log, " %s=[%s]", names[i], values[i]);
  pb_string_append_printf (l->log, " @%d:%d\n", line, chars);
}

static void
pb_end (PbMarkupParseContext *ctx, const char *name, void *data, PangoError **error)
{
  Log *l = data;
  int line, chars;

  pb_markup_parse_context_get_position (ctx, &line, &chars);
  pb_string_append_printf (l->log, "end %s @%d:%d\n", name, line, chars);
}

static void
pb_text (PbMarkupParseContext *ctx, const char *text, size_t len, void *data, PangoError **error)
{
  Log *l = data;

  pango_assert_cmpuint (strlen (text), ==, len);
  pb_string_append_printf (l->log, "text [%s]\n", text);
}

static const PbMarkupCallbacks pb_callbacks = { pb_start, pb_end, pb_text };

/* Parse in chunks of the given size (0 means in one piece). Return true if all was accepted. */

static bool
run_pb (const char *input, size_t chunk, PbString *out)
{
  Log l = { out };
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  PangoError *error = NULL;
  size_t len = strlen (input);
  bool ok = true;

  if (chunk == 0)
    chunk = len ? len : 1;
  for (size_t i = 0; i < len && ok; i += chunk)
    ok = pb_markup_parse_context_parse (ctx, input + i, PB_MIN (chunk, len - i), &error);
  if (ok)
    ok = pb_markup_parse_context_end_parse (ctx, &error);
  if (!ok)
    {
      pango_assert_nonnull (error);
      pb_string_append (out, "error\n");
      pb_clear_error (&error);
    }
  pb_markup_parse_context_free (ctx);

  return ok;
}

/* FNV-1a, 64 bit. */
static uint64_t
hash_log (uint64_t h, const char *s)
{
  for (; *s; s++)
    {
      h ^= (unsigned char) *s;
      h *= 0x100000001b3ULL;
    }

  return h;
}

static void
compare (const char *input, uint64_t expected)
{
  size_t chunks[] = { 0, 1, 2, 3, 7 };
  uint64_t h = 0xcbf29ce484222325ULL;

  for (unsigned int i = 0; i < PB_N_ELEMENTS (chunks); i++)
    {
      PbString *a = pb_string_new (NULL);
      bool ok = run_pb (input, chunks[i], a);

      h = hash_log (h, a->str);
      h ^= ok;
      h *= 0x100000001b3ULL;
      pb_string_free (a, true);
    }

  if (h != expected)
    pb_error ("Different result for %s: 0x%016llxULL", input, (unsigned long long) h);
}

static void
test_valid (void)
{
  static const struct { const char *input; uint64_t hash; } inputs[] = {
    { "<a/>", 0xaf218195a54c4efcULL },
    { "<a></a>", 0x952e1a47522a7296ULL },
    { "<a>text</a>", 0xe210ad8561ff75f6ULL },
    { "<a>one<b>two</b>three</a>", 0x3975a99163d23462ULL },
    { "<a x=\"1\" y='2'>t</a>", 0x3748dc4996f6cac0ULL },
    { "<a x = \"1\"   y\n=\n'2'/>", 0x2fd42cd56e56036aULL },
    { "<a x=\"a&amp;b &lt;&gt; &quot;&apos;\">&amp;&lt;&gt;&quot;&apos;</a>", 0xf904ff2f7cb3f68cULL },
    { "<a>&#65;&#x42;&#x1F600;</a>", 0x1a735ad40ba9c2b8ULL },
    { "  <a>x</a>  \n", 0xcd3b1b2843af233eULL },
    { "<?xml version=\"1.0\"?><a>x</a>", 0x670f5431ee64bac0ULL },
    { "<!-- comment --><a>x<!-- inner -->y</a>", 0x1985bcc4aa89c288ULL },
    { "<!DOCTYPE a><a/>", 0xcff6afab9e4d8fb6ULL },
    { "<a><![CDATA[ <ignored> ]]>x</a>", 0x1d8682bda6f1bfbaULL },
    { "<a>\n  <b>\n    text\n  </b>\n</a>", 0x3832a80f86d06fc9ULL },
    { "<a x=\"\xc3\xa9\xe2\x82\xac\">\xf0\x9f\x98\x80</a>", 0xf5723bc8526ae0a7ULL },
    { "<a x=\"b > c\">y</a>", 0x72564ef8ad178244ULL },
    { "<a><b/><c/><d/></a>", 0x4c9bf78b756dd3cbULL },
    { "<a-b.c_d:e>x</a-b.c_d:e>", 0x068c5b698c46ef7cULL },
    { "<a>x</a >", 0x6f5872feb459330bULL },
    { "<a x=\"1\"y=\"2\"/>", 0xccaa4ef153cc1dc0ULL },
    { "<a b=\"1\" b=\"2\"/>", 0x7013a1d8448c4a89ULL },
    { "<markup><span foreground=\"red\">hi</span> there</markup>", 0x256c10216906af9bULL },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (inputs); i++)
    compare (inputs[i].input, inputs[i].hash);
}

static void
test_invalid (void)
{
  static const struct { const char *input; uint64_t hash; } inputs[] = {
    { "", 0x20975d51934ad6bbULL },
    { "   ", 0x20975d51934ad6bbULL },
    { "text", 0x20975d51934ad6bbULL },
    { "<a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a><b></a>", 0xbe8c34931033d707ULL },
    { "</a>", 0x20975d51934ad6bbULL },
    { "<a></b>", 0x3a7b3c19b1a81a20ULL },
    { "<a/>x", 0xb17f6f936df53297ULL },
    { "<a/><b/>", 0xbacf8e00672e7d12ULL },
    { "<a", 0x20975d51934ad6bbULL },
    { "<a x", 0x20975d51934ad6bbULL },
    { "<a x=", 0x20975d51934ad6bbULL },
    { "<a x=\"", 0x20975d51934ad6bbULL },
    { "<a x=\"1", 0x20975d51934ad6bbULL },
    { "<a x=1/>", 0x20975d51934ad6bbULL },
    { "<a x/>", 0x20975d51934ad6bbULL },
    { "<a><", 0x3a7b3c19b1a81a20ULL },
    { "<>", 0x20975d51934ad6bbULL },
    { "< a/>", 0x20975d51934ad6bbULL },
    { "<1a/>", 0x20975d51934ad6bbULL },
    { "<a>&</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&foo;</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&;</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&#;</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&#0;</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&#xFFFFFFFF;</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>&#12</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a x=\"&bogus;\"/>", 0x20975d51934ad6bbULL },
    { "<a>\xff</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a>\xc3</a>", 0x5a9d51b5cafdf7d7ULL },
    { "<a x=\"\xc3\"/>", 0x20975d51934ad6bbULL },
    { "<a><!-- unfinished", 0x3a7b3c19b1a81a20ULL },
    { "<a></a", 0x3a7b3c19b1a81a20ULL },
    { "<a x=\"1\"y/>z", 0x20975d51934ad6bbULL },
    { "<a>\n\n  <b>\n</c>", 0x211cee453ac8c53aULL },
  };

  for (unsigned int i = 0; i < PB_N_ELEMENTS (inputs); i++)
    compare (inputs[i].input, inputs[i].hash);
}

static void
test_positions (void)
{
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, NULL, NULL);
  int line, chars;

  /* The callbacks get a Log. Use none here: only the position is of interest. */
  pb_markup_parse_context_get_position (ctx, &line, &chars);
  pango_assert_cmpint (line, ==, 1);
  pango_assert_cmpint (chars, ==, 1);
  pb_markup_parse_context_free (ctx);
}

static void
test_error_position (void)
{
  /* Pango reports "line 1 char 25" for an error in the start tag of this
   * text after <markup> has been fed. The position is after the '>'.
   */
  PbString *out = pb_string_new (NULL);
  Log l = { out };
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  PangoError *error = NULL;
  int line, chars;

  pango_assert_true (pb_markup_parse_context_parse (ctx, "<markup>", -1, &error));
  pango_assert_true (pb_markup_parse_context_parse (ctx, "<span foo=\"bar\">", -1, &error));
  pb_markup_parse_context_get_position (ctx, &line, &chars);
  pango_assert_cmpint (line, ==, 1);
  pango_assert_cmpint (chars, ==, 25);
  pb_markup_parse_context_free (ctx);
  pb_string_free (out, true);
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

  pango_assert_false (pb_markup_parse_context_parse (ctx, "<boo>", -1, &error));
  pango_assert_nonnull (error);
  pango_assert_cmpstr (error->message, ==, "Unknown tag 'boo'");
  pango_assert_true (pb_error_matches (error, PANGO_ERROR_DOMAIN_MARKUP, PANGO_MARKUP_ERROR_UNKNOWN_ELEMENT));
  pb_clear_error (&error);
  pango_assert_cmpint (destroyed, ==, 0);
  pb_markup_parse_context_free (ctx);
  pango_assert_cmpint (destroyed, ==, 1);
}

static void
test_error_messages (void)
{
  PbMarkupParseContext *ctx = pb_markup_parse_context_new (&pb_callbacks, NULL, NULL);
  PangoError *error = NULL;
  Log l = { pb_string_new (NULL) };

  pb_markup_parse_context_free (ctx);
  ctx = pb_markup_parse_context_new (&pb_callbacks, &l, NULL);
  pango_assert_false (pb_markup_parse_context_parse (ctx, "<a></b>", -1, &error));
  pango_assert_cmpstr (error->message, ==,
                   "Error on line 1 char 8: Element \xe2\x80\x9c" "b\xe2\x80\x9d was closed, but the currently open element is \xe2\x80\x9c" "a\xe2\x80\x9d");
  pb_clear_error (&error);
  pb_markup_parse_context_free (ctx);
  pb_string_free (l.log, true);
}

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/markup-parser/valid", test_valid);
  pango_test_add_func ("/markup-parser/invalid", test_invalid);
  pango_test_add_func ("/markup-parser/positions", test_positions);
  pango_test_add_func ("/markup-parser/error-position", test_error_position);
  pango_test_add_func ("/markup-parser/callback-error", test_callback_error);
  pango_test_add_func ("/markup-parser/error-messages", test_error_messages);

  return pango_test_run ();
}
