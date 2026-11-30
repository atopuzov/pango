/* Pango
 * pango-markup-parser.c: A parser for the markup language of Pango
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

#include "pango-markup-parser-private.h"
#include "pango-unicode-private.h"

typedef enum
{
  STATE_START,        /* outside of all elements: only white space may be here */
  STATE_TEXT,         /* inside an element, collecting text up to the next '<' */
  STATE_TAG,          /* collecting a tag, from after the '<' up to the '>' */
  STATE_ERROR
} State;

struct _PangoMarkupParser
{
  PbMarkupCallbacks parser;
  void           *user_data;
  PbDestroyNotify user_data_dnotify;

  State           state;
  bool            parsing;

  int             line;
  int             chars;

  PbString       *text;       /* raw text, or raw tag */
  char            quote;      /* the open quote in a tag, or 0 */
  PbPtrArray     *tag_stack;  /* names of the open elements */
  bool            seen_root;
};

#define MAX_ATTRIBUTES 1024

static bool
xml_isspace (char c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static void
set_parse_error (PbMarkupParseContext  *context,
                 PangoError           **error,
                 int                    code,
                 const char            *format,
                 ...) PB_PRINTF (4, 5);

static void
set_parse_error (PbMarkupParseContext  *context,
                 PangoError           **error,
                 int                    code,
                 const char            *format,
                 ...)
{
  va_list args;
  char *s;

  va_start (args, format);
  s = pb_strdup_vprintf (format, args);
  va_end (args);

  pb_set_error (error, PANGO_ERROR_DOMAIN_MARKUP, code,
                "Error on line %d char %d: %s", context->line, context->chars, s);
  pb_free (s);

  context->state = STATE_ERROR;
}

PbMarkupParseContext *
pb_markup_parse_context_new (const PbMarkupCallbacks *parser,
                             void                 *user_data,
                             PbDestroyNotify       user_data_dnotify)
{
  PbMarkupParseContext *context;

  pb_return_val_if_fail (parser != NULL, NULL);

  context = pb_new0 (PbMarkupParseContext, 1);
  context->parser = *parser;
  context->user_data = user_data;
  context->user_data_dnotify = user_data_dnotify;
  context->state = STATE_START;
  context->line = 1;
  context->chars = 1;
  context->text = pb_string_new (NULL);
  context->tag_stack = pb_ptr_array_new_with_free_func (pb_free);

  return context;
}

void
pb_markup_parse_context_free (PbMarkupParseContext *context)
{
  pb_return_if_fail (context != NULL);
  pb_return_if_fail (!context->parsing);

  pb_string_free (context->text, true);
  pb_ptr_array_unref (context->tag_stack);
  if (context->user_data_dnotify)
    context->user_data_dnotify (context->user_data);
  pb_free (context);
}

void *
pb_markup_parse_context_get_user_data (PbMarkupParseContext *context)
{
  return context->user_data;
}

void
pb_markup_parse_context_get_position (PbMarkupParseContext *context,
                                      int                  *line_number,
                                      int                  *char_number)
{
  pb_return_if_fail (context != NULL);

  if (line_number)
    *line_number = context->line;
  if (char_number)
    *char_number = context->chars;
}

static const char *
current_element (PbMarkupParseContext *context)
{
  return context->tag_stack->len > 0
         ? pb_ptr_array_index (context->tag_stack, context->tag_stack->len - 1)
         : NULL;
}

/* Names. */

static bool
is_name_end_char (char c)
{
  return c == '/' || c == '>' || c == '=' || c == '<' || c == '"' || c == '\'' || c == '&' || c == ';' ||
         c == '?' || c == '!' || c == '(' || c == ')' || c == '*' || c == '+' || c == ',' || c == '@' ||
         c == '[' || c == ']' || c == '^' || c == '`' || c == '{' || c == '|' || c == '}' || c == '~';
}

static bool
name_validate (PbMarkupParseContext  *context,
               const char            *name,
               PangoError           **error)
{
  const char *p = name;

  if (!pb_utf8_validate (name, -1, NULL))
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_BAD_UTF8,
                       "Invalid UTF-8 encoded text in name \xe2\x80\x94 not valid \xe2\x80\x9c%s\xe2\x80\x9d", name);
      return false;
    }

  if (!(pb_ascii_isalpha (*p) ||
        (!is_name_end_char (*p) &&
         (*p == '_' || *p == ':' || pb_unichar_isalpha (pb_utf8_get_char (p))))))
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "\xe2\x80\x9c%s\xe2\x80\x9d is not a valid name", name);
      return false;
    }

  for (p = pb_utf8_next_char (name); *p != '\0'; p = pb_utf8_next_char (p))
    {
      if (!(pb_ascii_isalnum (*p) ||
            (!is_name_end_char (*p) &&
             (*p == '.' || *p == '-' || *p == '_' || *p == ':' ||
              pb_unichar_isalpha (pb_utf8_get_char (p))))))
        {
          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "\xe2\x80\x9c%s\xe2\x80\x9d is not a valid name: \xe2\x80\x9c%c\xe2\x80\x9d", name, *p);
          return false;
        }
    }

  return true;
}

