/* Tests for the object system. */

#include "pango-test.h"

#include "pango-object-private.h"

/* Types for the tests:
 *
 *   PangoObject <- TestAnimal (abstract, private data, an interface)
 *                  <- TestDog (more fields, a private struct)
 *                     <- TestPuppy (overrides a function and chains up)
 *   PangoObject <- TestPlant
 */

typedef struct { PangoObject parent; int legs; } TestAnimal;
typedef struct { int hunger; char *note; } TestAnimalPrivate;

typedef struct
{
  void (*sound) (void *self, char *buf, size_t len);
} TestSpeaker;

typedef struct
{
  PangoObjectClass parent_class;
  void (*feed) (TestAnimal *animal, int amount);
  int  (*count_legs) (TestAnimal *animal);
  TestSpeaker speaker;
} TestAnimalClass;

typedef struct { TestAnimal parent; double weight; char *name; } TestDog;
typedef struct { int tricks; } TestDogPrivate;
typedef struct { TestAnimalClass parent_class; } TestDogClass;

typedef struct { TestDog parent; int age; } TestPuppy;
typedef struct { TestDogClass parent_class; } TestPuppyClass;

typedef struct { PangoObject parent; } TestPlant;
typedef struct { PangoObjectClass parent_class; } TestPlantClass;

static PangoType test_speaker_get_type (void);
PangoType test_speaker_dummy_get_type (void);
PangoType test_lazy_get_type (void);
static PangoType test_animal_get_type (void);
static PangoType test_dog_get_type (void);
static PangoType test_puppy_get_type (void);
static PangoType test_plant_get_type (void);

static int finalized;
static int disposed;
static int init_order[16];
static int n_init;
static int class_inits;

#define TEST_TYPE_SPEAKER (test_speaker_get_type ())
#define TEST_TYPE_ANIMAL (test_animal_get_type ())
#define TEST_TYPE_DOG (test_dog_get_type ())
#define TEST_TYPE_PUPPY (test_puppy_get_type ())
#define TEST_TYPE_PLANT (test_plant_get_type ())
#define TEST_ANIMAL(o) PANGO_TYPE_CHECK_INSTANCE_CAST ((o), TEST_TYPE_ANIMAL, TestAnimal)
#define TEST_DOG(o) PANGO_TYPE_CHECK_INSTANCE_CAST ((o), TEST_TYPE_DOG, TestDog)
#define TEST_PUPPY(o) PANGO_TYPE_CHECK_INSTANCE_CAST ((o), TEST_TYPE_PUPPY, TestPuppy)
#define TEST_ANIMAL_GET_CLASS(o) PANGO_TYPE_INSTANCE_GET_CLASS ((o), TestAnimalClass)

/* The interface is a type of its own: an empty type for the type checks. */

typedef struct { PangoObject parent; } TestSpeakerDummy;
typedef struct { PangoObjectClass parent_class; } TestSpeakerDummyClass;

static void test_speaker_dummy_init (TestSpeakerDummy *self) { }
static void test_speaker_dummy_class_init (TestSpeakerDummyClass *klass) { }

PANGO_DEFINE_ABSTRACT_TYPE (TestSpeakerDummy, test_speaker_dummy, PANGO_TYPE_OBJECT)

static PangoType
test_speaker_get_type (void)
{
  return test_speaker_dummy_get_type ();
}

/* Animal */

static void
animal_default_speaker (void *iface)
{
  TestSpeaker *s = iface;

  s->sound = NULL;
}

static const PangoInterfaceEntry animal_ifaces[] = {
  PANGO_INTERFACE_ENTRY (test_speaker_get_type, TestAnimalClass, speaker, animal_default_speaker),
  PANGO_INTERFACE_ENTRIES_END
};

PANGO_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE_AND_IFACES (TestAnimal, test_animal, PANGO_TYPE_OBJECT, animal_ifaces)

