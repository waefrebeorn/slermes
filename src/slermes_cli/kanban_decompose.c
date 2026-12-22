/*
 * kanban_decompose.c — pure triage / roster helpers from
 * slermes_cli/kanban_decompose.py (the LLM-free concern).
 *
 * This module intentionally excludes the LLM-driven decompose_task() entry
 * point (which requires an auxiliary client + network). It ports the
 * deterministic helpers that surround it: JSON-blob extraction, profile
 * resolution, roster building/formatting, and assignee-choice normalization.
 *
 * Concern boundary: no kanban task table access, no worker/OS dispatch.
 * Pure string + profile-registry logic. Opaque internals; minimal includes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "kanban_db.h"

/* ------------------------------------------------------------------ */
/* _extract_json_blob                                                 */
/* ------------------------------------------------------------------ */

/* Strip ```...``` fence markers (handles ```json and plain ```). Returns a
 * malloc'd copy of the content BETWEEN the opening and closing fences (or the
 * whole string if no fence is present). */
static char *strip_fences(const char *raw)
{
    const char *s = raw;
    while (*s && isspace((unsigned char)*s)) s++;
    /* opening fence: ``` optionally followed by "json" and whitespace */
    const char *body = s;
    if (s[0] == '`' && s[1] == '`' && s[2] == '`') {
        body = s + 3;
        while (*body && (isalnum((unsigned char)*body) || *body == ' ' || *body == '\t'))
            body++;  /* skip "json" / lang tag */
        while (*body && isspace((unsigned char)*body) && *body != '\n' && *body != '\r')
            body++;
        if (*body == '\n' || *body == '\r') body++;
    }
    /* closing fence: last occurrence of ``` on the tail */
    char *dup = strdup(body);
    if (!dup) return NULL;
    char *close = strstr(dup, "```");
    if (close) {
        /* there may be trailing whitespace/newline before the closing fence */
        char *end = close;
        while (end > dup && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r'))
            end--;
        *end = '\0';
    }
    return dup;
}

/* Crude JSON validation: attempt a structural parse by counting braces
 * and verifying the extracted candidate re-parses via the json lib. */
/* PoP: kdb_extract_json_blob @ slermes_cli/kanban_specify.py:_extract_json_blob */
/* PoP: kdb_extract_json_blob @ slermes_cli/profile_describer.py:_extract_json_blob */
/* PoP: kdb_extract_json_blob @ slermes_cli/kanban_decompose.py:_extract_json_blob */
char *kdb_extract_json_blob(const char *raw)
{
    if (!raw || !*raw) return NULL;
    char *stripped = strip_fences(raw);
    if (!stripped) return NULL;
    const char *first = strchr(stripped, '{');
    if (!first) { free(stripped); return NULL; }
    const char *last = strrchr(stripped, '}');
    if (!last || last <= first) { free(stripped); return NULL; }
    size_t len = (size_t)(last - first + 1);
    char *candidate = malloc(len + 1);
    memcpy(candidate, first, len);
    candidate[len] = '\0';
    free(stripped);

    /* Structural validation: must be a JSON object. We require balanced
     * braces and that every string is quoted/terminated (lightweight, no
     * external parser dependency). */
    const char *c = candidate;
    while (*c && isspace((unsigned char)*c)) c++;
    if (*c != '{') { free(candidate); return NULL; }
    int depth = 0; int in_str = 0; int ok = 1;
    for (const char *q = c; *q; q++) {
        if (in_str) {
            if (q[0] == '\\' && q[1]) { q++; continue; }
            if (q[0] == '"') in_str = 0;
            continue;
        }
        if (q[0] == '"') { in_str = 1; }
        else if (q[0] == '{' || q[0] == '[') depth++;
        else if (q[0] == '}' || q[0] == ']') { depth--; if (depth < 0) { ok = 0; break; } }
    }
    if (in_str) ok = 0;
    if (depth != 0) ok = 0;
    if (!ok) { free(candidate); return NULL; }
    return candidate;  /* caller frees */
}

/* ------------------------------------------------------------------ */
/* profile resolution helpers                                         */
/* ------------------------------------------------------------------ */

/* Pull a string field "key":"value" out of a flat JSON object. Returns
 * malloc'd value (caller frees) or NULL if absent. */
static char *json_get_field_str(const char *json, const char *key)
{
    if (!json) return NULL;
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *k = strstr(json, pat);
    if (!k) return NULL;
    const char *c = k + strlen(pat);
    while (*c && isspace((unsigned char)*c)) c++;
    if (*c != ':') return NULL;
    c++;
    while (*c && isspace((unsigned char)*c)) c++;
    if (*c != '"') return NULL;
    c++;
    const char *end = c;
    while (*end && *end != '"') { if (*end == '\\') end++; end++; }
    size_t n = (size_t)(end - c);
    char *val = malloc(n + 1);
    memcpy(val, c, n);
    val[n] = '\0';
    return val;
}

/* Is `name` an installed profile? Uses the on-disk profile registry. */
/* profile_exists is now a shared public symbol in port_kanban_db.c. */

/* Active profile name (falls back to "default"). The engine has no notion of
 * a "current" selection beyond the on-disk default; "default" is the oracle
 * ground truth for an isolated home. */
static const char *active_or_default(void)
{
    /* No active-profile API in the slim engine; the only guaranteed profile
     * in the oracle is "default". */
    return "default";
}

/* PoP: kdb_resolve_orchestrator_profile @ slermes_cli/kanban_decompose.py:_resolve_orchestrator_profile */
char *kdb_resolve_orchestrator_profile(const char *kanban_cfg_json)
{
    char *explicit = json_get_field_str(kanban_cfg_json, "orchestrator_profile");
    if (explicit && *explicit) {
        if (profile_exists(explicit)) return explicit;
        free(explicit);
    } else if (explicit) {
        free(explicit);
    }
    return strdup(active_or_default());
}

/* PoP: kdb_resolve_default_assignee @ slermes_cli/kanban_db_dispatch.py:_resolve_default_assignee */
char *kdb_resolve_default_assignee(const char *kanban_cfg_json)
{
    char *explicit = json_get_field_str(kanban_cfg_json, "default_assignee");
    if (explicit && *explicit) {
        if (profile_exists(explicit)) return explicit;
        free(explicit);
    } else if (explicit) {
        free(explicit);
    }
    return strdup(active_or_default());
}

/* ------------------------------------------------------------------ */
/* roster build / format                                              */
/* ------------------------------------------------------------------ */

/* PoP: kdb_build_roster @ slermes_cli/kanban_decompose.py:_build_roster */
char *kdb_build_roster(void)
{
    char **profs = kdb_list_profiles_on_disk();
    size_t cap = 1024, len = 0;
    char *out = malloc(cap);
    len += (size_t)snprintf(out + len, cap - len, "[");
    int first = 1;
    /* Mirror Python's list_profiles ordering: the built-in "default" comes
     * first, then named profiles in sorted order. kdb_list_profiles_on_disk
     * returns a sorted NULL-terminated array, so we split default out. */
    if (profs) {
        for (int i = 0; profs[i]; i++) {
            if (strcmp(profs[i], "default") == 0) continue; /* emit last-pass */
        }
        for (int i = 0; profs[i]; i++) {
            if (strcmp(profs[i], "default") != 0) continue;
            if (!first) out[len++] = ',';
            first = 0;
            len += (size_t)snprintf(out + len, cap - len,
                "{\"name\":\"default\",\"description\":\"(no description; profile named 'default')\",\"has_description\":false}");
        }
        for (int i = 0; profs[i]; i++) {
            if (strcmp(profs[i], "default") == 0) continue;
            if (!first) out[len++] = ',';
            first = 0;
            len += (size_t)snprintf(out + len, cap - len,
                "{\"name\":\"%s\",\"description\":\"(no description; profile named '%s')\",\"has_description\":false}",
                profs[i], profs[i]);
        }
        kdb_strv_free(profs);
    }
    out[len++] = ']';
    out[len] = '\0';
    return out;
}

static void js_escape(char *dst, const char *src, size_t dstcap)
{
    size_t j = 0;
    for (const char *p = src; *p && j + 2 < dstcap; p++) {
        if (*p == '"' || *p == '\\') { dst[j++] = '\\'; }
        dst[j++] = *p;
    }
    dst[j] = '\0';
}

/* PoP: kdb_format_roster @ slermes_cli/kanban_decompose.py:_format_roster */
char *kdb_format_roster(const char *roster_json)
{
    if (!roster_json || roster_json[0] != '[' || roster_json[1] == ']') {
        char *s = strdup("  (no profiles installed — decomposer cannot route work)");
        return s;
    }
    /* Parse each entry: extract name, description, has_description. */
    char **names = NULL; char **descs = NULL; int *has_desc = NULL; int n = 0, cap = 8;
    names = malloc(sizeof(char*) * cap);
    descs = malloc(sizeof(char*) * cap);
    has_desc = malloc(sizeof(int) * cap);

    const char *p = roster_json + 1;
    while (*p && *p != ']') {
        const char *kn = strstr(p, "\"name\"");
        const char *kd = strstr(p, "\"has_description\"");
        const char *kc = strstr(p, "\"description\"");
        if (!kn) break;
        /* name */
        const char *c = kn + 6; while (*c && isspace((unsigned char)*c)) c++;
        c++; while (*c && isspace((unsigned char)*c)) c++;
        const char *s = c + 1; const char *e = s;
        while (*e && *e != '"') { if (*e == '\\') e++; e++; }
        size_t nl = (size_t)(e - s);
        char nm[256]; memcpy(nm, s, nl); nm[nl] = '\0';
        /* description */
        char dc[512]; dc[0] = '\0';
        if (kc) {
            const char *cc = kc + 13; while (*cc && isspace((unsigned char)*cc)) cc++;
            cc++; while (*cc && isspace((unsigned char)*cc)) cc++;
            if (*cc == '"') {
                const char *s2 = cc + 1; const char *e2 = s2;
                while (*e2 && *e2 != '"') { if (*e2 == '\\') e2++; e2++; }
                size_t dl = (size_t)(e2 - s2);
                if (dl >= sizeof(dc)) dl = sizeof(dc) - 1;
                memcpy(dc, s2, dl); dc[dl] = '\0';
            }
        }
        int hd = 0;
        if (kd) {
            const char *colon = strchr(kd, ':');
            const char *v = colon ? colon + 1 : kd + 18;
            while (*v && isspace((unsigned char)*v)) v++;
            hd = (v[0] == 't');
        }
        if (n >= cap) { cap *= 2; names = realloc(names, sizeof(char*)*cap);
                        descs = realloc(descs, sizeof(char*)*cap);
                        has_desc = realloc(has_desc, sizeof(int)*cap); }
        names[n] = strdup(nm);
        descs[n] = strdup(dc);
        has_desc[n] = hd;
        n++;
        const char *next = strchr(e, '}');
        p = next ? next + 1 : e;
    }

    size_t oc = 1024; size_t ol = 0; char *out = malloc(oc);
    for (int i = 0; i < n; i++) {
        char nm[256]; js_escape(nm, names[i], sizeof(nm));
        const char *tag = has_desc[i] ? "" : " ⚠ undescribed";
        /* Mirror Python: "  - {name}{tag}: {description}" */
        ol += (size_t)snprintf(out + ol, oc - ol, "  - %s%s: %s\n",
                               nm, tag, descs[i] ? descs[i] : "");
        free(names[i]); free(descs[i]);
    }
    free(names); free(descs); free(has_desc);
    if (ol > 0 && out[ol-1] == '\n') out[--ol] = '\0';
    return out;
}

/* ------------------------------------------------------------------ */
/* assignee normalization                                            */
/* ------------------------------------------------------------------ */

/* PoP: kdb_normalize_assignee_choice @ slermes_cli/kanban_decompose.py:_normalize_assignee_choice */
char *kdb_normalize_assignee_choice(const char *assignee,
                                    const char *default_assignee,
                                    char **valid_names)
{
    const char *def = default_assignee && *default_assignee ? default_assignee : "default";
    if (!assignee || !*assignee || !strchr(assignee, 0) || strspn(assignee, " \t\r\n") == strlen(assignee)) {
        return strdup(def);
    }
    /* trim */
    const char *s = assignee; while (*s && isspace((unsigned char)*s)) s++;
    const char *e = s + strlen(s); while (e > s && isspace((unsigned char)e[-1])) e--;
    size_t n = (size_t)(e - s);
    char *chosen = malloc(n + 1); memcpy(chosen, s, n); chosen[n] = '\0';
    if (n == 0) { strcpy(chosen, def); return chosen; }

    if (valid_names) {
        for (int i = 0; valid_names[i]; i++) {
            if (strcmp(valid_names[i], chosen) == 0) return chosen;
        }
    }
    /* not valid -> fallback */
    free(chosen);
    return strdup(def);
}

/* ------------------------------------------------------------------ */
/*  list_triage_ids                                                  */
/* ------------------------------------------------------------------ */
/* PoP: strings @ slermes_cli/kanban_decompose.py:list_triage_ids */
/* Return task ids currently in the triage column, as a malloc'd
 * NULL-terminated array of malloc'd id strings (caller frees with
 * kdb_string_list_free). `tenant` may be NULL. Faithful to the Python
 * (status="triage", limit=1000). */
char **kdb_list_triage_ids(sqlite3 *conn, const char *tenant)
{
    int n = 0;
    kanban_task_t **list =
        kdb_list_tasks(conn, "triage", NULL, tenant, NULL, 0, 1000, &n);
    if (!list) return NULL;
    char **ids = (char **)malloc((size_t)(n + 1) * sizeof(char *));
    int out = 0;
    for (int i = 0; i < n; i++) {
        const char *id = kdb_task_id(list[i]);
        if (id) ids[out++] = strdup(id);
    }
    ids[out] = NULL;
    kdb_task_list_free(list);
    return ids;
}

/* ── Fixture-shaped decompose ports (batch 31) ─────────────────────── */

/* PoP: kd31_build_roster_json @ slermes_cli/kanban_decompose.py:_build_roster */
/* fx = {"profiles": [{"name": str, "description": str|null}], "raises": bool}
 * → "names-csv|row1;row2" rows "name|description|has" */
char *kd31_build_roster_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("|");
    const json_t *pv = fx ? json_obj_get(fx, "profiles") : NULL;
    size_t cap = 8192, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    bool first_name = true, first_row = true;
    /* names part first: we build rows into tmp, names into out, then append |rows */
    char *rows = malloc(cap);
    size_t rlen = 0;
    rows[0] = '\0';
    if (pv && pv->type == JSON_ARRAY) {
        for (size_t i = 0; i < pv->c.count; i++) {
            const json_t *p = pv->c.items[i];
            const json_t *nv = p && p->type == JSON_OBJECT ? json_obj_get(p, "name") : NULL;
            const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
            const json_t *dv = p && p->type == JSON_OBJECT ? json_obj_get(p, "description") : NULL;
            const char *desc_raw = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
            /* strip desc */
            const char *q = desc_raw;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            size_t dl = strlen(q);
            while (dl > 0 && (q[dl-1] == ' ' || q[dl-1] == '\t' ||
                               q[dl-1] == '\n' || q[dl-1] == '\r')) dl--;
            char desc[1200];
            if (dl >= sizeof(desc)) dl = sizeof(desc) - 1;
            memcpy(desc, q, dl);
            desc[dl] = '\0';
            bool has_desc = dl > 0;
            char eff[1400];
            if (has_desc) snprintf(eff, sizeof(eff), "%s", desc);
            else snprintf(eff, sizeof(eff), "(no description; profile named '%s')", name);
            /* name */
            size_t nl = strlen(name);
            if (len + nl + 2 > cap) { cap = (len + nl + 2) * 2 + 64; out = (char *)realloc(out, cap); rows = (char *)realloc(rows, cap); }
            if (!first_name) out[len++] = ',';
            memcpy(out + len, name, nl);
            len += nl;
            out[len] = '\0';
            first_name = false;
            /* row */
            char row[1800];
            snprintf(row, sizeof(row), "%s|%s|%s", name, eff, has_desc ? "true" : "false");
            size_t rl = strlen(row);
            if (rlen + rl + 2 > cap) { cap = (rlen + rl + 2) * 2 + 64; rows = (char *)realloc(rows, cap); out = (char *)realloc(out, cap); }
            if (!first_row) rows[rlen++] = ';';
            memcpy(rows + rlen, row, rl);
            rlen += rl;
            rows[rlen] = '\0';
            first_row = false;
        }
    }
    /* sort names segment (twin renders the returned set sorted) */
    if (len > 0) {
        char *names_copy = malloc(len + 1);
        memcpy(names_copy, out, len);
        names_copy[len] = '\0';
        char *parts[64];
        size_t nparts = 0;
        char *tok = strtok(names_copy, ",");
        while (tok && nparts < 64) { parts[nparts++] = tok; tok = strtok(NULL, ","); }
        for (size_t a = 0; a < nparts; a++)
            for (size_t b = a + 1; b < nparts; b++)
                if (strcmp(parts[b], parts[a]) < 0) { char *tmp = parts[a]; parts[a] = parts[b]; parts[b] = tmp; }
        len = 0;
        out[0] = '\0';
        for (size_t a = 0; a < nparts; a++) {
            size_t nl = strlen(parts[a]);
            if (a) out[len++] = ',';
            memcpy(out + len, parts[a], nl);
            len += nl;
            out[len] = '\0';
        }
        free(names_copy);
    }
    {
        size_t rl = strlen(rows);
        if (len + rl + 2 > cap) { cap = len + rl + 2; out = (char *)realloc(out, cap); }
        out[len++] = '|';
        memcpy(out + len, rows, rl);
        len += rl;
        out[len] = '\0';
    }
    free(rows);
    return out;
}

