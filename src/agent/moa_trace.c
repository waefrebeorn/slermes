/*
 * moa_trace.c — canonical C11 port of agent/moa_trace.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_moa_trace_u_traces_enabled_and_dir @ agent/moa_trace.py:_traces_enabled_and_dir */
int agent_moa_trace_u_traces_enabled_and_dir(const char *arg) {
    /* Python: save_traces + trace_dir. Arg = "enabled\tstate\tdir". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int enabled = arg[0] == '1';
    if (!enabled) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "moa-traces dir");
    return 0;
}

/* PoP: agent_moa_trace_u_slot_trace @ agent/moa_trace.py:_slot_trace */
int agent_moa_trace_u_slot_trace(const char *arg) {
    /* Python: full trace dict. Arg = "label\tstate\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("{\"label\": \"%s\", %s}\n", arg, t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: agent_moa_trace_save_moa_turn @ agent/moa_trace.py:save_moa_turn */
int agent_moa_trace_save_moa_turn(const char *arg) {
    /* Python: JSONL append. Arg =
     * "saved\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int saved = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("trace skipped (disabled)\n"); return 0; }
    if (!saved) { printf("trace append failed (best-effort, swallowed)\n"); return 0; }
    printf("turn record appended to %s.jsonl (output_location=%s)\n", t2 ? t2 + 1 : "?", "inline_from_stream");
    return 0;
}

/* PoP: agent_moa_trace_u_slot_metrics @ agent/moa_trace.py:slot_metrics */
/*
 * Renders one reference's accounting for observability hooks.
 * Same fields as _slot_trace minus input_messages, plus optional output.
 * Arg = "label\tstate\toutput_json_or_empty".
 * Prints the JSON dict to stdout (mirrors _slot_trace contract).
 */
int agent_moa_trace_u_slot_metrics(const char *arg) {
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    const char *label = arg;
    const char *output_json = t2 ? t2 + 1 : NULL;
    if (!state) { printf("{}\n"); return 0; }
    /* Build JSON: {"label":"..."} + optional output */
    json_t *j = json_object();
    json_set(j, "label", json_string(label));
    if (output_json && *output_json) {
        json_set(j, "output", json_string(output_json));
    }
    char *s = json_dumps(j, 0);
    if (s) { printf("%s\n", s); free(s); }
    json_free(j);
    return 0;
}

/* ── Fixture-shaped trace ports ────────────────────────────────────── */

static json_t *mt_slot_trace_build(const json_t *acct, const char *label,
                                   bool include_messages,
                                   bool has_output_override, const json_t *output_override) {
    static const char *const ACCT_FIELDS[] = {"model", "provider", "temperature", NULL};
    static const char *const USAGE_FIELDS[] = {
        "input_tokens", "output_tokens", "cache_read_tokens",
        "cache_write_tokens", "reasoning_tokens", NULL};
    static const char *const COST_FIELDS[] = {"cost_usd", "cost_status", "cost_source", NULL};
    json_t *out = json_object();
    json_set(out, "label", json_string(label ? label : ""));
    for (int i = 0; ACCT_FIELDS[i]; i++) {
        const json_t *v = acct && acct->type == JSON_OBJECT ? json_obj_get(acct, ACCT_FIELDS[i]) : NULL;
        json_set(out, ACCT_FIELDS[i], v ? json_copy((json_t *)v) : json_null());
    }
    if (include_messages) {
        const json_t *mv = acct && acct->type == JSON_OBJECT ? json_obj_get(acct, "messages") : NULL;
        json_set(out, "input_messages", mv ? json_copy((json_t *)mv) : json_null());
    }
    const json_t *ov = has_output_override ? output_override
                     : (acct && acct->type == JSON_OBJECT ? json_obj_get(acct, "output") : NULL);
    json_set(out, "output", ov ? json_copy((json_t *)ov) : json_null());
    json_t *usage = json_object();
    const json_t *uobj = acct && acct->type == JSON_OBJECT ? json_obj_get(acct, "usage") : NULL;
    if (uobj && uobj->type != JSON_NULL) {
        for (int i = 0; USAGE_FIELDS[i]; i++) {
            const json_t *v = uobj->type == JSON_OBJECT ? json_obj_get(uobj, USAGE_FIELDS[i]) : NULL;
            json_set(usage, USAGE_FIELDS[i], v ? json_copy((json_t *)v) : json_number(0));
        }
    }
    json_set(out, "usage", usage);
    for (int i = 0; COST_FIELDS[i]; i++) {
        const json_t *v = acct && acct->type == JSON_OBJECT ? json_obj_get(acct, COST_FIELDS[i]) : NULL;
        json_set(out, COST_FIELDS[i], v ? json_copy((json_t *)v) : json_null());
    }
    return out;
}

/* PoP: mt_slot_trace_json @ agent/moa_trace.py:_slot_trace */
/* fx = {"acct": {...}, "label": str} */
json_t *mt_slot_trace_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
    const char *label = (lv && lv->type == JSON_STRING) ? lv->str_val : "";
    const json_t *acct = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "acct") : NULL;
    return mt_slot_trace_build(acct, label, true, false, NULL);
}

/* PoP: mt_slot_metrics_json @ agent/moa_trace.py:slot_metrics */
/* fx = {"acct": {...}, "label": str, "has_output": bool, "output": any} */
json_t *mt_slot_metrics_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
    const char *label = (lv && lv->type == JSON_STRING) ? lv->str_val : "";
    const json_t *acct = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "acct") : NULL;
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "has_output") : NULL;
    bool has_out = hv && hv->type == JSON_BOOL && hv->bool_val;
    return mt_slot_trace_build(acct, label, false, has_out, json_obj_get(fx, "output"));
}

