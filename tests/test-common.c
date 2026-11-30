/* Pango
 * test-common.c: Common test code
 *
 * Copyright (C) 2014 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include "pango-test.h"
#include <stdlib.h>
#include <string.h>

#include <locale.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include <pango/pangocairo.h>

#ifdef _WIN32
#include <pango/pangowin32.h>
#endif

#ifdef HAVE_FREETYPE
#include <pango/pangoft2.h>
#include <pango/pangocairo-fc.h>
#endif

#include "test-common.h"
#include "script-nicks.h"


/* Compare two texts line by line, like "diff -i". Return an empty string if
 * they are the same. Otherwise return a list of the lines that are
 * different (at most 40). The tests do not start the diff program: some
 * systems (wasm, the iOS simulator, Windows) do not have it. */
static char *
compare_text (const char *a, size_t alen,
              const char *b, size_t blen)
{
  PbString *out = pb_string_new (NULL);
  const char *pa = a, *pb = b;
  const char *ea = a + alen, *eb = b + blen;
  int line = 1, shown = 0;
  bool different = false;

  while (pa < ea || pb < eb)
    {
      const char *na = pa, *nb = pb;
      size_t la, lb;
      bool end_a = (pa >= ea), end_b = (pb >= eb);
      bool nl_a = false, nl_b = false;
      bool same;

      while (na < ea && *na != '\n')
        na++;
      while (nb < eb && *nb != '\n')
        nb++;
      nl_a = (na < ea);
      nl_b = (nb < eb);
      la = (size_t) (na - pa);
      lb = (size_t) (nb - pb);
#ifdef _WIN32
      if (la > 0 && pa[la - 1] == '\r')
        la--;
      if (lb > 0 && pb[lb - 1] == '\r')
        lb--;
#endif
      same = (end_a == end_b) && (nl_a == nl_b) && la == lb;
      for (size_t i = 0; same && i < la; i++)
        {
          char ca = pa[i], cb = pb[i];

          if (ca >= 'A' && ca <= 'Z')
            ca = (char) (ca - 'A' + 'a');
          if (cb >= 'A' && cb <= 'Z')
            cb = (char) (cb - 'A' + 'a');
          same = (ca == cb);
        }

      if (!same)
        {
          if (!different)
            pb_string_append (out, "--- expected\n+++ actual\n");
          different = true;
          if (shown++ < 40)
            {
              pb_string_append_printf (out, "@@ line %d @@\n", line);
              if (!end_a)
                pb_string_append_printf (out, "-%.*s%s\n", (int) la, pa,
                                         nl_a ? "" : "\n\\ No newline at end of file");
              if (!end_b)
                pb_string_append_printf (out, "+%.*s%s\n", (int) lb, pb,
                                         nl_b ? "" : "\n\\ No newline at end of file");
            }
        }

      pa = nl_a ? na + 1 : ea;
      pb = nl_b ? nb + 1 : eb;
      line++;
    }

  if (shown > 40)
    pb_string_append_printf (out, "... and %d more lines\n", shown - 40);

  return pb_string_free (out, false);
}

char *
diff_with_file (const char  *file,
                char        *text,
                ptrdiff_t    len,
                PangoError **error)
{
  char *contents = NULL;
  size_t length = 0;
  char *diff;

  if (len < 0)
    len = (ptrdiff_t) strlen (text);

  if (!pango_test_get_file_contents (file, &contents, &length, NULL))
    {
      /* Not the code NOENT: the callers use it for "no diff program". */
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED,
                    "Could not read the reference file '%s'", file);
      return NULL;
    }

  diff = compare_text (contents, length, text, (size_t) len);
  pb_free (contents);

  return diff;
}

char *
diff_bytes (hb_blob_t   *b1,
            hb_blob_t   *b2,
            PangoError **error)
{
  unsigned int len1, len2;
  const char *text1 = hb_blob_get_data (b1, &len1);
  const char *text2 = hb_blob_get_data (b2, &len2);

  return compare_text (text1, len1, text2, len2);
}

bool
file_has_prefix (const char  *filename,
                 const char  *str,
                 PangoError     **error)
{
  char *contents;
  size_t len;
  bool ret;

  if (!pango_test_get_file_contents (filename, &contents, &len, error))
    return false;

  ret = pb_str_has_prefix (contents, str);

  pb_free (contents);

  return ret;
}

void
print_attribute (PangoAttribute *attr, PbString *string)
{
  PangoAttrList *l = pango_attr_list_new ();
  char *s;

  pango_attr_list_insert (l, pango_attribute_copy (attr));
  s = pango_attr_list_to_string (l);
  pb_string_append (string, s);
  pb_free (s);
  pango_attr_list_unref (l);
}

void
print_attr_list (PangoAttrList *attrs, PbString *string)
{
  PangoAttrIterator *iter;

  if (!attrs)
    return;

  iter = pango_attr_list_get_iterator (attrs);
  do {
    int start, end;
    PangoSList *list, *l;

    pango_attr_iterator_range (iter, &start, &end);
    pb_string_append_printf (string, "range %d %d\n", start, end);
    list = pango_attr_iterator_get_attrs (iter);
    for (l = list; l; l = l->next)
      {
        PangoAttribute *attr = l->data;
        print_attribute (attr, string);
        pb_string_append (string, "\n");
      }
    pango_slist_free_full (list, (PangoDestroyNotify)pango_attribute_destroy);
  } while (pango_attr_iterator_next (iter));

  pango_attr_iterator_destroy (iter);
}

void
print_attributes (PangoSList *attrs, PbString *string)
{
  PangoSList *l;

  for (l = attrs; l; l = l->next)
    {
      PangoAttribute *attr = l->data;

      print_attribute (attr, string);
      pb_string_append (string, "\n");
    }
}

const char *
get_script_name (PbUnicodeScript s)
{
  return script_nicks[s];
}

/* Create a fontmap that will return our included Cantarell-VF.otf
 * for "Cantarell"
 *
 * FIXME: Make this work for macOS
 */
PangoFontMap *
get_font_map_with_cantarell (void)
{
  PangoFontMap *fontmap;
  PangoError *error = NULL;
  char *path;

  fontmap = pango_cairo_font_map_new ();

  /* FIXME: the coretext backend doesn't implement add_font_file */
  if (strcmp (pango_type_name (pango_object_get_type_of (fontmap)), "PangoCairoCoreTextFontMap") != 0)
    {
      path = pango_test_build_filename (PANGO_TEST_DIST, "fonts", "Cantarell-VF.otf", NULL);
      if (pango_test_verbose ())
        pango_test_message ("adding %s to font map", path);
      pango_font_map_add_font_file (fontmap, path, &error);
      pango_assert_no_error (error);
      pb_free (path);
    }

  pango_assert_true (pango_cairo_font_map_get_resolution (PANGO_CAIRO_FONT_MAP (fontmap)) == 96.0);

  return fontmap;
}