/* Entities. Replace the entities in str. Return false for an error. */

static bool
unescape (PbMarkupParseContext  *context,
          PbString              *str,
          PangoError           **error)
{
  char *from, *to;
  char *end = str->str + str->len;

  from = memchr (str->str, '&', str->len);
  if (!from)
    return true;

  to = from;
  while (from < end)
    {
      if (*from != '&')
        {
          *to++ = *from++;
          continue;
        }

      from++;
      if (from < end && *from == '#')
        {
          bool is_hex = false;
          uint32_t l = 0;
          char *s;

          from++;
          if (from < end && *from == 'x')
            {
              is_hex = true;
              from++;
            }

          for (s = from; s < end && *s != ';'; s++)
            {
              uint32_t digit;

              if (is_hex && pb_ascii_isxdigit (*s))
                digit = (uint32_t) pb_ascii_xdigit_value (*s);
              else if (!is_hex && pb_ascii_isdigit (*s))
                digit = (uint32_t) (*s - '0');
              else
                digit = UINT32_MAX;

              if (digit == UINT32_MAX || l > (0x10FFFF - digit) / (is_hex ? 16 : 10))
                {
                  set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                                   "Failed to parse \xe2\x80\x9c%.*s\xe2\x80\x9d, which should have been a digit "
                                   "inside a character reference (&#234; for example) \xe2\x80\x94 perhaps the "
                                   "digit is too large", (int) (end - from < 8 ? end - from : 8), from);
                  return false;
                }
              l = l * (is_hex ? 16 : 10) + digit;
            }

          if (s == end || *s != ';')
            {
              set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                               "Character reference did not end with a semicolon; most likely you used an "
                               "ampersand character without intending to start an entity \xe2\x80\x94 escape "
                               "ampersand as &amp;");
              return false;
            }

          /* The same rule as GLib: a valid character that is not U+0000. */
          if (s == from || l == 0 || l >= 0x110000 || (l & 0xFFFFF800) == 0xD800 ||
              (l >= 0xFDD0 && l <= 0xFDEF) || (l & 0xFFFE) == 0xFFFE)
            {
              set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                               "Character reference \xe2\x80\x9c%.*s\xe2\x80\x9d does not encode a permitted character",
                               (int) (s - from), from);
              return false;
            }

          to += pb_unichar_to_utf8 (l, to);
          from = s + 1;
        }
      else
        {
          char *s = from;

          while (s < end && *s != ';')
            s++;

          if (s == end)
            {
              set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                               "Entity did not end with a semicolon; most likely you used an ampersand "
                               "character without intending to start an entity \xe2\x80\x94 escape ampersand "
                               "as &amp;");
              return false;
            }

          switch (s - from)
            {
            case 0:
              set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                               "Empty entity \xe2\x80\x9c&;\xe2\x80\x9d seen; valid entities are: "
                               "&amp; &quot; &lt; &gt; &apos;");
              return false;
            case 2:
              if (strncmp (from, "lt", 2) == 0)
                {
                  *to++ = '<';
                  from = s + 1;
                  continue;
                }
              if (strncmp (from, "gt", 2) == 0)
                {
                  *to++ = '>';
                  from = s + 1;
                  continue;
                }
              break;
            case 3:
              if (strncmp (from, "amp", 3) == 0)
                {
                  *to++ = '&';
                  from = s + 1;
                  continue;
                }
              break;
            case 4:
              if (strncmp (from, "quot", 4) == 0)
                {
                  *to++ = '"';
                  from = s + 1;
                  continue;
                }
              if (strncmp (from, "apos", 4) == 0)
                {
                  *to++ = '\'';
                  from = s + 1;
                  continue;
                }
              break;
            default:
              break;
            }

          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "Entity name \xe2\x80\x9c%.*s\xe2\x80\x9d is not known",
                           (int) (s - from), from);
          return false;
        }
    }

  pb_string_truncate (str, (size_t) (to - str->str));

  return true;
}

