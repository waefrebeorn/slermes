#ifndef SLERMES_PTHREAD_COMPAT_H
#define SLERMES_PTHREAD_COMPAT_H

/* POSIX threads over Win32, in C11.
 *
 * libwinpthread-1.dll is the last small dependency the binary carries: 37 imports (threads, mutexes,
 * condition variables, rwlocks' neighbours, keys, once, semaphores, clock_gettime, nanosleep). The
 * static archive cannot be used -- it is built against msvcrt while this toolchain is ucrt, and
 * linking it dead-ends on __imp___msvcrt_assert -- so the surface is implemented here instead.
 *
 * Types are opaque-buffer plus lazy initialisation: that keeps PTHREAD_MUTEX_INITIALIZER a static
 * initialiser, which POSIX code relies on, without needing a constructor or a Windows handle at
 * compile time.
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sler_pthread *pthread_t;
typedef struct { volatile long ready; void *impl; } pthread_mutex_t;
typedef struct { volatile long ready; void *impl; } pthread_cond_t;
typedef struct { volatile long ready; void *impl; } pthread_rwlock_t;
typedef struct { volatile long ready; void *impl; } sem_t;
typedef unsigned int pthread_key_t;
typedef int pthread_once_t;

#define PTHREAD_MUTEX_INITIALIZER { 0, 0 }
#define PTHREAD_COND_INITIALIZER  { 0, 0 }
#define PTHREAD_RWLOCK_INITIALIZER { 0, 0 }
#define PTHREAD_ONCE_INIT 0

/* Our mutexes are recursive whatever the initialiser says, so the aliases are the same value. */
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER    PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_ERRORCHECK_MUTEX_INITIALIZER   PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_NORMAL_MUTEX_INITIALIZER_NP    PTHREAD_MUTEX_INITIALIZER

#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1

#define PTHREAD_MUTEX_NORMAL     0
#define PTHREAD_MUTEX_RECURSIVE  1
#define PTHREAD_MUTEX_ERRORCHECK 2
#define PTHREAD_MUTEX_DEFAULT    PTHREAD_MUTEX_NORMAL

#define PTHREAD_CANCELED ((void *)-1)

typedef struct { int detachstate; } pthread_attr_t;
typedef struct { int type; } pthread_mutexattr_t;
typedef struct { int clock; } pthread_condattr_t;
typedef struct { int dummy; } pthread_rwlockattr_t;

#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1

int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start)(void *), void *arg);
int pthread_join(pthread_t thread, void **retval);
int pthread_detach(pthread_t thread);
void pthread_exit(void *retval);
pthread_t pthread_self(void);
int pthread_equal(pthread_t a, pthread_t b);
int pthread_cancel(pthread_t thread);
int pthread_kill(pthread_t thread, int sig);

int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int state);

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *m);
int pthread_mutex_lock(pthread_mutex_t *m);
int pthread_mutex_trylock(pthread_mutex_t *m);
int pthread_mutex_unlock(pthread_mutex_t *m);
int pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *abs_timeout);
int pthread_mutex_timedlock64(pthread_mutex_t *m, const struct _timespec64 *abs_timeout);
int pthread_mutexattr_init(pthread_mutexattr_t *attr);
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr);
int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type);

int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *attr);
int pthread_cond_destroy(pthread_cond_t *c);
int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m);
int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *abstime);
int pthread_cond_timedwait64(pthread_cond_t *c, pthread_mutex_t *m, const struct _timespec64 *abstime);
int pthread_cond_signal(pthread_cond_t *c);
int pthread_cond_broadcast(pthread_cond_t *c);
int pthread_condattr_init(pthread_condattr_t *attr);
int pthread_condattr_destroy(pthread_condattr_t *attr);
int pthread_condattr_setclock(pthread_condattr_t *attr, int clock_id);

int pthread_once(pthread_once_t *once, void (*init)(void));
int pthread_key_create(pthread_key_t *key, void (*destructor)(void *));
int pthread_setspecific(pthread_key_t key, const void *value);
void *pthread_getspecific(pthread_key_t key);

int pthread_rwlock_rdlock(pthread_rwlock_t *rw);
int pthread_rwlock_wrlock(pthread_rwlock_t *rw);
int pthread_rwlock_unlock(pthread_rwlock_t *rw);

int sem_init(sem_t *sem, int pshared, unsigned int value);
int sem_destroy(sem_t *sem);
int sem_post(sem_t *sem);
int sem_wait(sem_t *sem);
int sem_trywait(sem_t *sem);

int clock_gettime(int clock_id, struct timespec *tp);
int clock_gettime64(int clock_id, struct _timespec64 *tp);
int nanosleep(const struct timespec *req, struct timespec *rem);
int nanosleep64(const struct _timespec64 *req, struct _timespec64 *rem);
int sched_yield(void);

#ifdef __cplusplus
}
#endif

#endif
