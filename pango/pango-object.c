/* Pango
 * pango-object.c: The object system of Pango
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

#include "pango-object-private.h"

/* All state of the types is protected by one recursive lock: a class_init
 * function may use other types.
 */
static PbRecMutex type_lock;

/* Data of objects (qdata and weak pointers) is protected by one lock. */
PB_LOCK_DEFINE_STATIC (object_data);

enum {
  STATE_NEW = 0,
  STATE_REGISTERED = 1
};

#define TYPE_ALIGNMENT 16

typedef struct _PbQData PbQData;
struct _PbQData
{
  PbQuark          quark;
  void            *data;
  PbDestroyNotify  destroy;
  PbQData         *next;
};

/* Weak pointers are in the list with a special quark. */
static PbQuark
get_weak_quark (void)
{
  static PbQuark q;

  if (!q)
    q = pb_quark_from_static_string ("pango-weak-pointers");

  return q;
}

/* ------------------------------------------------------------------ */
/* Types                                                               */
/* ------------------------------------------------------------------ */

PangoType
pango_type_register_static (PangoTypeInfo *info)
{
  if (PB_LIKELY (__atomic_load_n (&info->runtime_state, __ATOMIC_ACQUIRE) == STATE_REGISTERED))
    return info;

  pb_rec_mutex_lock (&type_lock);
  if (info->runtime_state != STATE_REGISTERED)
    {
      PangoType parent = info->get_parent ? info->get_parent () : NULL;

      info->runtime_parent = parent;
      info->runtime_depth = parent ? parent->runtime_depth + 1 : 0;
      __atomic_store_n (&info->runtime_state, STATE_REGISTERED, __ATOMIC_RELEASE);
    }
  pb_rec_mutex_unlock (&type_lock);

  return info;
}

const char *
pango_type_name (PangoType type)
{
  return type ? type->name : NULL;
}

static bool
type_implements (PangoType type, PangoType iface)
{
  for (; type; type = type->runtime_parent)
    {
      const PangoInterfaceEntry *e = type->interfaces;

      for (; e && e->get_type; e++)
        if (e->get_type () == iface)
          return true;
    }

  return false;
}

bool
pango_type_is_a (PangoType type, PangoType ancestor)
{
  if (!type || !ancestor)
    return false;

  for (PangoType t = type; t; t = t->runtime_parent)
    if (t == ancestor)
      return true;

  return type_implements (type, ancestor);
}

void *
pango_type_get_class (PangoType type)
{
  PangoTypeInfo *info = (PangoTypeInfo *) type;
  void *klass;

  klass = __atomic_load_n (&info->runtime_class, __ATOMIC_ACQUIRE);
  if (PB_LIKELY (klass))
    return klass;

  pb_rec_mutex_lock (&type_lock);
  klass = info->runtime_class;
  if (!klass)
    {
      PangoObjectClass *parent_class = NULL;
      PangoObjectClass *c;
      uint32_t *offsets;
      uint32_t running;
      PangoType chain[64];
      int depth = info->runtime_depth;

      pb_assert (info->runtime_state == STATE_REGISTERED);
      pb_assert (depth < (int) PB_N_ELEMENTS (chain));

      if (info->runtime_parent)
        parent_class = pango_type_get_class (info->runtime_parent);

      c = pb_malloc0 (info->class_size);
      if (parent_class)
        {
          pb_assert (info->class_size >= info->runtime_parent->class_size);
          memcpy (c, parent_class, info->runtime_parent->class_size);
        }
      c->type = type;

      /* Offsets of the private data. The data of the types follow the
       * instance, the root first.
       */
      for (PangoType t = type; t; t = t->runtime_parent)
        chain[t->runtime_depth] = t;

      offsets = pb_new0 (uint32_t, depth + 1);
      running = (uint32_t) ((info->instance_size + TYPE_ALIGNMENT - 1) & ~(size_t) (TYPE_ALIGNMENT - 1));
      for (int i = 0; i <= depth; i++)
        {
          if (chain[i]->private_size > 0)
            {
              offsets[i] = running;
              running += (uint32_t) ((chain[i]->private_size + TYPE_ALIGNMENT - 1) & ~(size_t) (TYPE_ALIGNMENT - 1));
            }
        }
      c->private_offsets = offsets;
      c->instance_size = running;

      /* Defaults of the interfaces of this type, then the class function. */
      for (const PangoInterfaceEntry *e = info->interfaces; e && e->get_type; e++)
        if (e->init)
          e->init ((char *) c + e->offset);

      __atomic_store_n (&info->runtime_class, c, __ATOMIC_RELEASE);

      /* The class can be used by the init function: publish it before. */
      if (info->class_init)
        info->class_init (c);

      klass = c;
    }
  pb_rec_mutex_unlock (&type_lock);

  return klass;
}

void *
pango_type_peek_parent_class (void *klass)
{
  PangoType type = ((PangoObjectClass *) klass)->type;

  return type->runtime_parent ? pango_type_get_class (type->runtime_parent) : NULL;
}

/* ------------------------------------------------------------------ */
/* PangoObject                                                         */
/* ------------------------------------------------------------------ */

