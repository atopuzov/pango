/* Tests for the threads of the internal utility layer. The layer is
 * compiled into this test.
 */

#include "pango-test.h"

#include "pango-base-private.h"

#ifndef PANGO_THREADS_NONE

#define N_THREADS 8
#define N_ITERATIONS 20000

/* A mutex that is a static variable, with no init call. */

PB_LOCK_DEFINE_STATIC (counter);
static int locked_counter;
static int atomic_counter;

static void *
count_thread (void *data)
{
  for (int i = 0; i < N_ITERATIONS; i++)
    {
      PB_LOCK (counter);
      locked_counter++;
      PB_UNLOCK (counter);
      pb_atomic_int_inc (&atomic_counter);
    }

  return NULL;
}

/* Wait for the threads by counting how many have finished. */

static PbMutex done_mutex;
static PbCond done_cond;
static int done_count;

static void
thread_done (void)
{
  pb_mutex_lock (&done_mutex);
  done_count++;
  pb_cond_broadcast (&done_cond);
  pb_mutex_unlock (&done_mutex);
}

static void
wait_for_threads (int n)
{
  pb_mutex_lock (&done_mutex);
  while (done_count < n)
    pb_cond_wait (&done_cond, &done_mutex);
  done_count = 0;
  pb_mutex_unlock (&done_mutex);
}

static void *
counted_thread (void *data)
{
  void *(*func) (void *) = data;

  func (NULL);
  thread_done ();

  return NULL;
}

static void
test_mutex (void)
{
  locked_counter = 0;
  atomic_counter = 0;

  for (int i = 0; i < N_THREADS; i++)
    pb_thread_unref (pb_thread_new ("count", counted_thread, (void *) count_thread));
  wait_for_threads (N_THREADS);

  pango_assert_cmpint (locked_counter, ==, N_THREADS * N_ITERATIONS);
  pango_assert_cmpint (atomic_counter, ==, N_THREADS * N_ITERATIONS);

  pango_assert_true (PB_TRYLOCK (counter));
  PB_UNLOCK (counter);
}

static void
test_rec_mutex (void)
{
  static PbRecMutex m;

  pb_rec_mutex_lock (&m);
  pb_rec_mutex_lock (&m);
  pango_assert_true (pb_rec_mutex_trylock (&m));
  pb_rec_mutex_unlock (&m);
  pb_rec_mutex_unlock (&m);
  pb_rec_mutex_unlock (&m);

  PbRecMutex m2;

  pb_rec_mutex_init (&m2);
  pb_rec_mutex_lock (&m2);
  pb_rec_mutex_unlock (&m2);
  pb_rec_mutex_clear (&m2);
}

static PbMutex cond_mutex;
static PbCond cond;
static int cond_value;

static void *
signal_thread (void *data)
{
  pb_mutex_lock (&cond_mutex);
  cond_value = 42;
  pb_cond_signal (&cond);
  pb_mutex_unlock (&cond_mutex);
  thread_done ();

  return NULL;
}

static void
test_cond (void)
{
  cond_value = 0;
  pb_mutex_lock (&cond_mutex);
  pb_thread_unref (pb_thread_new ("signal", signal_thread, NULL));
  while (cond_value == 0)
    pb_cond_wait (&cond, &cond_mutex);
  pb_mutex_unlock (&cond_mutex);
  pango_assert_cmpint (cond_value, ==, 42);
  wait_for_threads (1);
}

/* Once: many threads start at the same time, and the init runs one time. */

static int init_calls;
static int *init_value;
static int init_results[N_THREADS];
static int init_index;

static void *
once_thread (void *data)
{
  int *v;

  if (pb_once_init_enter (&init_value))
    {
      int *p = pb_new (int, 1);

      pb_atomic_int_inc (&init_calls);
      *p = 1234;
      pango_test_usleep (20000);
      pb_once_init_leave (&init_value, p);
    }
  v = init_value;
  pango_assert_nonnull (v);
  init_results[pb_atomic_int_add (&init_index, 1)] = *v;
  thread_done ();

  return NULL;
}

static void
test_once (void)
{
  for (int i = 0; i < N_THREADS; i++)
    pb_thread_unref (pb_thread_new ("once", once_thread, NULL));
  wait_for_threads (N_THREADS);

  pango_assert_cmpint (init_calls, ==, 1);
  for (int i = 0; i < N_THREADS; i++)
    pango_assert_cmpint (init_results[i], ==, 1234);
  pb_free (init_value);
}

static int notify_count;
static int notify_values_sum;

static void
private_notify (void *data)
{
  pb_atomic_int_inc (&notify_count);
  pb_atomic_int_add (&notify_values_sum, PB_PTR_TO_INT (data));
}

static PbPrivate private_key = PB_PRIVATE_INIT (private_notify);

static void *
private_thread (void *data)
{
  pango_assert_null (pb_private_get (&private_key));
  pb_private_set (&private_key, PB_INT_TO_PTR (PB_PTR_TO_INT (data)));
  pango_assert_cmpint (PB_PTR_TO_INT (pb_private_get (&private_key)), ==, PB_PTR_TO_INT (data));
  thread_done ();

  return NULL;
}

