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


/* Write a buffer to a new temporary file. The caller owns the name. */
static char *
write_tmp (const char *text, size_t len, PangoError **error)
{
  char *name = NULL;
  int fd = pango_test_open_tmp (&name, error);

  if (fd < 0)
    return NULL;

  if (write (fd, text, len) != (ssize_t) len)
    {
      close (fd);
      pb_set_error (error, PANGO_ERROR_DOMAIN_FILE, PANGO_FILE_ERROR_FAILED,
                    "Could not write data to temporary file '%s'", name);
      unlink (name);
      pb_free (name);
      return NULL;
    }
  close (fd);

  return name;
}

char *
diff_with_file (const char  *file,
                char        *text,
                ptrdiff_t    len,
                PangoError **error)
{
#ifdef _WIN32
  const char *command[] = { "diff", "-u", "-i", "--strip-trailing-cr", file, NULL, NULL };
  const int tmp_file_idx = 5;
#else
  const char *command[] = { "diff", "-u", "-i", file, NULL, NULL };
  const int tmp_file_idx = 4;
#endif
  char *diff, *tmpfile;

  if (len < 0)
    len = strlen (text);

  tmpfile = write_tmp (text, (size_t) len, error);
  if (!tmpfile)
    return NULL;

  command[tmp_file_idx] = tmpfile;
  diff = pango_test_run_command (command, error);

  unlink (tmpfile);
  pb_free (tmpfile);

  return diff;
}

char *
diff_bytes (hb_blob_t   *b1,
            hb_blob_t   *b2,
            PangoError **error)
{
  const char *command[] = { "diff", "-u", "-i", NULL, NULL, NULL };
  char *diff = NULL, *tmpfile, *tmpfile2;
  unsigned int len;
  const char *text;

  text = hb_blob_get_data (b1, &len);
  tmpfile = write_tmp (text, len, error);
  if (!tmpfile)
    return NULL;

  text = hb_blob_get_data (b2, &len);
  tmpfile2 = write_tmp (text, len, error);
  if (!tmpfile2)
    {
      unlink (tmpfile);
      pb_free (tmpfile);
      return NULL;
    }

  command[3] = tmpfile;
  command[4] = tmpfile2;
  diff = pango_test_run_command (command, error);

  unlink (tmpfile);
  pb_free (tmpfile);
  unlink (tmpfile2);
  pb_free (tmpfile2);

  return diff;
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

