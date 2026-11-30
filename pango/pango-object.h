/* Pango
 * pango-object.h: The object system of Pango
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

/* The object system has single inheritance, reference counting and
 * interfaces. It replaces GObject for the types of Pango. There are no
 * properties and no signals.
 */

#ifndef __PANGO_OBJECT_H__
#define __PANGO_OBJECT_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <pango/pango-version-macros.h>

PANGO_BEGIN_DECLS

/**
 * PangoDestroyNotify:
 * @data: the data to destroy
 *
 * The type of a function that frees data.
 */
typedef void (*PangoDestroyNotify) (void *data);

/**
 * PangoSList:
 * @data: the data of this element
 * @next: the next element, or %NULL
 *
 * A singly linked list.
 */
typedef struct _PangoSList PangoSList;
struct _PangoSList
{
  void       *data;
  PangoSList *next;
};

/**
 * PangoList:
 * @data: the data of this element
 * @next: the next element, or %NULL
 * @prev: the previous element, or %NULL
 *
 * A doubly linked list.
 */
typedef struct _PangoList PangoList;
struct _PangoList
{
  void      *data;
  PangoList *next;
  PangoList *prev;
};

/**
 * PangoError:
 * @domain: the kind of error. See the PANGO_ERROR_DOMAIN_* constants.
 * @code: the number of the error in its domain
 * @message: a text for the user, in UTF-8
 *
 * The information about an error. A function that can fail has an argument
 * of type `PangoError **`. If the function fails, it makes a new
 * `PangoError` and stores it. The caller must free it.
 */
typedef struct _PangoError PangoError;
struct _PangoError
{
  uint32_t  domain;
  int       code;
  char     *message;
};

PANGO_AVAILABLE_IN_ALL
void          pango_slist_free         (PangoSList *list);
PANGO_AVAILABLE_IN_ALL
void          pango_slist_free_full    (PangoSList *list, PangoDestroyNotify free_func);
PANGO_AVAILABLE_IN_ALL
void          pango_list_free          (PangoList *list);
PANGO_AVAILABLE_IN_ALL
void          pango_list_free_full     (PangoList *list, PangoDestroyNotify free_func);
PANGO_AVAILABLE_IN_ALL
void          pango_error_free         (PangoError *error);

typedef struct _PangoObject          PangoObject;
typedef struct _PangoObjectClass     PangoObjectClass;
typedef struct _PangoTypeInfo        PangoTypeInfo;
typedef struct _PangoInterfaceEntry  PangoInterfaceEntry;

/**
 * PangoType:
 *
 * The identifier of a type. It points to the description of the type.
 */
typedef const PangoTypeInfo *PangoType;

/**
 * PANGO_TYPE_FLAG_ABSTRACT:
 *
 * The flag for a type that has no instances.
 */
#define PANGO_TYPE_FLAG_ABSTRACT (1u << 0)

/**
 * PANGO_TYPE_FLAG_INTERFACE:
 *
 * The flag for a type that is an interface. Such a type has no class and
 * no instances. A type implements it with an interface entry.
 */
#define PANGO_TYPE_FLAG_INTERFACE (1u << 1)

/* The entry of an interface in the description of a type. The interface
 * is a struct of functions that is part of the class struct of the type
 * that implements it: offset is the position of the struct in the class
 * struct. init sets the default values in it.
 */
struct _PangoInterfaceEntry
{
  PangoType (*get_type) (void);
  size_t      offset;
  void      (*init) (void *iface);
};

struct _PangoTypeInfo
{
  const char                 *name;
  PangoType                 (*get_parent) (void);   /* NULL for PangoObject */
  size_t                      class_size;
  size_t                      instance_size;
  size_t                      private_size;         /* 0 for no private data */
  void                      (*class_init) (void *klass);
  void                      (*instance_init) (void *instance);
  unsigned int                flags;
  /* An array that ends with an entry with a NULL get_type. Or NULL. */
  const PangoInterfaceEntry  *interfaces;

  /* Set by the runtime. Do not use. */
  void                       *runtime_class;
  PangoType                   runtime_parent;
  int                         runtime_depth;
  unsigned int                runtime_state;
};

struct _PangoObjectClass
{
  PangoType   type;

