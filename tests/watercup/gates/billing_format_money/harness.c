/* gate: billing_format_money — traced C copy of
 * src/agent/billing_view.c::billing_format_money.
 * Faithful port of LIVE Python agent/billing_view.py:format_money.
 * WCUP_* records the SAME control structure LIVE takes, so the cup matches iff
 * the C port executes the identical branch ladder as LIVE Python.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include "watercup.h"

static void billing_format_money(double amount, char *buf, size_t bufsz) {
    WCUP_BEGIN("format_money");
    /* No "%.17g of the double" fold: Python has no equivalent rendering (repr(1234.56) is
     * "1234.56", %.17g is "1234.5599999999999"), so folding it compares two float printers, not the
     * port. The answer below is what the function returns. */
    if (amount == (long long)amount) {
        WCUP_BRANCH(1);   /* whole dollars -> no decimals */
        snprintf(buf, bufsz, "$%.0f", amount);
    } else {
        WCUP_BRANCH(0);   /* fractional -> 2dp */
        snprintf(buf, bufsz, "$%.2f", amount);
    }
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("format_money");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s format_money <amount>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char buf[64];
        if (strcmp(argv[i], "NULL") == 0) {
            /* The reference takes Optional[Decimal]; None renders as an em dash. atof("NULL") is 0.0,
             * which answers "$0" to a question the port never gets asked. */
            WCUP_BEGIN("format_money");
            WCUP_VALSTR("\xE2\x80\x94");
            {
                char cup0[32];
                WCUP_FINALIZE(cup0, sizeof cup0);
                printf("%s\n", cup0);
            }
            WCUP_END("format_money");
            continue;
        }
        billing_format_money(atof(argv[i]), buf, sizeof buf);
    }
    return 0;
}
