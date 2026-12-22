#include "slermes_json.h"
#include <stdio.h>
#ifndef SRC_CLI_PORT_MODEL_SWITCH_C
#define SRC_CLI_PORT_MODEL_SWITCH_C

#include "slermes_logger.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* Port of Python: resolve_persist_behavior */
bool resolve_persist_behavior(void* ctx, void* is_global, void* is_session)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "resolve_persist_behavior: null context");
        return false;
    }
    slermes_log(LOG_DEBUG, "port", "resolve_persist_behavior called");
    if (is_global) {
        slermes_log(LOG_DEBUG, "port", "resolve_persist_behavior: is_global is set");
    }
    if (is_session) {
        slermes_log(LOG_DEBUG, "port", "resolve_persist_behavior: is_session is set");
    }
    /* Determine persist behavior based on flags */
    bool persist_global = (is_global != NULL);
    bool persist_session = (is_session != NULL);
    bool result = persist_global || persist_session;
    slermes_log(LOG_DEBUG, "port", "resolve_persist_behavior: global=%d session=%d -> %d",
               persist_global, persist_session, result);
    return result;
}

#endif /* SRC_CLI_PORT_MODEL_SWITCH_C */

/* ── Fixture-shaped model-switch ports ─────────────────────────────── */

static void msw_sb(char **buf, size_t *len, size_t *cap, const char *s) {
    size_t l = strlen(s);
    if (*len + l + 1 > *cap) {
        *cap = (*len + l + 1) * 2 + 64;
        *buf = (char *)realloc(*buf, *cap);
    }
    memcpy(*buf + *len, s, l);
    *len += l;
    (*buf)[*len] = '\0';
}

static const char *msw_strip_of(const json_t *v, char *typbuf) {
    if (!v || v->type != JSON_STRING || !v->str_val) return NULL;
    const char *q = v->str_val;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                       q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len >= 512) len = 511;
    memcpy(typbuf, q, len);
    typbuf[len] = '\0';
    return typbuf;
}