  /* Release the references to other objects. May be called more than once. */
  void      (*dispose)  (PangoObject *object);
  /* Free the memory of the object. Call the function of the parent class. */
  void      (*finalize) (PangoObject *object);

  /* Internal: the offset of the private data of each type of the class,
   * counted from the start of the instance. The index is the depth of the type.
   */
  const uint32_t *private_offsets;
  uint32_t        instance_size;
};

struct _PangoObject
{
  const PangoObjectClass *klass;
  int                     ref_count;
  struct _PbQData        *qdata;      /* internal */
};

PANGO_AVAILABLE_IN_ALL
PangoType     pango_object_get_type    (void);

#define PANGO_TYPE_OBJECT              (pango_object_get_type ())

PANGO_AVAILABLE_IN_ALL
void *        pango_object_new         (PangoType type);
PANGO_AVAILABLE_IN_ALL
void *        pango_object_ref         (void *object);
PANGO_AVAILABLE_IN_ALL
void          pango_object_unref       (void *object);

PANGO_AVAILABLE_IN_ALL
bool          pango_type_is_a          (PangoType type, PangoType ancestor);
PANGO_AVAILABLE_IN_ALL
bool          pango_object_is_a        (const void *object, PangoType type);
PANGO_AVAILABLE_IN_ALL
const char *  pango_type_name          (PangoType type);
PANGO_AVAILABLE_IN_ALL
PangoType     pango_object_get_type_of (const void *object);

/* The functions for the interfaces and the checks of casts. */

PANGO_AVAILABLE_IN_ALL
const void *  pango_object_get_iface   (const void *object, PangoType iface);
PANGO_AVAILABLE_IN_ALL
void *        pango_object_check_cast  (void *object, PangoType type);
PANGO_AVAILABLE_IN_ALL
void *        pango_class_check_cast   (void *klass, PangoType type);

/* Weak pointers: the pointer is set to NULL before the object is
 * disposed. */
PANGO_AVAILABLE_IN_ALL
void          pango_object_add_weak_pointer    (PangoObject *object, void **weak_pointer_location);
PANGO_AVAILABLE_IN_ALL
void          pango_object_remove_weak_pointer (PangoObject *object, void **weak_pointer_location);

/**
 * pango_object_clear:
 * @pp: the address of a pointer to an object
 *
 * Sets the pointer to %NULL and unrefs the object that it pointed to.
 */
#if defined(_MSC_VER) && !defined(__clang__) && !defined(__cplusplus)
/* MSVC has no __typeof__ in C mode. */
#define pango_object_clear(pp)                                \
  do {                                                        \
    void *_pb_o = *(pp);                                      \
    if (_pb_o)                                                \
      {                                                       \
        *(pp) = NULL;                                         \
        pango_object_unref (_pb_o);                           \
      }                                                       \
  } while (0)
#else
#define pango_object_clear(pp)                                \
  do {                                                        \
    __typeof__ (*(pp)) _pb_o = *(pp);                         \
    if (_pb_o)                                                \
      {                                                       \
        *(pp) = NULL;                                         \
        pango_object_unref (_pb_o);                           \
      }                                                       \
  } while (0)
#endif

/**
 * pango_object_set:
 * @pp: the address of a pointer to an object
 * @new_object: (nullable): the new object
 *
 * Sets the pointer to the new object. Takes a reference on the new object
 * and unrefs the old one.
 */
#if defined(_MSC_VER) && !defined(__clang__) && !defined(__cplusplus)
#define pango_object_set(pp, new_object)                      \
  do {                                                        \
    void *_pb_new = (new_object);                             \
    void *_pb_old = *(pp);                                    \
    if (_pb_new != _pb_old)                                   \
      {                                                       \
        if (_pb_new)                                          \
          pango_object_ref (_pb_new);                         \
        *(pp) = _pb_new;                                      \
        if (_pb_old)                                          \
          pango_object_unref (_pb_old);                       \
      }                                                       \
  } while (0)
#else
#define pango_object_set(pp, new_object)                      \
  do {                                                        \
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
  } while (0)
#endif

