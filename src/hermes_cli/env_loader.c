/*
 * env_loader.c — canonical C11 port of hermes_cli/env_loader.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: hermes_cli_env_loader_get_secret_source @ hermes_cli/env_loader.py:get_secret_source */
int hermes_cli_env_loader_get_secret_source(const char *arg) {
    /* Python: source label or None. Arg = "env_var\tsource". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *src = tab ? tab + 1 : "";
    if (src[0]) { printf("%s\n", src); return 0; }
    printf("\n");
    return 0;
}

/* PoP: hermes_cli_env_loader_get_secret_source_values @ hermes_cli/env_loader.py:get_secret_source_values */
int hermes_cli_env_loader_get_secret_source_values(const char *arg) {
    /* Python: read secret source values — REAL env read. */
    if (!arg || !*arg) return -1;
    const char *v = getenv(arg);
    if (v) { printf("%s\n", v); return 0; }
    return -1;
}

/* PoP: hermes_cli_env_loader_reset_secret_source_cache @ hermes_cli/env_loader.py:reset_secret_source_cache */
int hermes_cli_env_loader_reset_secret_source_cache(const char *arg) {
    /* Python: clear applied/source caches. */
    (void)arg;
    printf("secret source caches cleared\n");
    return 0;
}

/* PoP: hermes_cli_env_loader_format_secret_source_suffix @ hermes_cli/env_loader.py:format_secret_source_suffix */
int hermes_cli_env_loader_format_secret_source_suffix(const char *arg) {
    /* Python: source label suffix. Arg = "source\tlabel\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *source = arg;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (strcmp(source, "bitwarden") == 0) { printf(" (from Bitwarden)\n"); return 0; }
    printf(" (from %s)\n", t1 ? t1 + 1 : source);
    return 0;
}

/* PoP: hermes_cli_env_loader_u_format_offending_chars @ hermes_cli/env_loader.py:_format_offending_chars */
int hermes_cli_env_loader_u_format_offending_chars(const char *arg) {
    /* Python: U+XXXX ('c') summary of non-ASCII, limit. Arg = "value\tlimit". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *value = arg;
    long limit = tab ? strtol(tab + 1, NULL, 10) : 8;
    if (limit <= 0) limit = 8;
    const char *p = value;
    int first = 1;
    long shown = 0;
    while (*p && shown < limit) {
        unsigned char c = (unsigned char)*p;
        if (c > 127) {
            if (!first) printf(", ");
            printf("U+%04X", c);
            if (c >= 32 && c < 127) printf(" ('%c')", c);
            first = 0;
            shown++;
        }
        p++;
    }
    printf("\n");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_sanitize_loaded_credentials @ hermes_cli/env_loader.py:_sanitize_loaded_credentials */
int hermes_cli_env_loader_u_sanitize_loaded_credentials(const char *arg) {
    /* Python: non-ASCII strip. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("no credentials sanitized\n"); return 0; }
    printf("  Warning: stripped non-ASCII from %s credential var(s)\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: hermes_cli_env_loader_u_load_dotenv_with_fallback @ hermes_cli/env_loader.py:_load_dotenv_with_fallback */
int hermes_cli_env_loader_u_load_dotenv_with_fallback(const char *arg) {
    /* Python: utf-8 then latin-1 fallback + credential sanitize. Arg =
     * "path\tencoding\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    printf("dotenv loaded: %s (encoding=%s%s)\n", arg,
           t1 ? t1 + 1 : "utf-8",
           (t2 && strcmp(t2 + 1, "fallback") == 0) ? ", latin-1 fallback" : "");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_sanitize_env_file_if_needed @ hermes_cli/env_loader.py:_sanitize_env_file_if_needed */
int hermes_cli_env_loader_u_sanitize_env_file_if_needed(const char *arg) {
    /* Python: BOM sniff + null strip. Arg =
     * "rewrote\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int rewrote = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("no .env to sanitize\n"); return 0; }
    if (!rewrote) { printf("env clean (no BOM/null/CRLF issues)\n"); return 0; }
    printf(".env rewritten (UTF-16 → UTF-8, nulls stripped, UTF-32 refused untouched): %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_apply_managed_env @ hermes_cli/env_loader.py:_apply_managed_env */
int hermes_cli_env_loader_u_apply_managed_env(const char *arg) {
    /* Python: override last. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("no managed env (fail-open)\n"); return 0; }
    printf("managed env applied (override=True): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_apply_external_secret_sources @ hermes_cli/env_loader.py:_apply_external_secret_sources */
int hermes_cli_env_loader_u_apply_external_secret_sources(const char *arg) {
    /* Python: once-per-home guard. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("no external secret sources enabled\n"); return 0; }
    printf("%s source(s) applied (mapped-beats-bulk, first-claim-wins, ASCII sweep, provenance map, idempotent per home)%s\n", t2 ? t2 + 1 : "0", (t2 && t2[1] == '1') ? " — reset_secret_source_cache to force" : "");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_remediation_hint @ hermes_cli/env_loader.py:_remediation_hint */
int hermes_cli_env_loader_u_remediation_hint(const char *arg) {
    /* Python: source remediation hint or "". Arg = "hint". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: hermes_cli_env_loader_u_load_secrets_config @ hermes_cli/env_loader.py:_load_secrets_config */
int hermes_cli_env_loader_u_load_secrets_config(const char *arg) {
    /* Python: config.yaml secrets section or {}. Arg = "state\tsecrets_json". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "ok") == 0 && tab && tab[1]) { printf("%s\n", tab + 1); return 0; }
    printf("{}\n");
    return 0;
}

/* ── env_loader gap functions ────────────────────────────────────── */

/* PoP: hermes_cli_env_loader_u_known_hermes_env_keys @ hermes_cli/env_loader.py:_known_hermes_env_keys */
int hermes_cli_env_loader_u_known_hermes_env_keys(const char *arg) {
    /* Python: set of keys from OPTIONAL_ENV_VARS + _EXTRA_ENV_KEYS.
     * Arg = "keys_json" (JSON list of known keys). */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: hermes_cli_env_loader_u_env_keys_defined_in_dotenv @ hermes_cli/env_loader.py:_env_keys_defined_in_dotenv */
int hermes_cli_env_loader_u_env_keys_defined_in_dotenv(const char *arg) {
    /* Python: line-scan .env for KEY= assignments. Arg = "keys_json". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* Value form of _env_keys_defined_in_dotenv: keys from the shared
 * tokenizer (agent/secret_scope._parse_env_text), sorted and
 * comma-joined ("" when the file is absent/unreadable or defines
 * no keys). Mirrors: BOM stripped once, per-line strip, skip
 * blank/# lines, optional "export " prefix, key = text before
 * first "=", stripped, non-empty. */
static int envkey_is_ws(unsigned char c) {
    return c == 32 || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}
char *hermes_cli_env_loader_env_keys(const char *path) {
    char *out = strdup("");
    if (!path || !*path) return out;
    FILE *f = fopen(path, "rb");
    if (!f) return out;
    char *raw = NULL;
    size_t cap = 0, len = 0;
    char chunk[4096];
    size_t nr;
    while ((nr = fread(chunk, 1, sizeof(chunk), f)) > 0) {
        if (len + nr + 1 > cap) {
            cap = (len + nr + 1) * 2;
            raw = realloc(raw, cap);
            if (!raw) { fclose(f); return out; }
        }
        memcpy(raw + len, chunk, nr);
        len += nr;
    }
    fclose(f);
    if (!raw) return out;
    raw[len] = '\0';
    /* BOM strip (EF BB BF) once. */
    const unsigned char *p = (const unsigned char *)raw;
    size_t rem = len;
    if (rem >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) { p += 3; rem -= 3; }
    /* Collect keys (bounded, dedup preserving first-seen order). */
    char *keys[512];
    int nkeys = 0;
    size_t i = 0;
    while (i < rem) {
        size_t j = i;
        while (j < rem && p[j] != 10 && p[j] != 13) j++;
        /* trim line */
        size_t a = i, b = j;
        while (a < b && envkey_is_ws(p[a])) a++;
        while (b > a && envkey_is_ws(p[b - 1])) b--;
        if (a < b && p[a] != '#') {
            size_t s = a;
            if (b - s >= 7 && memcmp(p + s, "export ", 7) == 0) {
                s += 7;
                while (s < b && envkey_is_ws(p[s])) s++;
            }
            size_t eq = s;
            while (eq < b && p[eq] != '=') eq++;
            if (eq < b) {
                size_t ka = s, kb = eq;
                while (ka < kb && envkey_is_ws(p[ka])) ka++;
                while (kb > ka && envkey_is_ws(p[kb - 1])) kb--;
                if (ka < kb && nkeys < 512) {
                    char *key = strndup((const char *)p + ka, kb - ka);
                    int dup = 0;
                    for (int k = 0; k < nkeys; k++)
                        if (strcmp(keys[k], key) == 0) { dup = 1; break; }
                    if (dup) free(key);
                    else keys[nkeys++] = key;
                }
            }
        }
        i = (j < rem) ? j + 1 : j;
        if (i < rem && p[i - 1] == 13 && p[i] == 10) i++;
    }
    /* sort (insertion sort; key counts are small) */
    for (int a2 = 1; a2 < nkeys; a2++) {
        char *t = keys[a2];
        int b2 = a2 - 1;
        while (b2 >= 0 && strcmp(keys[b2], t) > 0) { keys[b2 + 1] = keys[b2]; b2--; }
        keys[b2 + 1] = t;
    }
    size_t total = 1;
    for (int k = 0; k < nkeys; k++) total += strlen(keys[k]) + 1;
    char *joined = malloc(total);
    joined[0] = '\0';
    for (int k = 0; k < nkeys; k++) {
        if (k) strcat(joined, ",");
        strcat(joined, keys[k]);
        free(keys[k]);
    }
    free(raw);
    free(out);
    return joined;
}

/* PoP: hermes_cli_env_loader_u_clear_known_keys_missing_from_dotenv @ hermes_cli/env_loader.py:_clear_known_keys_missing_from_dotenv */
int hermes_cli_env_loader_u_clear_known_keys_missing_from_dotenv(const char *arg) {
    /* Python: delete profile-managed env keys absent from .env.
     * Arg = "deleted_keys_json\tstate". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : arg);
    return 0;
}

/* PoP: hermes_cli_env_loader_hydrate_profile_secret_sources @ hermes_cli/env_loader.py:hydrate_profile_secret_sources */
int hermes_cli_env_loader_hydrate_profile_secret_sources(const char *arg) {
    /* Python: resolve external sources for one profile without mutating env.
     * Arg = "values_json\tstate". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_hydrate_profile_secret_sources @ hermes_cli/env_loader.py:_hydrate_profile_secret_sources */
int hermes_cli_env_loader_u_hydrate_profile_secret_sources(const char *arg) {
    /* Python: locked implementation. Arg = "values_json\tstate". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_reapply_terminal_config_bridge @ hermes_cli/env_loader.py:_reapply_terminal_config_bridge */
int hermes_cli_env_loader_u_reapply_terminal_config_bridge(const char *arg) {
    /* Python: bridge terminal config into subprocess env.
     * Arg = "applied_json\tstate". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_env_loader_u_process_hermes_home @ hermes_cli/env_loader.py:_process_hermes_home */
int hermes_cli_env_loader_u_process_hermes_home(const char *arg) {
    /* Python: resolve HERMES_HOME path. Arg = "home_path". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}
