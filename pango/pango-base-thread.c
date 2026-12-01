/* Pango
 * pango-base-thread.c: Threads for the internal utility layer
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

#include <stddef.h>

#include "pango-base-private.h"

/* ------------------------------------------------------------------ */
/* Reference counted blocks (do not depend on the thread platform)      */
/* ------------------------------------------------------------------ */

typedef struct
{
  int ref_count;
  /* The data is after the header. The union has the strictest alignment of the
   * basic types, so that the data has it too. (max_align_t and _Alignas need
   * C11 mode in Microsoft Visual C++.) */
  union
  {
    long long ll;
    double d;
    long double ld;
    void *p;
    void (*fp) (void);
    char data[1];
  } u;
} RcBox;

void *
pb_atomic_rc_box_alloc0 (size_t block_size)
{
  RcBox *box = pb_malloc0 (sizeof (RcBox) + block_size);

  box->ref_count = 1;

  return box->u.data;
}

void *
pb_atomic_rc_box_acquire (void *mem_block)
{
  RcBox *box = (RcBox *) (void *) ((char *) mem_block - offsetof (RcBox, u.data));

  pb_atomic_int_inc (&box->ref_count);

  return mem_block;
}

void
pb_atomic_rc_box_release_full (void *mem_block, PbDestroyNotify clear_func)
{
  RcBox *box = (RcBox *) (void *) ((char *) mem_block - offsetof (RcBox, u.data));

  if (pb_atomic_int_dec_and_test (&box->ref_count))
    {
      if (clear_func)
        clear_func (mem_block);
      pb_free (box);
    }
}

/* ------------------------------------------------------------------ */
/* Async queue (the same for all platforms)                             */
/* ------------------------------------------------------------------ */

struct _PbAsyncQueue
{
  PbMutex  mutex;
  PbCond   cond;
  PbQueue *queue;
  int      ref_count;
};

PbAsyncQueue *
pb_async_queue_new (void)
{
  PbAsyncQueue *queue = pb_new0 (PbAsyncQueue, 1);

  pb_mutex_init (&queue->mutex);
  pb_cond_init (&queue->cond);
  queue->queue = pb_queue_new ();
  queue->ref_count = 1;

  return queue;
}

PbAsyncQueue *
pb_async_queue_ref (PbAsyncQueue *queue)
{
  pb_atomic_int_inc (&queue->ref_count);

  return queue;
}

void
pb_async_queue_unref (PbAsyncQueue *queue)
{
  if (pb_atomic_int_dec_and_test (&queue->ref_count))
    {
      pb_queue_free (queue->queue);
      pb_cond_clear (&queue->cond);
      pb_mutex_clear (&queue->mutex);
      pb_free (queue);
    }
}

void
pb_async_queue_push (PbAsyncQueue *queue, void *data)
{
  pb_mutex_lock (&queue->mutex);
  pb_queue_push_head (queue->queue, data);
  pb_cond_signal (&queue->cond);
  pb_mutex_unlock (&queue->mutex);
}

void *
pb_async_queue_pop (PbAsyncQueue *queue)
{
  void *data;

  pb_mutex_lock (&queue->mutex);
  while (queue->queue->length == 0)
    pb_cond_wait (&queue->cond, &queue->mutex);
  data = pb_queue_pop_tail (queue->queue);
  pb_mutex_unlock (&queue->mutex);

  return data;
}

/* ------------------------------------------------------------------ */
/* Once                                                                */
/* ------------------------------------------------------------------ */

/* Threads that wait for an initialization that another thread does. */

static PbMutex once_mutex;
static PbCond once_cond;
static volatile void *once_in_progress[16];

bool
pb_once_init_enter_impl (volatile void *location)
{
  volatile void *volatile *loc = location;
  bool need_init = false;
  int free_slot;

  pb_mutex_lock (&once_mutex);
  while (true)
    {
      bool found = false;

      free_slot = -1;
      if (pb_atomic_pointer_get ((void *const volatile *) loc) != NULL)
        break;

      for (size_t i = 0; i < PB_N_ELEMENTS (once_in_progress); i++)
        {
          if (once_in_progress[i] == location)
            found = true;
          else if (!once_in_progress[i] && free_slot < 0)
            free_slot = (int) i;
        }

      if (!found && free_slot >= 0)
        {
          once_in_progress[free_slot] = location;
          need_init = true;
          break;
        }

      /* Another thread works on it, or the table is full. Wait. */
      pb_cond_wait (&once_cond, &once_mutex);
    }
  pb_mutex_unlock (&once_mutex);

  return need_init;
}