/* Callbacks. An error in a callback ends the parse and the error is not changed. */

static bool
emit_text (PbMarkupParseContext  *context,
           PangoError           **error)
{
  PangoError *tmp_error = NULL;

  if (!unescape (context, context->text, error))
    return false;

  if (!pb_utf8_validate (context->text->str, (ptrdiff_t) context->text->len, NULL))
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_BAD_UTF8,
                       "Invalid UTF-8 encoded text in name \xe2\x80\x94 not valid \xe2\x80\x9c%s\xe2\x80\x9d",
                       context->text->str);
      return false;
    }

  if (context->parser.text)
    context->parser.text (context, context->text->str, context->text->len,
                          context->user_data, &tmp_error);

  pb_string_truncate (context->text, 0);

  if (tmp_error)
    {
      context->state = STATE_ERROR;
      pb_propagate_error (error, tmp_error);
      return false;
    }

  return true;
}

static bool
call_start (PbMarkupParseContext  *context,
            const char            *name,
            const char           **attr_names,
            const char           **attr_values,
            PangoError           **error)
{
  PangoError *tmp_error = NULL;

  if (context->parser.start_element)
    context->parser.start_element (context, name, attr_names, attr_values,
                                   context->user_data, &tmp_error);

  if (tmp_error)
    {
      context->state = STATE_ERROR;
      pb_propagate_error (error, tmp_error);
      return false;
    }

  return true;
}

static bool
call_end (PbMarkupParseContext  *context,
          PangoError           **error)
{
  PangoError *tmp_error = NULL;

  if (context->parser.end_element)
    context->parser.end_element (context, current_element (context),
                                 context->user_data, &tmp_error);

  pb_ptr_array_remove_index (context->tag_stack, context->tag_stack->len - 1);
  if (context->tag_stack->len == 0)
    context->state = STATE_START;

  if (tmp_error)
    {
      context->state = STATE_ERROR;
      pb_propagate_error (error, tmp_error);
      return false;
    }

  return true;
}

/* The tag in context->text, from after the '<' to before the '>'. */