static void
pango_object_real_finalize (PangoObject *object)
{
  PbQData *q;

  PB_LOCK (object_data);
  q = object->qdata;
  object->qdata = NULL;
  PB_UNLOCK (object_data);

  while (q)
    {
      PbQData *next = q->next;

      if (q->quark != get_weak_quark () && q->destroy)
        q->destroy (q->data);
      pb_free (q);
      q = next;
    }

  pb_free (object);
}

static void
pango_object_real_dispose (PangoObject *object PB_UNUSED)
{
}

static void pango_object_init (PangoObject *self PB_UNUSED);
static void pango_object_class_init (PangoObjectClass *klass);

PANGO_DEFINE_TYPE_FULL (PangoObject, pango_object, NULL, 0, 0, NULL)

static void
pango_object_init (PangoObject *self PB_UNUSED)
{
}

static void
pango_object_class_init (PangoObjectClass *klass)
{
  klass->dispose = pango_object_real_dispose;
  klass->finalize = pango_object_real_finalize;
}

void *
pango_object_new (PangoType type)
{
  PangoObjectClass *klass;
  PangoObject *object;
  PangoType chain[64];
  int depth;

  pb_return_val_if_fail (type != NULL, NULL);

  klass = pango_type_get_class (type);

  if (type->flags & PANGO_TYPE_FLAG_ABSTRACT)
    {
      pb_critical ("Cannot create an object of the abstract type '%s'", type->name);
      return NULL;
    }

  object = pb_malloc0 (klass->instance_size);
  object->klass = klass;
  object->ref_count = 1;

  depth = type->runtime_depth;
  pb_assert (depth < (int) PB_N_ELEMENTS (chain));
  for (PangoType t = type; t; t = t->runtime_parent)
    chain[t->runtime_depth] = t;

  for (int i = 0; i <= depth; i++)
    if (chain[i]->instance_init)
      chain[i]->instance_init (object);

  return object;
}

void *
pango_object_ref (void *object)
{
  PangoObject *o = object;

  pb_return_val_if_fail (o != NULL, NULL);
  pb_return_val_if_fail (o->ref_count > 0, NULL);

  pb_atomic_int_inc (&o->ref_count);

  return o;
}