void
pb_once_init_leave_impl (volatile void *location, size_t result)
{
  volatile void *volatile *loc = location;

  pb_return_if_fail (result != 0);

  pb_mutex_lock (&once_mutex);
  pb_atomic_pointer_set ((void *volatile *) loc, (void *) result);
  for (size_t i = 0; i < PB_N_ELEMENTS (once_in_progress); i++)
    if (once_in_progress[i] == location)
      once_in_progress[i] = NULL;
  pb_cond_broadcast (&once_cond);
  pb_mutex_unlock (&once_mutex);
}

/* ------------------------------------------------------------------ */
/* POSIX                                                               */
/* ------------------------------------------------------------------ */

#if defined(PANGO_THREADS_POSIX)

#include <pthread.h>
#include <errno.h>

/* The mutex, the recursive mutex and the condition variable are created
 * on first use, because a zero-filled pthread object is not always valid.
 */

#define IMPL(type, create, handle)                                                  \
  static type *                                                                     \
  get_##handle (void * volatile *impl)                                              \
  {                                                                                 \
    type *p = pb_atomic_pointer_get ((void *const volatile *) impl);                \
    if (PB_UNLIKELY (!p))                                                           \
      {                                                                             \
        type *created = pb_new (type, 1);                                           \
        create;                                                                     \
        if (pb_atomic_pointer_compare_and_exchange (impl, NULL, created))           \
          p = created;                                                              \
        else                                                                        \
          {                                                                         \
            destroy_##handle (created);                                             \
            pb_free (created);                                                      \
            p = pb_atomic_pointer_get ((void *const volatile *) impl);              \
          }                                                                         \
      }                                                                             \
    return p;                                                                       \
  }

static void
destroy_mutex (pthread_mutex_t *m)
{
  pthread_mutex_destroy (m);
}

static void
destroy_rec_mutex (pthread_mutex_t *m)
{
  pthread_mutex_destroy (m);
}

static void
destroy_cond (pthread_cond_t *c)
{
  pthread_cond_destroy (c);
}

IMPL (pthread_mutex_t, pthread_mutex_init (created, NULL), mutex)