static bool
handle_element_tag (PbMarkupParseContext  *context,
                    const char            *tag_end PB_UNUSED,
                    PangoError           **error)
{
  char *p = context->text->str;
  char *end = p + context->text->len;
  char *name;
  PbPtrArray *names = NULL, *values = NULL;
  bool empty_element = false;
  bool ok = false;
  char *name_copy;

  if (!pb_utf8_validate (p, (ptrdiff_t) context->text->len, NULL))
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_BAD_UTF8,
                       "Invalid UTF-8 encoded text in name \xe2\x80\x94 not valid \xe2\x80\x9c%s\xe2\x80\x9d", p);
      return false;
    }

  /* The empty-element mark. */
  if (end > p && end[-1] == '/')
    {
      empty_element = true;
      end--;
    }
  *end = '\0';

  name = p;
  while (p < end && !xml_isspace (*p) && !is_name_end_char (*p))
    p++;

  if (p == name)
    {
      char odd[8];
      int n = pb_unichar_to_utf8 (pb_utf8_get_char (name), odd);

      odd[n] = 0;
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "\xe2\x80\x9c%s\xe2\x80\x9d is not a valid character following a \xe2\x80\x9c<\xe2\x80\x9d "
                       "character; it may not begin an element name", odd);
      return false;
    }

  name_copy = pb_strndup (name, (size_t) (p - name));
  names = pb_ptr_array_new_with_free_func (pb_free);
  values = pb_ptr_array_new_with_free_func (pb_free);

  while (true)
    {
      char *attr_name_start, *attr_name;
      char quote;
      char *value_start;
      PbString *value;

      while (p < end && xml_isspace (*p))
        p++;
      if (p == end)
        break;

      attr_name_start = p;
      while (p < end && !xml_isspace (*p) && !is_name_end_char (*p))
        p++;

      if (p == attr_name_start)
        {
          char odd[8];
          int n = pb_unichar_to_utf8 (pb_utf8_get_char (p), odd);

          odd[n] = 0;
          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "Odd character \xe2\x80\x9c%s\xe2\x80\x9d, expected a \xe2\x80\x9c>\xe2\x80\x9d or "
                           "\xe2\x80\x9c/\xe2\x80\x9d character to end the start tag of element "
                           "\xe2\x80\x9c%s\xe2\x80\x9d, or optionally an attribute; perhaps you used an "
                           "invalid character in an attribute name", odd, name_copy);
          goto out;
        }

      if (names->len >= MAX_ATTRIBUTES)
        {
          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "Too many attributes in element \xe2\x80\x9c%s\xe2\x80\x9d", name_copy);
          goto out;
        }

      attr_name = pb_strndup (attr_name_start, (size_t) (p - attr_name_start));
      pb_ptr_array_add (names, attr_name);
      if (!name_validate (context, attr_name, error))
        goto out;

      while (p < end && xml_isspace (*p))
        p++;

      if (p == end || *p != '=')
        {
          char odd[8] = "";

          if (p < end)
            {
              int n = pb_unichar_to_utf8 (pb_utf8_get_char (p), odd);

              odd[n] = 0;
            }
          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "Odd character \xe2\x80\x9c%s\xe2\x80\x9d, expected a \xe2\x80\x9c=\xe2\x80\x9d after "
                           "attribute name \xe2\x80\x9c%s\xe2\x80\x9d of element \xe2\x80\x9c%s\xe2\x80\x9d",
                           odd, attr_name, name_copy);
          goto out;
        }
      p++;

      while (p < end && xml_isspace (*p))
        p++;

      if (p == end || (*p != '"' && *p != '\''))
        {
          char odd[8] = "";

          if (p < end)
            {
              int n = pb_unichar_to_utf8 (pb_utf8_get_char (p), odd);

              odd[n] = 0;
            }
          set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                           "Odd character \xe2\x80\x9c%s\xe2\x80\x9d, expected an open quote mark after the "
                           "equals sign when giving value for attribute \xe2\x80\x9c%s\xe2\x80\x9d of "
                           "element \xe2\x80\x9c%s\xe2\x80\x9d", odd, attr_name, name_copy);
          goto out;
        }

      quote = *p++;
      value_start = p;
      while (p < end && *p != quote)
        p++;

      /* The scanner in parse() makes sure that the quote is closed. */
      value = pb_string_new_len (value_start, p - value_start);
      p++;

      if (!unescape (context, value, error))
        {
          pb_string_free (value, true);
          goto out;
        }
      pb_ptr_array_add (values, pb_string_free (value, false));
    }

  if (!name_validate (context, name_copy, error))
    goto out;

  pb_ptr_array_add (context->tag_stack, name_copy);
  context->seen_root = true;

  {
    const char **attr_names = pb_newa (const char *, names->len + 1);
    const char **attr_values = pb_newa (const char *, names->len + 1);

    for (unsigned int i = 0; i < names->len; i++)
      {
        attr_names[i] = pb_ptr_array_index (names, i);
        attr_values[i] = pb_ptr_array_index (values, i);
      }
    attr_names[names->len] = NULL;
    attr_values[names->len] = NULL;

    name_copy = NULL; /* now owned by the stack */

    if (!call_start (context, current_element (context), attr_names, attr_values, error))
      goto out;
  }

  (void) empty_element;
  ok = true;

out:
  pb_free (name_copy);
  pb_ptr_array_unref (names);
  pb_ptr_array_unref (values);

  return ok;
}

