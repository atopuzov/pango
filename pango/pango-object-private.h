/* Pango
 * pango-object-private.h: Internal functions of the object system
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

#pragma once

#include "pango-base-private.h"
#include "pango-object.h"

PANGO_BEGIN_DECLS

/* Data that is attached to an object. A key is a PbQuark. */

PB_PRIVATE void *pb_object_get_qdata       (PangoObject *object, PbQuark quark);
PB_PRIVATE void  pb_object_set_qdata_full  (PangoObject *object, PbQuark quark,
                                            void *data, PbDestroyNotify destroy);
#define pb_object_set_qdata(object, quark, data) pb_object_set_qdata_full ((object), (quark), (data), NULL)

/* Replace the data of the key if it is oldval. The destroy function of the
 * old data is returned in old_destroy, if that is not NULL, and is not called.
 * Returns true if the data was replaced.
 */
PB_PRIVATE bool  pb_object_replace_qdata   (PangoObject *object, PbQuark quark,
                                            void *oldval, void *newval,
                                            PbDestroyNotify destroy,
                                            PbDestroyNotify *old_destroy);

/* Set a pointer to NULL and unref the object that it pointed to. */
#define pango_object_clear(pp)                                \
  PB_STMT_START {                                             \
    __typeof__ (*(pp)) _pb_o = *(pp);                         \
    if (_pb_o)                                                \
      {                                                       \
        *(pp) = NULL;                                         \
        pango_object_unref (_pb_o);                           \
      }                                                       \
  } PB_STMT_END

/* Set a pointer to a new object. Ref the new object and unref the old one. */
#define pango_object_set(pp, new_object)                      \
  PB_STMT_START {                                             \
    __typeof__ (*(pp)) _pb_new = (new_object);                \
    __typeof__ (*(pp)) _pb_old = *(pp);                       \
    if (_pb_new != _pb_old)                                   \
      {                                                       \
        if (_pb_new)                                          \
          pango_object_ref (_pb_new);                         \
        *(pp) = _pb_new;                                      \
        if (_pb_old)                                          \
          pango_object_unref (_pb_old);                       \
      }                                                       \
  } PB_STMT_END

PANGO_END_DECLS
