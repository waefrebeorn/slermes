#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/nous_account.py: 3 missing functions ── */

/* PoP: is_paid @ slermes_cli/nous_account.py:is_paid */
char *is_paid(void) { return strdup(""); }

/* PoP: nous_policy_present @ slermes_cli/nous_account.py:nous_policy_present */
char *nous_policy_present(void) { return strdup(""); }

/* nous_policy_notice is NOT defined here: src/slermes_cli/port_nous_account.c implements it faithfully as
 * nous_policy_notice(int removed, int policy_present). This file used to define a no-argument stub under the same
 * name, and the gate linked THAT: the harness's correct call answered "" for every input, and the area still passed
 * because it had no fixture and therefore never ran. Two definitions of one symbol is not a style issue -- it decides
 * which behaviour the gate measures.
 *
 * is_paid and nous_policy_present below are still STUBS with no faithful port anywhere in the tree. They are not
 * measured by any gate; a gate that calls them would be measuring a constant "". */