/* PoP: msw_declared_model_ids_json @ slermes_cli/model_switch.py:_declared_model_ids */
/* fx = {"value": any} → comma-joined ids */
char *msw_declared_model_ids_json(const json_t *fx) {
    const json_t *value = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    char seen[256][512];
    size_t nseen = 0;
    if (!value) return strdup("");
    /* candidate collection as (is_str, text) */
    typedef struct { bool is_str; char text[512]; } cand_t;
    cand_t cands[512];
    size_t ncand = 0;
    if (value->type == JSON_STRING) {
        if (ncand < 512) { cands[ncand].is_str = true; snprintf(cands[ncand].text, 512, "%s", value->str_val ? value->str_val : ""); ncand++; }
    } else if (value->type == JSON_OBJECT) {
        for (size_t i = 0; i < value->c.count && ncand < 512; i++) {
            const char *k = value->c.keys ? value->c.keys[i] : "";
            if (strcmp(k, "__explicit_model_allowlist__") == 0 ||
                strcmp(k, "__discovered_model_catalog__") == 0) continue;
            cands[ncand].is_str = true;
            snprintf(cands[ncand].text, 512, "%s", k);
            ncand++;
        }
    } else if (value->type == JSON_ARRAY) {
        for (size_t i = 0; i < value->c.count && ncand < 512; i++) {
            const json_t *item = value->c.items[i];
            if (item && item->type == JSON_OBJECT) {
                const json_t *idv = json_obj_get(item, "id");
                char tbuf[512];
                const char *picked = NULL;
                if (idv && idv->type == JSON_STRING && idv->str_val) {
                    const char *t = idv->str_val;
                    while (*t == ' ' || *t == '\t' || *t == '\n' || *t == '\r') t++;
                    if (*t) picked = msw_strip_of(idv, tbuf);
                }
                if (!picked) {
                    const json_t *nv = json_obj_get(item, "name");
                    if (nv && nv->type == JSON_STRING && nv->str_val) {
                        cands[ncand].is_str = true;
                        snprintf(cands[ncand].text, 512, "%s", nv->str_val);
                    } else if (nv && nv->type != JSON_NULL) {
                        cands[ncand].is_str = false;
                        cands[ncand].text[0] = '\0';
                        /* _declared_item_id returns name as-is (any type); non-str dropped later */
                        if (nv->type == JSON_NUMBER) {
                            cands[ncand].is_str = false;
                        }
                    } else {
                        cands[ncand].is_str = false;
                        cands[ncand].text[0] = '\0';
                    }
                } else {
                    cands[ncand].is_str = true;
                    snprintf(cands[ncand].text, 512, "%s", picked);
                }
                ncand++;
            } else if (item && item->type == JSON_STRING) {
                cands[ncand].is_str = true;
                snprintf(cands[ncand].text, 512, "%s", item->str_val ? item->str_val : "");
                ncand++;
            } else {
                cands[ncand].is_str = false;
                cands[ncand].text[0] = '\0';
                ncand++;
            }
        }
    } else {
        return strdup("");
    }
    for (size_t i = 0; i < ncand; i++) {
        if (!cands[i].is_str) continue;
        char tbuf[512];
        const char *stripped = cands[i].text;
        const char *q = stripped;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t tl = strlen(q);
        while (tl > 0 && (q[tl-1] == ' ' || q[tl-1] == '\t' ||
                           q[tl-1] == '\n' || q[tl-1] == '\r')) tl--;
        if (tl == 0) continue;
        if (tl >= sizeof(tbuf)) tl = sizeof(tbuf) - 1;
        memcpy(tbuf, q, tl);
        tbuf[tl] = '\0';
        char low[512];
        size_t lp = 0;
        for (size_t k = 0; k < tl && lp + 1 < sizeof(low); k++) {
            unsigned char c = (unsigned char)tbuf[k];
            low[lp++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        low[lp] = '\0';
        bool dup = false;
        for (size_t j = 0; j < nseen; j++)
            if (strcmp(seen[j], low) == 0) { dup = true; break; }
        if (dup) continue;
        if (nseen < 256) snprintf(seen[nseen++], 512, "%s", low);
        if (len) msw_sb(&out, &len, &cap, ",");
        msw_sb(&out, &len, &cap, tbuf);
    }
    return out ? out : strdup("");
}

/* PoP: msw_format_model_for_display_json @ slermes_cli/model_switch.py:format_model_for_display */
/* fx = {"model_name": str|null} */
char *msw_format_model_for_display_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_name") : NULL;
    const char *model_name = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const char *prefix = "ri.language-model-service..language-model.";
    size_t pl = strlen(prefix);
    if (*model_name && strncmp(model_name, prefix, pl) == 0) {
        const char *rest = model_name + pl;
        return strdup(*rest ? rest : model_name);
    }
    return strdup(model_name);
}

/* PoP: msw_is_nous_non_agentic_json @ slermes_cli/model_switch.py:is_nous_slermes_non_agentic */
/* fx = {"model_name": str|null} — regex (?:^|[/:])slermes[-_ ]?[34](?:[-_.:]|$) */
bool msw_is_nous_non_agentic_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_name") : NULL;
    const char *s = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : NULL;
    if (!s || !*s) return false;
    for (size_t i = 0; s[i]; i++) {
        size_t start = i;
        if (i > 0 && s[i - 1] == '/') start = i;
        else if (i > 0 && s[i - 1] == ':') start = i;
        else if (i != 0) continue;
        if (strncmp(s + start, "slermes", 6) != 0) continue;
        size_t j = start + 6;
        if (s[j] == '-' || s[j] == '_' || s[j] == ' ') j++;
        if (s[j] != '3' && s[j] != '4') continue;
        j++;
        char after = s[j];
        if (after == '\0' || after == '-' || after == '_' || after == '.' || after == ':')
            return true;
    }
    return false;
}