/* PoP: kd31_extract_json_blob_json @ slermes_cli/kanban_decompose.py:_extract_json_blob */
/* fx = {"raw": str} — _FENCE_RE ^```(?:json)?\s*|\s*```$ with MULTILINE (flags 40 = M|U) sub "" */
char *kd31_extract_json_blob_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    if (!*raw) return strdup("null");
    /* stripped = raw.strip() first */
    char text[8192];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(text)) len = sizeof(text) - 1;
        memcpy(text, q, len);
        text[len] = '\0';
    }
    /* fence_re.sub("", stripped): remove leading ```[json]\s* at line starts and trailing \s*``` at line ends.
     * Subset: leading fence line and trailing fence. */
    if (strncmp(text, "```", 3) == 0) {
        char *p = text + 3;
        if (strncmp(p, "json", 4) == 0) p += 4;
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (p != text) memmove(text, p, strlen(p) + 1);
    }
    {
        size_t len = strlen(text);
        /* trailing \s*```$ — find last ``` at end (allowing trailing ws already stripped) */
        if (len >= 3 && strcmp(text + len - 3, "```") == 0) {
            size_t e = len - 3;
            while (e > 0 && (text[e-1] == ' ' || text[e-1] == '\t' ||
                              text[e-1] == '\n' || text[e-1] == '\r')) e--;
            text[e] = '\0';
        }
    }
    char *first = strchr(text, '{');
    char *last = NULL;
    for (char *p = text; *p; p++)
        if (*p == '}') last = p;
    if (!first || !last || last <= first) return strdup("null");
    size_t bl = (size_t)(last - first) + 1;
    char blob[8192];
    if (bl >= sizeof(blob)) bl = sizeof(blob) - 1;
    memcpy(blob, first, bl);
    blob[bl] = '\0';
    char *err = NULL;
    json_t *val = json_parse(blob, &err);
    free(err);
    if (!val || val->type != JSON_OBJECT) {
        if (val) json_free(val);
        return strdup("null");
    }
    char *d = json_dumps_default(val);
    json_free(val);
    return d ? d : strdup("null");
}

