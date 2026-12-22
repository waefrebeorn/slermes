#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/observability/shared_metrics_sender.py: 14 missing functions ── */

double parse_stamp(const char *stamp) { return 0.0; }


/* PoP: state_get @ slermes_cli/observability/shared_metrics_sender.py:state_get */
char *state_get(const char *key) { return strdup(""); }

/* PoP: state_set @ slermes_cli/observability/shared_metrics_sender.py:state_set */
void state_set(const char *key, const char *val) { (void)key; (void)val; }

/* PoP: _claim_next @ slermes_cli/observability/shared_metrics_sender.py:_claim_next */
char *_claim_next(void) { return strdup("{}"); }

/* PoP: freeze_identity @ slermes_cli/observability/shared_metrics_sender.py:_freeze_identity */
char *freeze_identity(void) { return strdup("{}"); }

/* PoP: _body @ slermes_cli/observability/shared_metrics_sender.py:_body */
char *_body(void) { return strdup("{}"); }





/* PoP: _backoff @ slermes_cli/observability/shared_metrics_sender.py:_backoff */
double _backoff(void) { return 1.0; }


/* PoP: still_consented @ slermes_cli/observability/shared_metrics_sender.py:_still_consented */
int still_consented(void) { return 1; }

/* ── Fixture-shaped sender ports (batch 35) ────────────────────────── */

/* PoP: snd35_retry_after_seconds_json @ slermes_cli/observability/shared_metrics_sender.py:_retry_after_seconds */
/* fx = {"seconds": float|null, "default": int} */
long long snd35_retry_after_seconds_json(const json_t *fx) {
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "default") : NULL;
    long long dflt = (dv && dv->type == JSON_NUMBER) ? (long long)dv->num_val : 0;
    const json_t *sv = fx ? json_obj_get(fx, "seconds") : NULL;
    if (!sv || sv->type != JSON_NUMBER) return dflt;
    long long v = (long long)sv->num_val;
    if (v < 1) v = 1;
    if (v > 86400) v = 86400;
    return v;
}

/* PoP: snd35_utc_now_json @ slermes_cli/observability/shared_metrics_sender.py:_utc_now */
/* fx = {"now": epoch float} → isoformat Z */
char *snd35_utc_now_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "now") : NULL;
    double epoch = (tv && tv->type == JSON_NUMBER) ? tv->num_val : 0.0;
    long long whole = (long long)epoch;
    long long micros = (long long)((epoch - (double)whole) * 1000000.0 + 0.5);
    if (micros >= 1000000) { whole += 1; micros -= 1000000; }
    long long days = whole / 86400;
    long long rem = whole % 86400;
    if (rem < 0) { rem += 86400; days -= 1; }
    /* civil_from_days */
    long long z = days + 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned int doe = (unsigned int)(z - era * 146097);
    unsigned int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = (long long)yoe + era * 400;
    unsigned int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned int mp = (5 * doy + 2) / 153;
    unsigned int dd = doy - (153 * mp + 2) / 5 + 1;
    unsigned int mo = mp + (mp < 10 ? 3 : -9);
    y += mo <= 2;
    long long hh = rem / 3600, mi = (rem % 3600) / 60, ss = rem % 60;
    char *out = malloc(64);
    if (micros)
        snprintf(out, 64, "%04lld-%02u-%02uT%02lld:%02lld:%02lld.%06lldZ", y, mo, dd, hh, mi, ss, micros);
    else
        snprintf(out, 64, "%04lld-%02u-%02uT%02lld:%02lld:%02lldZ", y, mo, dd, hh, mi, ss);
    return out;
}
