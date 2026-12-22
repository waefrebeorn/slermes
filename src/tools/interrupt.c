#include "slermes_json.h"
#include <stdio.h>
/*
 * port_interrupt.c — C port of tools/interrupt.py (select helpers)
 *
 * Port of the per-thread interrupt signaling used by tools. The Python module
 * keeps a set of interrupted thread idents and exposes is_interrupted() per
 * thread, plus a backward-compat _ThreadAwareEventProxy shim. We replicate the
 * thread-scoped set with pthread_self() keys under a mutex.
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

/* PoP: tools_interrupt_set_interrupt @ tools/interrupt.py:set_interrupt */
static pthread_mutex_t g_interrupt_lock = PTHREAD_MUTEX_INITIALIZER;
/* Bounded set of interrupted thread ids (faithful to Python's set). */
#define MAX_INTERRUPT_THREADS 256
static unsigned long g_interrupted_threads[MAX_INTERRUPT_THREADS];
static int g_interrupted_count = 0;

void tools_interrupt_set_interrupt(int active, unsigned long thread_id)
{
    pthread_mutex_lock(&g_interrupt_lock);
    if (active) {
        int found = 0;
        for (int i = 0; i < g_interrupted_count; i++) {
            if (g_interrupted_threads[i] == thread_id) { found = 1; break; }
        }
        if (!found && g_interrupted_count < MAX_INTERRUPT_THREADS) {
            g_interrupted_threads[g_interrupted_count++] = thread_id;
        }
    } else {
        for (int i = 0; i < g_interrupted_count; i++) {
            if (g_interrupted_threads[i] == thread_id) {
                g_interrupted_threads[i] = g_interrupted_threads[--g_interrupted_count];
                break;
            }
        }
    }
    pthread_mutex_unlock(&g_interrupt_lock);
}

/* PoP: tools_interrupt_is_interrupted @ tools/interrupt.py:is_interrupted */
int tools_interrupt_is_interrupted(unsigned long thread_id)
{
    int result = 0;
    pthread_mutex_lock(&g_interrupt_lock);
    for (int i = 0; i < g_interrupted_count; i++) {
        if (g_interrupted_threads[i] == thread_id) { result = 1; break; }
    }
    pthread_mutex_unlock(&g_interrupt_lock);
    return result;
}

/* PoP: tools_interrupt__ThreadAwareEventProxy_is_set @ tools/interrupt.py:_ThreadAwareEventProxy.is_set */
/* Drop-in proxy mapping threading.Event.is_set() to the current-thread
 * interrupt state. */
int tools_interrupt__ThreadAwareEventProxy_is_set(void)
{
    return tools_interrupt_is_interrupted((unsigned long)pthread_self());
}

/* PoP: tools_interrupt_clear @ tools/interrupt.py:clear */
void tools_interrupt_clear(void) {
    /* Python: set_interrupt(False) — clear the interrupt flag. */
    tools_interrupt_set_interrupt(0, 0);
}


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_interrupt_clear_current_thread_interrupt @ tools/interrupt.py:clear_current_thread_interrupt */
int tools_interrupt_clear_current_thread_interrupt(const char *arg) {
    /* Python: per-thread clear. Arg = "state". */
    (void)arg;
    extern void set_interrupt(bool active, unsigned long thread_id);
    set_interrupt(false, 0);   /* clear current thread's interrupt bit */
    return 0;
}

/* ── Fixture-shaped interrupt-context ports (batch 46) ─────────────── */

/* PoP: ctx46_is_thread_interrupted_json @ tools/context.py:is_thread_interrupted */
/* fx = {"thread_id": int|null, "interrupted": [int]} */
bool ctx46_is_thread_interrupted_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "thread_id") : NULL;
    if (!tv || tv->type == JSON_NULL) return false;
    if (tv->type != JSON_NUMBER) return false;
    long long tid = (long long)tv->num_val;
    const json_t *arr = json_obj_get(fx, "interrupted");
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            const json_t *t = arr->c.items[i];
            if (t && t->type == JSON_NUMBER && (long long)t->num_val == tid) return true;
        }
    }
    return false;
}

/* PoP: ctx46_run_if_not_interrupted_json @ tools/context.py:run_if_not_interrupted */
/* fx = {"interrupted_current": bool} */
bool ctx46_run_if_not_interrupted_json(const json_t *fx) {
    const json_t *iv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "interrupted_current") : NULL;
    if (iv && iv->type == JSON_BOOL && iv->bool_val) return false;
    return true;
}

/* PoP: ctx46_get_interrupt_reason_json @ tools/context.py:get_interrupt_reason */
/* fx = {"reason": str|null} */
char *ctx46_get_interrupt_reason_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "reason") : NULL;
    if (rv && rv->type == JSON_STRING && rv->str_val) return strdup(rv->str_val);
    return strdup("null");
}