static void
test_animal_init (TestAnimal *self)
{
  TestAnimalPrivate *priv = test_animal_get_instance_private (self);

  if (n_init < 16)
    init_order[n_init++] = 1;
  self->legs = 4;
  priv->hunger = 10;
}

static void
test_animal_dispose (PangoObject *object)
{
  TestAnimalPrivate *priv = test_animal_get_instance_private (TEST_ANIMAL (object));

  disposed++;
  pb_clear_pointer (&priv->note, pb_free);

  ((PangoObjectClass *) test_animal_parent_class)->dispose (object);
}

static void
test_animal_finalize (PangoObject *object)
{
  finalized++;
  ((PangoObjectClass *) test_animal_parent_class)->finalize (object);
}

static void
test_animal_real_feed (TestAnimal *animal, int amount)
{
  TestAnimalPrivate *priv = test_animal_get_instance_private (animal);

  priv->hunger -= amount;
}

static int
test_animal_real_count_legs (TestAnimal *animal)
{
  return animal->legs;
}

static void
test_animal_class_init (TestAnimalClass *klass)
{
  class_inits++;
  klass->parent_class.dispose = test_animal_dispose;
  klass->parent_class.finalize = test_animal_finalize;
  klass->feed = test_animal_real_feed;
  klass->count_legs = test_animal_real_count_legs;
}

/* Dog */

PANGO_DEFINE_TYPE_WITH_PRIVATE (TestDog, test_dog, TEST_TYPE_ANIMAL)

static void
dog_sound (void *self, char *buf, size_t len)
{
  pb_snprintf (buf, len, "Woof");
}

static void
test_dog_init (TestDog *self)
{
  TestDogPrivate *priv = test_dog_get_instance_private (self);

  if (n_init < 16)
    init_order[n_init++] = 2;
  self->weight = 12.5;
  self->name = pb_strdup ("Rex");
  priv->tricks = 3;
}

static void
test_dog_finalize (PangoObject *object)
{
  TestDog *dog = TEST_DOG (object);

  pb_free (dog->name);
  ((PangoObjectClass *) test_dog_parent_class)->finalize (object);
}

static void
test_dog_class_init (TestDogClass *klass)
{
  class_inits++;
  ((PangoObjectClass *) klass)->finalize = test_dog_finalize;
  ((TestAnimalClass *) klass)->speaker.sound = dog_sound;
}

/* Puppy */

PANGO_DEFINE_TYPE (TestPuppy, test_puppy, TEST_TYPE_DOG)

static void
test_puppy_init (TestPuppy *self)
{
  if (n_init < 16)
    init_order[n_init++] = 3;
  self->age = 1;
}

static void
test_puppy_feed (TestAnimal *animal, int amount)
{
  /* A puppy eats twice as much. Chain up. */
  ((TestAnimalClass *) test_puppy_parent_class)->feed (animal, amount * 2);
}

static void
test_puppy_class_init (TestPuppyClass *klass)
{
  class_inits++;
  ((TestAnimalClass *) klass)->feed = test_puppy_feed;
}

/* Plant */

PANGO_DEFINE_TYPE (TestPlant, test_plant, PANGO_TYPE_OBJECT)

static void test_plant_init (TestPlant *self) { }
static void test_plant_class_init (TestPlantClass *klass) { }

static void
reset (void)
{
  finalized = 0;
  disposed = 0;
  n_init = 0;
}

static void
test_basic (void)
{
  TestDog *dog;

  reset ();
  dog = pango_object_new (TEST_TYPE_DOG);
  pango_assert_nonnull (dog);
  pango_assert_cmpint (n_init, ==, 2);
  pango_assert_cmpint (init_order[0], ==, 1);
  pango_assert_cmpint (init_order[1], ==, 2);
  pango_assert_cmpint (TEST_ANIMAL (dog)->legs, ==, 4);
  pango_assert_cmpfloat (dog->weight, ==, 12.5);
  pango_assert_cmpstr (dog->name, ==, "Rex");

  pango_assert_true (pango_object_ref (dog) == dog);
  pango_object_unref (dog);
  pango_assert_cmpint (finalized, ==, 0);
  pango_object_unref (dog);
  pango_assert_cmpint (disposed, ==, 1);
  pango_assert_cmpint (finalized, ==, 1);
}

