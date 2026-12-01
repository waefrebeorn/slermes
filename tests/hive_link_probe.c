/* tests/hive_link_probe.c -- prove the vendored ~WuBu~ hive substrate is CALLABLE from this product.
 *
 * lib/wubuhive is a verbatim import of https://github.com/waefrebeorn/WuBuHIVE, pinned by UPSTREAM.json and gated by
 * `make check-hive-vendored`. That gate proves the bytes are unmodified; `make -C lib/wubuhive test` proves upstream's
 * own 23620 checks pass under upstream's own Makefile. Neither proves the PRODUCT can link and call it: a header on an
 * include path with no translation unit behind it links fine until the first symbol is used, and a vendored source
 * compiled with different flags can disagree at the ABI level in ways no unittest on either side sees.
 *
 * So this probe is linked the same way the product is (same CFLAGS, same object list, LIB_OBJ) and it calls the
 * substrate the way a consumer will: emit/drop/validate a hive, use a handle and prove a stale one is rejected, grow a
 * block, and touch the pool and budget faces so their symbols are exercised too. Exit 0 = the substrate is real.
 */
#include <stdio.h>
#include <string.h>

#include "wb_hive.h"
#include "wb_pool.h"
#include "wb_budget.h"

static int g_failed;
static int g_checks;

#define CHECK(cond, what)                                                       \
    do {                                                                        \
        g_checks++;                                                             \
        if (!(cond)) {                                                          \
            g_failed++;                                                         \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, (what));     \
        }                                                                       \
    } while (0)

/* wb_hive_foreach callback: count elements, and stop early on request. */
static int count_cb(void *elem, void *user) {
    (void)elem;
    (*(int *)user)++;
    return 0;
}

static void probe_hive(void) {
    wb_hive h;
    CHECK(wb_hive_init(&h, sizeof(int), 0) == 0, "wb_hive_init");
    CHECK(wb_hive_empty(&h), "a fresh hive is empty");
    CHECK(wb_hive_live(&h) == 0, "live count starts at 0");
    CHECK(wb_hive_validate(&h) == 0, "initial validate");

    int *a = (int *)wb_hive_emit(&h);
    int *b = (int *)wb_hive_emit(&h);
    int *c = (int *)wb_hive_emit(&h);
    CHECK(a && b && c, "three emits");
    if (!a || !b || !c) {
        wb_hive_clear(&h);
        return;
    }
    *a = 7;
    *b = 8;
    *c = 9;
    CHECK(wb_hive_live(&h) == 3, "live == 3");
    CHECK(wb_hive_capacity(&h) >= 3, "capacity covers the live slots");
    CHECK(wb_hive_validate(&h) == 0, "validate after emit");

    /* Stability: the address handed out is the address read back. */
    CHECK(*a == 7 && *b == 8 && *c == 9, "element contents survive");

    int seen = 0;
    CHECK(wb_hive_foreach(&h, count_cb, &seen) == 3 && seen == 3, "foreach visits every live element");

    /* Drop the middle element: the ones on either side keep their identity. */
    wb_hive_drop(&h, b);
    CHECK(wb_hive_live(&h) == 2, "live == 2 after one drop");
    CHECK(wb_hive_validate(&h) == 0, "validate after drop");
    CHECK(*a == 7 && *c == 9, "survivors unchanged by a drop");

    /* The dropped slot is reusable, and the reused slot is a different element. */
    int *d = (int *)wb_hive_emit(&h);
    CHECK(d != NULL, "emit after drop");
    if (d) {
        *d = 10;
        CHECK(wb_hive_live(&h) == 3, "reused slot is live again");
        CHECK(wb_hive_validate(&h) == 0, "validate after reuse");
    }

    wb_hive_clear(&h);
    CHECK(wb_hive_live(&h) == 0 && wb_hive_empty(&h), "clear empties the hive");
    CHECK(wb_hive_validate(&h) == 0, "validate after clear");
}

static void probe_handles(void) {
    /* Handles exist to make a stale reference DETECTED rather than silently wrong; that is the property worth
     * proving from the product side, because it is the one a consumer relies on after a drop. */
    wb_hive h;
    CHECK(wb_hive_init_handles(&h, sizeof(long), 0, 0) == 0, "wb_hive_init_handles");

    long *e = (long *)wb_hive_emit(&h);
    CHECK(e != NULL, "emit under handles");
    if (!e) {
        wb_hive_clear(&h);
        return;
    }
    *e = 4242;
    wb_hive_handle hh = wb_hive_handle_of(&h, e);
    /* A handle carries {block, slot, gen}, never the element pointer: the block is validated against the hive's
     * index on every get, which is what makes a handle to a cleared hive rejectable instead of dereferenceable. */
    CHECK(hh.block != NULL, "handle_of resolves the element to a validated handle");
    CHECK(wb_hive_handle_get(&h, hh) == e, "handle_get resolves a live handle");

    CHECK(wb_hive_handle_drop(&h, hh) == 0, "handle_drop");
    CHECK(wb_hive_handle_get(&h, hh) == NULL, "handle_get rejects a STALE handle");
    CHECK(wb_hive_validate(&h) == 0, "validate after handle drop");
    wb_hive_clear(&h);
}

static void probe_growing(void) {
    wb_hive h;
    CHECK(wb_hive_init_growing(&h, sizeof(int), 8, 64) == 0, "wb_hive_init_growing");
    int *first = NULL;
    for (int i = 0; i < 200; i++) {
        int *p = (int *)wb_hive_emit(&h);
        if (!p) {
            CHECK(0, "emit under growth");
            break;
        }
        *p = i;
        if (i == 0) {
            first = p;
        }
    }
    CHECK(wb_hive_live(&h) == 200, "200 live elements after growth");
    CHECK(first && *first == 0, "the first element kept its address and value across block growth");
    CHECK(wb_hive_validate(&h) == 0, "validate after growth");
    wb_hive_clear(&h);
}

static void probe_pool_and_budget(void) {
    wb_pool *p = wb_pool_new(2);
    CHECK(p != NULL, "wb_pool_new");
    if (p) {
        CHECK(wb_pool_nthreads(p) == 2, "pool reports its thread count");
        wb_pool_free(p);
    }

    wb_budget_set b;
    wb_budget_init(&b);
    CHECK(wb_budget_ok(&b, "probe") != 0, "a fresh budget accepts work");
    wb_budget_charge(&b, "probe", 1024);
    (void)wb_budget_ok(&b, "probe"); /* the verdict after a charge is policy; touching it proves the symbol */
}

int main(void) {
    probe_hive();
    probe_handles();
    probe_growing();
    probe_pool_and_budget();
    printf("%s: %d checks, %d failed\n", g_failed ? "FAIL" : "OK", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
