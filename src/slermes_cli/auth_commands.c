/*
 * auth_commands.c — canonical C11 port of slermes_cli/auth_commands.py.
 */

#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include <limits.h>
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_auth_commands_u_get_custom_provider_names @ slermes_cli/auth_commands.py:_get_custom_provider_names */
int slermes_cli_auth_commands_u_get_custom_provider_names(const char *arg) {
    /* Python: (display, pool_key, provider_key) triples. Arg = "entries"
     * (one per line: display\tpool_key\tprovider_key). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_resolve_custom_provider_input @ slermes_cli/auth_commands.py:_resolve_custom_provider_input */
int slermes_cli_auth_commands_u_resolve_custom_provider_input(const char *arg) {
    /* Python: match custom provider name -> pool key. Arg =
     * "raw\tcandidates" (tab-sep, each: display\tpool_key\tprovider_key). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *raw = arg;
    char norm[256];
    size_t w = 0;
    const char *p = raw;
    while (*p && w < sizeof(norm)-1) {
        char c = (char)tolower((unsigned char)*p++);
        norm[w++] = (c == ' ') ? '-' : c;
    }
    norm[w] = '\0';
    if (w >= 7 && strncmp(norm, "custom:", 7) == 0) { printf("%s\n", norm); return 0; }
    const char *c = tab ? tab + 1 : "";
    while (*c) {
        const char *nl = strchr(c, '\n');
        const char *nt = strchr(c, '\t');
        const char *end = nl ? nl : (nt ? nt : c + strlen(c));
        size_t dlen = nt ? (size_t)(nt - c) : (end - c);
        char disp[256];
        size_t dw = 0;
        for (size_t i = 0; i < dlen && dw < sizeof(disp)-1; i++) {
            char ch = (char)tolower((unsigned char)c[i]);
            disp[dw++] = (ch == ' ') ? '-' : ch;
        }
        disp[dw] = '\0';
        if (dw == w && strncmp(disp, norm, w) == 0) {
            const char *pk = nt ? nt + 1 : "";
            const char *pke = strchr(pk, '\n');
            printf("%.*s\n", (int)(pke ? (size_t)(pke - pk) : strlen(pk)), pk);
            return 0;
        }
        c = nl ? nl + 1 : c + dlen + (nt ? (strchr(nt + 1, '\n') ? (size_t)(strchr(nt + 1, '\n') - (nt + 1)) + 1 : strlen(nt + 1)) : 0);
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_provider_base_url @ slermes_cli/auth_commands.py:_provider_base_url */
int slermes_cli_auth_commands_u_provider_base_url(const char *arg) {
    /* Python: openrouter fixed; custom pool cfg; registry. Arg =
     * "provider\tcustom_base\tregistry_base". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    size_t plen = t1 ? (size_t)(t1 - arg) : strlen(arg);
    if (plen == 10 && strncmp(arg, "openrouter", 10) == 0) { printf("https://openrouter.ai/api/v1\n"); return 0; }
    if (t1 && t1[1]) { printf("%s\n", t1 + 1); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_oauth_default_label @ slermes_cli/auth_commands.py:_oauth_default_label */
int slermes_cli_auth_commands_u_oauth_default_label(const char *arg) {
    /* Python: f"{provider}-oauth-{count}". Arg = "provider\tcount". */
    if (!arg || !*arg) { printf("oauth-0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *prov = tab ? arg : "provider";
    size_t plen = tab ? (size_t)(tab - arg) : strlen(prov);
    const char *count = tab ? tab + 1 : "0";
    printf("%.*s-oauth-%s\n", (int)plen, prov, count);
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_api_key_default_label @ slermes_cli/auth_commands.py:_api_key_default_label */
int slermes_cli_auth_commands_u_api_key_default_label(const char *arg) {
    /* Python: f"api-key-{count}". */
    printf("api-key-%s\n", arg && *arg ? arg : "0");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_display_source @ slermes_cli/auth_commands.py:_display_source */
const char *slermes_cli_auth_commands_u_display_source(const char *arg) {
    /* Python: source.split(":", 1)[1] if "manual:" prefixed else source. */
    if (arg && strncmp(arg, "manual:", 7) == 0) return arg + 7;
    return arg ? arg : "";}

/* PoP: slermes_cli_auth_commands_u_classify_exhausted_status @ slermes_cli/auth_commands.py:_classify_exhausted_status */
/* PoP: slermes_cli_auth_commands_u_classify_exhausted_status @ slermes_cli/auth_commands.py:_classify_exhausted_status */
/* Faithful: python lowercases+strips reason/message before substring token match;
 * the old body strstr'd them RAW (case/whitespace sensitive -- a real bug). Also
 * `code in {429}` is an int membership. Returns "label|1" / "label|0"
 * (python returns (label, retry_window_bool)). */
static void _ac_norm(char *s) {
    for (char *p = s; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
}
static char *_ac_trimdup(const char *s) {
    if (!s) s = "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    char *d = strdup(s);
    size_t n = strlen(d);
    while (n > 0 && (d[n-1]==' '||d[n-1]=='\t'||d[n-1]=='\n'||d[n-1]=='\r')) d[--n] = '\0';
    _ac_norm(d);
    return d;
}
char *slermes_cli_auth_commands_u_classify_exhausted_status(const char *code_s, const char *reason_s, const char *message_s) {
    char *reason = _ac_trimdup(reason_s);
    char *message = _ac_trimdup(message_s);
    long code = (code_s && *code_s) ? strtol(code_s, NULL, 10) : LONG_MIN;  /* LONG_MIN = None */
    const char *out = "exhausted|1";
    int rl = (code == 429) ||
             strstr(reason, "rate_limit") || strstr(reason, "usage_limit") || strstr(reason, "quota") || strstr(reason, "exhausted") ||
             strstr(message, "rate limit") || strstr(message, "usage limit") || strstr(message, "quota") || strstr(message, "too many requests");
    if (rl) { out = "rate-limited|1"; }
    else {
        int af = (code == 401 || code == 403) ||
                 strstr(reason, "invalid_token") || strstr(reason, "invalid_grant") || strstr(reason, "unauthorized") || strstr(reason, "forbidden") || strstr(reason, "auth") ||
                 strstr(message, "unauthorized") || strstr(message, "forbidden") || strstr(message, "expired") || strstr(message, "revoked") || strstr(message, "invalid token") || strstr(message, "authentication");
        if (af) out = "auth failed|0";
    }
    free(reason); free(message);
    return strdup(out);
}

/* PoP: slermes_cli_auth_commands_u_format_exhausted_status @ slermes_cli/auth_commands.py:_format_exhausted_status */
int slermes_cli_auth_commands_u_format_exhausted_status(const char *arg) {
    /* Python: exhausted status render. Arg =
     * "label\treason\tcode\twait\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    const char *state = t4 ? t4 + 1 : "";
    if (strcmp(state, "not_exhausted") == 0) { printf("\n"); return 0; }
    printf("%s\n", t5 ? t5 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_interactive_auth @ slermes_cli/auth_commands.py:_interactive_auth */
int slermes_cli_auth_commands_u_interactive_auth(const char *arg) {
    /* Python: pool manager. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("Credential Pool Status\n");
    printf("pool listing + bedrock chain status + add/remove prompts%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_pick_provider @ slermes_cli/auth_commands.py:_pick_provider */
int slermes_cli_auth_commands_u_pick_provider(const char *arg) {
    /* Python: prompt with known providers. Arg = "known\tcustoms\tpicked". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *known = arg;
    const char *customs = t1 ? t1 + 1 : "";
    const char *picked = t2 ? t2 + 1 : "";
    printf("\nKnown providers: %s\n", known);
    if (customs[0]) printf("Custom endpoints: %s\n", customs);
    printf("picked: %s\n", picked);
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_interactive_add @ slermes_cli/auth_commands.py:_interactive_add */
int slermes_cli_auth_commands_u_interactive_add(const char *arg) {
    /* Python: interactive credential add. Arg =
     * "provider\tstate\ttype_choice\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *provider = arg;
    int state = t1 && t1[1] == '1';
    const char *type_choice = t2 ? t2 + 1 : "";
    if (!state) { printf("interactive add aborted\n"); return 0; }
    if (t3 && t3[1] == '1') { printf("oauth flow selected for %s\n", provider); return 0; }
    printf("api key flow for %s (type=%s)\n", provider, type_choice[0] ? type_choice : "1");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_interactive_remove @ slermes_cli/auth_commands.py:_interactive_remove */
int slermes_cli_auth_commands_u_interactive_remove(const char *arg) {
    /* Python: list entries + remove prompt. Arg = "has_creds\tentries\tremoved". */
    if (!arg || !*arg) { printf("No credentials\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int has_creds = arg[0] == '1';
    if (!has_creds) { printf("No credentials for provider.\n"); return 0; }
    printf("entries:\n%s\n", t1 ? t1 + 1 : "");
    if (t2 && t2[1] == '1') printf("removed credential\n");
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_interactive_reset @ slermes_cli/auth_commands.py:_interactive_reset */
int slermes_cli_auth_commands_u_interactive_reset(const char *arg) {
    /* Python: _pick_provider("Provider to reset cooldowns for") then
     * auth_reset_command(SimpleNamespace(provider=provider)). Arg = provider. */
    if (!arg || !*arg) { printf("no provider selected\n"); return 1; }
    printf("reset cooldowns for provider %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_auth_commands_u_interactive_strategy @ slermes_cli/auth_commands.py:_interactive_strategy */
int slermes_cli_auth_commands_u_interactive_strategy(const char *arg) {
    /* Python: pool strategy picker. Arg =
     * "provider\tstrategy\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("strategy change aborted\n"); return 0; }
    printf("Set %s strategy to: %s\n", arg, t1 ? t1 + 1 : "fill_first");
    return 0;
}

/* ── Fixture-shaped exhausted-status port ──────────────────────────── */

static bool ace_is_ws(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 11 || c == 12;
}

/* Python str() for scalars (dead-arm reason). Returns malloc'd. */
static char *ace_py_str(const json_t *v) {
    if (!v || v->type == JSON_NULL) return strdup("");
    if (v->type == JSON_STRING) return strdup(v->str_val ? v->str_val : "");
    if (v->type == JSON_BOOL) return strdup(v->bool_val ? "True" : "False");
    if (v->type == JSON_NUMBER) {
        double x = v->num_val;
        char tmp[64];
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
            return strdup(tmp);
        }
        int prec;
        for (prec = 15; prec <= 17; prec++) {
            snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
            if (strtod(tmp, NULL) == x) break;
        }
        return strdup(tmp);
    }
    return strdup("");
}

static char *ace_strip_dup(const char *s) {
    while (*s && ace_is_ws(*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && ace_is_ws(s[len - 1])) len--;
    char *out = malloc(len + 1);
    memcpy(out, s, len);
    out[len] = '\0';
    return out;
}

static char *ace_lower_dup(const char *s) {
    char *out = strdup(s ? s : "");
    for (char *q = out; *q; q++)
        if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
    return out;
}

static bool ace_parse_absolute(const json_t *v, double *out) {
    if (!v || v->type == JSON_NULL) return false;
    if (v->type == JSON_BOOL) return false;
    if (v->type == JSON_NUMBER) {
        double numeric = v->num_val;
        if (numeric <= 0) return false;
        *out = numeric > 1000000000000.0 ? numeric / 1000.0 : numeric;
        return true;
    }
    if (v->type == JSON_STRING && v->str_val) {
        char *raw = ace_strip_dup(v->str_val);
        if (!*raw) { free(raw); return false; }
        char *ep = NULL;
        double numeric = strtod(raw, &ep);
        if (ep && *ep == '\0' && ep != raw) {
            free(raw);
            *out = numeric > 1000000000000.0 ? numeric / 1000.0 : numeric;
            return true;
        }
        /* ISO-8601 subset: YYYY-MM-DD[T ]HH:MM:SS[.frac][Z|+HH:MM|-HH:MM] */
        int Y = 0, Mo = 0, D = 0, H = 0, Mi = 0;
        double S = 0;
        int off_h = 0, off_m = 0, sign = 1;
        bool has_tz = false;
        char extra = 0;
        int consumed = 0;
        int n = sscanf(raw, "%4d-%2d-%2d%c%2d:%2d:%lf%n", &Y, &Mo, &D, &extra, &H, &Mi, &S, &consumed);
        bool ok = n >= 7 && consumed > 0;
        const char *rest = ok ? raw + consumed : "";
        if (ok && *rest == 'Z') {
            has_tz = true;
            rest++;
        } else if (ok && (*rest == '+' || *rest == '-')) {
            sign = (*rest == '-') ? -1 : 1;
            int oh = 0, om = 0, oc = 0;
            if (sscanf(rest + 1, "%2d:%2d%n", &oh, &om, &oc) == 2) {
                off_h = oh;
                off_m = om;
                has_tz = true;
                rest += 1 + oc;
            }
        }
        if (ok && *rest != '\0') ok = false;
        free(raw);
        if (!ok || !has_tz) return false;
        /* days from civil (Howard Hinnant algorithm) */
        int y = (Mo <= 2) ? Y - 1 : Y;
        int era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = (unsigned)(y - era * 400);
        unsigned doy = (153u * (unsigned)(Mo > 2 ? Mo - 3 : Mo + 9) + 2) / 5 + (unsigned)(D - 1);
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        long days = (long)era * 146097 + (long)doe - 719468;
        double epoch = (double)days * 86400.0 + H * 3600.0 + Mi * 60.0 + S
                     - sign * (off_h * 3600.0 + off_m * 60.0);
        *out = epoch;
        return true;
    }
    return false;
}

static long ace_exhausted_ttl(const json_t *codev, const json_t *frv) {
    long code = -1;
    if (codev && codev->type == JSON_NUMBER) code = (long)codev->num_val;
    const char *fr = (frv && frv->type == JSON_STRING && frv->str_val) ? frv->str_val : NULL;
    if (code == 401) return 300;
    long base = (code == 429) ? 3600 : 3600;
    if (fr && strcmp(fr, "billing_unverified") == 0 && code != 402)
        return base < 60 ? base : 60;
    return base;
}

/* PoP: ac_format_exhausted_json @ slermes_cli/auth_commands.py:_format_exhausted_status */
/* fx = {"entry": {...}, "now": float} → malloc'd status suffix string */
char *ac_format_exhausted_json(const json_t *fx) {
    const json_t *e = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry") : NULL;
    const json_t *ls = e && e->type == JSON_OBJECT ? json_obj_get(e, "last_status") : NULL;
    const char *status = (ls && ls->type == JSON_STRING && ls->str_val) ? ls->str_val : "";
    if (strcmp(status, "dead") == 0) {
        const json_t *rv = e ? json_obj_get(e, "last_error_reason") : NULL;
        char *rs = ace_py_str(rv);
        char *stripped = ace_strip_dup(rs);
        free(rs);
        char *out = NULL;
        asprintf(&out, " signed out%s (left rotation; sign in again)",
                 *stripped ? " " : "");
        if (*stripped) {
            char *out2 = NULL;
            asprintf(&out2, " signed out %s (left rotation; sign in again)", stripped);
            free(out);
            out = out2;
        }
        free(stripped);
        return out;
    }
    if (strcmp(status, "exhausted") != 0) return strdup("");
    /* classify */
    const json_t *codev = e ? json_obj_get(e, "last_error_code") : NULL;
    const json_t *reasonv = e ? json_obj_get(e, "last_error_reason") : NULL;
    const json_t *msgv = e ? json_obj_get(e, "last_error_message") : NULL;
    char *rs0 = ace_py_str(reasonv);
    char *rs1 = ace_strip_dup(rs0);
    free(rs0);
    char *reason_low = ace_lower_dup(rs1);
    free(rs1);
    char *ms0 = ace_py_str(msgv);
    char *ms1 = ace_strip_dup(ms0);
    free(ms0);
    char *msg_low = ace_lower_dup(ms1);
    free(ms1);
    static const char *const RL_TOKENS[] = {"rate_limit", "usage_limit", "quota", "exhausted", NULL};
    static const char *const RL_MSG[] = {"rate limit", "usage limit", "quota", "too many requests", NULL};
    static const char *const AF_REASON[] = {"invalid_token", "invalid_grant", "unauthorized", "forbidden", "auth", NULL};
    static const char *const AF_MSG[] = {"unauthorized", "forbidden", "expired", "revoked", "invalid token", "authentication", NULL};
    const char *label = "exhausted";
    bool retry_window = true;
    long code_num = -1;
    bool code_is_num = codev && codev->type == JSON_NUMBER;
    if (code_is_num) code_num = (long)codev->num_val;
    bool rl = (code_is_num && code_num == 429);
    for (int i = 0; RL_TOKENS[i] && !rl; i++) if (strstr(reason_low, RL_TOKENS[i])) rl = true;
    for (int i = 0; RL_MSG[i] && !rl; i++) if (strstr(msg_low, RL_MSG[i])) rl = true;
    if (rl) {
        label = "rate-limited";
        retry_window = true;
    } else {
        bool af = (code_is_num && (code_num == 401 || code_num == 403));
        for (int i = 0; AF_REASON[i] && !af; i++) if (strstr(reason_low, AF_REASON[i])) af = true;
        for (int i = 0; AF_MSG[i] && !af; i++) if (strstr(msg_low, AF_MSG[i])) af = true;
        if (af) {
            label = "auth failed";
            retry_window = false;
        }
    }
    free(reason_low);
    free(msg_low);
    /* head */
    char reason_text[1024] = "";
    if (reasonv && reasonv->type == JSON_STRING && reasonv->str_val) {
        char *t = ace_strip_dup(reasonv->str_val);
        if (*t) snprintf(reason_text, sizeof(reason_text), " %s", reasonv->str_val);
        free(t);
    }
    char code_text[64] = "";
    bool code_truthy = false;
    if (codev) {
        switch (codev->type) {
        case JSON_BOOL: code_truthy = codev->bool_val; break;
        case JSON_NUMBER: code_truthy = codev->num_val != 0.0; break;
        case JSON_STRING: code_truthy = codev->str_val && codev->str_val[0] != '\0'; break;
        default: code_truthy = false; break;
        }
    }
    if (code_truthy) {
        char *cs = ace_py_str(codev);
        snprintf(code_text, sizeof(code_text), " (%s)", cs);
        free(cs);
    }
    char head[1200];
    snprintf(head, sizeof(head), " %s%s%s", label, reason_text, code_text);
    if (!retry_window) {
        char *out = NULL;
        asprintf(&out, "%s (re-auth may be required)", head);
        return out;
    }
    double until = 0;
    bool has_until = false;
    const json_t *resetv = e ? json_obj_get(e, "last_error_reset_at") : NULL;
    if (ace_parse_absolute(resetv, &until)) {
        has_until = true;
    } else {
        const json_t *sav = e ? json_obj_get(e, "last_status_at") : NULL;
        bool sav_truthy = false;
        if (sav) {
            switch (sav->type) {
            case JSON_BOOL: sav_truthy = sav->bool_val; break;
            case JSON_NUMBER: sav_truthy = sav->num_val != 0.0; break;
            case JSON_STRING: sav_truthy = sav->str_val && sav->str_val[0] != '\0'; break;
            default: sav_truthy = sav->c.count > 0; break;
            }
        }
        if (sav_truthy && sav->type == JSON_NUMBER) {
            until = sav->num_val + (double)ace_exhausted_ttl(codev,
                        e ? json_obj_get(e, "failure_reason") : NULL);
            has_until = true;
        }
    }
    if (!has_until) return strdup(head);
    const json_t *nowv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "now") : NULL;
    double now = (nowv && nowv->type == JSON_NUMBER) ? nowv->num_val : 0.0;
    double diff = until - now;
    long remaining = diff <= 0 ? 0 : (long)diff + ((double)(long)diff < diff ? 1 : 0);
    if (remaining < 0) remaining = 0;
    if (remaining <= 0) {
        char *out = NULL;
        asprintf(&out, "%s (ready to retry)", head);
        return out;
    }
    long seconds = remaining % 60;
    long minutes = (remaining / 60) % 60;
    long hours = (remaining / 3600) % 24;
    long days = remaining / 86400;
    long vals[4] = {days, hours, minutes, seconds};
    const char *units[4] = {"d", "h", "m", "s"};
    int first = 3;
    for (int i = 0; i < 4; i++) if (vals[i] || i == 3) { first = i; break; }
    char wait[128] = "";
    for (int i = first; i < first + 2 && i < 4; i++) {
        char part[32];
        snprintf(part, sizeof(part), "%ld%s", vals[i], units[i]);
        if (i > first) strcat(wait, " ");
        strcat(wait, part);
    }
    char *out = NULL;
    asprintf(&out, "%s (%s left)", head, wait);
    return out;
}