/* Data on objects, with string keys. */
PANGO_AVAILABLE_IN_ALL
void *        pango_object_get_data      (PangoObject *object, const char *key);
PANGO_AVAILABLE_IN_ALL
void          pango_object_set_data      (PangoObject *object, const char *key, void *data);
PANGO_AVAILABLE_IN_ALL
void          pango_object_set_data_full (PangoObject *object, const char *key, void *data,
                                          PangoDestroyNotify destroy);

/* The functions that the macros below use. */
PANGO_AVAILABLE_IN_ALL
PangoType     pango_type_register_static (PangoTypeInfo *info);
PANGO_AVAILABLE_IN_ALL
void *        pango_type_get_class     (PangoType type);
PANGO_AVAILABLE_IN_ALL
void *        pango_type_peek_parent_class (void *klass);
PANGO_AVAILABLE_IN_ALL
void *        pango_object_get_private (const void *object, PangoType type);

/**
 * PANGO_OBJECT:
 * @object: a pointer to an object
 *
 * Casts to a `PangoObject`.
 */
#ifdef PANGO_DISABLE_CAST_CHECKS
#define PANGO_TYPE_CHECK_INSTANCE_CAST(object, type, c_type) ((c_type *) (object))
#define PANGO_TYPE_CHECK_CLASS_CAST(klass, type, c_type)     ((c_type *) (klass))
#else
#define PANGO_TYPE_CHECK_INSTANCE_CAST(object, type, c_type) ((c_type *) pango_object_check_cast ((object), (type)))
#define PANGO_TYPE_CHECK_CLASS_CAST(klass, type, c_type)     ((c_type *) pango_class_check_cast ((klass), (type)))
#endif

#define PANGO_TYPE_CHECK_INSTANCE_TYPE(object, type) (pango_object_is_a ((object), (type)))
#define PANGO_TYPE_INSTANCE_GET_CLASS(object, c_type) ((c_type *) (((const PangoObject *) (object))->klass))

#define PANGO_OBJECT(object)             PANGO_TYPE_CHECK_INSTANCE_CAST ((object), PANGO_TYPE_OBJECT, PangoObject)
#define PANGO_OBJECT_CLASS(klass)        PANGO_TYPE_CHECK_CLASS_CAST ((klass), PANGO_TYPE_OBJECT, PangoObjectClass)
#define PANGO_IS_OBJECT(object)          PANGO_TYPE_CHECK_INSTANCE_TYPE ((object), PANGO_TYPE_OBJECT)
#define PANGO_OBJECT_GET_CLASS(object)   PANGO_TYPE_INSTANCE_GET_CLASS ((object), PangoObjectClass)

/* Macros that define a type. They are like the macros G_DEFINE_TYPE of GObject.
 *
 *   PANGO_DEFINE_TYPE (PangoFoo, pango_foo, PANGO_TYPE_OBJECT)
 *
 * defines pango_foo_get_type() and the variable pango_foo_parent_class.
 * The code must define the functions
 *
 *   static void pango_foo_init (PangoFoo *self);
 *   static void pango_foo_class_init (PangoFooClass *klass);
 *
 * PANGO_DEFINE_TYPE_WITH_PRIVATE also defines
 * pango_foo_get_instance_private(), for the struct PangoFooPrivate.
 *
 * The extended forms take the interfaces: an array of PangoInterfaceEntry,
 * made with PANGO_INTERFACE_ENTRY(), or NULL.
 */

#define PANGO_INTERFACE_ENTRY(iface_get_type, class_type, member, init_func) \
  { (iface_get_type), offsetof (class_type, member), (void (*) (void *)) (init_func) }
#define PANGO_INTERFACE_ENTRIES_END { NULL, 0, NULL }

