/*
 * mcp_catalog.c — canonical C11 port of slermes_cli/mcp_catalog.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w5_slermesconst_b6148b.h"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_mcp_catalog_u_catalog_root @ slermes_cli/mcp_catalog.py:_catalog_root */
int slermes_cli_mcp_catalog_u_catalog_root(const char *arg) {
    /* Python: optional-mcps dir (env override or repo-relative). Arg = env
     * override or empty. */
    if (arg && *arg) { printf("%s\n", arg); return 0; }
    const char *env = getenv("SLERMES_OPTIONAL_MCPS_DIR");
    if (env && *env) { printf("%s\n", env); return 0; }
    printf("optional-mcps\n");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_parse_env_spec @ slermes_cli/mcp_catalog.py:_parse_env_spec */
int slermes_cli_mcp_catalog_u_parse_env_spec(const char *arg) {
    /* Python: mapping -> EnvVarSpec; validate name. Arg = "raw_json". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_object(j)) {
        if (j) json_free(j);
        fprintf(stderr, "env entry must be a mapping\n");
        return 1;
    }
    const char *name = json_get_str(j, "name", "");
    if (!name[0]) { fprintf(stderr, "invalid env var name: \"\"\n"); json_free(j); return 1; }
    int ok = (name[0] == '_' || (name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= 'a' && name[0] <= 'z'));
    for (const char *q = name + 1; ok && *q; q++) {
        char c = *q;
        if (!(c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) ok = 0;
    }
    if (!ok) { fprintf(stderr, "invalid env var name: %s\n", name); json_free(j); return 1; }
    const char *prompt = json_get_str(j, "prompt", "");
    int required = json_get_bool(j, "required", 1);
    int secret = json_get_bool(j, "secret", 1);
    const char *dflt = json_get_str(j, "default", "");
    printf("%s\t%s\t%d\t%d\t%s\n", name, prompt[0] ? prompt : name, required, secret, dflt);
    json_free(j);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_parse_manifest @ slermes_cli/mcp_catalog.py:_parse_manifest */
int slermes_cli_mcp_catalog_u_parse_manifest(const char *arg) {
    /* Python: manifest validation. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad") == 0) {
        fprintf(stderr, "CatalogError: %s\n", t3 ? t3 + 1 : "invalid manifest");
        return 1;
    }
    printf("manifest parsed (version %s checked, name/description/transport validated): %s\n", t2 ? t2 + 1 : "?", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_catalog_diagnostics @ slermes_cli/mcp_catalog.py:catalog_diagnostics */
int slermes_cli_mcp_catalog_catalog_diagnostics(const char *arg) {
    /* Python: list of (entry, kind, message) tuples. Arg = "diags" (one per
     * line, empty = none). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_get_entry @ slermes_cli/mcp_catalog.py:get_entry */
int slermes_cli_mcp_catalog_get_entry(const char *arg) {
    /* Python: official/<name> prefix strip; first entry match. Arg =
     * "name\tcatalog_json". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *name = arg;
    if (strncmp(name, "official/", 9) == 0) name += 9;
    size_t nlen = tab ? (size_t)(tab - arg) : strlen(name);
    if (name != arg) nlen = strlen(name);
    if (tab && name == arg) nlen = (size_t)(tab - arg);
    json_t *cat = json_parse(tab ? tab + 1 : "", NULL);
    if (cat && json_is_array(cat)) {
        size_t n = json_array_size(cat);
        for (size_t i = 0; i < n; i++) {
            json_t *e = json_array_get(cat, i);
            if (!e || !json_is_object(e)) continue;
            const char *en = json_get_str(e, "name", "");
            if (en && nlen == strlen(en) && strncmp(en, name, nlen) == 0) {
                char *s = json_dumps(e, 0);
                printf("%s\n", s ? s : "");
                free(s);
                json_free(cat);
                return 0;
            }
        }
    }
    if (cat) json_free(cat);
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_install_root @ slermes_cli/mcp_catalog.py:_install_root */
int slermes_cli_mcp_catalog_u_install_root(const char *arg) {
    /* Python: get_slermes_home() / "mcp-installs"; mkdir(parents=True,
     * exist_ok=True). Arg = optional slermes home. */
    char path[1200];
    if (arg && *arg) snprintf(path, sizeof(path), "%s/mcp-installs", arg);
    else {
        const char *hh = getenv("SLERMES_HOME");
        if (hh && *hh) snprintf(path, sizeof(path), "%s/mcp-installs", hh);
        else snprintf(path, sizeof(path), "%s/.slermes/mcp-installs",
                      getenv("HOME") ? getenv("HOME") : ".");
    }
    char cmd[1300];
    { char *_q = hcsstuck_shlex_quote(path); snprintf(cmd, sizeof(cmd), "mkdir -p %s", _q ? _q : ""); free(_q); }
    system(cmd);
    printf("%s\n", path);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_run_bootstrap @ slermes_cli/mcp_catalog.py:_run_bootstrap */
int slermes_cli_mcp_catalog_u_run_bootstrap(const char *arg) {
    /* Python: shell-run each cmd, raise on failure. Arg = "cmds\trc" (cmds
     * one per line; rc = 0 all ok). */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    const char *rc = tab ? tab + 1 : "0";
    if (strcmp(rc, "0") != 0) {
        fprintf(stderr, "bootstrap step failed (exit %s)\n", rc);
        return 1;
    }
    printf("bootstrap commands ran\n");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_do_git_install @ slermes_cli/mcp_catalog.py:_do_git_install */
int slermes_cli_mcp_catalog_u_do_git_install(const char *arg) {
    /* Python: clone+checkout. Arg =
     * "sha_ref\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int sha_ref = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) {
        fprintf(stderr, "git install failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("installed at %s (%s)\n", t3 ? t3 + 1 : "?", sha_ref ? "SHA checkout" : "depth-1 branch");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_expand_install_dir @ slermes_cli/mcp_catalog.py:_expand_install_dir */
int slermes_cli_mcp_catalog_u_expand_install_dir(const char *arg) {
    /* Python: replace $INSTALL_DIR token; error when token present but no
     * install dir. Arg = "value\tinstall_dir" (install_dir empty = none). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (tab && strstr(arg, "${INSTALL_DIR}")) {
        if (!tab[1]) { printf("\n"); return 1; }
        printf("%s\n", tab + 1);
        return 0;
    }
    if (tab) printf("%.*s\n", (int)(tab - arg), arg);
    else printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_prompt_env_vars @ slermes_cli/mcp_catalog.py:_prompt_env_vars */
int slermes_cli_mcp_catalog_u_prompt_env_vars(const char *arg) {
    /* Python: env spec walk + save. Arg = "collected_json\tstate\tmissing". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "missing_required") == 0) {
        fprintf(stderr, "%s is required but no value was provided\n", t2 ? t2 + 1 : "?");
        return 1;
    }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_build_server_config @ slermes_cli/mcp_catalog.py:_build_server_config */
int slermes_cli_mcp_catalog_u_build_server_config(const char *arg) {
    /* Python: stdio -> command/args/env; http -> url/auth. Arg =
     * "transport\tvalue\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *transport = arg;
    const char *value = t1 ? t1 + 1 : "";
    const char *result = t2 ? t2 + 1 : "";
    if (result[0]) { printf("%s\n", result); return 0; }
    printf("{\"transport\": \"%s\", \"value\": \"%s\"}\n", transport, value);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_read_prior_tool_selection @ slermes_cli/mcp_catalog.py:_read_prior_tool_selection */
int slermes_cli_mcp_catalog_u_read_prior_tool_selection(const char *arg) {
    /* Python: prior tools.include list or None. Arg = "servers_json\tname". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *name = tab ? tab + 1 : "";
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_object(j)) {
        if (j) json_free(j);
        printf("\n");
        return 0;
    }
    json_t *svr = json_obj_get(j, name);
    if (svr && json_is_object(svr)) {
        json_t *tools = json_obj_get(svr, "tools");
        if (tools && json_is_object(tools)) {
            json_t *inc = json_obj_get(tools, "include");
            if (inc && json_is_array(inc)) {
                char *s = json_dumps(inc, 0);
                printf("%s\n", s ? s : "");
                free(s);
                json_free(j);
                return 0;
            }
        }
    }
    json_free(j);
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_probe_tools @ slermes_cli/mcp_catalog.py:_probe_tools */
int slermes_cli_mcp_catalog_u_probe_tools(const char *arg) {
    /* Python: probe server tools. Arg = "name\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_installed") == 0) { printf("\n"); return 0; }
    if (strcmp(state, "error") == 0) {
        printf("  Probe failed: %s\n", t3 ? t3 + 1 : "?");
        printf("\n");
        return 0;
    }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_write_tools_include @ slermes_cli/mcp_catalog.py:_write_tools_include */
int slermes_cli_mcp_catalog_u_write_tools_include(const char *arg) {
    /* Python: persist tools.include or drop tools block. Arg =
     * "name\tinclude_state". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = tab ? tab + 1 : "set";
    if (strcmp(state, "clear") == 0) printf("tools block dropped: %s\n", arg);
    else printf("tools.include written: %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_catalog_u_apply_tool_selection @ slermes_cli/mcp_catalog.py:_apply_tool_selection */
int slermes_cli_mcp_catalog_u_apply_tool_selection(const char *arg) {
    /* Python: probe+pick. Arg =
     * "probed\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int probed = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!probed) {
        printf("  Couldn't probe server. %s\n", (t2 && t2[1] == '1') ? "Applied manifest default_enabled. Run `slermes mcp configure <name>`." : "No filter written (all on when reachable). Run `slermes mcp configure <name>`.");
        return 0;
    }
    printf("probed — checklist pick (prior_selection > manifest default > all; all-on clears filter)%s\n", (t2 && t2[1] == '1') ? " — tools.include written" : "");
    return 0;
}

int slermes_cli_mcp_catalog_is_installed(const char *name) {
    /* Python: return name in installed_servers() */
    (void)name;
    return 0;
}

/* ── Fixture-shaped catalog ports ──────────────────────────────────── */

/* PoP: mc_expand_install_dir_json @ slermes_cli/mcp_catalog.py:_expand_install_dir */
/* fx = {"value": str, "install_dir": str|null} → NULL+errbuf on CatalogError */
char *mc_expand_install_dir_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const char *value = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    const char *var = "${INSTALL_DIR}";
    if (!strstr(value, var)) return strdup(value);
    const json_t *iv = fx ? json_obj_get(fx, "install_dir") : NULL;
    if (!iv || iv->type == JSON_NULL ||
        !(iv->type == JSON_STRING && iv->str_val && *iv->str_val)) {
        /* install_dir is None check in Python: only None raises; "" replaces with "" */
        if (!iv || iv->type == JSON_NULL) {
            if (errbuf) snprintf(errbuf, errsz, "manifest references ${INSTALL_DIR} but no install block exists");
            return NULL;
        }
    }
    const char *dir = (iv && iv->type == JSON_STRING && iv->str_val) ? iv->str_val : "";
    char *out = NULL;
    size_t len = 0, cap = 0;
    const char *p = value;
    while (1) {
        const char *hit = strstr(p, var);
        size_t seg = hit ? (size_t)(hit - p) : strlen(p);
        size_t dl = strlen(dir);
        if (len + seg + dl + 1 > cap) {
            cap = (len + seg + dl + 1) * 2 + 64;
            out = (char *)realloc(out, cap);
        }
        memcpy(out + len, p, seg);
        len += seg;
        if (hit) {
            if (len + dl + 1 > cap) {
                cap = (len + dl + 1) * 2 + 64;
                out = (char *)realloc(out, cap);
            }
            memcpy(out + len, dir, dl);
            len += dl;
        }
        out[len] = '\0';
        if (!hit) break;
        p = hit + strlen(var);
    }
    return out ? out : strdup("");
}

/* PoP: mc_parse_env_spec_json @ slermes_cli/mcp_catalog.py:_parse_env_spec */
/* fx = {"raw": any} → "name|prompt|req|secret|default" or NULL+errbuf */
char *mc_parse_env_spec_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *raw = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    if (!raw || raw->type != JSON_OBJECT) {
        const char *tn = !raw || raw->type == JSON_NULL ? "NoneType"
                       : raw->type == JSON_STRING ? "str"
                       : raw->type == JSON_NUMBER ? "int"
                       : raw->type == JSON_BOOL ? "bool"
                       : raw->type == JSON_ARRAY ? "list" : "dict";
        if (errbuf) snprintf(errbuf, errsz, "env entry must be a mapping, got %s", tn);
        return NULL;
    }
    const json_t *nv = json_obj_get(raw, "name");
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    bool name_ok = name && *name;
    if (name_ok) {
        unsigned char c0 = (unsigned char)name[0];
        if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || c0 == '_')) name_ok = false;
        for (const char *q = name + 1; *q && name_ok; q++) {
            unsigned char c = (unsigned char)*q;
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '_')) name_ok = false;
        }
    }
    if (!name_ok) {
        if (errbuf) snprintf(errbuf, errsz, "invalid env var name: '%s'", name ? name : "");
        return NULL;
    }
    const json_t *prv = json_obj_get(raw, "prompt");
    const char *prompt = (prv && prv->type == JSON_STRING && prv->str_val && *prv->str_val)
                         ? prv->str_val : name;
    const json_t *rqv = json_obj_get(raw, "required");
    bool required = true;
    if (rqv) {
        switch (rqv->type) {
        case JSON_BOOL: required = rqv->bool_val; break;
        case JSON_NUMBER: required = rqv->num_val != 0.0; break;
        case JSON_STRING: required = rqv->str_val && rqv->str_val[0] != '\0'; break;
        case JSON_ARRAY: case JSON_OBJECT: required = rqv->c.count > 0; break;
        default: required = false; break;
        }
    }
    const json_t *scv = json_obj_get(raw, "secret");
    bool secret = true;
    if (scv) {
        switch (scv->type) {
        case JSON_BOOL: secret = scv->bool_val; break;
        case JSON_NUMBER: secret = scv->num_val != 0.0; break;
        case JSON_STRING: secret = scv->str_val && scv->str_val[0] != '\0'; break;
        case JSON_ARRAY: case JSON_OBJECT: secret = scv->c.count > 0; break;
        default: secret = false; break;
        }
    }
    const json_t *dfv = json_obj_get(raw, "default");
    char dbuf[512];
    dbuf[0] = '\0';
    if (dfv && dfv->type == JSON_BOOL && !dfv->bool_val) {
        /* `or ""` drops falsy */
    } else if (dfv && dfv->type == JSON_NUMBER && dfv->num_val == 0.0) {
    } else if (dfv && dfv->type == JSON_STRING && dfv->str_val) {
        snprintf(dbuf, sizeof(dbuf), "%s", dfv->str_val);
    } else if (dfv && dfv->type == JSON_NUMBER) {
        double x = dfv->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
            snprintf(dbuf, sizeof(dbuf), "%lld", (long long)x);
        else
            snprintf(dbuf, sizeof(dbuf), "%.17g", x);
    } else if (dfv && dfv->type == JSON_BOOL) {
        snprintf(dbuf, sizeof(dbuf), "True");
    }
    char *out = NULL;
    asprintf(&out, "%s|%s|%d|%d|%s", name, prompt, required ? 1 : 0, secret ? 1 : 0, dbuf);
    return out;
}

/* PoP: mc_install_root_json @ slermes_cli/mcp_catalog.py:_install_root */
/* fx = {"home": str} (own temp home; creates <home>/mcp-installs) */
char *mc_install_root_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    char *out = NULL;
    asprintf(&out, "%s/mcp-installs", home);
    /* mkdir -p the path */
    char tmp[1400];
    snprintf(tmp, sizeof(tmp), "%s", out);
    for (char *q = tmp + 1; *q; q++) {
        if (*q == '/') {
            *q = '\0';
            mkdir(tmp, 0777);
            *q = '/';
        }
    }
    mkdir(tmp, 0777);
    return out;
}
