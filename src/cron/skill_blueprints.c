/* skill_blueprints.c — C home for upstream Slermes cron/skill_blueprints.py.
 *
 * PoP: w7_skillbluepr_blueprint_to_job_spec @ cron/skill_blueprints.py:blueprint_to_job_spec
 * A blueprint is an ordinary skill; this bridge builds the create_job kwargs exactly as
 * the Python dataclass-to-dict projection does (frontmatter/YAML and cron I/O stay out).
 */
#include "noc_w7_skillbluepr_859fa5.h"
#include "slermes_json.h"
#include <stdio.h>
#include <string.h>

json_t *w7_skillbluepr_blueprint_to_job_spec(const char *skill_name, const char *schedule,
                                             const char *deliver,
                                             bool has_prompt, const char *prompt,
                                             bool no_agent,
                                             bool has_model, const char *model,
                                             bool has_provider, const char *provider,
                                             const json_t *enabled_toolsets,
                                             bool has_name, const char *name) {
    if (!skill_name) skill_name = "";
    if (!schedule) schedule = "";
    if (!deliver) deliver = "";
    json_t *r = json_object();

    json_set(r, "prompt", has_prompt && prompt ? json_string(prompt) : json_null());
    json_set(r, "schedule", json_string(schedule));

    char default_name[1024];
    if (has_name && name && name[0]) {
        json_set(r, "name", json_string(name));
    } else {
        snprintf(default_name, sizeof(default_name), "blueprint:%s", skill_name);
        json_set(r, "name", json_string(default_name));
    }

    json_set(r, "deliver", json_string(deliver));
    json_t *skills = skill_name[0] ? json_array() : json_null();
    if (skills) json_append(skills, json_string(skill_name));
    json_set(r, "skills", skills);
    json_set(r, "model", has_model && model ? json_string(model) : json_null());
    json_set(r, "provider", has_provider && provider ? json_string(provider) : json_null());
    json_set(r, "enabled_toolsets",
             (enabled_toolsets && enabled_toolsets->type == JSON_ARRAY)
                 ? json_copy(enabled_toolsets) : json_null());
    json_set(r, "no_agent", json_bool(no_agent));
    return r;
}

/* ── Fixture-shaped blueprint frontmatter port (flat YAML subset) ──── */

/* Parse one YAML plain/quoted scalar (subset: null/bool/int/float/str).
 * Returns json_t (owned) or NULL on failure. */
static json_t *sb_yaml_scalar(const char *raw) {
    const char *q = raw;
    while (*q == ' ' || *q == '\t') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\r' || q[len-1] == '\n')) len--;
    char buf[1024];
    if (len >= sizeof(buf)) return NULL;
    memcpy(buf, q, len);
    buf[len] = '\0';
    /* strip trailing comment for plain scalars (space + #) */
    if (buf[0] != '\'' && buf[0] != '"') {
        for (size_t i = 1; buf[i]; i++) {
            if (buf[i] == '#' && (buf[i-1] == ' ' || buf[i-1] == '\t')) {
                buf[i] = '\0';
                size_t nl = strlen(buf);
                while (nl > 0 && (buf[nl-1] == ' ' || buf[nl-1] == '\t')) buf[--nl] = '\0';
                break;
            }
        }
    }
    if (buf[0] == '\0' || strcmp(buf, "~") == 0 ||
        strcmp(buf, "null") == 0 || strcmp(buf, "Null") == 0 ||
        strcmp(buf, "NULL") == 0) return json_null();
    if (strcmp(buf, "true") == 0 || strcmp(buf, "True") == 0 ||
        strcmp(buf, "TRUE") == 0 || strcmp(buf, "on") == 0 ||
        strcmp(buf, "On") == 0 || strcmp(buf, "ON") == 0 ||
        strcmp(buf, "yes") == 0 || strcmp(buf, "Yes") == 0 ||
        strcmp(buf, "YES") == 0) return json_bool(true);
    if (strcmp(buf, "false") == 0 || strcmp(buf, "False") == 0 ||
        strcmp(buf, "FALSE") == 0 || strcmp(buf, "off") == 0 ||
        strcmp(buf, "Off") == 0 || strcmp(buf, "OFF") == 0 ||
        strcmp(buf, "no") == 0 || strcmp(buf, "No") == 0 ||
        strcmp(buf, "NO") == 0) return json_bool(false);
    if (buf[0] == '\'') {
        /* single-quoted: '' → ' ; must end with ' */
        if (len < 2 || buf[len-1] != '\'') return NULL;
        char out[1024];
        size_t pos = 0;
        for (size_t i = 1; i + 1 < len; i++) {
            if (buf[i] == '\'' && buf[i+1] == '\'') { out[pos++] = '\''; i++; }
            else out[pos++] = buf[i];
            if (pos + 1 >= sizeof(out)) return NULL;
        }
        out[pos] = '\0';
        return json_string(out);
    }
    if (buf[0] == '"') {
        if (len < 2 || buf[len-1] != '"') return NULL;
        char out[1024];
        size_t pos = 0;
        for (size_t i = 1; i + 1 < len; i++) {
            if (buf[i] == 92 && i + 2 < len) {
                i++;
                char e = buf[i];
                char rep = e;
                if (e == 'n') rep = '\n';
                else if (e == 't') rep = '\t';
                else if (e == 'r') rep = '\r';
                else if (e == '0') rep = '\0';
                out[pos++] = rep;
            } else out[pos++] = buf[i];
            if (pos + 1 >= sizeof(out)) return NULL;
        }
        out[pos] = '\0';
        return json_string(out);
    }
    /* int (decimal, optional sign, underscores) */
    {
        const char *t = buf;
        bool neg = false;
        if (*t == '+' || *t == '-') { neg = (*t == '-'); t++; }
        bool alldigit = *t != '\0';
        char clean[128];
        size_t ci = 0;
        for (const char *u = t; *u; u++) {
            if (*u == '_') continue;
            if (!(*u >= '0' && *u <= '9')) { alldigit = false; break; }
            if (ci + 1 < sizeof(clean)) clean[ci++] = *u;
        }
        clean[ci] = '\0';
        if (alldigit && ci > 0 && ci < 100) {
            long v = strtol(clean, NULL, 10);
            return json_int(neg ? -v : v);
        }
    }
    /* float */
    {
        char *ep = NULL;
        double d = strtod(buf, &ep);
        if (ep && *ep == '\0' && ep != buf &&
            (strchr(buf, '.') || strchr(buf, 'e') || strchr(buf, 'E'))) {
            return json_number(d);
        }
    }
    /* YAML plain scalars can't start with indicators in this subset */
    if (strchr("[]{},#&*!|>'\"%@`", buf[0])) return NULL;
    return json_string(buf);
}