static void
test_private (void)
{
  notify_count = 0;
  notify_values_sum = 0;

  for (int i = 1; i <= 4; i++)
    pb_thread_unref (pb_thread_new ("private", private_thread, PB_INT_TO_PTR (i)));
  wait_for_threads (4);

  /* The notify functions run when the threads end. Give them time. */
  for (int i = 0; i < 200 && pb_atomic_int_get (&notify_count) < 4; i++)
    pango_test_usleep (10000);
  pango_assert_cmpint (notify_count, ==, 4);
  pango_assert_cmpint (notify_values_sum, ==, 10);

  /* In the main thread: replace calls notify on the old value, set does not. */
  notify_count = 0;
  notify_values_sum = 0;
  pb_private_set (&private_key, PB_INT_TO_PTR (5));
  pango_assert_cmpint (notify_count, ==, 0);
  pb_private_replace (&private_key, PB_INT_TO_PTR (6));
  pango_assert_cmpint (notify_count, ==, 1);
  pango_assert_cmpint (notify_values_sum, ==, 5);
  pb_private_set (&private_key, NULL);
}

static void *
queue_consumer (void *data)
{
  PbAsyncQueue *queue = data;
  int sum = 0;

  while (true)
    {
      int v = PB_PTR_TO_INT (pb_async_queue_pop (queue));

      if (v < 0)
        break;
      sum += v;
    }

  pb_atomic_int_add (&atomic_counter, sum);
  pb_async_queue_unref (queue);
  thread_done ();

  return NULL;
}

static void
test_async_queue (void)
{
  PbAsyncQueue *queue = pb_async_queue_new ();

  atomic_counter = 0;
  pb_thread_unref (pb_thread_new ("consumer", queue_consumer, pb_async_queue_ref (queue)));
  for (int i = 1; i <= 100; i++)
    pb_async_queue_push (queue, PB_INT_TO_PTR (i));
  pb_async_queue_push (queue, PB_INT_TO_PTR (-1));
  wait_for_threads (1);
  pango_assert_cmpint (atomic_counter, ==, 5050);
  pb_async_queue_unref (queue);
}

static int box_cleared;

static void
box_clear (void *data)
{
  box_cleared++;
}

static void *
box_thread (void *data)
{
  for (int i = 0; i < 1000; i++)
    {
      pb_atomic_rc_box_acquire (data);
      pb_atomic_rc_box_release_full (data, box_clear);
    }
  pb_atomic_rc_box_release_full (data, box_clear);
  thread_done ();

  return NULL;
}

static void
test_rc_box (void)
{
  int *p = pb_atomic_rc_box_new0 (int);

  pango_assert_cmpint (*p, ==, 0);
  box_cleared = 0;
  for (int i = 0; i < 4; i++)
    pb_thread_unref (pb_thread_new ("box", box_thread, pb_atomic_rc_box_acquire (p)));
  pb_atomic_rc_box_release_full (p, box_clear);
  wait_for_threads (4);
  pango_assert_cmpint (box_cleared, ==, 1);
}

static void
test_atomics (void)
{
  int v = 5;
  void *ptr = NULL;
  int x;

  pb_atomic_int_set (&v, 7);
  pango_assert_cmpint (pb_atomic_int_get (&v), ==, 7);
  pb_atomic_int_inc (&v);
  pango_assert_false (pb_atomic_int_dec_and_test (&v));
  pango_assert_cmpint (pb_atomic_int_add (&v, 3), ==, 7);
  pango_assert_cmpint (v, ==, 10);

  pango_assert_true (pb_atomic_pointer_compare_and_exchange (&ptr, NULL, &x));
  pango_assert_false (pb_atomic_pointer_compare_and_exchange (&ptr, NULL, &v));
  pango_assert_true (pb_atomic_pointer_get (&ptr) == &x);

  v = 1;
  pango_assert_true (pb_atomic_int_dec_and_test (&v));
}

#else /* PANGO_THREADS_NONE */

static void
test_none (void)
{
  PbMutex m = { 0 };
  static PbPrivate key = PB_PRIVATE_INIT (NULL);
  static int *value;

  pb_mutex_lock (&m);
  pango_assert_true (pb_mutex_trylock (&m));
  pb_mutex_unlock (&m);

  pb_private_set (&key, PB_INT_TO_PTR (3));
  pango_assert_cmpint (PB_PTR_TO_INT (pb_private_get (&key)), ==, 3);

  if (pb_once_init_enter (&value))
    pb_once_init_leave (&value, pb_new (int, 1));
  pango_assert_nonnull (value);
  pango_assert_false (pb_once_init_enter (&value));
  pb_free (value);

  pango_assert_null (pb_thread_new ("x", NULL, NULL));
}

#endif

int
main (int argc, char *argv[])
{
  pango_test_init (&argc, &argv);

#ifndef PANGO_THREADS_NONE
  pango_test_add_func ("/base-thread/mutex", test_mutex);
  pango_test_add_func ("/base-thread/rec-mutex", test_rec_mutex);
  pango_test_add_func ("/base-thread/cond", test_cond);
  pango_test_add_func ("/base-thread/once", test_once);
  pango_test_add_func ("/base-thread/private", test_private);
  pango_test_add_func ("/base-thread/async-queue", test_async_queue);
  pango_test_add_func ("/base-thread/rc-box", test_rc_box);
  pango_test_add_func ("/base-thread/atomics", test_atomics);
#else
  pango_test_add_func ("/base-thread/none", test_none);
#endif

  return pango_test_run ();
}