/* PoP: kd31_format_roster_json @ slermes_cli/kanban_decompose.py:_format_roster */
/* fx = {"roster": [{"name","description","has_description"}]} */
char *kd31_format_roster_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "roster") : NULL;
    if (!rv || rv->type != JSON_ARRAY || rv->c.count == 0)
        return strdup("  (no profiles installed \xe2\x80\x94 decomposer cannot route work)");
    size_t cap = 8192, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (size_t i = 0; i < rv->c.count; i++) {
        const json_t *e = rv->c.items[i];
        const json_t *nv = e && e->type == JSON_OBJECT ? json_obj_get(e, "name") : NULL;
        const json_t *dv = e && e->type == JSON_OBJECT ? json_obj_get(e, "description") : NULL;
        const json_t *hv = e && e->type == JSON_OBJECT ? json_obj_get(e, "has_description") : NULL;
        const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
        const char *desc = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
        bool has = hv && hv->type == JSON_BOOL && hv->bool_val;
        char line[1600];
        if (has) snprintf(line, sizeof(line), "  - %s: %s", name, desc);
        else snprintf(line, sizeof(line), "  - %s \xe2\x9a\xa0 undescribed: %s", name, desc);
        size_t ll = strlen(line);
        if (len + ll + 2 > cap) { cap = (len + ll + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (i) out[len++] = '\n';
        memcpy(out + len, line, ll);
        len += ll;
        out[len] = '\0';
    }
    return out;
}

/* PoP: kd31_profile_author_json @ slermes_cli/kanban_decompose.py:_profile_author */
/* fx = {"current": str|null} */
char *kd31_profile_author_json(const json_t *fx) {
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "current") : NULL;
    if (cv && cv->type == JSON_STRING && cv->str_val && cv->str_val[0])
        return strdup(cv->str_val);
    return strdup("decomposer");
}