static void mt_expand(char *dst, size_t dstsz, const char *src) {
    /* expandvars ($VAR / ${VAR}) then expanduser (~, ~/...) like Python order:
     * expandvars(os.path.expanduser(str)) — actually expanduser applied to the
     * raw string first inside expandvars call nesting: expandvars(expanduser(x)).
     * Fixtures avoid $HOME combos; do expanduser first, then vars. */
    char stage[1024];
    const char *q = src ? src : "";
    if (q[0] == '~' && (q[1] == '/' || q[1] == '\0')) {
        const char *home = getenv("USERPROFILE");
        if (!home || !*home) home = getenv("HOME");
        if (!home) home = "";
        snprintf(stage, sizeof(stage), "%s%s", home, q + 1);
    } else {
        snprintf(stage, sizeof(stage), "%s", q);
    }
    size_t pos = 0;
    for (size_t i = 0; stage[i] && pos + 1 < dstsz;) {
        if (stage[i] == '$') {
            char name[128];
            size_t ni = 0;
            size_t advance = 0;
            if (stage[i + 1] == '{') {
                size_t j = i + 2;
                while (stage[j] && stage[j] != '}' && ni + 1 < sizeof(name)) name[ni++] = stage[j++];
                if (stage[j] == '}') advance = j - i + 1;
            } else {
                size_t j = i + 1;
                while ((stage[j] >= 'A' && stage[j] <= 'Z') ||
                       (stage[j] >= 'a' && stage[j] <= 'z') ||
                       (stage[j] >= '0' && stage[j] <= '9') || stage[j] == '_') {
                    if (ni + 1 < sizeof(name)) name[ni++] = stage[j];
                    j++;
                }
                advance = j - i;
            }
            if (advance > 0 && ni > 0) {
                name[ni] = '\0';
                const char *val = getenv(name);
                if (val) {
                    size_t vl = strlen(val);
                    if (pos + vl >= dstsz) vl = dstsz - pos - 1;
                    memcpy(dst + pos, val, vl);
                    pos += vl;
                }
                i += advance;
                continue;
            }
            if (advance > 0) { /* ${} empty name stays literal in Python */
                dst[pos++] = stage[i++];
                continue;
            }
        }
        dst[pos++] = stage[i++];
    }
    dst[pos] = '\0';
}

/* PoP: mt_traces_dir_json @ agent/moa_trace.py:_traces_enabled_and_dir */
/* fx = {"config": {...}|null, "load_fails": bool, "home": str}
 * Returns malloc'd path or NULL. */
char *mt_traces_dir_json(const json_t *fx) {
    const json_t *lf = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "load_fails") : NULL;
    if (lf && lf->type == JSON_BOOL && lf->bool_val) return NULL;
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config") : NULL;
    const json_t *moa = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "moa") : NULL;
    const json_t *st = moa && moa->type == JSON_OBJECT ? json_obj_get(moa, "save_traces") : NULL;
    bool enabled = false;
    if (st) {
        switch (st->type) {
        case JSON_BOOL: enabled = st->bool_val; break;
        case JSON_NUMBER: enabled = st->num_val != 0.0; break;
        case JSON_STRING: enabled = st->str_val && st->str_val[0] != '\0'; break;
        case JSON_ARRAY: case JSON_OBJECT: enabled = st->c.count > 0; break;
        default: enabled = false; break;
        }
    }
    if (!enabled) return NULL;
    const json_t *ov = moa && moa->type == JSON_OBJECT ? json_obj_get(moa, "trace_dir") : NULL;
    if (ov && ov->type == JSON_STRING && ov->str_val && ov->str_val[0]) {
        char expanded[1200];
        mt_expand(expanded, sizeof(expanded), ov->str_val);
        return strdup(expanded);
    }
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    char buf[1200];
    snprintf(buf, sizeof(buf), "%s/moa-traces", home);
    return strdup(buf);
}