static void
test_types (void)
{
  TestPuppy *puppy = pango_object_new (TEST_TYPE_PUPPY);

  pango_assert_true (pango_object_is_a (puppy, TEST_TYPE_PUPPY));
  pango_assert_true (pango_object_is_a (puppy, TEST_TYPE_DOG));
  pango_assert_true (pango_object_is_a (puppy, TEST_TYPE_ANIMAL));
  pango_assert_true (pango_object_is_a (puppy, PANGO_TYPE_OBJECT));
  pango_assert_false (pango_object_is_a (puppy, TEST_TYPE_PLANT));
  pango_assert_false (pango_object_is_a (NULL, PANGO_TYPE_OBJECT));
  pango_assert_true (pango_type_is_a (TEST_TYPE_DOG, TEST_TYPE_ANIMAL));
  pango_assert_false (pango_type_is_a (TEST_TYPE_ANIMAL, TEST_TYPE_DOG));
  pango_assert_cmpstr (pango_type_name (TEST_TYPE_PUPPY), ==, "TestPuppy");
  pango_assert_true (pango_object_get_type_of (puppy) == TEST_TYPE_PUPPY);

  /* An interface counts as an ancestor. */
  pango_assert_true (pango_object_is_a (puppy, TEST_TYPE_SPEAKER));
  pango_assert_false (pango_object_is_a (pango_object_new (TEST_TYPE_PLANT), TEST_TYPE_SPEAKER));

  /* The type objects are the same each time. */
  pango_assert_true (test_dog_get_type () == test_dog_get_type ());

  pango_object_unref (puppy);
}

/* Store the level (C for critical) and the text of the messages. */
static void
log_to_buffer (PangoLogLevel level, const char *message, void *data)
{
  PbString *log = data;

  pb_string_append_c (log, level >= PANGO_LOG_CRITICAL ? 'C' : 'W');
  pb_string_append (log, message);
}

static void
test_abstract (void)
{
  PbString *log = pb_string_new (NULL);

  pango_set_log_handler (log_to_buffer, log);
  pango_assert_null (pango_object_new (TEST_TYPE_ANIMAL));
  pango_set_log_handler (NULL, NULL);

  pango_assert_nonnull (strstr (log->str, "abstract"));
  pango_assert_true (log->str[0] == 'C');
  pb_string_free (log, true);
}

static void
test_virtual_and_chaining (void)
{
  TestDog *dog = pango_object_new (TEST_TYPE_DOG);
  TestPuppy *puppy = pango_object_new (TEST_TYPE_PUPPY);
  TestAnimalPrivate *dp = test_animal_get_instance_private (TEST_ANIMAL (dog));
  TestAnimalPrivate *pp = test_animal_get_instance_private (TEST_ANIMAL (puppy));

  TEST_ANIMAL_GET_CLASS (dog)->feed (TEST_ANIMAL (dog), 3);
  pango_assert_cmpint (dp->hunger, ==, 7);
  TEST_ANIMAL_GET_CLASS (puppy)->feed (TEST_ANIMAL (puppy), 3);
  pango_assert_cmpint (pp->hunger, ==, 4);
  pango_assert_cmpint (TEST_ANIMAL_GET_CLASS (puppy)->count_legs (TEST_ANIMAL (puppy)), ==, 4);

  pango_object_unref (dog);
  pango_object_unref (puppy);
}