static void msw_split_version_suffix(const char *rest, double *nums, size_t *nnums, char *suffix, size_t suffix_sz) {
    *nnums = 0;
    suffix[0] = '\0';
    char run[128];
    size_t runlen = 0;
    size_t pos = 0;
    size_t restlen = strlen(rest);
    /* _flush closure emulation inline */
    while (pos < restlen) {
        char ch = rest[pos];
        if (ch == '-' || ch == '_' || ch == '.') { pos++; continue; }
        if (!(ch == 'v' || ch == 'V' || (ch >= '0' && ch <= '9'))) break;
        if (ch == 'v' || ch == 'V') pos++;
        while (pos < restlen && ((rest[pos] >= '0' && rest[pos] <= '9') || rest[pos] == '.')) {
            if (rest[pos] == '.' && memchr(run, '.', runlen)) {
                /* flush */
                run[runlen] = '\0';
                size_t rl = runlen;
                while (rl > 0 && run[rl - 1] == '.') rl--;
                run[rl] = '\0';
                if (rl > 0) {
                    char *ep = NULL;
                    double dv = strtod(run, &ep);
                    if (ep && *ep == '\0' && *nnums < 32) nums[(*nnums)++] = dv;
                }
                runlen = 0;
                run[0] = '\0';
            } else {
                if (runlen + 1 < sizeof(run)) run[runlen++] = rest[pos];
            }
            pos++;
        }
        /* flush */
        run[runlen] = '\0';
        {
            size_t rl = runlen;
            while (rl > 0 && run[rl - 1] == '.') rl--;
            run[rl] = '\0';
            if (rl > 0) {
                char *ep = NULL;
                double dv = strtod(run, &ep);
                if (ep && *ep == '\0' && *nnums < 32) nums[(*nnums)++] = dv;
            }
        }
        runlen = 0;
        run[0] = '\0';
        if (pos < restlen && rest[pos] != '-' && rest[pos] != '_') break;
    }
    snprintf(suffix, suffix_sz, "%s", rest + pos);
}

static void msw_py_float_repr(double x, char *buf, size_t bufsz) {
    if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
        snprintf(buf, bufsz, "%lld.0", (long long)x);
        return;
    }
    int prec;
    for (prec = 15; prec <= 17; prec++) {
        snprintf(buf, bufsz, "%.*g", prec, x);
        if (strtod(buf, NULL) == x) break;
    }
}

