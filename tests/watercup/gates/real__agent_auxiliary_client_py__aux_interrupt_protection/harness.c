/* gate: aux_interrupt_protection -- protected sequence via inc/dec ports */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool auxc_aux_interrupt_protected(void);
extern void aux_interrupt_protected_inc(void);
extern void aux_interrupt_protected_dec(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("aux_interrupt_protection");
        char *err = NULL;
        (void)json_parse(argv[i], &err);
        int before = auxc_aux_interrupt_protected() ? 1 : 0;
        aux_interrupt_protected_inc();
        int inside = auxc_aux_interrupt_protected() ? 1 : 0;
        aux_interrupt_protected_dec();
        int after = auxc_aux_interrupt_protected() ? 1 : 0;
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d:%d", before, inside, after);
        WCUP_VALSTR(pack);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("aux_interrupt_protection");
    }
    return 0;
}
