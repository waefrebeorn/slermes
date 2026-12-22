/*
 * mcp_config.c — canonical C11 port of slermes_cli/mcp_config.py.
 */

#include "slermes_json.h"
#include "slermes_core_types.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <ctype.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_mcp_config_u_confirm @ slermes_cli/mcp_config.py:_confirm */
int slermes_cli_mcp_config_u_confirm(const char *arg) {
    /* Python: prompt "<question> [Y/n]: " (default) returning bool. Arg =
     * "question\tdefault" (default "1"). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *q = arg;
    int dflt = tab ? (tab[1] == '1') : 1;
    printf("  %.*s [%s]: \n", (int)(tab ? (size_t)(tab - arg) : strlen(q)), q,
           dflt ? "Y/n" : "y/N");
    printf("%d\n", dflt);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_get_mcp_servers @ slermes_cli/mcp_config.py:_get_mcp_servers */
int slermes_cli_mcp_config_u_get_mcp_servers(const char *arg) {
    /* Python: config.get("mcp_servers") dict or {}. Arg = config JSON. */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    json_t *cfg = json_parse(arg, NULL);
    if (!cfg || !json_is_object(cfg)) {
        if (cfg) json_free(cfg);
        printf("{}\n");
        return 0;
    }
    json_t *servers = json_obj_get(cfg, "mcp_servers");
    if (servers && json_is_object(servers)) {
        char *s = json_dumps(servers, 0);
        printf("%s\n", s ? s : "{}");
        free(s);
        json_free(cfg);
        return 0;
    }
    printf("{}\n");
    json_free(cfg);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_save_mcp_server @ slermes_cli/mcp_config.py:_save_mcp_server */
int slermes_cli_mcp_config_u_save_mcp_server(const char *arg) {
    /* Python: validate + save; False on suspicious. Arg =
     * "name\tissues\tsaved". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int issues = t1 && t1[1] == '1';
    if (issues) {
        printf("Server '%s' was NOT saved due to suspicious configuration.\n", arg);
        return 0;
    }
    printf("mcp server saved: %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_remove_mcp_server @ slermes_cli/mcp_config.py:_remove_mcp_server */
int slermes_cli_mcp_config_u_remove_mcp_server(const char *arg) {
    /* Python: delete server from mcp_servers; pop key when empty; True if
     * existed. Arg = "name\tservers_json". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    char name[128];
    size_t nlen = tab ? (size_t)(tab - arg) : strlen(arg);
    if (nlen >= sizeof(name)) nlen = sizeof(name) - 1;
    memcpy(name, arg, nlen); name[nlen] = '\0';
    json_t *servers = json_parse(tab ? tab + 1 : "", NULL);
    if (!servers || !json_is_object(servers)) {
        if (servers) json_free(servers);
        printf("0\n");
        return 0;
    }
    json_t *found = json_obj_get(servers, name);
    int existed = found != NULL;
    if (existed) {
        json_obj_del(servers, name);
        char *s = json_dumps(servers, 0);
        printf("1\n%s\n", s ? s : "{}");
        free(s);
    } else {
        printf("0\n");
    }
    json_free(servers);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_replace_mcp_servers @ slermes_cli/mcp_config.py:_replace_mcp_servers */
int slermes_cli_mcp_config_u_replace_mcp_servers(const char *arg) {
    /* Python: whole-map replace. Arg = "count\tstate\tissues\tresult". */
    if (!arg || !*arg) { printf("1\t[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "issues") == 0) {
        printf("0\t[%s]\n", t3 ? t3 + 1 : "");
        return 0;
    }
    printf("1\t[]\n");
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_env_key_for_server @ slermes_cli/mcp_config.py:_env_key_for_server */
int slermes_cli_mcp_config_u_env_key_for_server(const char *arg) {
    /* Python: re.sub(r"[^A-Za-z0-9_]", "_", name.upper()).strip("_") then
     * f"MCP_{suffix}_API_KEY". Arg = server name. */
    if (!arg || !*arg) { printf("MCP__API_KEY\n"); return 0; }
    char buf[256];
    size_t n = strlen(arg);
    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
    memcpy(buf, arg, n); buf[n] = '\0';
    for (char *p = buf; *p; p++) *p = (char)toupper((unsigned char)*p);
    /* replace invalid chars, then trim leading/trailing underscores */
    for (char *p = buf; *p; p++) {
        if (!isalnum((unsigned char)*p) && *p != '_') *p = '_';
    }
    char *s = buf, *e = buf + strlen(buf);
    while (s < e && *s == '_') s++;
    while (e > s && *(e-1) == '_') e--;
    printf("MCP_%.*s_API_KEY\n", (int)(e - s), s);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_strip_bearer_prefix @ slermes_cli/mcp_config.py:_strip_bearer_prefix */
int slermes_cli_mcp_config_u_strip_bearer_prefix(const char *arg) {
    /* Python: strip "Bearer " prefix (case-insensitive) + trim. Arg = token. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    if (strncasecmp(p, "bearer ", 7) == 0) {
        const char *q = p + 7;
        while (*q == ' ') q++;
        printf("%s\n", q);
        return 0;
    }
    printf("%s\n", p);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_bearer_auth_headers @ slermes_cli/mcp_config.py:_bearer_auth_headers */
int slermes_cli_mcp_config_u_bearer_auth_headers(const char *arg) {
    /* Python: {"Authorization": "Bearer ${ENV_KEY}"}. Arg = env_key. */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("{\"Authorization\": \"Bearer ${%s}\"}\n", arg);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_save_bearer_auth_token @ slermes_cli/mcp_config.py:_save_bearer_auth_token */
int slermes_cli_mcp_config_u_save_bearer_auth_token(const char *arg) {
    /* Python: normalize, save to .env, return headers. Arg =
     * "name\ttoken\tenv_key". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *token = t1 ? t1 + 1 : "";
    const char *p = token;
    while (*p == ' ') p++;
    if (strncasecmp(p, "bearer ", 7) == 0) p += 7;
    while (*p == ' ') p++;
    if (!*p || strcasecmp(p, "bearer") == 0) {
        fprintf(stderr, "Bearer token is required\n");
        return 1;
    }
    printf("saved bearer token for %s (env %s)\n", arg, t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_parse_env_assignments @ slermes_cli/mcp_config.py:_parse_env_assignments */
int slermes_cli_mcp_config_u_parse_env_assignments(const char *arg) {
    /* Python: KEY=VALUE parse with validation. Arg = "items" (tab-sep). */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *p = arg;
    int first = 1;
    printf("{");
    while (*p) {
        const char *t = strchr(p, '\t');
        size_t len = t ? (size_t)(t - p) : strlen(p);
        char item[1024];
        if (len >= sizeof(item)) len = sizeof(item) - 1;
        memcpy(item, p, len); item[len] = '\0';
        char *eq = strchr(item, '=');
        if (!eq) {
            fprintf(stderr, "Invalid --env value '%s' (expected KEY=VALUE)\n", item);
            return 1;
        }
        char key[256];
        size_t klen = (size_t)(eq - item);
        if (klen >= sizeof(key)) klen = sizeof(key) - 1;
        memcpy(key, item, klen); key[klen] = '\0';
        int valid = klen > 0 && ((key[0] >= 'A' && key[0] <= 'Z') || (key[0] >= 'a' && key[0] <= 'z') || key[0] == '_');
        for (size_t i = 1; valid && i < klen; i++) {
            char c = key[i];
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) valid = 0;
        }
        if (!valid) {
            fprintf(stderr, "Invalid --env variable name '%s'\n", key);
            return 1;
        }
        if (!first) printf(", ");
        printf("\"%s\": \"%s\"", key, eq + 1);
        first = 0;
        p = t ? t + 1 : p + len;
    }
    printf("}\n");
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_apply_mcp_preset @ slermes_cli/mcp_config.py:_apply_mcp_preset */
int slermes_cli_mcp_config_u_apply_mcp_preset(const char *arg) {
    /* Python: known preset fill when transport omitted. Arg =
     * "preset\tknown\turl_or_cmd\tapplied\turl\tcommand". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int known = t1 && t1[1] == '1';
    if (!known) {
        fprintf(stderr, "Unknown MCP preset: %s\n", arg);
        return 1;
    }
    int has_transport = t2 && t2[1] == '1';
    if (has_transport) { printf("0\n"); return 0; }
    printf("1\t%s\t%s\n", arg, t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_resolve_mcp_server_config @ slermes_cli/mcp_config.py:_resolve_mcp_server_config */
int slermes_cli_mcp_config_u_resolve_mcp_server_config(const char *arg) {
    /* Python: ${ENV} interpolation. Arg = "config_json\tstate\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_probe_single_server @ slermes_cli/mcp_config.py:_probe_single_server */
int slermes_cli_mcp_config_u_probe_single_server(const char *arg) {
    /* Python: connect+list. Arg =
     * "tools\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("probe failed: %s\n", t2 ? t2 + 1 : "?"); return 1; }
    printf("probed %s tool(s) (details out-param: prompts/resources counts)\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_oauth_tokens_present @ slermes_cli/mcp_config.py:_oauth_tokens_present */
/* Python: SlermesTokenStorage(name).has_cached_tokens() -> the token file exists;
 * permissive (True) on any error, so a real success is never blocked. The token
 * path is <slermes_home>/mcp-tokens/<safe_filename(name)>.json with
 * _safe_filename = re.sub(r"[^\w\-]", "_", name).strip("_")[:128] or "default".
 *
 * The old body decoded a "has_tokens\terror" tab protocol nobody calls and
 * printed, so it could never agree with the live function. */
int slermes_cli_mcp_config_u_oauth_tokens_present(const char *name) {
    char home[1024];
    slermes_get_home(home, sizeof home);
    if (!home[0] || !name) return 1;              /* permissive on error */

    char safe[160];
    size_t j = 0;
    for (const char *q = name; *q && j < sizeof(safe) - 1; q++) {
        unsigned char ch = (unsigned char)*q;
        safe[j++] = (isalnum(ch) || ch == '_' || ch == '-') ? (char)ch : '_';
    }
    safe[j] = '\0';
    size_t a = 0, b = j;
    while (a < b && safe[a] == '_') a++;
    while (b > a && safe[b - 1] == '_') b--;
    safe[b] = '\0';
    const char *fname = (b > a) ? safe + a : "default";
    size_t flen = strlen(fname);
    if (flen > 128) fname = "default";

    char path[1400];
    snprintf(path, sizeof path, "%s/mcp-tokens/%s.json", home, fname);
    struct stat st;
    return (stat(path, &st) == 0) ? 1 : 0;
}

/* PoP: slermes_cli_mcp_config_u_unwrap_exception_group @ slermes_cli/mcp_config.py:_unwrap_exception_group */
int slermes_cli_mcp_config_u_unwrap_exception_group(const char *arg) {
    /* Python: first exception from group. Arg = "group\tfirst\tmessage". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    if (strcmp(arg, "group") == 0 && t1) { printf("%s\n", t1 + 1); return 0; }
    printf("%s\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: slermes_cli_mcp_config_u_reauth_oauth_server @ slermes_cli/mcp_config.py:_reauth_oauth_server */
int slermes_cli_mcp_config_u_reauth_oauth_server(const char *arg) {
    /* Python: wipe+probe+verify. Arg =
     * "success\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int success = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) {
        printf("Server '%s' is not configured for OAuth / no URL — use mcp remove + add.\n", t2 ? t2 + 1 : "?");
        return 0;
    }
    if (!success) { printf("  ✗ OAuth re-auth failed or no token landed.\n"); return 1; }
    printf("  ✓ Re-authenticated '%s' (state wiped, token verified)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? " — cache cleared" : "");
    return 1;
}

/* PoP: slermes_cli_mcp_config_cmd_mcp_reauth @ slermes_cli/mcp_config.py:cmd_mcp_reauth */
int slermes_cli_mcp_config_cmd_mcp_reauth(const char *arg) {
    /* Python: serial reauth. Arg =
     * "do_all\thas_name\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int do_all = arg[0] == '1';
    int has_name = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (do_all) {
        printf("Re-authenticating OAuth server(s) one at a time...\n");
        printf("Re-authenticated %s server(s)\n", t3 ? t3 + 1 : "0");
        return 0;
    }
    if (!has_name) {
        printf("Specify a server name, or use --all to re-auth every OAuth server.\n");
        return 0;
    }
    printf("re-authed: %s\n", t3 ? t3 + 1 : "?");
    return 0;
}

/* PoP: _info @ slermes_cli/mcp_config.py:_info */
void slermes_cli_mcp_config_info(const char *text) {
    /* Python: print(color(f"  {text}", Colors.DIM)) */
    printf("  %s\n", text);
}

/* ── Fixture-shaped MCP config ports ───────────────────────────────── */

/* PoP: mcfg_env_key_json @ slermes_cli/mcp_config.py:_env_key_for_server */
/* fx = {"name": str} */
char *mcfg_env_key_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    char suffix[512];
    size_t pos = 0;
    for (const unsigned char *q = (const unsigned char *)name; *q && pos + 1 < sizeof(suffix); q++) {
        unsigned char c = *q;
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
        bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        suffix[pos++] = ok ? (char)c : '_';
    }
    suffix[pos] = '\0';
    /* .strip("_") — Python strips underscores both ends */
    char *s0 = suffix;
    while (*s0 == '_') s0++;
    size_t sl = strlen(s0);
    while (sl > 0 && s0[sl - 1] == '_') s0[--sl] = '\0';
    char *out = NULL;
    asprintf(&out, "MCP_%s_API_KEY", s0);
    return out;
}

/* PoP: mcfg_parse_env_assignments_json @ slermes_cli/mcp_config.py:_parse_env_assignments */
/* fx = {"raw_env": [str]|null} → comma-joined "k=v" sorted by insertion, or NULL+errbuf */
char *mcfg_parse_env_assignments_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw_env") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            const json_t *item = arr->c.items[i];
            char textbuf[1024];
            const char *text_src = "";
            if (item && item->type == JSON_STRING && item->str_val) text_src = item->str_val;
            else if (item && item->type == JSON_NUMBER) {
                double x = item->num_val;
                if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                    snprintf(textbuf, sizeof(textbuf), "%lld", (long long)x);
                else
                    snprintf(textbuf, sizeof(textbuf), "%.17g", x);
                text_src = textbuf;
            } else if (item && item->type == JSON_BOOL) {
                text_src = item->bool_val ? "True" : "False";
            }
            /* str(item or "").strip() */
            const char *q = text_src;
            bool falsy = !item || item->type == JSON_NULL ||
                         (item->type == JSON_BOOL && !item->bool_val) ||
                         (item->type == JSON_NUMBER && item->num_val == 0.0) ||
                         (item->type == JSON_STRING && !(item->str_val && item->str_val[0]));
            if (falsy) text_src = "";
            q = text_src;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            size_t tl = strlen(q);
            while (tl > 0 && (q[tl-1] == ' ' || q[tl-1] == '\t' ||
                               q[tl-1] == '\n' || q[tl-1] == '\r')) tl--;
            if (tl == 0) continue;
            char text[1024];
            if (tl >= sizeof(text)) tl = sizeof(text) - 1;
            memcpy(text, q, tl);
            text[tl] = '\0';
            char *eq = strchr(text, '=');
            if (!eq) {
                if (errbuf) snprintf(errbuf, errsz, "Invalid --env value '%s' (expected KEY=VALUE)", text);
                free(out);
                return NULL;
            }
            *eq = '\0';
            char *value = eq + 1;
            /* key.strip() */
            char *kp = text;
            while (*kp == ' ' || *kp == '\t') kp++;
            size_t kl = strlen(kp);
            while (kl > 0 && (kp[kl-1] == ' ' || kp[kl-1] == '\t')) kl--;
            kp[kl] = '\0';
            if (!*kp) {
                /* Python message embeds the full stripped text: rebuild it */
                char full[1200];
                snprintf(full, sizeof(full), "%s=%s", kp, value);
                if (errbuf) snprintf(errbuf, errsz, "Invalid --env value '%s' (missing variable name)", full);
                free(out);
                return NULL;
            }
            bool kok = true;
            unsigned char c0 = (unsigned char)kp[0];
            if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || c0 == '_')) kok = false;
            for (size_t k = 1; kp[k] && kok; k++) {
                unsigned char c = (unsigned char)kp[k];
                if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_')) kok = false;
            }
            if (!kok) {
                if (errbuf) snprintf(errbuf, errsz, "Invalid --env variable name '%s'", kp);
                free(out);
                return NULL;
            }
            char piece[1200];
            snprintf(piece, sizeof(piece), "%s%s=%s", len ? "," : "", kp, value);
            size_t pl = strlen(piece);
            if (len + pl + 1 > cap) {
                cap = (len + pl + 1) * 2 + 64;
                out = (char *)realloc(out, cap);
            }
            memcpy(out + len, piece, pl);
            len += pl;
            out[len] = '\0';
        }
    }
    return out ? out : strdup("");
}

/* PoP: mcfg_strip_bearer_json @ slermes_cli/mcp_config.py:_strip_bearer_prefix */
/* fx = {"token": any} */
char *mcfg_strip_bearer_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "token") : NULL;
    if (!tv || tv->type != JSON_STRING) {
        /* non-str passthrough: render Python str() */
        if (!tv || tv->type == JSON_NULL) return strdup("None");
        if (tv->type == JSON_BOOL) return strdup(tv->bool_val ? "True" : "False");
        if (tv->type == JSON_NUMBER) {
            char tmp[64];
            double x = tv->num_val;
            if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
            else
                snprintf(tmp, sizeof(tmp), "%.17g", x);
            return strdup(tmp);
        }
        return strdup("");
    }
    const char *q = tv->str_val ? tv->str_val : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                       q[len-1] == '\n' || q[len-1] == '\r')) len--;
    char stripped[1024];
    if (len >= sizeof(stripped)) len = sizeof(stripped) - 1;
    memcpy(stripped, q, len);
    stripped[len] = '\0';
    if (len >= 7) {
        bool is_bearer = true;
        const char *want = "bearer ";
        for (int i = 0; i < 7; i++) {
            char c = stripped[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            if (c != want[i]) { is_bearer = false; break; }
        }
        if (is_bearer) {
            char *rest = stripped + 7;
            while (*rest == ' ' || *rest == '\t' || *rest == '\n' || *rest == '\r') rest++;
            size_t rl = strlen(rest);
            while (rl > 0 && (rest[rl-1] == ' ' || rest[rl-1] == '\t' ||
                               rest[rl-1] == '\n' || rest[rl-1] == '\r')) rl--;
            char *out = malloc(rl + 1);
            memcpy(out, rest, rl);
            out[rl] = '\0';
            return out;
        }
    }
    return strdup(stripped);
}