void
pango_object_unref (void *object)
{
  PangoObject *o = object;
  int old_ref;

  pb_return_if_fail (o != NULL);

  /* Not the last reference: just release ours. */
  old_ref = pb_atomic_int_get (&o->ref_count);
  while (old_ref > 1)
    {
      int expected = old_ref;

      if (__atomic_compare_exchange_n (&o->ref_count, &expected, old_ref - 1, false,
                                       __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
        return;
      old_ref = expected;
    }

  pb_return_if_fail (old_ref == 1);

  /* The last reference. Clear the weak pointers and dispose, with the
   * reference still held, because dispose can take a new reference.
   */
  /* Clear the weak pointers one at a time. */
  for (;;)
    {
      void **location = NULL;
      PbQData **p;

      PB_LOCK (object_data);
      for (p = &o->qdata; *p; p = &(*p)->next)
        if ((*p)->quark == get_weak_quark ())
          {
            PbQData *e = *p;

            location = e->data;
            *p = e->next;
            pb_free (e);
            break;
          }
      PB_UNLOCK (object_data);

      if (!location)
        break;
      *location = NULL;
    }

  o->klass->dispose (o);

  if (pb_atomic_int_dec_and_test (&o->ref_count))
    o->klass->finalize (o);
}

PangoType
pango_object_get_type_of (const void *object)
{
  return object ? ((const PangoObject *) object)->klass->type : NULL;
}

bool
pango_object_is_a (const void *object, PangoType type)
{
  if (!object)
    return false;

  return pango_type_is_a (((const PangoObject *) object)->klass->type, type);
}

const void *
pango_object_get_iface (const void *object, PangoType iface)
{
  const PangoObject *o = object;

  pb_return_val_if_fail (o != NULL, NULL);

  for (PangoType t = o->klass->type; t; t = t->runtime_parent)
    {
      for (const PangoInterfaceEntry *e = t->interfaces; e && e->get_type; e++)
        if (e->get_type () == iface)
          return (const char *) o->klass + e->offset;
    }

  return NULL;
}

void *
pango_object_check_cast (void *object, PangoType type)
{
  if (object && !pango_object_is_a (object, type))
    pb_critical ("Invalid cast from '%s' to '%s'",
                 ((PangoObject *) object)->klass->type->name, type->name);

  return object;
}

void *
pango_class_check_cast (void *klass, PangoType type)
{
  if (klass && !pango_type_is_a (((PangoObjectClass *) klass)->type, type))
    pb_critical ("Invalid class cast from '%s' to '%s'",
                 ((PangoObjectClass *) klass)->type->name, type->name);

  return klass;
}

void *
pango_object_get_private (const void *object, PangoType type)
{
  const PangoObject *o = object;

  pb_return_val_if_fail (o != NULL, NULL);
  pb_return_val_if_fail (type->private_size > 0, NULL);

  return (char *) o + o->klass->private_offsets[type->runtime_depth];
}

/* ------------------------------------------------------------------ */
/* Weak pointers and data                                              */
/* ------------------------------------------------------------------ */

void
pango_object_add_weak_pointer (PangoObject *object, void **weak_pointer_location)
{
  PbQData *e;

  pb_return_if_fail (PANGO_IS_OBJECT (object));
  pb_return_if_fail (weak_pointer_location != NULL);

  e = pb_new0 (PbQData, 1);
  e->quark = get_weak_quark ();
  e->data = weak_pointer_location;

  PB_LOCK (object_data);
  e->next = object->qdata;
  object->qdata = e;
  PB_UNLOCK (object_data);
}

void
pango_object_remove_weak_pointer (PangoObject *object, void **weak_pointer_location)
{
  PbQData **p;
  PbQData *found = NULL;

  pb_return_if_fail (PANGO_IS_OBJECT (object));

  PB_LOCK (object_data);
  for (p = &object->qdata; *p; p = &(*p)->next)
    if ((*p)->quark == get_weak_quark () && (*p)->data == weak_pointer_location)
      {
        found = *p;
        *p = found->next;
        break;
      }
  PB_UNLOCK (object_data);

  pb_free (found);
}

void *
pb_object_get_qdata (PangoObject *object, PbQuark quark)
{
  void *data = NULL;

  pb_return_val_if_fail (PANGO_IS_OBJECT (object), NULL);

  PB_LOCK (object_data);
  for (PbQData *q = object->qdata; q; q = q->next)
    if (q->quark == quark)
      {
        data = q->data;
        break;
      }
  PB_UNLOCK (object_data);

  return data;
}

void
pb_object_set_qdata_full (PangoObject *object, PbQuark quark, void *data, PbDestroyNotify destroy)
{
  void *old_data = NULL;
  PbDestroyNotify old_destroy = NULL;
  bool had = false;

  pb_return_if_fail (PANGO_IS_OBJECT (object));
  pb_return_if_fail (quark != 0);
  pb_return_if_fail (quark != get_weak_quark ());

  PB_LOCK (object_data);
  for (PbQData *q = object->qdata; q; q = q->next)
    if (q->quark == quark)
      {
        had = true;
        old_data = q->data;
        old_destroy = q->destroy;
        q->data = data;
        q->destroy = destroy;
        break;
      }
  if (!had)
    {
      PbQData *q = pb_new0 (PbQData, 1);

      q->quark = quark;
      q->data = data;
      q->destroy = destroy;
      q->next = object->qdata;
      object->qdata = q;
    }
  PB_UNLOCK (object_data);

  if (had && old_destroy)
    old_destroy (old_data);
}

bool
pb_object_replace_qdata (PangoObject *object, PbQuark quark, void *oldval, void *newval,
                         PbDestroyNotify destroy, PbDestroyNotify *old_destroy)
{
  bool replaced = false;
  bool found = false;

  pb_return_val_if_fail (PANGO_IS_OBJECT (object), false);
  pb_return_val_if_fail (quark != 0, false);

  PB_LOCK (object_data);
  for (PbQData *q = object->qdata; q; q = q->next)
    if (q->quark == quark)
      {
        found = true;
        if (q->data == oldval)
          {
            if (old_destroy)
              *old_destroy = q->destroy;
            q->data = newval;
            q->destroy = destroy;
            replaced = true;
          }
        break;
      }
  if (!found && oldval == NULL)
    {
      PbQData *q = pb_new0 (PbQData, 1);

      q->quark = quark;
      q->data = newval;
      q->destroy = destroy;
      q->next = object->qdata;
      object->qdata = q;
      if (old_destroy)
        *old_destroy = NULL;
      replaced = true;
    }
  PB_UNLOCK (object_data);

  return replaced;
}

/* Data with string keys. */

static PbQuark
data_quark (const char *key)
{
  return pb_quark_from_string (key);
}

void *
pango_object_get_data (PangoObject *object, const char *key)
{
  pb_return_val_if_fail (key != NULL, NULL);

  return pb_object_get_qdata (object, data_quark (key));
}

void
pango_object_set_data_full (PangoObject *object, const char *key, void *data, PangoDestroyNotify destroy)
{
  pb_return_if_fail (key != NULL);

  pb_object_set_qdata_full (object, data_quark (key), data, destroy);
}

void
pango_object_set_data (PangoObject *object, const char *key, void *data)
{
  pango_object_set_data_full (object, key, data, NULL);
}

/* ------------------------------------------------------------------ */
/* Lists and errors                                                    */
/* ------------------------------------------------------------------ */

void
pango_slist_free (PangoSList *list)
{
  pb_slist_free (list);
}

void
pango_slist_free_full (PangoSList *list, PangoDestroyNotify free_func)
{
  pb_slist_free_full (list, free_func);
}

void
pango_list_free (PangoList *list)
{
  pb_list_free (list);
}

void
pango_list_free_full (PangoList *list, PangoDestroyNotify free_func)
{
  pb_list_free_full (list, free_func);
}

void
pango_error_free (PangoError *error)
{
  pb_error_free (error);
}
