/* Self-test for the Win32-backed pthread layer: the things a wrong implementation gets wrong.
 *
 * Every check prints PASS or FAIL, and the program exits non-zero if anything failed. Run it before
 * this layer replaces libwinpthread-1.dll, not after.
 */
#include <stdio.h>
#include <string.h>

#include "pthread.h"

#define THREADS 8
#define PER_THREAD 50000

static pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;
static long counter;
static int failures;

static void check(const char *what, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

static void *bump(void *arg) {
    (void)arg;
    for (int i = 0; i < PER_THREAD; i++) {
        pthread_mutex_lock(&counter_mutex);
        counter++;
        pthread_mutex_unlock(&counter_mutex);
    }
    return (void *)(long)42;
}

/* condition variable: producer waits for the flag, consumer sets it */
static pthread_mutex_t flag_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t flag_cond = PTHREAD_COND_INITIALIZER;
static int flag;

static void *waiter(void *arg) {
    (void)arg;
    pthread_mutex_lock(&flag_mutex);
    while (!flag) pthread_cond_wait(&flag_cond, &flag_mutex);
    pthread_mutex_unlock(&flag_mutex);
    return NULL;
}

static void *setter(void *arg) {
    (void)arg;
    pthread_mutex_lock(&flag_mutex);
    flag = 1;
    pthread_cond_broadcast(&flag_cond);
    pthread_mutex_unlock(&flag_mutex);
    return NULL;
}

static pthread_once_t once_ctl = PTHREAD_ONCE_INIT;
static int once_count;

static void once_body(void) { once_count++; }

static void *once_thread(void *arg) {
    (void)arg;
    pthread_once(&once_ctl, once_body);
    return NULL;
}

static pthread_key_t tls_key;

static void *tls_thread(void *arg) {
    long id = (long)arg;
    pthread_setspecific(tls_key, (void *)id);
    for (int i = 0; i < 1000; i++) {
        if ((long)pthread_getspecific(tls_key) != id) return (void *)-1;
    }
    return (void *)id;
}

static sem_t sem;
static long sem_total;

static void *sem_consumer(void *arg) {
    (void)arg;
    for (int i = 0; i < 100; i++) {
        sem_wait(&sem);
        sem_total++;
    }
    return NULL;
}

static void *trylock_probe(void *arg) {
    (void)arg;
    int rc = pthread_mutex_trylock(&counter_mutex);
    if (rc == 0) pthread_mutex_unlock(&counter_mutex);
    return rc != 0 ? (void *)1 : NULL;
}

int main(void) {
    /* 1. mutual exclusion across threads */
    counter = 0;
    pthread_t t[THREADS];
    for (int i = 0; i < THREADS; i++) {
        if (pthread_create(&t[i], NULL, bump, NULL) != 0) { printf("FAIL create\n"); return 1; }
    }
    void *rv = NULL;
    for (int i = 0; i < THREADS; i++) pthread_join(t[i], &rv);
    check("mutual exclusion counts every increment", counter == (long)THREADS * PER_THREAD);
    check("join returns the thread result", rv == (void *)(long)42);

    /* 2. condition variable handshake */
    pthread_t w, s;
    flag = 0;
    pthread_create(&w, NULL, waiter, NULL);
    pthread_create(&s, NULL, setter, NULL);
    pthread_join(w, NULL);
    pthread_join(s, NULL);
    check("condition variable wakes the waiter", flag == 1);

    /* 3. timed wait times out instead of hanging */
    pthread_mutex_lock(&flag_mutex);
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += 50 * 1000000L;
    if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
    int rc = pthread_cond_timedwait(&flag_cond, &flag_mutex, &ts);
    pthread_mutex_unlock(&flag_mutex);
    check("timed wait reports ETIMEDOUT (110)", rc == 110);

    /* 4. once runs exactly once across threads */
    once_count = 0;
    pthread_t o[THREADS];
    for (int i = 0; i < THREADS; i++) pthread_create(&o[i], NULL, once_thread, NULL);
    for (int i = 0; i < THREADS; i++) pthread_join(o[i], NULL);
    check("pthread_once runs exactly once", once_count == 1);

    /* 5. thread-local storage stays per-thread */
    pthread_key_create(&tls_key, NULL);
    pthread_t k[THREADS];
    int tls_ok = 1;
    for (long i = 0; i < THREADS; i++) pthread_create(&k[i], NULL, tls_thread, (void *)(i + 1));
    for (int i = 0; i < THREADS; i++) {
        void *got = NULL;
        pthread_join(k[i], &got);
        if (got == (void *)-1) tls_ok = 0;
    }
    check("thread-local storage is per thread", tls_ok);

    /* 6. semaphore delivers exactly the posted count */
    sem_init(&sem, 0, 0);
    sem_total = 0;
    pthread_t sc;
    pthread_create(&sc, NULL, sem_consumer, NULL);
    for (int i = 0; i < 100; i++) sem_post(&sem);
    pthread_join(sc, NULL);
    sem_destroy(&sem);
    check("semaphore delivers every post", sem_total == 100);

    /* 7. trylock from another thread does not block on a held mutex.
     * Our mutexes are recursive (a CRITICAL_SECTION underneath), so a trylock from the owning thread
     * succeeds by design -- asserting POSIX's non-recursive behaviour here would test the wrong
     * contract. What matters is that a second thread gets EBUSY instead of waiting. */
    pthread_mutex_lock(&counter_mutex);
    pthread_t probe;
    pthread_create(&probe, NULL, trylock_probe, NULL);
    void *probe_rc = NULL;
    pthread_join(probe, &probe_rc);
    pthread_mutex_unlock(&counter_mutex);
    check("trylock from another thread reports busy", probe_rc != NULL);

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
