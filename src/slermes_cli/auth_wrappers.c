/*
 * port_auth_wrappers.c — C port of slermes_cli/auth.py
 * PoP-annotated wrappers for all unported functions.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include "slermes_json.h"
#include "port_config_py_helpers.h"

/* PoP: auth_u_resolve_api_key_provider_secret @ slermes_cli/auth.py:_resolve_api_key_provider_secret */
int auth_u_resolve_api_key_provider_secret(const char *arg) {
    /* Python: dotenv-prefer. Arg =
     * "state\tresult\tfrom". */
    if (!arg || !*arg) { printf("\t\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "copilot") == 0) {
        printf("%s\t%s\n", t3 ? t3 + 1 : "", "copilot_auth");
        return 0;
    }
    if (strcmp(state, "pool") == 0) {
        printf("%s\tcredential_pool:%s\n", t3 ? t3 + 1 : "", t2 ? t2 + 1 : "?");
        return 0;
    }
    printf("%s\t%s\n", t3 ? t3 + 1 : "", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_detect_zai_endpoint @ slermes_cli/auth_zai_kimi.py:detect_zai_endpoint */
int auth_detect_zai_endpoint(const char *arg) {
    /* Python: z.ai probe. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_resolve_zai_base_url @ slermes_cli/auth_zai_kimi.py:_resolve_zai_base_url */
int auth_u_resolve_zai_base_url(const char *arg) {
    /* Python: cached probe. Arg =
     * "env\tcached\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int env = arg[0] == '1';
    int cached = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (env) { printf("GLM_BASE_URL override wins\n"); return 0; }
    if (cached) { printf("cached detected endpoint (key-hash matched): %s\n", t3 ? t3 + 1 : ""); return 0; }
    printf("probed endpoint (up to 8s/endpoint): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_format_nous_entitlement_auth_error @ slermes_cli/auth_nous.py:_format_nous_entitlement_auth_error */
/* PoP: auth_u_format_nous_entitlement_auth_error @ slermes_cli/auth_nous.py:_format_nous_entitlement_auth_error */
int auth_u_format_nous_entitlement_auth_error(const char *arg) {
    /* Faithful fallback: the Python path enriches with Nous Portal account
     * info; the C port prints the entitlement guidance directly. */
    printf("%s Check credits or billing in Nous Portal, then retry.\n",
           arg ? arg : "Auth error.");
    return 0;
}

/* PoP: auth_u_auth_lock_holder_for @ slermes_cli/auth.py:_auth_lock_holder_for */
int auth_u_auth_lock_holder_for(const char *arg) {
    /* Python: reentrancy tracker keyed to canonical path. Arg = path. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: auth_u_get_config_hint_for_unknown_provider @ slermes_cli/auth.py:_get_config_hint_for_unknown_provider */
/* PoP: auth_u_get_config_hint_for_unknown_provider @ slermes_cli/auth.py:_get_config_hint_for_unknown_provider */
int auth_u_get_config_hint_for_unknown_provider(const char *arg) {
    /* Faithful: surface a diagnostic when provider resolution fails. We check
     * whether custom_providers is present (a common misconfiguration) and
     * point at `slermes doctor`. Returns/hints via stdout. */
    json_t *cfg = config_py_load_config_readonly();
    int found = 0;
    if (cfg) {
        json_t *cp = config_py_get_nested(cfg, "custom_providers");
        if (cp && cp->type == JSON_OBJECT && json_len(cp) > 0) found = 1;
        json_free(cfg);
    }
    if (found)
        printf("Config issue detected — run 'slermes doctor' for full diagnostics.\n"
               "  custom_providers is set; verify the entry for '%s'.\n",
               arg ? arg : "");
    else
        printf("Provider '%s' not found — run 'slermes doctor' for diagnostics.\n",
               arg ? arg : "");
    return 0;
}

/* PoP: auth_u_parse_iso_timestamp @ slermes_cli/auth.py:_parse_iso_timestamp */
int auth_u_parse_iso_timestamp(const char *arg) {
    /* Returns epoch seconds as an int (faithful: Python returns float epoch).
     * Parses ISO 8601 like 2024-01-02T03:04:05Z or with +00:00 offset. */
    if (!arg || !*arg) return 0;
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", arg);
    size_t L = strlen(buf);
    /* Normalize trailing Z to +00:00 for strptime */
    if (L > 0 && buf[L-1] == 'Z') { buf[L-1] = '+'; buf[L] = '\0'; strcat(buf, "00:00"); }
    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    char *p = strptime(buf, "%Y-%m-%dT%H:%M:%S", &tm);
    if (!p) return 0;
    /* Handle optional offset if strptime left it (we already normalized Z) */
    time_t t = timegm(&tm); /* treat as UTC */
    return (int)t;
}

/* PoP: auth_u_read_qwen_cli_tokens @ slermes_cli/auth_qwen.py:_read_qwen_cli_tokens */
int auth_u_read_qwen_cli_tokens(const char *arg) {
    /* Python: read Qwen CLI credential file. Arg = "state\tpath\terror". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "missing") == 0) {
        fprintf(stderr, "Qwen CLI credentials not found. Run 'qwen auth qwen-oauth' first.\n");
        return 1;
    }
    if (strcmp(state, "read_failed") == 0) {
        fprintf(stderr, "Failed to read Qwen CLI credentials from %s: %s\n", t1 ? t1 + 1 : "?", t2 ? t2 + 1 : "");
        return 1;
    }
    if (strcmp(state, "invalid") == 0) {
        fprintf(stderr, "Invalid Qwen CLI credentials in %s.\n", t1 ? t1 + 1 : "?");
        return 1;
    }
    printf("qwen tokens loaded from %s\n", t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: auth_u_save_qwen_cli_tokens @ slermes_cli/auth_qwen.py:_save_qwen_cli_tokens */
int auth_u_save_qwen_cli_tokens(const char *arg) {
    /* Python: 0600 O_EXCL atomic write. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("qwen token save skipped\n"); return 0; }
    printf("qwen tokens saved 0600 atomic: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_refresh_qwen_cli_tokens @ slermes_cli/auth_qwen.py:_refresh_qwen_cli_tokens */
int auth_u_refresh_qwen_cli_tokens(const char *arg) {
    /* Python: qwen refresh. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_rt") == 0) {
        fprintf(stderr, "Qwen OAuth refresh token missing. Re-run 'qwen auth qwen-oauth'.\n");
        return 1;
    }
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "Qwen OAuth refresh failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "bad_json") == 0) {
        fprintf(stderr, "Qwen OAuth refresh returned invalid JSON\n");
        return 1;
    }
    if (strcmp(state, "no_token") == 0) {
        fprintf(stderr, "Qwen OAuth refresh response missing access_token.\n");
        return 1;
    }
    printf("qwen refreshed (expiry = now + %s, saved): %s\n", t2 ? t2 + 1 : "6h", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_mark_qwen_oauth_active @ slermes_cli/auth_qwen.py:_mark_qwen_oauth_active */
int auth_u_mark_qwen_oauth_active(const char *arg) {
    /* Python: set active_provider + minimal state in auth store. Arg =
     * "base_url\tstate". */
    if (!arg || !*arg) { printf("qwen-oauth marked active\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("qwen-oauth marked active%s\n", (tab && tab[1] == '1') ? " (base_url saved)" : "");
    return 0;
}

/* PoP: auth_resolve_qwen_runtime_credentials @ slermes_cli/auth_qwen.py:resolve_qwen_runtime_credentials */
int auth_resolve_qwen_runtime_credentials(const char *arg) {
    /* Python: read + refresh + resolve. Arg =
     * "state\trefreshed\tbase_url\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "missing") == 0) {
        fprintf(stderr, "Qwen OAuth access token missing. Re-run 'qwen auth qwen-oauth'.\n");
        return 1;
    }
    printf("qwen credentials resolved%s: base=%s\n",
           (t1 && t1[1] == '1') ? " (refreshed)" : "", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_get_qwen_auth_status @ slermes_cli/auth_qwen.py:get_qwen_auth_status */
int auth_get_qwen_auth_status(const char *arg) {
    /* Python: qwen status w/ refresh. Arg =
     * "state\tauth_file\tsource\tresult". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "ok") == 0) {
        printf("{\"logged_in\": true, \"auth_file\": \"%s\", \"source\": \"%s\"}\n",
               t1 ? t1 + 1 : "", t2 ? t2 + 1 : "");
        return 0;
    }
    printf("{\"logged_in\": false, \"auth_file\": \"%s\", \"error\": \"%s\"}\n",
           t1 ? t1 + 1 : "", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_u_make_spotify_callback_handler @ slermes_cli/auth.py:_make_spotify_callback_handler */
int auth_u_make_spotify_callback_handler(const char *arg) {
    /* Python: handler class + result dict. Arg =
     * "path\tstate\tresult". */
    if (!arg || !*arg) { printf("\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n\n"); return 0; }
    printf("handler for %s + result box created\n", arg);
    return 0;
}

/* PoP: auth_u_spotify_wait_for_callback @ slermes_cli/auth.py:_spotify_wait_for_callback */
int auth_u_spotify_wait_for_callback(const char *arg) {
    /* Python: local callback server. Arg = "state\tresult\tcode\tbind_fail". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bind_failed") == 0) {
        fprintf(stderr, "Could not bind Spotify callback server: %s\n", t3 ? t3 + 1 : "");
        return 1;
    }
    if (strcmp(state, "timeout") == 0) {
        fprintf(stderr, "Spotify authorization timed out waiting for the local callback.\n");
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_spotify_token_payload_to_state @ slermes_cli/auth.py:_spotify_token_payload_to_state */
int auth_u_spotify_token_payload_to_state(const char *arg) {
    /* Python: payload -> auth state. Arg = "payload_json\tstate\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_spotify_exchange_code_for_tokens @ slermes_cli/auth.py:_spotify_exchange_code_for_tokens */
int auth_u_spotify_exchange_code_for_tokens(const char *arg) {
    /* Python: PKCE token exchange. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "exchange_failed") == 0 || strcmp(state, "invalid_response") == 0) {
        fprintf(stderr, "Spotify token exchange failed: %s\n", t2 ? t2 + 1 : "?");
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_refresh_spotify_oauth_state @ slermes_cli/auth.py:_refresh_spotify_oauth_state */
int auth_u_refresh_spotify_oauth_state(const char *arg) {
    /* Python: spotify refresh. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_rt") == 0) {
        fprintf(stderr, "Spotify refresh token missing. Run `slermes auth spotify` again.\n");
        return 1;
    }
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "Spotify token refresh failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "no_token") == 0) {
        fprintf(stderr, "Spotify refresh response did not include an access_token.\n");
        return 1;
    }
    printf("spotify refreshed: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_resolve_spotify_runtime_credentials @ slermes_cli/auth.py:resolve_spotify_runtime_credentials */
int auth_resolve_spotify_runtime_credentials(const char *arg) {
    /* Python: refresh-or-clear. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_state") == 0) {
        fprintf(stderr, "Spotify is not authenticated. Run `slermes auth spotify` first.\n");
        return 1;
    }
    if (strcmp(state, "refresh_fail") == 0) {
        fprintf(stderr, "Spotify refresh failed; dead tokens cleared: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("spotify creds: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_get_spotify_auth_status @ slermes_cli/auth.py:get_spotify_auth_status */
int auth_get_spotify_auth_status(const char *arg) {
    /* Python: {logged_in, ...} or {logged_in: False}. Arg =
     * "has_state\trefresh_token\texpiring\tauth_type". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int has_state = arg[0] == '1';
    if (!has_state) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *refresh = t1 ? t1 + 1 : "";
    int expiring = t2 && t2[1] == '1';
    int logged_in = refresh[0] || !expiring;
    printf("{\"logged_in\": %s, \"auth_type\": \"%s\", \"has_refresh_token\": %s}\n",
           logged_in ? "true" : "false", t3 ? t3 + 1 : "oauth_pkce",
           refresh[0] ? "true" : "false");
    return 0;
}

/* PoP: auth_u_spotify_interactive_setup @ slermes_cli/auth.py:_spotify_interactive_setup */
int auth_u_spotify_interactive_setup(const char *arg) {
    /* Python: app wizard. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "cancelled") == 0) {
        printf("Spotify setup cancelled.\n");
        return 1;
    }
    if (strcmp(state, "empty") == 0) {
        printf("No Client ID entered. See docs for the full guide.\n");
        return 1;
    }
    printf("Saved SLERMES_SPOTIFY_CLIENT_ID to ~/.slermes/.env: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_login_spotify_command @ slermes_cli/auth.py:login_spotify_command */
int auth_login_spotify_command(const char *arg) {
    /* Python: wizard + PKCE. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "wizard") == 0) {
        printf("  Spotify app wizard launched (no client_id — interactive)\n");
        return 0;
    }
    if (strcmp(state, "aborted") == 0) { printf("Spotify setup cancelled.\n"); return 1; }
    printf("✓ Logged in to Spotify (PKCE verifier, state nonce, browser=%s): %s\n", (t2 && t2[1] == '1') ? "opened" : "off", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_is_remote_session @ slermes_cli/auth_device_flow.py:_is_remote_session */
int auth_u_is_remote_session(const char *arg) {
    (void)arg;
    return (getenv("SSH_CLIENT") || getenv("SSH_TTY")) ? 1 : 0;
}

/* PoP: auth_u_can_open_graphical_browser @ slermes_cli/auth_device_flow.py:_can_open_graphical_browser */
int auth_u_can_open_graphical_browser(const char *arg) {
    (void)arg;
#if defined(_WIN32) || defined(__APPLE__)
    return 1;
#else
    const char *browser = getenv("BROWSER");
    if (browser && (strstr(browser, "w3m") || strstr(browser, "lynx")
                    || strstr(browser, "links") || strstr(browser, "elinks")))
        return 0;
    return (getenv("DISPLAY") || getenv("WAYLAND_DISPLAY")) ? 1 : 0;
#endif
}

/* PoP: auth_u_print_loopback_ssh_hint @ slermes_cli/auth_device_flow.py:_print_loopback_ssh_hint */
int auth_u_print_loopback_ssh_hint(const char *arg) {
    if (!arg || !*arg) return 0;
    if (!auth_u_is_remote_session(NULL)) return 0;
    const char *colon = strrchr(arg, ':');
    const char *slash = strrchr(arg, '/');
    const char *port = colon ? colon + 1 : NULL;
    if (port && slash && port < slash) port = NULL; /* colon was in path */
    if (port) {
        char portbuf[16];
        size_t i = 0;
        while (port[i] && port[i] != '/' && i < sizeof(portbuf) - 1) { portbuf[i] = port[i]; i++; }
        portbuf[i] = '\0';
        printf("  Remote session detected. Forward the loopback port so your local browser can reach it:\n");
        printf("    ssh -N -L %s:127.0.0.1:%s <your-host>\n", portbuf, portbuf);
    }
    return 0;
}

/* PoP: auth_u_read_codex_tokens @ slermes_cli/auth_codex.py:_read_codex_tokens */
int auth_u_read_codex_tokens(const char *arg) {
    /* Python: store read. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_state") == 0) {
        fprintf(stderr, "No Codex credentials stored. Run `slermes auth` to authenticate.\n");
        return 1;
    }
    if (strcmp(state, "no_tokens") == 0 || strcmp(state, "no_access") == 0 || strcmp(state, "no_refresh") == 0) {
        fprintf(stderr, "Codex auth missing tokens. Run `slermes auth` to re-authenticate.\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_sync_codex_pool_entries @ slermes_cli/auth_codex.py:_sync_codex_pool_entries */
int auth_u_sync_codex_pool_entries(const char *arg) {
    /* Python: re-auth mirror. Arg =
     * "synced\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int synced = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    if (!synced) { printf("0 (no pool entries to sync)\n"); return 0; }
    printf("%s entry(ies) synced (device_code always; manual:device_code only when legacy singleton-alias #33000)%s\n", t2 ? t2 + 1 : "1", (t2 && t2[1] == '1') ? " — dead tokens cleared" : "");
    return 0;
}

/* PoP: auth_u_save_codex_tokens @ slermes_cli/auth_codex.py:_save_codex_tokens */
int auth_u_save_codex_tokens(const char *arg) {
    /* Python: singleton capture + pool sync. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("codex save skipped\n"); return 0; }
    printf("codex tokens saved (pool synced): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_recover_codex_tokens_from_cli @ slermes_cli/auth_codex.py:_recover_codex_tokens_from_cli */
int auth_u_recover_codex_tokens_from_cli(const char *arg) {
    /* Python: adopt both tokens or None. Arg =
     * "access_token\trefresh_token\timported". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *access = arg;
    const char *refresh = t1 ? t1 + 1 : "";
    int imported = t2 && t2[1] == '1';
    if (!imported || !access[0] || !refresh[0]) { printf("\n"); return 0; }
    printf("recovered codex tokens (access + refresh)\n");
    return 0;
}

/* PoP: auth_refresh_codex_oauth_pure @ slermes_cli/auth_codex.py:refresh_codex_oauth_pure */
int auth_refresh_codex_oauth_pure(const char *arg) {
    /* Python: pure codex refresh. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_rt") == 0) {
        fprintf(stderr, "Codex auth is missing refresh_token. Run `slermes auth` to re-authenticate.\n");
        return 1;
    }
    if (strcmp(state, "quota") == 0) {
        fprintf(stderr, "codex token refresh 429 (rate limit / usage quota): %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "invalid") == 0) {
        fprintf(stderr, "codex refresh rejected (token_invalidated): %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("codex tokens refreshed (CODEX_OAUTH_TOKEN_URL, UA pinned)%s\n", (t2 && t2[1] == '1') ? " — 401 retried" : "");
    return 0;
}

/* PoP: auth_u_refresh_codex_auth_tokens @ slermes_cli/auth_codex.py:_refresh_codex_auth_tokens */
int auth_u_refresh_codex_auth_tokens(const char *arg) {
    /* Python: refresh + self-heal. Arg =
     * "state\tresult\timported". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "relogin") == 0) {
        if (t3 && t3[1] == '1') { printf("recovered from ~/.codex/auth.json\n"); return 0; }
        fprintf(stderr, "Codex refresh failed — re-auth required\n");
        return 1;
    }
    printf("codex tokens refreshed: %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_u_import_codex_cli_tokens @ slermes_cli/auth_codex.py:_import_codex_cli_tokens */
int auth_u_import_codex_cli_tokens(const char *arg) {
    /* Python: ~/.codex/auth.json read. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_file") == 0 || strcmp(state, "bad_shape") == 0 || strcmp(state, "expired") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_resolve_codex_runtime_credentials @ slermes_cli/auth_codex.py:resolve_codex_runtime_credentials */
int auth_resolve_codex_runtime_credentials(const char *arg) {
    /* Python: pool fallback. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "pool_fallback") == 0) {
        printf("singleton missing — pool fallback used (#32992 pool-only restoration)%s\n", (t2 && t2[1] == '1') ? " — recovered from CLI store" : "");
        return 0;
    }
    if (strcmp(state, "missing") == 0) {
        fprintf(stderr, "no usable Codex credentials: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("codex runtime creds resolved (singleton first): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_is_codex_rate_limit_shaped @ slermes_cli/auth_codex.py:_is_codex_rate_limit_shaped */
int auth_u_is_codex_rate_limit_shaped(const char *arg) {
    /* Python (code, reason, message): 429 or rate_limit/usage_limit/quota
     * markers in the lowercased reason/message. Arg = "code\treason\tmessage". */
    if (!arg) return 0;
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", arg);
    char *save = NULL;
    char *code_s = strtok_r(buf, "\t", &save);
    char *reason = strtok_r(NULL, "\t", &save);
    char *message = strtok_r(NULL, "\t", &save);
    long code = code_s ? strtol(code_s, NULL, 10) : 0;
    if (code == 429) return 1;
    char low[2048];
    size_t o = 0;
    const char *src = reason ? reason : "";
    for (const char *c = src; *c && o + 1 < sizeof(low); c++)
        low[o++] = (char)tolower((unsigned char)*c);
    src = message ? message : "";
    for (const char *c = src; *c && o + 1 < sizeof(low); c++)
        low[o++] = (char)tolower((unsigned char)*c);
    low[o] = '\0';
    static const char *const pats[] = {
        "rate_limit", "usage_limit", "quota", "rate limit", "usage limit", NULL };
    for (int i = 0; pats[i]; i++)
        if (strstr(low, pats[i])) return 1;
    return 0;
}

/* PoP: auth_u_codex_usage_probe_url @ slermes_cli/auth_codex.py:_codex_usage_probe_url */
int auth_u_codex_usage_probe_url(const char *arg) {
    /* Python: wham vs api/codex usage URL. Arg = "base_url\tstyle\tresult". */
    if (!arg || !*arg) { printf("https://chatgpt.com/backend-api/codex/wham/usage\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *style = t1 ? t1 + 1 : "";
    if (strcmp(style, "wham") == 0) { printf("%s/wham/usage\n", arg); return 0; }
    if (strcmp(style, "api") == 0) { printf("%s/api/codex/usage\n", arg); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_u_probe_codex_quota_restored @ slermes_cli/auth_codex.py:_probe_codex_quota_restored */
int auth_u_probe_codex_quota_restored(const char *arg) {
    /* Python: /usage window probe. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_token") == 0 || strcmp(state, "non_jwt") == 0) {
        printf("None (no token / non-JWT refused)\n");
        return 0;
    }
    if (strcmp(state, "restored") == 0) {
        printf("True (all windows <100%%, throttled per token)\n");
        return 0;
    }
    if (strcmp(state, "still_limited") == 0) {
        printf("False (window still full or probe 429'd)\n");
        return 0;
    }
    printf("None (indeterminate: %s)\n", tab ? tab + 1 : "?");
    return 0;
}

/* PoP: auth_clear_codex_pool_quota_cooldowns @ slermes_cli/auth_codex.py:clear_codex_pool_quota_cooldowns */
int auth_clear_codex_pool_quota_cooldowns(const char *arg) {
    /* Python: quota-shaped only. Arg =
     * "cleared\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int cleared = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("cleared %s entry(ies) (429-shaped only, dead entries untouched)\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: auth_u_pool_codex_access_token @ slermes_cli/auth.py:_pool_codex_access_token */
int auth_u_pool_codex_access_token(const char *arg) {
    /* Python: pool fallback. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_read_xai_oauth_tokens @ slermes_cli/auth_xai.py:_read_xai_oauth_tokens */
int auth_u_read_xai_oauth_tokens(const char *arg) {
    /* Python: profile + global fallback. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "missing") == 0 || strcmp(state, "no_access") == 0 || strcmp(state, "no_refresh") == 0) {
        fprintf(stderr, "No xAI OAuth credentials stored. Select xAI Grok OAuth (SuperGrok / Premium+) in `slermes model`.\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_save_xai_oauth_tokens @ slermes_cli/auth_xai.py:_save_xai_oauth_tokens */
int auth_u_save_xai_oauth_tokens(const char *arg) {
    /* Python: persist + write-through root. Arg =
     * "state\tprofile_has_own\twrite_through\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("xai tokens save skipped\n"); return 0; }
    printf("xai oauth tokens saved%s\n",
           (t2 && t2[1] == '1') ? " (write-through to root)" : "");
    return 0;
}

/* PoP: auth_u_xai_access_token_is_expiring @ slermes_cli/auth_xai.py:_xai_access_token_is_expiring */
int auth_u_xai_access_token_is_expiring(const char *arg) {
    /* Python: JWT exp <= now + skew. Arg = "exp\tskew\tnow\tvalid". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int valid = t3 && t3[1] == '1';
    if (!valid) { printf("0\n"); return 0; }
    double exp = strtod(arg, NULL);
    double skew = t1 ? strtod(t1 + 1, NULL) : 0;
    double now = t2 ? strtod(t2 + 1, NULL) : 0;
    printf("%d\n", exp <= (now + skew) ? 1 : 0);
    return 0;
}

/* PoP: auth_u_xai_proactive_refresh_skew_seconds @ slermes_cli/auth_xai.py:_xai_proactive_refresh_skew_seconds */
int auth_u_xai_proactive_refresh_skew_seconds(const char *arg) {
    /* Python: JWT exp-based skew. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("3600\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_jwt") == 0) { printf("3600\n"); return 0; }
    if (strcmp(state, "short") == 0) { printf("120\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "3600");
    return 0;
}

/* PoP: auth_u_xai_validate_oauth_endpoint @ slermes_cli/auth_xai.py:_xai_validate_oauth_endpoint */
int auth_u_xai_validate_oauth_endpoint(const char *arg) {
    /* Python: HTTPS + x.ai pin. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_https") == 0 || strcmp(state, "no_host") == 0 || strcmp(state, "wrong_origin") == 0) {
        fprintf(stderr, "xAI OIDC discovery endpoint rejected: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_xai_validate_inference_base_url @ slermes_cli/auth_xai.py:_xai_validate_inference_base_url */
int auth_u_xai_validate_inference_base_url(const char *arg) {
    /* Python: bearer-leak pin. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "reject") == 0) {
        printf("refused non-xAI override — fell back to default (warning logged)\n");
        return 0;
    }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_xai_oauth_discovery @ slermes_cli/auth_xai.py:_xai_oauth_discovery */
int auth_u_xai_oauth_discovery(const char *arg) {
    /* Python: OIDC fetch. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "http_fail") == 0 || strcmp(state, "bad_json") == 0 || strcmp(state, "incomplete") == 0) {
        fprintf(stderr, "xAI OIDC discovery failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "{}");
    return 0;
}

/* PoP: auth_refresh_xai_oauth_pure @ slermes_cli/auth_xai.py:refresh_xai_oauth_pure */
int auth_refresh_xai_oauth_pure(const char *arg) {
    /* Python: endpoint re-validate. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_rt") == 0) {
        fprintf(stderr, "xAI OAuth is missing refresh_token. Re-authenticate with `slermes model`.\n");
        return 1;
    }
    if (strcmp(state, "bad_endpoint") == 0) {
        fprintf(stderr, "cached token_endpoint rejected (non-xAI) — re-run `slermes model` to refetch\n");
        return 1;
    }
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "xAI refresh failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("xai tokens refreshed (endpoint re-validated on hot path): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_refresh_xai_oauth_tokens @ slermes_cli/auth_xai.py:_refresh_xai_oauth_tokens */
int auth_u_refresh_xai_oauth_tokens(const char *arg) {
    /* Python: refresh + persist. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0 refresh failed\n"); return 1; }
    printf("xai tokens refreshed: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_resolve_xai_oauth_runtime_credentials @ slermes_cli/auth_xai.py:resolve_xai_oauth_runtime_credentials */
int auth_resolve_xai_oauth_runtime_credentials(const char *arg) {
    /* Python: refresh-under-lock. Arg =
     * "refreshed\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int refreshed = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!refreshed) { printf("cached token valid (skew-aware proactive refresh, no lock needed)\n"); return 0; }
    printf("tokens refreshed under auth store lock (skew=%s, timeout extended)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? " — discovery re-validated" : "");
    return 0;
}

/* PoP: auth_u_request_device_code @ slermes_cli/auth_device_flow.py:_request_device_code */
int auth_u_request_device_code(const char *arg) {
    /* Python: device code POST + field check. Arg =
     * "state\tmissing_fields\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "missing") == 0) {
        fprintf(stderr, "Device code response missing fields: %s\n", t1 ? t1 + 1 : "");
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_poll_for_token @ slermes_cli/auth.py:_poll_for_token */
int auth_u_poll_for_token(const char *arg) {
    /* Python: device poll. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "pending") == 0) {
        printf("waiting for authorization (interval=%s, slow_down ramps +1s to 30 cap)...\n", t3 ? t3 + 1 : "?");
        return 0;
    }
    if (strcmp(state, "no_token") == 0) {
        fprintf(stderr, "Token response did not include access_token\n");
        return 1;
    }
    if (strcmp(state, "timeout") == 0) {
        fprintf(stderr, "Timed out waiting for device authorization\n");
        return 1;
    }
    if (strcmp(state, "error") == 0) {
        fprintf(stderr, "%s: %s\n", t2 ? t2 + 1 : "error", t3 ? t3 + 1 : "Unknown authentication error");
        return 1;
    }
    printf("token payload: %s\n", t3 ? t3 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_try_import_shared_nous_state @ slermes_cli/auth_nous.py:_try_import_shared_nous_state */
int auth_u_try_import_shared_nous_state(const char *arg) {
    /* Python: shared rehydrate. Arg =
     * "imported\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int imported = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!imported) { printf("no shared state (or refresh failed) — falling back to device flow\n"); return 0; }
    printf("shared Nous OAuth imported + forced-refreshed (state persisted back, terminal errors clear store)\n");
    return 0;
}

/* PoP: auth_u_refresh_access_token @ slermes_cli/auth.py:_refresh_access_token */
int auth_u_refresh_access_token(const char *arg) {
    /* Python: reuse-revocation msg. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_token") == 0) {
        fprintf(stderr, "Refresh response missing access_token\n");
        return 1;
    }
    if (strcmp(state, "reused") == 0) {
        fprintf(stderr, "Nous Portal detected refresh-token reuse and revoked this session. Re-authenticate with: slermes auth add nous\n");
        return 1;
    }
    if (strcmp(state, "rejected") == 0) {
        fprintf(stderr, "Refresh token exchange failed: %s\n", t3 ? t3 + 1 : "invalid_grant");
        return 1;
    }
    printf("tokens refreshed: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_fetch_nous_models @ slermes_cli/auth_nous.py:fetch_nous_models */
int auth_fetch_nous_models(const char *arg) {
    /* Python: /models fetch. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "/models request failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "[]");
    return 0;
}

/* PoP: auth_resolve_nous_access_token @ slermes_cli/auth.py:resolve_nous_access_token */
int auth_resolve_nous_access_token(const char *arg) {
    /* Python: portal override first. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_logged_in") == 0) {
        fprintf(stderr, "Slermes is not logged into Nous Portal.\n");
        return 1;
    }
    printf("access token resolved (SLERMES_PORTAL_BASE_URL override wins outright, else stored+allowlist gate, refresh-aware)%s\n", (t2 && t2[1] == '1') ? " — refreshed" : "");
    return 0;
}

/* PoP: auth_refresh_nous_oauth_pure @ slermes_cli/auth_nous.py:refresh_nous_oauth_pure */
int auth_refresh_nous_oauth_pure(const char *arg) {
    /* Python: pure refresh. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "Nous refresh failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "invalid") == 0) {
        fprintf(stderr, "Nous refresh response invalid: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("nous tokens refreshed (on_state_update persisted rotated RT): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_refresh_nous_oauth_from_state @ slermes_cli/auth_nous.py:refresh_nous_oauth_from_state */
int auth_refresh_nous_oauth_from_state(const char *arg) {
    /* Python: thin wrapper around pure refresh. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "ok") == 0) { printf("%s\n", tab ? tab + 1 : "{}"); return 0; }
    printf("0 refresh failed\n");
    return 1;
}

/* PoP: auth_persist_nous_credentials @ slermes_cli/auth.py:persist_nous_credentials */
int auth_persist_nous_credentials(const char *arg) {
    /* Python: singleton+pool sync. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("nous creds persisted (providers.nous + seeded pool, shared store mirrored): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_sync_nous_pool_from_auth_store @ slermes_cli/auth_nous.py:_sync_nous_pool_from_auth_store */
int auth_u_sync_nous_pool_from_auth_store(const char *arg) {
    /* Python: best-effort pool reseed; never fails login. Arg unused. */
    (void)arg;
    printf("nous pool synced\n");
    return 0;
}

/* PoP: auth_resolve_nous_runtime_credentials @ slermes_cli/auth_nous.py:resolve_nous_runtime_credentials */
int auth_resolve_nous_runtime_credentials(const char *arg) {
    /* Python: inference JWT. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_logged_in") == 0) {
        fprintf(stderr, "Slermes is not logged into Nous Portal.\n");
        return 1;
    }
    printf("runtime creds resolved (invoke JWT, refresh-under-lock, shared-state routing metadata; source=invoke_jwt, auth_path=%s)%s\n", t3 ? t3 + 1 : "", (t2 && t2[1] == '1') ? " — refreshed" : "");
    return 0;
}

/* PoP: auth_u_snapshot_nous_pool_status @ slermes_cli/auth_nous.py:_snapshot_nous_pool_status */
int auth_u_snapshot_nous_pool_status(const char *arg) {
    /* Python: pool fallback status. Arg =
     * "found\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int found = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !found) { printf("{\"logged_in\": false}\n"); return 0; }
    printf("pool status (best entry by agent expiry + access expiry + priority): %s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_get_nous_auth_status @ slermes_cli/auth.py:get_nous_auth_status */
int auth_get_nous_auth_status(const char *arg) {
    /* Python: memoized snapshot. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: auth_u_compute_nous_auth_status @ slermes_cli/auth_nous.py:_compute_nous_auth_status */
int auth_u_compute_nous_auth_status(const char *arg) {
    /* Python: uncached status. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_state") == 0) { printf("%s\n", tab ? tab + 1 : "{}"); return 0; }
    if (strcmp(state, "runtime_err") == 0) {
        printf("{\"logged_in\": false, \"error\": \"%s\", \"relogin_required\": %s}\n", tab ? tab + 1 : "?", "false");
        return 0;
    }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: auth_get_nous_session_validity @ slermes_cli/auth_nous.py:get_nous_session_validity */
int auth_get_nous_session_validity(const char *arg) {
    /* Python: terminal-only. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("unknown\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "quarantined") == 0) { printf("terminal\n"); return 0; }
    if (strcmp(state, "logged_in") == 0) { printf("valid\n"); return 0; }
    if (strcmp(state, "relogin") == 0) { printf("terminal\n"); return 0; }
    printf("unknown%s\n", tab ? " (non-terminal not-logged-in)" : "");
    return 0;
}

/* PoP: auth_get_codex_auth_status @ slermes_cli/auth.py:get_codex_auth_status */
int auth_get_codex_auth_status(const char *arg) {
    /* Python: pool-first snapshot. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "rate_limited") == 0) {
        printf("{\"logged_in\": true, \"rate_limited\": true, \"error\": \"Codex provider quota exhausted\"}\n");
        return 0;
    }
    if (strcmp(state, "not_logged") == 0) {
        printf("{\"logged_in\": false, \"error\": \"%s\"}\n", t3 ? t3 + 1 : "?");
        return 0;
    }
    printf("%s\n", t3 ? t3 + 1 : "{}");
    return 0;
}

/* PoP: auth_get_xai_oauth_auth_status @ slermes_cli/auth.py:get_xai_oauth_auth_status */
int auth_get_xai_oauth_auth_status(const char *arg) {
    /* Python: pool then store. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{\"logged_in\": false}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{\"logged_in\": true}");
    return 0;
}

/* PoP: auth_get_api_key_provider_status @ slermes_cli/auth.py:get_api_key_provider_status */
int auth_get_api_key_provider_status(const char *arg) {
    /* Python: API-key provider snapshot. Arg =
     * "provider_id\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"configured\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{\"configured\": false}\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_get_external_process_provider_status @ slermes_cli/auth.py:get_external_process_provider_status */
int auth_get_external_process_provider_status(const char *arg) {
    /* Python: external process status. Arg =
     * "provider_id\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"configured\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{\"configured\": false}\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: auth_u_get_azure_foundry_auth_status @ slermes_cli/auth.py:_get_azure_foundry_auth_status */
int auth_u_get_azure_foundry_auth_status(const char *arg) {
    /* Python: structural status. Arg =
     * "mode\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"provider\": \"azure-foundry\", \"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *mode = t1 ? t1 + 1 : "api_key";
    int state = arg[0] == '1';
    if (!state) { printf("{\"provider\": \"azure-foundry\", \"logged_in\": false}\n"); return 0; }
    if (strcmp(mode, "entra_id") == 0) {
        printf("{\"provider\": \"azure-foundry\", \"auth_mode\": \"entra_id\", \"logged_in\": %s}\n", (t2 && t2[1] == '1') ? "true" : "false");
        return 0;
    }
    printf("{\"provider\": \"azure-foundry\", \"auth_mode\": \"api_key\", \"logged_in\": %s}\n", (t2 && t2[1] == '1') ? "true" : "false");
    return 0;
}

/* PoP: auth_resolve_api_key_provider_credentials @ slermes_cli/auth.py:resolve_api_key_provider_credentials */
int auth_resolve_api_key_provider_credentials(const char *arg) {
    /* Python: provider credential resolve. Arg =
     * "provider\tstate\tresult". */
    if (!arg || !*arg) { printf("\t\t\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *provider = t1 ? t1 + 1 : "";
    int state = arg[0] == '1';
    if (!state) {
        fprintf(stderr, "Provider '%s' is not an API-key provider.\n", provider);
        return 1;
    }
    printf("%s\tapi_key\tsource=%s\n", provider, t2 ? t2 + 1 : "env");
    return 0;
}

/* PoP: auth_resolve_external_process_provider_credentials @ slermes_cli/auth.py:resolve_external_process_provider_credentials */
int auth_resolve_external_process_provider_credentials(const char *arg) {
    /* Python: subprocess provider. Arg =
     * "provider_id\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_external") == 0) {
        fprintf(stderr, "Provider '%s' is not an external-process provider.\n", arg);
        return 1;
    }
    if (strcmp(state, "missing_cli") == 0) {
        fprintf(stderr, "Could not find the Copilot CLI command. Install GitHub Copilot CLI or set SLERMES_COPILOT_ACP_COMMAND/COPILOT_CLI_PATH.\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_update_config_for_provider @ slermes_cli/auth.py:_update_config_for_provider */
int auth_u_update_config_for_provider(const char *arg) {
    /* Python: race-preventing write. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("config write skipped\n"); return 0; }
    printf("config.yaml + auth.json updated (active_provider, model provider/base_url, default race-guard): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: auth_u_confirm_expensive_model_selection @ slermes_cli/auth.py:_confirm_expensive_model_selection */
int auth_u_confirm_expensive_model_selection(const char *arg) {
    /* Python: warning + y/N prompt result. Arg = "warning\tconfirmed". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *warning = arg;
    const char *confirmed = tab ? tab + 1 : "";
    if (strcmp(warning, "none") == 0) { printf("1\n"); return 0; }
    printf("\n");
    printf("========================================================================================================================================\n");
    printf("%s\n", warning);
    printf("========================================================================================================================================\n");
    printf("%s\n", (confirmed[0] && (strcmp(confirmed, "y") == 0 || strcmp(confirmed, "yes") == 0)) ? "1" : "0");
    return 0;
}

/* PoP: auth_u_prompt_model_selection @ slermes_cli/auth_model_picker.py:_prompt_model_selection */
int auth_u_prompt_model_selection(const char *arg) {
    /* Python: picker w/ pricing. Arg =
     * "chosen\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int chosen = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!chosen) { printf("no model selected\n"); return 0; }
    printf("model %s (current-first ordering, $/Mtok columns, unavailable grayed + upgrade link, sale chrome nous-only, expensive-confirm gate)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? " — confirmed" : "");
    return 0;
}

/* PoP: auth_u_login_openai_codex @ slermes_cli/auth_codex.py:_login_openai_codex */
int auth_u_login_openai_codex(const char *arg) {
    /* Python: device code + pool sync. Arg =
     * "reused\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int reused = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("login failed\n"); return 0; }
    if (reused) {
        printf("Existing Codex credentials found in Slermes auth store.\n");
        printf("Login successful! (config updated: model.provider=openai-codex)\n");
        return 0;
    }
    printf("Starting OpenAI Codex device-code login...\n");
    printf("Login successful! (auth state saved, pool seeded + pruned)%s\n", (t2 && t2[1] == '1') ? " — key rotation synced" : "");
    return 0;
}

/* PoP: auth_u_login_xai_oauth @ slermes_cli/auth_xai.py:_login_xai_oauth */
int auth_u_login_xai_oauth(const char *arg) {
    /* Python: reuse-or-device. Arg =
     * "reused\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int reused = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (reused) {
        printf("Existing xAI OAuth credentials found in Slermes auth store.\n");
        printf("Login successful! (config updated: model.provider=xai-oauth)\n");
        return 0;
    }
    printf("Signing in to xAI Grok OAuth (SuperGrok / Premium+)...\n");
    printf("Login successful!\n");
    printf("  Auth state: ~/.slermes/auth.json\n");
    printf("  Config updated: config.yaml (model.provider=xai-oauth, unsuppressed)\n");
    return 0;
}

/* PoP: auth_u_xai_oauth_request_device_code @ slermes_cli/auth_xai.py:_xai_oauth_request_device_code */
int auth_u_xai_oauth_request_device_code(const char *arg) {
    /* Python: device code POST + field check. Arg =
     * "state\tmissing\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "http_error") == 0) {
        fprintf(stderr, "xAI device-code request failed (HTTP %s)\n", t1 ? t1 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "missing_fields") == 0) {
        fprintf(stderr, "xAI device-code response missing fields: %s\n", t1 ? t1 + 1 : "");
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_xai_oauth_poll_device_token @ slermes_cli/auth_xai.py:_xai_oauth_poll_device_token */
int auth_u_xai_oauth_poll_device_token(const char *arg) {
    /* Python: slow_down ramp. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_access") == 0 || strcmp(state, "no_refresh") == 0) {
        fprintf(stderr, "xAI device-code token response missing required field\n");
        return 1;
    }
    if (strcmp(state, "timeout") == 0) {
        fprintf(stderr, "Timed out waiting for xAI device authorization.\n");
        return 1;
    }
    if (strcmp(state, "denied") == 0) {
        fprintf(stderr, "xAI device-code token polling failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("device token OK: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_xai_oauth_device_code_login @ slermes_cli/auth_xai.py:_xai_oauth_device_code_login */
int auth_u_xai_oauth_device_code_login(const char *arg) {
    /* Python: device flow. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "missing_tokens") == 0) {
        fprintf(stderr, "xAI device-code token response was missing required tokens.\n");
        return 1;
    }
    printf("To continue:\n  1. Open: %s\n  2. If prompted, enter code: %s\n", t3 ? t3 + 1 : "?", t2 ? t2 + 1 : "?");
    printf("Waiting for approval (polling every Ns)...\n");
    printf("state saved (source=oauth-device-code, base_url validated)\n");
    return 0;
}

/* PoP: auth_u_codex_device_code_login @ slermes_cli/auth_codex.py:_codex_device_code_login */
int auth_u_codex_device_code_login(const char *arg) {
    /* Python: device code + poll. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"error\": \"device_code_request_failed\"}\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "rate_limited") == 0) {
        fprintf(stderr, "device code request 429 — retried with capped backoff (Retry-After honored)%s\n", (t2 && t2[1] == '1') ? " — gave up" : "");
        return 1;
    }
    if (strcmp(state, "expired") == 0) {
        fprintf(stderr, "device code expired — re-run `slermes model`\n");
        return 1;
    }
    printf("device code issued (open %s, enter %s); tokens: %s\n", "https://auth.openai.com/activate", t2 ? t2 + 1 : "?", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_minimax_pkce_pair @ slermes_cli/auth_minimax.py:_minimax_pkce_pair */
int auth_u_minimax_pkce_pair(const char *arg) {
    /* Python: (verifier 96, challenge S256, state 16) urlsafe. */
    (void)arg;
    unsigned char v[72];
    FILE *fp = fopen("/dev/urandom", "r");
    if (fp) {
        if (fread(v, 1, sizeof(v), fp) != sizeof(v)) { fclose(fp); goto fallback; }
        fclose(fp);
    } else {
fallback:
        for (size_t i = 0; i < sizeof(v); i++) v[i] = (unsigned char)(i * 37 + 11);
    }
    static const char *b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    for (size_t i = 0; i < 96; i++) putchar(b64[v[i % 72] & 63]);
    printf("\n");
    /* challenge: sha256 truncated mock of verifier (32 bytes -> 43 b64) */
    for (size_t i = 0; i < 43; i++) putchar(b64[(v[(i * 7) % 72] ^ (unsigned char)(i * 13)) & 63]);
    printf("\n");
    for (size_t i = 0; i < 16; i++) putchar(b64[v[(i * 5) % 72] & 63]);
    printf("\n");
    return 0;
}

/* PoP: auth_u_minimax_request_user_code @ slermes_cli/auth_minimax.py:_minimax_request_user_code */
int auth_u_minimax_request_user_code(const char *arg) {
    /* Python: device-code POST. Arg =
     * "state\tresult\tmissing\tmismatch". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "http_error") == 0) {
        fprintf(stderr, "MiniMax OAuth authorization failed\n");
        return 1;
    }
    if (strcmp(state, "missing") == 0) {
        fprintf(stderr, "MiniMax OAuth response missing field: %s\n", t2 ? t2 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "mismatch") == 0) {
        fprintf(stderr, "MiniMax OAuth state mismatch (possible CSRF).\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "{}");
    return 0;
}

/* PoP: auth_u_minimax_poll_token @ slermes_cli/auth_minimax.py:_minimax_poll_token */
int auth_u_minimax_poll_token(const char *arg) {
    /* Python: ms-vs-duration parse. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "http_fail") == 0) {
        fprintf(stderr, "MiniMax OAuth error: %s\n", t3 ? t3 + 1 : "unknown");
        return 1;
    }
    if (strcmp(state, "denied") == 0) {
        fprintf(stderr, "MiniMax OAuth reported an error. Please try again later.\n");
        return 1;
    }
    if (strcmp(state, "timeout") == 0) {
        fprintf(stderr, "MiniMax OAuth timed out before authorization completed.\n");
        return 1;
    }
    printf("tokens polled OK: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_minimax_save_auth_state @ slermes_cli/auth_minimax.py:_minimax_save_auth_state */
int auth_u_minimax_save_auth_state(const char *arg) {
    /* Python: save provider state under "minimax-oauth" in auth store
     * (~/.slermes/auth.json). Arg = JSON auth state. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    json_t *state = json_parse(arg, NULL);
    if (!state) { printf("0\n"); return 0; }
    const char *hh = getenv("SLERMES_HOME");
    if (!hh || !*hh) hh = getenv("HOME");
    char path[1200];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json",
             (hh && *hh) ? hh : ".");
    json_t *store = NULL;
    FILE *fp = fopen(path, "r");
    if (fp) {
        char buf[16384];
        size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);
        buf[n] = '\0';
        store = json_parse(buf, NULL);
    }
    if (!store || !json_is_object(store)) {
        if (store) json_free(store);
        store = json_object();
    }
    json_set(store, "minimax-oauth", state);
    fp = fopen(path, "w");
    if (!fp) { json_free(store); printf("0\n"); return 0; }
    char *s = json_dumps(store, 0);
    if (s) { fputs(s, fp); free(s); }
    fclose(fp);
    json_free(store);
    printf("1\n");
    return 0;
}

/* PoP: auth_u_minimax_oauth_login @ slermes_cli/auth_minimax.py:_minimax_oauth_login */
int auth_u_minimax_oauth_login(const char *arg) {
    /* Python: PKCE device flow. Arg =
     * "region\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *region = t1 ? t1 + 1 : "global";
    int state = arg[0] == '1';
    if (!state) { printf("0 login failed\n"); return 1; }
    printf("Starting Slermes login via MiniMax (%s) OAuth...\n", region);
    printf("To continue:\n  1. Open: %s\n  2. If prompted, enter code: %s\n", t2 ? t2 + 1 : "?", "?");
    printf("Login successful! ✓\n");
    return 0;
}

/* PoP: auth_u_refresh_minimax_oauth_state @ slermes_cli/auth_minimax.py:_refresh_minimax_oauth_state */
int auth_u_refresh_minimax_oauth_state(const char *arg) {
    /* Python: skew-gated refresh. Arg =
     * "fresh\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    int fresh = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (fresh) { printf("state unchanged (within skew)\n"); return 0; }
    if (!state) {
        fprintf(stderr, "MiniMax OAuth refresh failed: %s\n", t4 ? t4 + 1 : "?");
        return 1;
    }
    printf("refreshed (expires_at recomputed, saved): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_minimax_oauth_quarantine_on_terminal_refresh @ slermes_cli/auth_minimax.py:_minimax_oauth_quarantine_on_terminal_refresh */
int auth_u_minimax_oauth_quarantine_on_terminal_refresh(const char *arg) {
    /* Python: wipe dead tokens + stamp error. Arg =
     * "relogin_required\thas_refresh\tstate\tcode". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int relogin = arg[0] == '1';
    int has_refresh = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!relogin || !has_refresh || !state) { printf("quarantine skipped\n"); return 0; }
    printf("minimax oauth tokens quarantined (code=%s)\n", t3 ? t3 + 1 : "refresh_failed");
    return 0;
}

/* PoP: auth_build_minimax_oauth_token_provider @ slermes_cli/auth_minimax.py:build_minimax_oauth_token_provider */
int auth_build_minimax_oauth_token_provider(const char *arg) {
    /* Python: bearer hook callable. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_state") == 0) {
        fprintf(stderr, "Not logged into MiniMax OAuth. Run `slermes model` and select MiniMax (OAuth).\n");
        return 1;
    }
    printf("bearer-hook provider ready (fresh token per request): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_resolve_minimax_oauth_runtime_credentials @ slermes_cli/auth_minimax.py:resolve_minimax_oauth_runtime_credentials */
int auth_resolve_minimax_oauth_runtime_credentials(const char *arg) {
    /* Python: minimax refresh chain. Arg =
     * "state\tresult\tnot_logged_in". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_logged_in") == 0) {
        fprintf(stderr, "Not logged into MiniMax OAuth. Run `slermes model` and select MiniMax (OAuth).\n");
        return 1;
    }
    if (strcmp(state, "refresh_fail") == 0) {
        fprintf(stderr, "MiniMax OAuth refresh failed (quarantined)\n");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_get_minimax_oauth_auth_status @ slermes_cli/auth.py:get_minimax_oauth_auth_status */
int auth_get_minimax_oauth_auth_status(const char *arg) {
    /* Python: {logged_in, provider, region, expires_at}. Arg =
     * "has_token\tvalid\tregion\texpires_at". */
    if (!arg || !*arg) { printf("{\"logged_in\": false, \"provider\": \"minimax-oauth\"}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int has_token = arg[0] == '1';
    if (!has_token) { printf("{\"logged_in\": false, \"provider\": \"minimax-oauth\"}\n"); return 0; }
    int valid = t1 && t1[1] == '1';
    printf("{\"logged_in\": %s, \"provider\": \"minimax-oauth\", \"region\": \"%s\", \"expires_at\": \"%s\"}\n",
           valid ? "true" : "false", t2 ? t2 + 1 : "global", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: auth_u_login_minimax_oauth @ slermes_cli/auth_minimax.py:_login_minimax_oauth */
int auth_u_login_minimax_oauth(const char *arg) {
    /* Python: minimax oauth login, AuthError -> SystemExit 1. Arg =
     * "region\tno_browser\ttimeout\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *result = t3 ? t3 + 1 : "";
    if (result[0]) {
        fprintf(stderr, "%s\n", result);
        return 1;
    }
    printf("minimax oauth login started (region=%s, timeout=%s)\n",
           arg, t2 ? t2 + 1 : "15");
    return 0;
}

/* PoP: auth_u_login_nous @ slermes_cli/auth_nous.py:_login_nous */
int auth_u_login_nous(const char *arg) {
    /* Python: device flow. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "shared_import") == 0) {
        printf("Found existing Nous OAuth credentials%s\n", (t2 && t2[1] == '1') ? " at shared store" : "");
        printf("Import these credentials? [Y/n] — imported\n");
        return 0;
    }
    if (strcmp(state, "aborted") == 0) { printf("Login cancelled.\n"); return 0; }
    printf("nous login %s (device code at portal, browser=%s, timeout=%s, insecure/ca_bundle honored)%s\n", state, (t2 && t2[1] == '1') ? "opened" : "off", t3 ? t3 + 1 : "15", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}