/* PoP: msw_model_sort_key_json @ slermes_cli/model_switch.py:_model_sort_key */
/* fx = {"model_id": str, "prefix": str} → repr(tuple) render */
char *msw_model_sort_key_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_id") : NULL;
    const json_t *pv = fx ? json_obj_get(fx, "prefix") : NULL;
    const char *model_id = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const char *prefix = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    size_t pl = strlen(prefix);
    const char *rest = strlen(model_id) >= pl ? model_id + pl : model_id + strlen(model_id);
    if (rest[0] == '/') rest++;
    while (*rest == '-') rest++;
    /* .strip() */
    while (*rest == ' ' || *rest == '\t' || *rest == '\n' || *rest == '\r') rest++;
    size_t rl = strlen(rest);
    while (rl > 0 && (rest[rl-1] == ' ' || rest[rl-1] == '\t' ||
                       rest[rl-1] == '\n' || rest[rl-1] == '\r')) rl--;
    char restbuf[512];
    if (rl >= sizeof(restbuf)) rl = sizeof(restbuf) - 1;
    memcpy(restbuf, rest, rl);
    restbuf[rl] = '\0';
    double nums[32];
    size_t nnums = 0;
    char suffix_raw[512];
    msw_split_version_suffix(restbuf, nums, &nnums, suffix_raw, sizeof(suffix_raw));
    /* suffix.lower().strip("-_.").strip() */
    char suffix[512];
    {
        const char *q = suffix_raw;
        size_t pos = 0;
        for (; *q && pos + 1 < sizeof(suffix); q++) {
            unsigned char c = (unsigned char)*q;
            suffix[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        suffix[pos] = '\0';
        char *a = suffix;
        while (*a == '-' || *a == '_' || *a == '.') a++;
        size_t sl = strlen(a);
        while (sl > 0 && (a[sl-1] == '-' || a[sl-1] == '_' || a[sl-1] == '.')) a[--sl] = '\0';
        while (*a == ' ' || *a == '\t' || *a == '\n' || *a == '\r') a++;
        sl = strlen(a);
        while (sl > 0 && (a[sl-1] == ' ' || a[sl-1] == '\t' ||
                           a[sl-1] == '\n' || a[sl-1] == '\r')) a[--sl] = '\0';
        if (a != suffix) memmove(suffix, a, strlen(a) + 1);
    }
    double date_stamp = 0.0;
    for (size_t i = 0; i < nnums; i++)
        if (nums[i] >= 19000101.0 && nums[i] > date_stamp) date_stamp = nums[i];
    int suffix_rank = (strcmp(suffix, "pro") == 0 || strcmp(suffix, "max") == 0 ||
                       strcmp(suffix, "plus") == 0 || strcmp(suffix, "turbo") == 0 ||
                       strcmp(suffix, "sol") == 0 || strcmp(suffix, "astra") == 0) ? 0 : 1;
    char *out = NULL;
    size_t len = 0, cap = 0;
    msw_sb(&out, &len, &cap, "(");
    bool first = true;
    for (size_t i = 0; i < nnums; i++) {
        if (nums[i] >= 19000101.0) continue;
        char tmp[64];
        msw_py_float_repr(-nums[i], tmp, sizeof(tmp));
        if (!first) msw_sb(&out, &len, &cap, ", ");
        first = false;
        msw_sb(&out, &len, &cap, tmp);
    }
    {
        char tmp[64];
        snprintf(tmp, sizeof(tmp), "%s%d", first ? "" : ", ", suffix_rank);
        msw_sb(&out, &len, &cap, tmp);
        first = false;
        msw_sb(&out, &len, &cap, ", '");
        msw_sb(&out, &len, &cap, suffix);
        msw_sb(&out, &len, &cap, "'");
    }
    if (date_stamp == 0.0) {
        msw_sb(&out, &len, &cap, ", 0.0, 0.0");
    } else {
        char tmp[96];
        char dbuf[64];
        msw_py_float_repr(-date_stamp, dbuf, sizeof(dbuf));
        snprintf(tmp, sizeof(tmp), ", 1.0, %s", dbuf);
        msw_sb(&out, &len, &cap, tmp);
    }
    msw_sb(&out, &len, &cap, ")");
    return out ? out : strdup("()");
}

/* ── Fixture-shaped model-switch port (batch 33) ───────────────────── */

/* PoP: msw33_resolve_persist_behavior_json @ slermes_cli/model_switch.py:resolve_persist_behavior */
/* fx = {"is_global": bool, "is_session": bool, "is_once": bool, "explicit_provider": str,
 *       "config": any, "raises": bool} → "true"/"false" */
bool msw33_resolve_persist_behavior_json(const json_t *fx) {
    bool is_global = false, is_session = false, is_once = false;
    const char *explicit_provider = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "is_global"); if (v && v->type == JSON_BOOL) is_global = v->bool_val;
        v = json_obj_get(fx, "is_session"); if (v && v->type == JSON_BOOL) is_session = v->bool_val;
        v = json_obj_get(fx, "is_once"); if (v && v->type == JSON_BOOL) is_once = v->bool_val;
        v = json_obj_get(fx, "explicit_provider");
        if (v && v->type == JSON_STRING && v->str_val) explicit_provider = v->str_val;
    }
    if (is_once || is_session) return false;
    if (is_global) return true;
    const json_t *rv = fx ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return false;
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *model_cfg = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "model") : NULL;
    if (model_cfg && model_cfg->type == JSON_OBJECT) {
        const json_t *dv = json_obj_get(model_cfg, "default");
        const json_t *pv = json_obj_get(model_cfg, "provider");
        bool has_def = dv && ((dv->type == JSON_STRING && dv->str_val && dv->str_val[0]) ||
                              dv->type == JSON_NUMBER || dv->type == JSON_BOOL);
        if (dv && dv->type == JSON_STRING && dv->str_val && !dv->str_val[0]) has_def = false;
        bool has_prov = pv && ((pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ||
                               pv->type == JSON_NUMBER || pv->type == JSON_BOOL);
        if (pv && pv->type == JSON_STRING && pv->str_val && !pv->str_val[0]) has_prov = false;
        if (!has_def && !has_prov) return true;
        const json_t *ps = json_obj_get(model_cfg, "persist_switch_by_default");
        bool persist = ps && ((ps->type == JSON_BOOL && ps->bool_val) ||
                              (ps->type == JSON_NUMBER && ps->num_val != 0) ||
                              (ps->type == JSON_STRING && ps->str_val && ps->str_val[0]));
        if (persist) return true;
        if (explicit_provider[0]) return false;
        return false;
    }
    /* return not model_cfg */
    if (!model_cfg || model_cfg->type == JSON_NULL) return true;
    if (model_cfg->type == JSON_STRING) return !(model_cfg->str_val && model_cfg->str_val[0]);
    if (model_cfg->type == JSON_BOOL) return !model_cfg->bool_val;
    if (model_cfg->type == JSON_NUMBER) return model_cfg->num_val == 0;
    return false;
}