static bool
handle_close_tag (PbMarkupParseContext  *context,
                  PangoError           **error)
{
  /* context->text holds "/name" with optional white space after the name */
  char *p = context->text->str + 1;
  char *end = context->text->str + context->text->len;
  char *name = p;
  char *name_copy;

  while (p < end && !xml_isspace (*p) && !is_name_end_char (*p))
    p++;

  if (p == name)
    {
      char odd[8] = "";

      if (p < end)
        {
          int n = pb_unichar_to_utf8 (pb_utf8_get_char (p), odd);

          odd[n] = 0;
        }
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "\xe2\x80\x9c%s\xe2\x80\x9d is not a valid character following the characters "
                       "\xe2\x80\x9c</\xe2\x80\x9d; \xe2\x80\x9c%s\xe2\x80\x9d may not begin an element name",
                       odd, odd);
      return false;
    }

  name_copy = pb_strndup (name, (size_t) (p - name));

  while (p < end && xml_isspace (*p))
    p++;

  if (p < end)
    {
      char odd[8];
      int n = pb_unichar_to_utf8 (pb_utf8_get_char (p), odd);

      odd[n] = 0;
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "\xe2\x80\x9c%s\xe2\x80\x9d is not a valid character following the close element "
                       "name \xe2\x80\x9c%s\xe2\x80\x9d; the allowed character is \xe2\x80\x9c>\xe2\x80\x9d",
                       odd, name_copy);
      pb_free (name_copy);
      return false;
    }

  if (context->tag_stack->len == 0)
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "Element \xe2\x80\x9c%s\xe2\x80\x9d was closed, no element is currently open", name_copy);
      pb_free (name_copy);
      return false;
    }

  if (strcmp (current_element (context), name_copy) != 0)
    {
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "Element \xe2\x80\x9c%s\xe2\x80\x9d was closed, but the currently open element is "
                       "\xe2\x80\x9c%s\xe2\x80\x9d", name_copy, current_element (context));
      pb_free (name_copy);
      return false;
    }

  pb_free (name_copy);

  return call_end (context, error);
}

/* Is the tag in context->text finished by the '>' that was just added? */

static bool
tag_is_complete (PbMarkupParseContext *context)
{
  const char *s = context->text->str;
  size_t len = context->text->len;

  /* context->text includes the last '>' */
  if (len >= 3 && strncmp (s, "!--", 3) == 0)
    return len >= 6 && strcmp (s + len - 3, "-->") == 0;
  if (len >= 8 && strncmp (s, "![CDATA[", 8) == 0)
    return len >= 11 && strcmp (s + len - 3, "]]>") == 0;
  if (len >= 1 && s[0] == '?')
    return len >= 3 && s[len - 2] == '?';
  if (len >= 1 && s[0] == '!')
    return len >= 2 && strncmp (s, "!--", PB_MIN (len, 3)) != 0 && strncmp (s, "![CDATA[", PB_MIN (len, 8)) != 0;

  /* An element: a '>' inside quotes does not end it. */
  return context->quote == 0;
}

static void
track_quote (PbMarkupParseContext *context, char c)
{
  const char *s = context->text->str;

  /* Quotes only matter inside an element tag. */
  if (context->text->len > 0 && (s[0] == '!' || s[0] == '?'))
    return;

  if (context->quote)
    {
      if (c == context->quote)
        context->quote = 0;
    }
  else if (c == '"' || c == '\'')
    context->quote = c;
}

/* Position handling as in GMarkupParseContext: the position is the one of
 * the next character. A newline is counted when it becomes the next
 * character, but only inside of the chunk of text that is parsed now.
 */

static void
consume (PbMarkupParseContext *context, const char *p, const char *end)
{
  context->chars++;
  if (p + 1 != end && p[1] == '\n')
    {
      context->line++;
      context->chars = 1;
    }
}

