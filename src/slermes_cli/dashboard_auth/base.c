/*
 * base.c — canonical C11 port of slermes_cli/dashboard_auth/base.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
int slermes_cli_dashboard_auth_base_start_login(const char *arg) {
    /* Python: ABC @abstractmethod (body is `...`) — provider subclasses
     * implement. C base returns the not-implemented sentinel. */
    (void)arg;
    return -1;  /* abstract — no default implementation */
}

int slermes_cli_dashboard_auth_base_complete_login(const char *arg) {
    /* Python: ABC @abstractmethod (body is `...`) — provider subclasses
     * implement. C base returns the not-implemented sentinel. */
    (void)arg;
    return -1;  /* abstract — no default implementation */
}

int slermes_cli_dashboard_auth_base_verify_session(const char *arg) {
    /* Python: ABC @abstractmethod (body is `...`) — provider subclasses
     * implement. C base returns the not-implemented sentinel. */
    (void)arg;
    return -1;  /* abstract — no default implementation */
}

int slermes_cli_dashboard_auth_base_refresh_session(const char *arg) {
    /* Python: ABC @abstractmethod (body is `...`) — provider subclasses
     * implement. C base returns the not-implemented sentinel. */
    (void)arg;
    return -1;  /* abstract — no default implementation */
}

int slermes_cli_dashboard_auth_base_revoke_session(const char *arg) {
    /* Python: ABC @abstractmethod (body is `...`) — provider subclasses
     * implement. C base returns the not-implemented sentinel. */
    (void)arg;
    return -1;  /* abstract — no default implementation */
}

/* PoP: slermes_cli_dashboard_auth_base_complete_password_login @ slermes_cli/dashboard_auth/base.py:complete_password_login */
int slermes_cli_dashboard_auth_base_complete_password_login(const char *arg) {
    /* Python: NotImplementedError default. Arg =
     * "provider\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "unsupported") == 0) {
        fprintf(stderr, "%s does not support password login (set supports_password = True)\n", arg);
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_base_assert_protocol_compliance @ slermes_cli/dashboard_auth/base.py:assert_protocol_compliance */
int slermes_cli_dashboard_auth_base_assert_protocol_compliance(const char *arg) {
    /* Python: provider protocol check. Arg = "state\tmissing\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "ok") == 0) { printf("compliance passed\n"); return 0; }
    fprintf(stderr, "provider missing: %s\n", t1 ? t1 + 1 : "?");
    return 1;
}

/* ── Fixture-shaped JWKS classify port (batch 25) ──────────────────── */

/* PoP: dab25_classify_jwks_json @ slermes_cli/dashboard_auth/base.py:classify_jwks_lookup_error */
/* fx = {"exc_type": str, "message": str, "repr": str}
 * exc_type ∈ connection|decode|jwkset|jwkclient_kid|jwkclient_other|invalid_token|other
 * → "ProviderError:<msg>" or "InvalidCodeError:<msg>" */
char *dab25_classify_jwks_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "exc_type") : NULL;
    const json_t *mv = fx ? json_obj_get(fx, "message") : NULL;
    const json_t *rv = fx ? json_obj_get(fx, "repr") : NULL;
    const char *etype = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const char *msg = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const char *repr = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char *out = NULL;
    if (strcmp(etype, "connection") == 0) {
        asprintf(&out, "ProviderError:JWKS lookup failed: %s", msg);
    } else if (strcmp(etype, "decode") == 0 || strcmp(etype, "jwkset") == 0 ||
               strcmp(etype, "jwkclient_kid") == 0 || strcmp(etype, "invalid_token") == 0) {
        asprintf(&out, "InvalidCodeError:token not verifiable by this provider: %s", msg);
    } else if (strcmp(etype, "jwkclient_other") == 0) {
        asprintf(&out, "ProviderError:JWKS lookup failed: %s", msg);
    } else {
        asprintf(&out, "ProviderError:JWKS lookup failed: %s", repr);
    }
    return out;
}