/* PoP: sb_split_frontmatter_json @ cron/skill_blueprints.py:_split_frontmatter */
/* fx = {"text": str} → dumps of flat dict or "null" (nested YAML unmeasured) */
char *sb_split_frontmatter_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    if (!tv || tv->type != JSON_STRING) return strdup("null");
    const char *text = tv->str_val ? tv->str_val : "";
    const char *p = text;
    /* lstrip BOM (EF BB BF) then lstrip whitespace */
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
           *p == '\f' || *p == '\v') p++;
    if (strncmp(p, "---", 3) != 0) return strdup("null");
    /* find "\n---" at or after offset 3 */
    const char *end = NULL;
    for (const char *q = p + 3; *q; q++) {
        if (q[0] == '\n' && q[1] == '-' && q[2] == '-' && q[3] == '-') { end = q; break; }
    }
    if (!end) return strdup("null");
    size_t body_len = (size_t)(end - (p + 3));
    char *body = malloc(body_len + 1);
    memcpy(body, p + 3, body_len);
    body[body_len] = '\0';
    /* Flat subset: each non-empty line must be "key: value" without indentation */
    json_t *obj = json_object();
    char *cursor = body;
    bool ok = true;
    while (ok && *cursor) {
        char *line_end = strchr(cursor, '\n');
        size_t llen = line_end ? (size_t)(line_end - cursor) : strlen(cursor);
        char line[1200];
        if (llen >= sizeof(line)) { ok = false; break; }
        memcpy(line, cursor, llen);
        line[llen] = '\0';
        cursor = line_end ? line_end + 1 : cursor + llen;
        /* trim trailing \r */
        size_t ll = strlen(line);
        while (ll > 0 && line[ll-1] == '\r') line[--ll] = '\0';
        bool blank = true;
        for (size_t i = 0; i < ll; i++)
            if (line[i] != ' ' && line[i] != '\t') { blank = false; break; }
        if (blank) continue;
        if (line[0] == ' ' || line[0] == '\t') { ok = false; break; } /* nested: unmeasured */
        if (line[0] == '#') continue;
        char *colon = strchr(line, ':');
        if (!colon) { ok = false; break; }
        *colon = '\0';
        /* key: plain scalar trimmed (YAML also accepts quoted keys — subset: plain) */
        size_t kl = strlen(line);
        while (kl > 0 && (line[kl-1] == ' ' || line[kl-1] == '\t')) line[--kl] = '\0';
        if (kl == 0) { ok = false; break; }
        json_t *val = sb_yaml_scalar(colon + 1);
        if (!val) { ok = false; break; }
        json_object_set(obj, line, val);
    }
    free(body);
    if (!ok) {
        json_free(obj);
        return strdup("null");
    }
    char *out = json_dumps_default(obj);
    json_free(obj);
    return out;
}