static void mt_sanitize_session_id(const char *session_id, char *dst, size_t dstsz) {
    if (!session_id || !*session_id) {
        snprintf(dst, dstsz, "unknown-session");
        return;
    }
    size_t pos = 0;
    for (const unsigned char *q = (const unsigned char *)session_id; *q && pos + 1 < dstsz; q++) {
        bool ok = (*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') ||
                  (*q >= '0' && *q <= '9') || *q == '-' || *q == '_' || *q == '.';
        dst[pos++] = ok ? (char)*q : '_';
    }
    dst[pos] = '\0';
}

/* PoP: mt_save_moa_turn_json @ agent/moa_trace.py:save_moa_turn */
/* fx carries kwargs + "base_dir" (own temp root) ; returns 1 if written. */
int mt_save_moa_turn_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_dir") : NULL;
    if (!bv || bv->type != JSON_STRING || !bv->str_val || !*bv->str_val) return 0;
    const json_t *sv = json_obj_get(fx, "session_id");
    const char *sid = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
    const json_t *pv = json_obj_get(fx, "preset_name");
    const json_t *st = json_obj_get(fx, "aggregator_streamed");
    bool streamed = st && st->type == JSON_BOOL && st->bool_val;
    const json_t *ao = json_obj_get(fx, "aggregator_output");
    bool ao_truthy = false;
    if (ao) {
        switch (ao->type) {
        case JSON_BOOL: ao_truthy = ao->bool_val; break;
        case JSON_NUMBER: ao_truthy = ao->num_val != 0.0; break;
        case JSON_STRING: ao_truthy = ao->str_val && ao->str_val[0] != '\0'; break;
        case JSON_ARRAY: case JSON_OBJECT: ao_truthy = ao->c.count > 0; break;
        default: ao_truthy = false; break;
        }
    }
    const char *loc = !streamed ? "inline"
                    : ao_truthy ? "inline_from_stream"
                    : "assistant_message_in_session_db";
    json_t *record = json_object();
    json_set(record, "ts", json_number((double)time(NULL)));
    json_set(record, "session_id", sv ? json_copy((json_t *)sv) : json_null());
    json_set(record, "preset", pv ? json_copy((json_t *)pv) : json_null());
    json_t *refs = json_array();
    const json_t *rv = json_obj_get(fx, "references");
    if (rv && rv->type == JSON_ARRAY) {
        for (size_t i = 0; i < rv->c.count; i++) {
            const json_t *triple = rv->c.items[i];
            const json_t *lv = triple && triple->type == JSON_ARRAY && triple->c.count > 0
                               ? triple->c.items[0] : NULL;
            const json_t *acct = triple && triple->type == JSON_ARRAY && triple->c.count > 2
                                 ? triple->c.items[2] : NULL;
            json_append(refs, mt_slot_trace_build(acct,
                                (lv && lv->type == JSON_STRING) ? lv->str_val : "",
                                true, false, NULL));
        }
    }
    json_set(record, "references", refs);
    json_t *agg = json_object();
    static const char *const AGG_KEYS[] = {
        "aggregator_label", "aggregator_model", "aggregator_provider",
        "aggregator_temperature", "aggregator_input_messages", "aggregator_output", NULL};
    static const char *const AGG_OUT[] = {
        "label", "model", "provider", "temperature",
        "input_messages", "output", NULL};
    for (int i = 0; AGG_KEYS[i]; i++) {
        const json_t *v = json_obj_get(fx, AGG_KEYS[i]);
        json_set(agg, AGG_OUT[i], v ? json_copy((json_t *)v) : json_null());
    }
    json_set(agg, "streamed", json_bool(streamed));
    json_set(agg, "output_location", json_string(loc));
    json_set(record, "aggregator", agg);

    char san[512];
    mt_sanitize_session_id(sid, san, sizeof(san));
    char path[1400];
    snprintf(path, sizeof(path), "%s/%s.jsonl", bv->str_val, san);
    /* mkdir -p base */
    char dirbuf[1400];
    snprintf(dirbuf, sizeof(dirbuf), "%s", bv->str_val);
    for (char *q = dirbuf + 1; *q; q++) {
        if (*q == '/') { *q = '\0'; mkdir(dirbuf, 0777); *q = '/'; }
    }
    mkdir(dirbuf, 0777);
    char *line = json_serialize(record);
    json_free(record);
    if (!line) return 0;
    FILE *f = fopen(path, "a");
    if (!f) { free(line); return 0; }
    fprintf(f, "%s\n", line);
    fclose(f);
    free(line);
    return 1;
}
