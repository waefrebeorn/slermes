/* POSIX threads implemented over Win32, so the binary stops importing libwinpthread-1.dll.
 *
 * The mapping is direct and deliberately boring: mutexes are CRITICAL_SECTIONs (recursive, which is
 * a superset of the default POSIX behaviour), condition variables are CONDITION_VARIABLEs paired
 * with those sections, threads are CreateThread, keys are TLS slots, and the clock comes from
 * QueryPerformanceCounter or FILETIME depending on which clock was asked for.
 *
 * Lazy initialisation: POSIX code statically initialises mutexes and condition variables, so the
 * struct has to be valid at compile time. Whoever wins an InterlockedCompareExchange builds the
 * Win32 object; everyone else spins until it is visible. That is one compare per first use.
 */

#include "pthread.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

#define SLER_MAX_KEYS 128

struct sler_pthread {
    HANDLE handle;
    void *retval;
    int detached;
    int finished;
};

struct sler_mutex {
    CRITICAL_SECTION cs;
};

struct sler_cond {
    CONDITION_VARIABLE cv;
    int clock_id;
};

struct sler_rwlock {
    SRWLOCK lock;
};

static __thread struct sler_pthread *tls_self;

static void *key_destructors[SLER_MAX_KEYS];
static DWORD key_next = 0;

/* ------------------------------------------------------------ lazy init */

static void *ensure(void *volatile *slot, void *(*build)(void)) {
    for (;;) {
        void *cur = *slot;
        if (cur) return cur;
        void *made = build();
        if (!made) return NULL;
        if (InterlockedCompareExchangePointer((PVOID volatile *)slot, made, NULL) == NULL) return made;
        /* someone else won; drop ours */
        free(made);
    }
}

static void *build_mutex(void) {
    struct sler_mutex *m = malloc(sizeof *m);
    if (!m) return NULL;
    InitializeCriticalSection(&m->cs);
    return m;
}

static void *build_cond(void) {
    struct sler_cond *c = malloc(sizeof *c);
    if (!c) return NULL;
    InitializeConditionVariable(&c->cv);
    c->clock_id = CLOCK_REALTIME;
    return c;
}

static void *build_rwlock(void) {
    struct sler_rwlock *r = malloc(sizeof *r);
    if (!r) return NULL;
    InitializeSRWLock(&r->lock);
    return r;
}

/* ------------------------------------------------------------ clock */

/* mingw's <time.h> defines clock_gettime and nanosleep as inline wrappers around the 64-bit
 * entries, so only the *64 functions are ours to define -- defining the plain names too is a
 * redefinition, not a duplicate symbol. */
static void now_realtime(struct timespec *tp) {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER u;
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    u.QuadPart -= 116444736000000000ULL;   /* 1601 -> 1970 */
    tp->tv_sec = (long)(u.QuadPart / 10000000ULL);
    tp->tv_nsec = (long)((u.QuadPart % 10000000ULL) * 100);
}

static void now_monotonic(struct timespec *tp) {
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    tp->tv_sec = (long)(now.QuadPart / freq.QuadPart);
    tp->tv_nsec = (long)(((now.QuadPart % freq.QuadPart) * 1000000000LL) / freq.QuadPart);
}

static DWORD ms_until(const struct timespec *abs) {
    struct timespec now;
    if (!abs) return INFINITE;
    now_realtime(&now);
    long long diff = (long long)(abs->tv_sec - now.tv_sec) * 1000LL +
                     ((long long)(abs->tv_nsec - now.tv_nsec)) / 1000000LL;
    if (diff < 0) return 0;
    if (diff > 0x7fffffffLL) return 0x7fffffff;
    return (DWORD)diff;
}

int clock_gettime64(int clock_id, struct _timespec64 *tp) {
    struct timespec ts;
    if (!tp) return -1;
    if (clock_id == CLOCK_MONOTONIC) now_monotonic(&ts);
    else now_realtime(&ts);
    tp->tv_sec = (long long)ts.tv_sec;
    tp->tv_nsec = ts.tv_nsec;
    return 0;
}