static void
test_private (void)
{
  TestPuppy *puppy = pango_object_new (TEST_TYPE_PUPPY);
  TestAnimalPrivate *ap = test_animal_get_instance_private (TEST_ANIMAL (puppy));
  TestDogPrivate *dp = test_dog_get_instance_private (TEST_DOG (puppy));

  /* The private data of two types are two different blocks, and they do not
   * overlap the fields of the types, which are in subclasses.
   */
  pango_assert_cmpint (ap->hunger, ==, 10);
  pango_assert_cmpint (dp->tricks, ==, 3);
  pango_assert_true ((void *) ap != (void *) dp);
  pango_assert_true ((char *) ap >= (char *) puppy + sizeof (TestPuppy));
  pango_assert_true ((char *) dp >= (char *) puppy + sizeof (TestPuppy));

  puppy->age = 99;
  TEST_DOG (puppy)->weight = 1.0;
  ap->note = pb_strdup ("note");
  pango_assert_cmpint (ap->hunger, ==, 10);
  pango_assert_cmpint (dp->tricks, ==, 3);

  pango_object_unref (puppy);
}

static void
test_interface (void)
{
  TestDog *dog = pango_object_new (TEST_TYPE_DOG);
  TestPuppy *puppy = pango_object_new (TEST_TYPE_PUPPY);
  TestPlant *plant = pango_object_new (TEST_TYPE_PLANT);
  const TestSpeaker *iface;
  char buf[16];

  iface = pango_object_get_iface (dog, TEST_TYPE_SPEAKER);
  pango_assert_nonnull (iface);
  pango_assert_nonnull (iface->sound);
  iface->sound (dog, buf, sizeof buf);
  pango_assert_cmpstr (buf, ==, "Woof");

  /* The class of the puppy has the vtable of the dog. */
  iface = pango_object_get_iface (puppy, TEST_TYPE_SPEAKER);
  pango_assert_nonnull (iface->sound);

  pango_assert_null (pango_object_get_iface (plant, TEST_TYPE_SPEAKER));

  pango_object_unref (dog);
  pango_object_unref (puppy);
  pango_object_unref (plant);
}

static void
test_weak_pointer (void)
{
  TestDog *dog = pango_object_new (TEST_TYPE_DOG);
  TestDog *weak = dog;
  TestDog *weak2 = dog;
  TestDog *weak3 = dog;

  pango_object_add_weak_pointer (PANGO_OBJECT (dog), (void **) &weak);
  pango_object_add_weak_pointer (PANGO_OBJECT (dog), (void **) &weak2);
  pango_object_add_weak_pointer (PANGO_OBJECT (dog), (void **) &weak3);
  pango_object_remove_weak_pointer (PANGO_OBJECT (dog), (void **) &weak2);

  pango_object_ref (dog);
  pango_object_unref (dog);
  pango_assert_true (weak == dog);

  pango_object_unref (dog);
  pango_assert_null (weak);
  pango_assert_null (weak3);
  pango_assert_nonnull (weak2); /* it was removed, nothing cleared it */
}

static int destroyed;

static void
destroy_data (void *data)
{
  destroyed += PB_PTR_TO_INT (data);
}

static void
test_qdata (void)
{
  PangoObject *o = pango_object_new (TEST_TYPE_PLANT);
  PbQuark a = pb_quark_from_static_string ("test-a");
  PbQuark b = pb_quark_from_static_string ("test-b");
  PbDestroyNotify old_destroy = NULL;

  destroyed = 0;
  pango_assert_null (pb_object_get_qdata (o, a));
  pb_object_set_qdata_full (o, a, PB_INT_TO_PTR (1), destroy_data);
  pb_object_set_qdata (o, b, PB_INT_TO_PTR (7));
  pango_assert_cmpint (PB_PTR_TO_INT (pb_object_get_qdata (o, a)), ==, 1);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_object_get_qdata (o, b)), ==, 7);

  /* Setting again destroys the old value. */
  pb_object_set_qdata_full (o, a, PB_INT_TO_PTR (2), destroy_data);
  pango_assert_cmpint (destroyed, ==, 1);

  /* Replace succeeds only with the right old value. */
  pango_assert_false (pb_object_replace_qdata (o, a, PB_INT_TO_PTR (5), PB_INT_TO_PTR (3), destroy_data, &old_destroy));
  pango_assert_true (pb_object_replace_qdata (o, a, PB_INT_TO_PTR (2), PB_INT_TO_PTR (4), destroy_data, &old_destroy));
  pango_assert_true (old_destroy == destroy_data);
  pango_assert_cmpint (PB_PTR_TO_INT (pb_object_get_qdata (o, a)), ==, 4);
  pango_assert_cmpint (destroyed, ==, 1);

  /* The data is destroyed with the object. */
  pango_object_unref (o);
  pango_assert_cmpint (destroyed, ==, 1 + 4);
}