IMPL (pthread_mutex_t,
      do {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init (&attr);
        pthread_mutexattr_settype (&attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init (created, &attr);
        pthread_mutexattr_destroy (&attr);
      } while (0),
      rec_mutex)

IMPL (pthread_cond_t, pthread_cond_init (created, NULL), cond)

void
pb_mutex_init (PbMutex *mutex)
{
  mutex->impl = NULL;
  (void) get_mutex (&mutex->impl);
}

void
pb_mutex_clear (PbMutex *mutex)
{
  pthread_mutex_t *m = mutex->impl;

  if (m)
    {
      pthread_mutex_destroy (m);
      pb_free (m);
      mutex->impl = NULL;
    }
}

void
pb_mutex_lock (PbMutex *mutex)
{
  pthread_mutex_lock (get_mutex (&mutex->impl));
}

bool
pb_mutex_trylock (PbMutex *mutex)
{
  return pthread_mutex_trylock (get_mutex (&mutex->impl)) == 0;
}

void
pb_mutex_unlock (PbMutex *mutex)
{
  pthread_mutex_unlock (get_mutex (&mutex->impl));
}

void
pb_rec_mutex_init (PbRecMutex *mutex)
{
  mutex->impl = NULL;
  (void) get_rec_mutex (&mutex->impl);
}

void
pb_rec_mutex_clear (PbRecMutex *mutex)
{
  pthread_mutex_t *m = mutex->impl;

  if (m)
    {
      pthread_mutex_destroy (m);
      pb_free (m);
      mutex->impl = NULL;
    }
}

void
pb_rec_mutex_lock (PbRecMutex *mutex)
{
  pthread_mutex_lock (get_rec_mutex (&mutex->impl));
}

bool
pb_rec_mutex_trylock (PbRecMutex *mutex)
{
  return pthread_mutex_trylock (get_rec_mutex (&mutex->impl)) == 0;
}

void
pb_rec_mutex_unlock (PbRecMutex *mutex)
{
  pthread_mutex_unlock (get_rec_mutex (&mutex->impl));
}

void
pb_cond_init (PbCond *cond)
{
  cond->impl = NULL;
  (void) get_cond (&cond->impl);
}

void
pb_cond_clear (PbCond *cond)
{
  pthread_cond_t *c = cond->impl;

  if (c)
    {
      pthread_cond_destroy (c);
      pb_free (c);
      cond->impl = NULL;
    }
}

void
pb_cond_wait (PbCond *cond, PbMutex *mutex)
{
  pthread_cond_wait (get_cond (&cond->impl), get_mutex (&mutex->impl));
}

void
pb_cond_signal (PbCond *cond)
{
  pthread_cond_signal (get_cond (&cond->impl));
}

void
pb_cond_broadcast (PbCond *cond)
{
  pthread_cond_broadcast (get_cond (&cond->impl));
}

/* Per-thread values. The key is created on first use. */

static PbMutex private_mutex;

static pthread_key_t *
get_key (PbPrivate *key)
{
  pthread_key_t *k = pb_atomic_pointer_get ((void *const volatile *) &key->p);

  if (PB_UNLIKELY (!k))
    {
      pb_mutex_lock (&private_mutex);
      k = key->p;
      if (!k)
        {
          k = pb_new (pthread_key_t, 1);
          if (pthread_key_create (k, key->notify) != 0)
            pb_error ("Cannot create a thread-specific key");
          pb_atomic_pointer_compare_and_exchange (&key->p, NULL, k);
        }
      pb_mutex_unlock (&private_mutex);
    }

  return k;
}

void *
pb_private_get (PbPrivate *key)
{
  return pthread_getspecific (*get_key (key));
}

void
pb_private_set (PbPrivate *key, void *value)
{
  pthread_setspecific (*get_key (key), value);
}

void
pb_private_replace (PbPrivate *key, void *value)
{
  pthread_key_t *k = get_key (key);
  void *old = pthread_getspecific (*k);

  pthread_setspecific (*k, value);
  if (old && key->notify)
    key->notify (old);
}

struct _PbThread
{
  pthread_t       thread;
  int             ref_count;   /* the owner and the thread itself */
  PbThreadFunc    func;
  void           *data;
  char           *name;
};

static void
thread_unref (PbThread *thread)
{
  if (pb_atomic_int_dec_and_test (&thread->ref_count))
    {
      pb_free (thread->name);
      pb_free (thread);
    }
}

static void *
thread_start (void *arg)
{
  PbThread *thread = arg;

#if defined(__linux__) || defined(__ANDROID__)
  if (thread->name)
    {
      char short_name[16];

      /* Names are at most 15 characters long. */
      strncpy (short_name, thread->name, sizeof short_name - 1);
      short_name[sizeof short_name - 1] = 0;
      pthread_setname_np (pthread_self (), short_name);
    }
#endif

  thread->func (thread->data);
  thread_unref (thread);

  return NULL;
}

PbThread *
pb_thread_new (const char *name, PbThreadFunc func, void *data)
{
  PbThread *thread = pb_new0 (PbThread, 1);
  int ret;

  thread->ref_count = 2;
  thread->func = func;
  thread->data = data;
  thread->name = pb_strdup (name);

  ret = pthread_create (&thread->thread, NULL, thread_start, thread);
  if (ret != 0)
    pb_error ("Cannot create a thread: %s", strerror (ret));

  return thread;
}

void
pb_thread_unref (PbThread *thread)
{
  /* Nobody waits for the thread: let the system free it when it ends. */
  pthread_detach (thread->thread);
  thread_unref (thread);
}

#elif defined(PANGO_THREADS_WIN32)

/* ------------------------------------------------------------------ */
/* Windows                                                             */
/* ------------------------------------------------------------------ */

#include <windows.h>
#include <process.h>

/* SRWLOCK and CONDITION_VARIABLE are valid when filled with zeros. The
 * PbMutex holds the lock itself: sizeof (void *) is the size of SRWLOCK.
 */

_Static_assert (sizeof (SRWLOCK) == sizeof (void *), "SRWLOCK size");
_Static_assert (sizeof (CONDITION_VARIABLE) == sizeof (void *), "CONDITION_VARIABLE size");

#define SRW(m) ((SRWLOCK *) &(m)->impl)
#define CV(c) ((CONDITION_VARIABLE *) &(c)->impl)

void
pb_mutex_init (PbMutex *mutex)
{
  InitializeSRWLock (SRW (mutex));
}

void
pb_mutex_clear (PbMutex *mutex)
{
  (void) mutex;
}

void
pb_mutex_lock (PbMutex *mutex)
{
  AcquireSRWLockExclusive (SRW (mutex));
}

bool
pb_mutex_trylock (PbMutex *mutex)
{
  return TryAcquireSRWLockExclusive (SRW (mutex)) != 0;
}

void
pb_mutex_unlock (PbMutex *mutex)
{
  ReleaseSRWLockExclusive (SRW (mutex));
}

/* A recursive mutex needs a critical section. It is created on first use. */

static CRITICAL_SECTION *
get_critical_section (void * volatile *impl)
{
  CRITICAL_SECTION *cs = pb_atomic_pointer_get ((void *const volatile *) impl);

  if (PB_UNLIKELY (!cs))
    {
      CRITICAL_SECTION *created = pb_new (CRITICAL_SECTION, 1);

      InitializeCriticalSection (created);
      if (pb_atomic_pointer_compare_and_exchange (impl, NULL, created))
        cs = created;
      else
        {
          DeleteCriticalSection (created);
          pb_free (created);
          cs = pb_atomic_pointer_get ((void *const volatile *) impl);
        }
    }

  return cs;
}

void
pb_rec_mutex_init (PbRecMutex *mutex)
{
  mutex->impl = NULL;
  (void) get_critical_section (&mutex->impl);
}

void
pb_rec_mutex_clear (PbRecMutex *mutex)
{
  CRITICAL_SECTION *cs = mutex->impl;

  if (cs)
    {
      DeleteCriticalSection (cs);
      pb_free (cs);
      mutex->impl = NULL;
    }
}

void
pb_rec_mutex_lock (PbRecMutex *mutex)
{
  EnterCriticalSection (get_critical_section (&mutex->impl));
}

bool
pb_rec_mutex_trylock (PbRecMutex *mutex)
{
  return TryEnterCriticalSection (get_critical_section (&mutex->impl)) != 0;
}

void
pb_rec_mutex_unlock (PbRecMutex *mutex)
{
  LeaveCriticalSection (get_critical_section (&mutex->impl));
}

void
pb_cond_init (PbCond *cond)
{
  InitializeConditionVariable (CV (cond));
}

void
pb_cond_clear (PbCond *cond)
{
  (void) cond;
}

void
pb_cond_wait (PbCond *cond, PbMutex *mutex)
{
  SleepConditionVariableSRW (CV (cond), SRW (mutex), INFINITE, 0);
}

void
pb_cond_signal (PbCond *cond)
{
  WakeConditionVariable (CV (cond));
}

void
pb_cond_broadcast (PbCond *cond)
{
  WakeAllConditionVariable (CV (cond));
}

/* Per-thread values: fiber local storage calls a function when a thread ends. That function
 * has the calling convention of Windows (NTAPI), and it gets only the stored pointer. The
 * notify function of the key has the convention of C, and a cast between the two breaks the
 * stack on 32-bit x86. So the value is stored in a box with its notify function, and the
 * function of Windows calls the notify function. The index is created on first use; it is
 * stored plus one so that zero means "not created".
 */

static PbMutex private_mutex;

typedef struct
{
  void            *value;
  PbDestroyNotify  notify;
} PrivateBox;

static VOID NTAPI
private_box_callback (PVOID data)
{
  PrivateBox *box = data;

  if (box->notify && box->value)
    box->notify (box->value);
  pb_free (box);
}

static DWORD
get_fls_index (PbPrivate *key)
{
  uintptr_t v = (uintptr_t) pb_atomic_pointer_get ((void *const volatile *) &key->p);

  if (PB_UNLIKELY (!v))
    {
      pb_mutex_lock (&private_mutex);
      v = (uintptr_t) key->p;
      if (!v)
        {
          DWORD index = FlsAlloc (private_box_callback);

          if (index == FLS_OUT_OF_INDEXES)
            pb_error ("Cannot create a thread-specific key");
          v = (uintptr_t) index + 1;
          pb_atomic_pointer_compare_and_exchange (&key->p, NULL, (void *) v);
        }
      pb_mutex_unlock (&private_mutex);
    }

  return (DWORD) (v - 1);
}

/* The box of this thread for the key. It is created when the value is set. */
static PrivateBox *
get_box (PbPrivate *key, bool create)
{
  DWORD index = get_fls_index (key);
  PrivateBox *box = FlsGetValue (index);

  if (!box && create)
    {
      box = pb_new0 (PrivateBox, 1);
      box->notify = key->notify;
      FlsSetValue (index, box);
    }

  return box;
}

void *
pb_private_get (PbPrivate *key)
{
  PrivateBox *box = get_box (key, false);

  return box ? box->value : NULL;
}

void
pb_private_set (PbPrivate *key, void *value)
{
  get_box (key, true)->value = value;
}

void
pb_private_replace (PbPrivate *key, void *value)
{
  PrivateBox *box = get_box (key, true);
  void *old = box->value;

  box->value = value;
  if (old && key->notify)
    key->notify (old);
}

struct _PbThread
{
  HANDLE        handle;
  int           ref_count;
  PbThreadFunc  func;
  void         *data;
};

static void
thread_unref (PbThread *thread)
{
  if (pb_atomic_int_dec_and_test (&thread->ref_count))
    {
      CloseHandle (thread->handle);
      pb_free (thread);
    }
}

static unsigned __stdcall
thread_start (void *arg)
{
  PbThread *thread = arg;

  thread->func (thread->data);
  thread_unref (thread);

  return 0;
}

PbThread *
pb_thread_new (const char *name, PbThreadFunc func, void *data)
{
  PbThread *thread = pb_new0 (PbThread, 1);

  (void) name;
  thread->ref_count = 2;
  thread->func = func;
  thread->data = data;
  thread->handle = (HANDLE) _beginthreadex (NULL, 0, thread_start, thread, 0, NULL);
  if (!thread->handle)
    pb_error ("Cannot create a thread");

  return thread;
}

void
pb_thread_unref (PbThread *thread)
{
  thread_unref (thread);
}

#elif defined(PANGO_THREADS_NONE)

/* ------------------------------------------------------------------ */
/* No threads: all locks do nothing                                     */
/* ------------------------------------------------------------------ */

void pb_mutex_init    (PbMutex *mutex) { (void) mutex; }
void pb_mutex_clear   (PbMutex *mutex) { (void) mutex; }
void pb_mutex_lock    (PbMutex *mutex) { (void) mutex; }
bool pb_mutex_trylock (PbMutex *mutex) { (void) mutex; return true; }
void pb_mutex_unlock  (PbMutex *mutex) { (void) mutex; }

void pb_rec_mutex_init    (PbRecMutex *mutex) { (void) mutex; }
void pb_rec_mutex_clear   (PbRecMutex *mutex) { (void) mutex; }
void pb_rec_mutex_lock    (PbRecMutex *mutex) { (void) mutex; }
bool pb_rec_mutex_trylock (PbRecMutex *mutex) { (void) mutex; return true; }
void pb_rec_mutex_unlock  (PbRecMutex *mutex) { (void) mutex; }

void pb_cond_init      (PbCond *cond) { (void) cond; }
void pb_cond_clear     (PbCond *cond) { (void) cond; }
void pb_cond_signal    (PbCond *cond) { (void) cond; }
void pb_cond_broadcast (PbCond *cond) { (void) cond; }

void
pb_cond_wait (PbCond *cond, PbMutex *mutex)
{
  /* Nobody can wake us. */
  (void) cond;
  (void) mutex;
  pb_error ("pb_cond_wait() with no threads: the program would wait for ever");
}

/* There is one thread, so one value for each key. A key has no notify call
 * at the end of the program.
 */

void *
pb_private_get (PbPrivate *key)
{
  return key->future1;
}

void
pb_private_set (PbPrivate *key, void *value)
{
  key->future1 = value;
}

void
pb_private_replace (PbPrivate *key, void *value)
{
  void *old = key->future1;

  key->future1 = value;
  if (old && key->notify)
    key->notify (old);
}

PbThread *
pb_thread_new (const char *name, PbThreadFunc func, void *data)
{
  (void) name;
  (void) func;
  (void) data;

  return NULL;
}

void
pb_thread_unref (PbThread *thread)
{
  (void) thread;
}

#endif