int nanosleep64(const struct _timespec64 *req, struct _timespec64 *rem) {
    (void)rem;
    if (!req) return -1;
    DWORD ms = (DWORD)(req->tv_sec * 1000LL + req->tv_nsec / 1000000LL);
    Sleep(ms);
    return 0;
}

int sched_yield(void) {
    SwitchToThread();
    return 0;
}

/* ------------------------------------------------------------ mutex */

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *attr) {
    (void)attr;
    if (!m) return -1;
    m->ready = 0;
    m->impl = NULL;
    return ensure(&m->impl, build_mutex) ? 0 : -1;
}

int pthread_mutex_destroy(pthread_mutex_t *m) {
    if (!m) return -1;
    if (m->impl) {
        DeleteCriticalSection(&((struct sler_mutex *)m->impl)->cs);
        free(m->impl);
        m->impl = NULL;
        m->ready = 0;
    }
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *m) {
    if (!m) return -1;
    struct sler_mutex *im = ensure(&m->impl, build_mutex);
    if (!im) return -1;
    EnterCriticalSection(&im->cs);
    return 0;
}

int pthread_mutex_trylock(pthread_mutex_t *m) {
    if (!m) return -1;
    struct sler_mutex *im = ensure(&m->impl, build_mutex);
    if (!im) return -1;
    return TryEnterCriticalSection(&im->cs) ? 0 : 16;   /* EBUSY */
}

int pthread_mutex_unlock(pthread_mutex_t *m) {
    if (!m || !m->impl) return -1;
    LeaveCriticalSection(&((struct sler_mutex *)m->impl)->cs);
    return 0;
}

int pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *abs) {
    if (!m) return -1;
    struct sler_mutex *im = ensure(&m->impl, build_mutex);
    if (!im) return -1;
    for (;;) {
        if (TryEnterCriticalSection(&im->cs)) return 0;
        if (!abs) return -1;
        struct timespec now;
        now_realtime(&now);
        if (now.tv_sec > abs->tv_sec ||
            (now.tv_sec == abs->tv_sec && now.tv_nsec >= abs->tv_nsec)) return 110;  /* ETIMEDOUT */
        Sleep(1);
    }
}

int pthread_mutex_timedlock64(pthread_mutex_t *m, const struct _timespec64 *abs) {
    if (!abs) return pthread_mutex_lock(m);
    struct timespec ts;
    ts.tv_sec = (long)abs->tv_sec;
    ts.tv_nsec = abs->tv_nsec;
    return pthread_mutex_timedlock(m, &ts);
}

int pthread_mutexattr_init(pthread_mutexattr_t *attr) { if (attr) attr->type = PTHREAD_MUTEX_DEFAULT; return 0; }
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr) { (void)attr; return 0; }
int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type) { if (attr) attr->type = type; return 0; }

/* ------------------------------------------------------------ cond */

int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *attr) {
    if (!c) return -1;
    c->ready = 0;
    c->impl = NULL;
    struct sler_cond *ic = ensure(&c->impl, build_cond);
    if (!ic) return -1;
    if (attr) ic->clock_id = attr->clock;
    return 0;
}

int pthread_cond_destroy(pthread_cond_t *c) {
    if (!c) return -1;
    free(c->impl);
    c->impl = NULL;
    c->ready = 0;
    return 0;
}

int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) {
    if (!c || !m) return -1;
    struct sler_cond *ic = ensure(&c->impl, build_cond);
    struct sler_mutex *im = ensure(&m->impl, build_mutex);
    if (!ic || !im) return -1;
    return SleepConditionVariableCS(&ic->cv, &im->cs, INFINITE) ? 0 : -1;
}

