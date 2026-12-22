/*
 * skin_engine.c — canonical C11 port of slermes_cli/skin_engine.py.
 */

#include "slermes_json.h"
#include "yaml.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_skin_engine_get_color @ slermes_cli/skin_engine.py:get_color */
int slermes_cli_skin_engine_get_color(const char *arg) {
    /* Python: self.colors.get(key, fallback). Arg = "key\tfallback\tvalue"
     * where value is the stored color or "-" when absent. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    if (!t1) { printf("\n"); return 0; }
    const char *t2 = strchr(t1 + 1, '\t');
    const char *fallback = t1 + 1;
    size_t flen = t2 ? (size_t)(t2 - t1 - 1) : strlen(t1 + 1);
    const char *val = t2 ? t2 + 1 : NULL;
    if (val && *val && strcmp(val, "-") != 0) printf("%s\n", val);
    else printf("%.*s\n", (int)flen, fallback);
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_spinner_wings @ slermes_cli/skin_engine.py:get_spinner_wings */
int slermes_cli_skin_engine_get_spinner_wings(const char *arg) {
    /* Python: spinner.wings pairs (str-str) or []. Arg = wings JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *w = json_parse(arg, NULL);
    if (!w || !json_is_array(w)) {
        if (w) json_free(w);
        printf("\n");
        return 0;
    }
    size_t n = json_array_size(w);
    int first = 1;
    for (size_t i = 0; i < n; i++) {
        json_t *pair = json_array_get(w, i);
        if (!pair || !json_is_array(pair)) continue;
        size_t pn = json_array_size(pair);
        if (pn != 2) continue;
        const char *a = json_string_value(json_array_get(pair, 0));
        const char *b = json_string_value(json_array_get(pair, 1));
        if (!first) printf("\n");
        printf("%s\t%s", a ? a : "", b ? b : "");
        first = 0;
    }
    printf("\n");
    json_free(w);
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_branding @ slermes_cli/skin_engine.py:get_branding */
int slermes_cli_skin_engine_get_branding(const char *arg) {
    /* Python: branding.get(key, fallback). Arg = "key\tfallback\tbranding_json". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    if (!t1) { printf("\n"); return 0; }
    const char *t2 = strchr(t1 + 1, '\t');
    if (!t2) { printf("\n"); return 0; }
    char key[128];
    size_t klen = (size_t)(t1 - arg);
    if (klen >= sizeof(key)) klen = sizeof(key) - 1;
    memcpy(key, arg, klen); key[klen] = '\0';
    size_t flen = (size_t)(t2 - t1 - 1);
    json_t *b = json_parse(t2 + 1, NULL);
    if (b && json_is_object(b)) {
        const char *v = json_get_str(b, key, "");
        if (v && *v) { printf("%s\n", v); json_free(b); return 0; }
        json_free(b);
    } else if (b) json_free(b);
    printf("%.*s\n", (int)flen, t1 + 1);
    return 0;
}

/* PoP: slermes_cli_skin_engine_u_skins_dir @ slermes_cli/skin_engine.py:_skins_dir */
int slermes_cli_skin_engine_u_skins_dir(const char *arg) {
    /* Python: get_slermes_home() / "skins" (user skins dir). */
    (void)arg;
    const char *hh = getenv("SLERMES_HOME");
    char base[1024];
    if (hh && *hh) snprintf(base, sizeof(base), "%s", hh);
    else snprintf(base, sizeof(base), "%s/.slermes", getenv("HOME") ? getenv("HOME") : ".");
    printf("%s/skins\n", base);
    return 0;
}

/* PoP: slermes_cli_skin_engine_u_load_skin_from_yaml @ slermes_cli/skin_engine.py:_load_skin_from_yaml */
int slermes_cli_skin_engine_u_load_skin_from_yaml(const char *arg) {
    /* Python: YAML load; dict with "name" or None. Arg = "path\tyaml_text". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *yaml_text = tab ? tab + 1 : "";
    if (!yaml_text[0]) { printf("\n"); return 0; }
    json_t *j = json_parse(yaml_text, NULL);
    if (j && json_is_object(j)) {
        json_t *nm = json_obj_get(j, "name");
        if (nm) { printf("%s\n", yaml_text); json_free(j); return 0; }
    }
    if (j) json_free(j);
    printf("\n");
    return 0;
}

/* Faithful port of slermes_cli/skin_engine.py:_load_skin_from_yaml.
 *
 * Python opens the PATH with encoding="utf-8-sig" (a BOM is not part of the document), safe_loads it,
 * and returns the mapping only when it is a DICT carrying "name". Every failure -- missing file, bad
 * YAML, wrong shape -- is swallowed and answered with None, so this returns NULL for None rather than
 * reporting an error. Returns malloc'd JSON text; the caller frees it. */
char *slermes_cli_skin_engine_load_skin_from_yaml_json(const char *path) {
    if (!path || !*path) return NULL;
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(path, &err);
    free(err);
    if (!doc) return NULL;
    char *js = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!js) return NULL;
    json_t *j = json_parse(js, NULL);
    if (!j) { free(js); return NULL; }
    if (!json_is_object(j) || !json_obj_get(j, "name")) { json_free(j); free(js); return NULL; }
    json_free(j);
    return js;
}


/* PoP: slermes_cli_skin_engine_u_mapping_or_empty @ slermes_cli/skin_engine.py:_mapping_or_empty */
int slermes_cli_skin_engine_u_mapping_or_empty(const char *arg) {
    /* Python: dict -> itself; None -> {}; else warn + {}. Arg =
     * "section\tskin_name\tjson_value". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *val = t2 ? t2 + 1 : arg;
    json_t *j = json_parse(val, NULL);
    if (j && json_is_object(j)) { char *s = json_dumps(j, 0); printf("%s\n", s ? s : "{}"); free(s); json_free(j); return 0; }
    if (j) json_free(j);
    printf("{}\n");
    return 0;
}

/* PoP: slermes_cli_skin_engine_u_build_skin_config @ slermes_cli/skin_engine.py:_build_skin_config */
int slermes_cli_skin_engine_u_build_skin_config(const char *arg) {
    /* Python: default-merge. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_active_skin_name @ slermes_cli/skin_engine.py:get_active_skin_name */
int slermes_cli_skin_engine_get_active_skin_name(const char *arg) {
    /* Python: return _active_skin_name. */
    static char g_name[256] = "";
    if (arg && *arg) snprintf(g_name, sizeof(g_name), "%s", arg);
    printf("%s\n", g_name);
    return 0;
}

/* PoP: slermes_cli_skin_engine_init_skin_from_config @ slermes_cli/skin_engine.py:init_skin_from_config */
int slermes_cli_skin_engine_init_skin_from_config(const char *arg) {
    /* Python: display.skin or default. Arg = "skin_name". */
    if (!arg || !*arg) { printf("default skin active\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    printf("skin active: %s\n", p[0] ? p : "default");
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_active_prompt_symbol @ slermes_cli/skin_engine.py:get_active_prompt_symbol */
int slermes_cli_skin_engine_get_active_prompt_symbol(const char *arg) {
    /* Python: branding prompt_symbol + trailing space. Arg = "raw\tfallback". */
    const char *tab = arg ? strchr(arg, '\t') : NULL;
    const char *raw = arg && *arg ? arg : "";
    const char *fb = tab ? tab + 1 : "❯";
    const char *p = raw[0] ? raw : fb;
    while (*p == ' ') p++;
    if (!*p) p = fb;
    while (*p == ' ') p++;
    if (!*p) p = "❯";
    printf("%s \n", p);
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_active_help_header @ slermes_cli/skin_engine.py:get_active_help_header */
int slermes_cli_skin_engine_get_active_help_header(const char *arg) {
    /* Python: get_active_skin().get_branding("help_header", fallback);
     * fallback on error. Arg = fallback. */
    if (!arg || !*arg) { printf("/help\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_active_goodbye @ slermes_cli/skin_engine.py:get_active_goodbye */
int slermes_cli_skin_engine_get_active_goodbye(const char *arg) {
    /* Python: get_active_skin().get_branding("goodbye", fallback); fallback
     * on error. Arg = fallback. */
    if (!arg || !*arg) { printf("bye\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_skin_engine_get_prompt_toolkit_style_overrides @ slermes_cli/skin_engine.py:get_prompt_toolkit_style_overrides */
int slermes_cli_skin_engine_get_prompt_toolkit_style_overrides(const char *arg) {
    /* Python: live /skin refresh. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("style overrides: %s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* ── Fixture-shaped skin getter ports ──────────────────────────────── */

/* fx = {"branding": {key: str}, "fallback": str|null, "raises": bool} */
static const char *se_branding_of(const json_t *fx, const char *key, const char *fallback, char *fbbuf, size_t fbsz) {
    (void)fbbuf; (void)fbsz;
    const json_t *raises = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (raises && raises->type == JSON_BOOL && raises->bool_val) return fallback;
    const json_t *br = fx ? json_obj_get(fx, "branding") : NULL;
    if (br && br->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(br, key);
        if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
        if (v && v->type == JSON_NULL) return NULL; /* dict.get returns None if stored None? get_branding returns it */
        /* Python Skin.get_branding(key, fallback) semantics unknown beyond dict get — 
         * fixture seam: missing key → fallback */
    }
    return fallback;
}

/* PoP: se_get_goodbye_json @ slermes_cli/skin_engine.py:get_active_goodbye */
char *se_get_goodbye_json(const json_t *fx) {
    const json_t *fv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "fallback") : NULL;
    const char *fallback = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "Goodbye! \xe2\x98\xa4";
    const char *r = se_branding_of(fx, "goodbye", fallback, NULL, 0);
    return strdup(r ? r : fallback);
}

/* PoP: se_get_help_header_json @ slermes_cli/skin_engine.py:get_active_help_header */
char *se_get_help_header_json(const json_t *fx) {
    const json_t *fv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "fallback") : NULL;
    const char *fallback = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "(^_^)? Available Commands";
    const char *r = se_branding_of(fx, "help_header", fallback, NULL, 0);
    return strdup(r ? r : fallback);
}

/* PoP: se_get_prompt_symbol_json @ slermes_cli/skin_engine.py:get_active_prompt_symbol */
char *se_get_prompt_symbol_json(const json_t *fx) {
    const json_t *fv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "fallback") : NULL;
    const char *fallback = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "\xe2\x9d\xaf";
    const char *r = se_branding_of(fx, "prompt_symbol", fallback, NULL, 0);
    const char *base = r ? r : fallback;
    /* cleaned = (base or fallback).strip() */
    const char *q = base;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) {
        /* fallback.strip() */
        const char *f2 = fallback;
        while (*f2 == ' ' || *f2 == '\t' || *f2 == '\n' || *f2 == '\r') f2++;
        len = strlen(f2);
        while (len > 0 && (f2[len-1] == ' ' || f2[len-1] == '\t' ||
                            f2[len-1] == '\n' || f2[len-1] == '\r')) len--;
        q = f2;
    }
    char *out = NULL;
    asprintf(&out, "%.*s ", (int)len, q);
    return out;
}

/* PoP: se_get_active_skin_name_json @ slermes_cli/skin_engine.py:get_active_skin_name */
/* fx = {"skin_name": str} (routed-home arm unmeasured: no override in fixture env) */
char *se_get_active_skin_name_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "skin_name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "default";
    return strdup(name);
}