#define PANGO_DEFINE_TYPE_FULL(TypeName, type_name, PARENT_TYPE, FLAGS, PRIVATE_SIZE, INTERFACES) \
static void type_name##_init (TypeName *self);                                                   \
static void type_name##_class_init (TypeName##Class *klass);                                     \
static void *type_name##_parent_class = NULL;                                                    \
static PangoType type_name##_parent_type (void) { return (PARENT_TYPE); }                        \
static void                                                                                      \
type_name##_class_init_wrapper (void *klass)                                                     \
{                                                                                                \
  type_name##_parent_class = pango_type_peek_parent_class (klass);                               \
  type_name##_class_init ((TypeName##Class *) klass);                                            \
}                                                                                                \
static void                                                                                      \
type_name##_instance_init_wrapper (void *instance)                                               \
{                                                                                                \
  type_name##_init ((TypeName *) instance);                                                      \
}                                                                                                \
static PangoTypeInfo type_name##_type_info = {                                                   \
  #TypeName, type_name##_parent_type, sizeof (TypeName##Class), sizeof (TypeName),               \
  (PRIVATE_SIZE), type_name##_class_init_wrapper, type_name##_instance_init_wrapper,             \
  (FLAGS), (INTERFACES), NULL, NULL, 0, 0                                                        \
};                                                                                               \
PangoType                                                                                        \
type_name##_get_type (void)                                                                      \
{                                                                                                \
  return pango_type_register_static (&type_name##_type_info);                                    \
}

/* The type of an interface. Use it for a type that has only a name and
 * is implemented by other types.
 */
#define PANGO_DEFINE_INTERFACE(TypeName, type_name)                                              \
static PangoType type_name##_no_parent (void) { return NULL; }                                   \
static PangoTypeInfo type_name##_type_info = {                                                   \
  #TypeName, type_name##_no_parent, 0, 0, 0, NULL, NULL,                                         \
  PANGO_TYPE_FLAG_ABSTRACT | PANGO_TYPE_FLAG_INTERFACE, NULL, NULL, NULL, 0, 0                   \
};                                                                                               \
PangoType                                                                                        \
type_name##_get_type (void)                                                                      \
{                                                                                                \
  return pango_type_register_static (&type_name##_type_info);                                    \
}

#define PANGO_DEFINE_TYPE(TypeName, type_name, PARENT_TYPE) \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, 0, 0, NULL)

#define PANGO_DEFINE_ABSTRACT_TYPE(TypeName, type_name, PARENT_TYPE) \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, PANGO_TYPE_FLAG_ABSTRACT, 0, NULL)

#define PANGO_DEFINE_TYPE_WITH_IFACES(TypeName, type_name, PARENT_TYPE, INTERFACES) \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, 0, 0, INTERFACES)

#define PANGO_DEFINE_ABSTRACT_TYPE_WITH_IFACES(TypeName, type_name, PARENT_TYPE, INTERFACES) \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, PANGO_TYPE_FLAG_ABSTRACT, 0, INTERFACES)

#define PANGO_DEFINE_TYPE_WITH_PRIVATE(TypeName, type_name, PARENT_TYPE)                         \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, 0, sizeof (TypeName##Private), NULL) \
  static inline TypeName##Private *                                                              \
  type_name##_get_instance_private (TypeName *self)                                              \
  {                                                                                              \
    return (TypeName##Private *) pango_object_get_private (self, &type_name##_type_info);        \
  }

#define PANGO_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE(TypeName, type_name, PARENT_TYPE)                                     \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, PANGO_TYPE_FLAG_ABSTRACT, sizeof (TypeName##Private), NULL) \
  static inline TypeName##Private *                                                                                   \
  type_name##_get_instance_private (TypeName *self)                                                                   \
  {                                                                                                                   \
    return (TypeName##Private *) pango_object_get_private (self, &type_name##_type_info);                             \
  }

#define PANGO_DEFINE_TYPE_WITH_PRIVATE_AND_IFACES(TypeName, type_name, PARENT_TYPE, INTERFACES)           \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, 0, sizeof (TypeName##Private), INTERFACES) \
  static inline TypeName##Private *                                                                    \
  type_name##_get_instance_private (TypeName *self)                                                    \
  {                                                                                                    \
    return (TypeName##Private *) pango_object_get_private (self, &type_name##_type_info);              \
  }

#define PANGO_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE_AND_IFACES(TypeName, type_name, PARENT_TYPE, INTERFACES)                       \
  PANGO_DEFINE_TYPE_FULL (TypeName, type_name, PARENT_TYPE, PANGO_TYPE_FLAG_ABSTRACT, sizeof (TypeName##Private), INTERFACES) \
  static inline TypeName##Private *                                                                                            \
  type_name##_get_instance_private (TypeName *self)                                                                            \
  {                                                                                                                            \
    return (TypeName##Private *) pango_object_get_private (self, &type_name##_type_info);                                      \
  }

PANGO_END_DECLS

#endif /* __PANGO_OBJECT_H__ */