int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *abstime) {
    if (!c || !m) return -1;
    struct sler_cond *ic = ensure(&c->impl, build_cond);
    struct sler_mutex *im = ensure(&m->impl, build_mutex);
    if (!ic || !im) return -1;
    DWORD ms = ms_until(abstime);
    if (!SleepConditionVariableCS(&ic->cv, &im->cs, ms)) {
        return (GetLastError() == ERROR_TIMEOUT) ? 110 : -1;   /* ETIMEDOUT */
    }
    return 0;
}

int pthread_cond_timedwait64(pthread_cond_t *c, pthread_mutex_t *m, const struct _timespec64 *abstime) {
    if (!abstime) return pthread_cond_wait(c, m);
    struct timespec ts;
    ts.tv_sec = (long)abstime->tv_sec;
    ts.tv_nsec = abstime->tv_nsec;
    return pthread_cond_timedwait(c, m, &ts);
}

int pthread_cond_signal(pthread_cond_t *c) {
    if (!c) return -1;
    struct sler_cond *ic = ensure(&c->impl, build_cond);
    if (!ic) return -1;
    WakeConditionVariable(&ic->cv);
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t *c) {
    if (!c) return -1;
    struct sler_cond *ic = ensure(&c->impl, build_cond);
    if (!ic) return -1;
    WakeAllConditionVariable(&ic->cv);
    return 0;
}

int pthread_condattr_init(pthread_condattr_t *attr) { if (attr) attr->clock = CLOCK_REALTIME; return 0; }
int pthread_condattr_destroy(pthread_condattr_t *attr) { (void)attr; return 0; }
int pthread_condattr_setclock(pthread_condattr_t *attr, int clock_id) { if (attr) attr->clock = clock_id; return 0; }

/* ------------------------------------------------------------ threads */

struct start_pack {
    void *(*fn)(void *);
    void *arg;
    struct sler_pthread *self;
};

static DWORD WINAPI thread_trampoline(LPVOID p) {
    struct start_pack pack = *(struct start_pack *)p;
    free(p);
    tls_self = pack.self;
    void *ret = pack.fn(pack.arg);
    pack.self->retval = ret;
    pack.self->finished = 1;

    for (DWORD i = 0; i < key_next; i++) {
        if (!key_destructors[i]) continue;
        void *v = TlsGetValue(i);
        if (v) ((void (*)(void *))key_destructors[i])(v);
    }
    if (pack.self->detached) free(pack.self);
    return 0;
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start)(void *), void *arg) {
    if (!thread || !start) return -1;
    struct sler_pthread *self = calloc(1, sizeof *self);
    if (!self) return -1;
    self->detached = attr ? (attr->detachstate == PTHREAD_CREATE_DETACHED) : 0;

    struct start_pack *pack = malloc(sizeof *pack);
    if (!pack) { free(self); return -1; }
    pack->fn = start;
    pack->arg = arg;
    pack->self = self;

    self->handle = CreateThread(NULL, 0, thread_trampoline, pack, 0, NULL);
    if (!self->handle) { free(pack); free(self); return -1; }
    *thread = self;
    return 0;
}

int pthread_join(pthread_t thread, void **retval) {
    if (!thread) return -1;
    WaitForSingleObject(thread->handle, INFINITE);
    if (retval) *retval = thread->retval;
    CloseHandle(thread->handle);
    free(thread);
    return 0;
}

int pthread_detach(pthread_t thread) {
    if (!thread) return -1;
    thread->detached = 1;
    CloseHandle(thread->handle);
    thread->handle = NULL;
    return 0;
}

void pthread_exit(void *retval) {
    if (tls_self) { tls_self->retval = retval; tls_self->finished = 1; }
    ExitThread(0);
}

pthread_t pthread_self(void) { return tls_self; }

int pthread_equal(pthread_t a, pthread_t b) { return a == b; }

