/* Pango
 * pango-attributes-private.h: Internal structures of PangoLayout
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

#ifndef __PANGO_ATTRIBUTES_PRIVATE_H__
#define __PANGO_ATTRIBUTES_PRIVATE_H__
#include "pango-base-private.h"

struct _PangoAttrIterator
{
  PbPtrArray *attrs; /* From the list */
  unsigned int n_attrs; /* Copied from the list */

  PbPtrArray *attribute_stack;

  unsigned int attr_index;
  unsigned int start_index;
  unsigned int end_index;
};

struct _PangoAttrList
{
  unsigned int ref_count;
  PbPtrArray *attributes;
};

void     _pango_attr_list_init         (PangoAttrList     *list);
void     _pango_attr_list_destroy      (PangoAttrList     *list);
bool _pango_attr_list_has_attributes (const PangoAttrList *list);

void     _pango_attr_list_get_iterator (PangoAttrList     *list,
                                        PangoAttrIterator *iterator);

void     _pango_attr_iterator_destroy  (PangoAttrIterator *iterator);
bool  pango_attr_iterator_advance  (PangoAttrIterator *iterator,
                                        int                index);


#endif