#ifndef PANGO_THREADS_NONE
#define N_THREADS 8

static PangoObject *shared;
static int released;

static void *
ref_thread (void *data)
{
  for (int i = 0; i < 20000; i++)
    {
      pango_object_ref (shared);
      pango_object_unref (shared);
    }
  pb_atomic_int_inc (&released);

  return NULL;
}

static void
test_concurrent_ref (void)
{
  PbThread *threads[N_THREADS];

  reset ();
  released = 0;
  shared = pango_object_new (TEST_TYPE_DOG);
  for (int i = 0; i < N_THREADS; i++)
    threads[i] = pb_thread_new ("ref", ref_thread, NULL);
  for (int i = 0; i < 1000 && pb_atomic_int_get (&released) < N_THREADS; i++)
    pango_test_usleep (10000);
  pango_assert_cmpint (released, ==, N_THREADS);
  for (int i = 0; i < N_THREADS; i++)
    pb_thread_unref (threads[i]);

  pango_assert_cmpint (finalized, ==, 0);
  pango_assert_cmpint (shared->ref_count, ==, 1);
  pango_object_unref (shared);
  pango_assert_cmpint (finalized, ==, 1);
}

/* A type that nobody has used is made by many threads at the same time. */

typedef struct { PangoObject parent; } TestLazy;
typedef struct { PangoObjectClass parent_class; } TestLazyClass;

static int lazy_class_inits;

static void test_lazy_init (TestLazy *self) { }
static void
test_lazy_class_init (TestLazyClass *klass)
{
  pb_atomic_int_inc (&lazy_class_inits);
  pango_test_usleep (20000);
}

PANGO_DEFINE_TYPE (TestLazy, test_lazy, PANGO_TYPE_OBJECT)

static int lazy_created;

static void *
lazy_thread (void *data)
{
  PangoObject *o = pango_object_new (test_lazy_get_type ());

  pango_assert_nonnull (o);
  pango_object_unref (o);
  pb_atomic_int_inc (&lazy_created);

  return NULL;
}

static void
test_lazy_types (void)
{
  PbThread *threads[N_THREADS];

  for (int i = 0; i < N_THREADS; i++)
    threads[i] = pb_thread_new ("lazy", lazy_thread, NULL);
  for (int i = 0; i < 1000 && pb_atomic_int_get (&lazy_created) < N_THREADS; i++)
    pango_test_usleep (10000);
  pango_assert_cmpint (lazy_created, ==, N_THREADS);
  for (int i = 0; i < N_THREADS; i++)
    pb_thread_unref (threads[i]);
  pango_assert_cmpint (lazy_class_inits, ==, 1);
}

#endif /* PANGO_THREADS_NONE */

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

  pango_test_add_func ("/object/basic", test_basic);
  pango_test_add_func ("/object/types", test_types);
  pango_test_add_func ("/object/abstract", test_abstract);
  pango_test_add_func ("/object/virtual-and-chaining", test_virtual_and_chaining);
  pango_test_add_func ("/object/private", test_private);
  pango_test_add_func ("/object/interface", test_interface);
  pango_test_add_func ("/object/weak-pointer", test_weak_pointer);
  pango_test_add_func ("/object/qdata", test_qdata);
#ifndef PANGO_THREADS_NONE
  pango_test_add_func ("/object/concurrent-ref", test_concurrent_ref);
  pango_test_add_func ("/object/lazy-types", test_lazy_types);
#endif

  return pango_test_run ();
}