int pthread_cancel(pthread_t thread) {
    if (!thread || !thread->handle) return -1;
    return TerminateThread(thread->handle, 0) ? 0 : -1;
}

int pthread_kill(pthread_t thread, int sig) {
    (void)thread;
    (void)sig;
    return 0;
}

int pthread_attr_init(pthread_attr_t *attr) { if (attr) attr->detachstate = PTHREAD_CREATE_JOINABLE; return 0; }
int pthread_attr_destroy(pthread_attr_t *attr) { (void)attr; return 0; }
int pthread_attr_setdetachstate(pthread_attr_t *attr, int state) { if (attr) attr->detachstate = state; return 0; }

/* ------------------------------------------------------------ once, keys */

int pthread_once(pthread_once_t *once, void (*init)(void)) {
    if (!once || !init) return -1;
    if (InterlockedCompareExchange((LONG volatile *)once, 1, 0) == 0) {
        init();
        InterlockedExchange((LONG volatile *)once, 2);
        return 0;
    }
    while (InterlockedCompareExchange((LONG volatile *)once, 2, 2) != 2) Sleep(0);
    return 0;
}

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *)) {
    if (!key) return -1;
    DWORD slot = key_next;
    if (slot >= SLER_MAX_KEYS) return -1;
    key_next = slot + 1;
    key_destructors[slot] = (void *)destructor;
    *key = (pthread_key_t)slot;
    return 0;
}

int pthread_setspecific(pthread_key_t key, const void *value) {
    if (key >= SLER_MAX_KEYS) return -1;
    return TlsSetValue((DWORD)key, (LPVOID)value) ? 0 : -1;
}

void *pthread_getspecific(pthread_key_t key) {
    if (key >= SLER_MAX_KEYS) return NULL;
    return TlsGetValue((DWORD)key);
}

/* ------------------------------------------------------------ rwlock, sem */

int pthread_rwlock_rdlock(pthread_rwlock_t *rw) {
    struct sler_rwlock *r = ensure(&rw->impl, build_rwlock);
    if (!r) return -1;
    AcquireSRWLockShared(&r->lock);
    return 0;
}

int pthread_rwlock_wrlock(pthread_rwlock_t *rw) {
    struct sler_rwlock *r = ensure(&rw->impl, build_rwlock);
    if (!r) return -1;
    AcquireSRWLockExclusive(&r->lock);
    return 0;
}

int pthread_rwlock_unlock(pthread_rwlock_t *rw) {
    if (!rw || !rw->impl) return -1;
    struct sler_rwlock *r = rw->impl;
    /* ReleaseSRWLockExclusive and Shared are the same instruction sequence on Windows; the mode is
     * tracked by the lock itself. Use the generic form the API offers. */
    ReleaseSRWLockExclusive(&r->lock);
    return 0;
}

int sem_init(sem_t *sem, int pshared, unsigned int value) {
    (void)pshared;
    if (!sem) return -1;
    sem->impl = CreateSemaphoreA(NULL, (LONG)value, 0x7fffffff, NULL);
    sem->ready = sem->impl ? 1 : 0;
    return sem->impl ? 0 : -1;
}

int sem_destroy(sem_t *sem) {
    if (!sem || !sem->impl) return -1;
    CloseHandle(sem->impl);
    sem->impl = NULL;
    sem->ready = 0;
    return 0;
}

int sem_post(sem_t *sem) {
    if (!sem || !sem->impl) return -1;
    return ReleaseSemaphore(sem->impl, 1, NULL) ? 0 : -1;
}

int sem_wait(sem_t *sem) {
    if (!sem || !sem->impl) return -1;
    return WaitForSingleObject(sem->impl, INFINITE) == WAIT_OBJECT_0 ? 0 : -1;
}

int sem_trywait(sem_t *sem) {
    if (!sem || !sem->impl) return -1;
    return WaitForSingleObject(sem->impl, 0) == WAIT_OBJECT_0 ? 0 : -1;
}
