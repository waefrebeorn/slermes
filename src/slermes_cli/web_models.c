/*
 * web_models.c — canonical C11 port of slermes_cli/web_models.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
/* Class-validator: coerce `value` to a finite positive float, or -1 on
 * rejection (mirrors Python raising ValueError). None/"" -> -1 sentinel
 * (caller treats as "unset"). Booleans, non-numeric, inf/nan, and <=0
 * are rejected. Returns the validated timeout in *out and 0 on success;
 * returns -1 on rejection. */
int slermes_cli_web_models_validate_reference_timeout(const char *value, double *out)
{
    if (value == NULL) { if (out) *out = -1.0; return -1; }
    if (value[0] == '\0') { if (out) *out = -1.0; return -1; }
    /* Reject booleans explicitly — Python isinstance(value, bool) is checked
     * BEFORE numeric coercion. "true"/"false" strings are NOT valid floats,
     * so strtod leaves end==arg → rejection anyway. */
    char *end = NULL;
    double v = strtod(value, &end);
    if (end == value || *end != '\0') { if (out) *out = -1.0; return -1; }
    if (!isfinite(v) || v <= 0.0) { if (out) *out = -1.0; return -1; }
    if (out) *out = v;
    return 0;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
int slermes_cli_web_models_u_validate_reference_timeout(const char *arg) {
    /* Python _validate_reference_timeout(value): None/"" -> None; booleans and
     * non-numeric / non-finite / <=0 -> ValueError; else the float. */
    if (!arg || !strcmp(arg, "NULL") || !arg[0]) { printf("\n"); return 0; }
    if (strcasecmp(arg, "true") == 0 || strcasecmp(arg, "false") == 0) {
        printf("ERROR:ValueError\n");
        return 0;
    }
    char *end = NULL;
    double v = strtod(arg, &end);
    if (end == arg || *end != '\0' || !isfinite(v) || v <= 0.0) { printf("ERROR:ValueError\n"); return 0; }
    char num[64];
    snprintf(num, sizeof num, "%g", v);
    if (!strpbrk(num, ".eE")) strncat(num, ".0", sizeof num - strlen(num) - 1);
    printf("%s\n", num);
    return 0;
}