bool
pb_markup_parse_context_parse (PbMarkupParseContext  *context,
                               const char            *text,
                               ptrdiff_t              text_len,
                               PangoError           **error)
{
  const char *p;
  const char *end;

  pb_return_val_if_fail (context != NULL, false);
  pb_return_val_if_fail (text != NULL, false);
  pb_return_val_if_fail (context->state != STATE_ERROR, false);
  pb_return_val_if_fail (!context->parsing, false);

  if (text_len < 0)
    text_len = (ptrdiff_t) strlen (text);

  if (text_len == 0)
    return true;

  context->parsing = true;
  p = text;
  end = text + text_len;

  while (p != end)
    {
      char c = *p;

      switch (context->state)
        {
        case STATE_START:
          if (c == '<')
            {
              context->state = STATE_TAG;
              context->quote = 0;
              pb_string_truncate (context->text, 0);
            }
          else if (!xml_isspace (c))
            {
              set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                               "Document must begin with an element (e.g. <book>)");
              goto fail;
            }
          break;

        case STATE_TEXT:
          if (c == '<')
            {
              /* The text ends here. The callback is called also for empty text. */
              if (!emit_text (context, error))
                goto fail;
              context->state = STATE_TAG;
              context->quote = 0;
              pb_string_truncate (context->text, 0);
            }
          else
            pb_string_append_c (context->text, c);
          break;

        case STATE_TAG:
          if (c == '>')
            {
              pb_string_append_c (context->text, c);
              if (tag_is_complete (context))
                {
                  bool ok = true;
                  bool is_element;

                  pb_string_truncate (context->text, context->text->len - 1);
                  is_element = !(context->text->len > 0 &&
                                 (context->text->str[0] == '!' ||
                                  context->text->str[0] == '?' ||
                                  context->text->str[0] == '/'));

                  if (is_element)
                    {
                      bool empty = context->text->len > 0 &&
                                   context->text->str[context->text->len - 1] == '/';

                      /* The start of an empty element is reported before the '>', the
                       * start of another element after it.
                       */
                      if (!empty)
                        consume (context, p, end);
                      ok = handle_element_tag (context, p, error);
                      if (ok && empty)
                        {
                          consume (context, p, end);
                          /* handle_element_tag does not call the end for us; see below */
                        }
                      if (ok && empty)
                        ok = call_end (context, error);
                    }
                  else
                    {
                      consume (context, p, end);
                      if (context->text->str[0] == '/')
                        ok = handle_close_tag (context, error);
                    }

                  pb_string_truncate (context->text, 0);
                  if (!ok)
                    goto fail;
                  if (context->state != STATE_START)
                    context->state = context->tag_stack->len > 0 ? STATE_TEXT : STATE_START;
                  p++;
                  continue;
                }
              break;
            }
          track_quote (context, c);
          pb_string_append_c (context->text, c);
          break;

        case STATE_ERROR:
        default:
          pb_assert_not_reached ();
        }

      consume (context, p, end);
      p++;
    }

  context->parsing = false;
  return true;

fail:
  context->parsing = false;
  context->state = STATE_ERROR;
  return false;
}

bool
pb_markup_parse_context_end_parse (PbMarkupParseContext  *context,
                                   PangoError           **error)
{
  pb_return_val_if_fail (context != NULL, false);
  pb_return_val_if_fail (!context->parsing, false);
  pb_return_val_if_fail (context->state != STATE_ERROR, false);

  context->parsing = true;

  switch (context->state)
    {
    case STATE_START:
      if (!context->seen_root)
        set_parse_error (context, error, PANGO_MARKUP_ERROR_EMPTY,
                         "Document was empty or contained only whitespace");
      break;

    case STATE_TEXT:
      set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                       "Document ended unexpectedly with elements still open \xe2\x80\x94 "
                       "\xe2\x80\x9c%s\xe2\x80\x9d was the last element opened",
                       current_element (context));
      break;

    case STATE_TAG:
      if (context->text->len == 0)
        set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                         "Document ended unexpectedly just after an open angle bracket \xe2\x80\x9c<\xe2\x80\x9d");
      else if (context->text->str[0] == '!' || context->text->str[0] == '?')
        set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                         "Document ended unexpectedly inside a comment or processing instruction");
      else if (context->text->str[0] == '/')
        set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                         "Document ended unexpectedly inside the close tag for element "
                         "\xe2\x80\x9c%s\xe2\x80\x9d", context->text->str + 1);
      else if (context->quote)
        set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                         "Document ended unexpectedly while inside an attribute value");
      else
        set_parse_error (context, error, PANGO_MARKUP_ERROR_PARSE,
                         "Document ended unexpectedly inside an element-opening tag.");
      break;

    case STATE_ERROR:
    default:
      pb_assert_not_reached ();
    }

  context->parsing = false;

  return context->state != STATE_ERROR;
}
