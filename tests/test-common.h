#ifndef __TEST_COMMON_H__
#define __TEST_COMMON_H__

#include "pango-test.h"

char * diff_with_file (const char  *file,
                       char        *text,
                       ptrdiff_t       len,
                       PangoError     **error);

char * diff_bytes (hb_blob_t  *b1,
                   hb_blob_t  *b2,
                   PangoError **error);

bool file_has_prefix (const char  *file,
                          const char  *str,
                          PangoError     **error);

void print_attribute (PangoAttribute *attr,
                      PbString        *string);

void print_attributes (PangoSList        *attrs,
                       PbString       *string);

void print_attr_list (PangoAttrList  *attrs,
                      PbString        *string);

const char *get_script_name (PbUnicodeScript s);

PangoFontMap *get_font_map_with_cantarell (void);

#endif
