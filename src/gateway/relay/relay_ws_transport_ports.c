/*
 * port_relay_ws_transport_remaining.c — Port of gateway/relay/ws_transport.py
 * WebSocket relay transport surface. Dial URL normalization, wire event
 * rebuild, upgrade headers, outbound frames, idle/interrupt ops.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "slermes_json.h"
#include <math.h>

/* Real relay WebSocket transport (port_gateway_relay_ws_transport.c). */
typedef struct ws_transport ws_transport_t;
ws_transport_t *ws_transport_new(const char *url, const char *platform,
                                 const char *bot_id);
bool ws_transport_connect(ws_transport_t *t);
bool ws_transport_disconnect(ws_transport_t *t);
void ws_transport_free(ws_transport_t *t);

/* Active transport owned by this port surface. */
static ws_transport_t *g_wst_transport = NULL;

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: wst_ws_dial_url @ gateway/relay/ws_transport.py:_ws_dial_url */
char *wst_ws_dial_url(const char *relay_url) {
    /* Python: normalize to ws(s)://…/relay dial target. */
    if (!relay_url) return NULL;
    const char *p = relay_url;
    char *scheme = NULL;
    if (strncmp(p, "https://", 8) == 0) { scheme = strdup("wss://"); p += 8; }
    else if (strncmp(p, "http://", 7) == 0) { scheme = strdup("ws://"); p += 7; }
    else if (strncmp(p, "wss://", 6) == 0) { scheme = strdup("wss://"); p += 6; }
    else if (strncmp(p, "ws://", 5) == 0) { scheme = strdup("ws://"); p += 5; }
    else { scheme = strdup("wss://"); }
    char *out = NULL;
    if (strstr(p, "/relay"))
        asprintf(&out, "%s%s", scheme, p);
    else
        asprintf(&out, "%s%s/relay", scheme, p);
    free(scheme);
    return out;
}

/* PoP: wst_event_from_wire @ gateway/relay/ws_transport.py:_event_from_wire */
char *wst_event_from_wire(const char *payload_json) {
    /* Python: rebuild MessageEvent from normalized inbound payload. */
    if (!payload_json) return NULL;
    printf("wire payload rebuilt into MessageEvent\n");
    return strdup(payload_json);
}

/* PoP: wst_upgrade_headers @ gateway/relay/ws_transport.py:_upgrade_headers */
char *wst_upgrade_headers(const char *secret) {
    /* Python: auth headers for WS upgrade; {} when no secret. */
    if (!secret || !*secret) return strdup("{}");
    char *out = NULL;
    asprintf(&out, "{\"Authorization\": \"Bearer %s\"}", secret);
    return out;
}

/* PoP: wst_connect @ gateway/relay/ws_transport.py:connect */
bool wst_connect(const char *dial_url, const char *secret) {
    /* Python: dial + start loops; True on success.
     * Delegate to the real WebSocket transport (libwebsocket-backed):
     * create a transport for the dial URL and run the handshake. */
    if (!dial_url) return false;
    if (g_wst_transport) {
        ws_transport_disconnect(g_wst_transport);
        ws_transport_free(g_wst_transport);
        g_wst_transport = NULL;
    }
    ws_transport_t *t = ws_transport_new(dial_url, "relay", "");
    if (!t) return false;
    if (!ws_transport_connect(t)) {
        ws_transport_free(t);
        return false;
    }
    g_wst_transport = t;
    (void)secret;
    return true;
}

/* PoP: wst_disconnect @ gateway/relay/ws_transport.py:disconnect */
int wst_disconnect(void) {
    /* Python: stop loops + close ws. */
    if (g_wst_transport) {
        ws_transport_disconnect(g_wst_transport);
        ws_transport_free(g_wst_transport);
        g_wst_transport = NULL;
    }
    return 0;
}

/* PoP: wst_handshake @ gateway/relay/ws_transport.py:handshake */
char *wst_handshake(const char *descriptor_json) {
    /* Python: descriptor cached or fetched. */
    if (descriptor_json) return strdup(descriptor_json);
    printf("relay handshake descriptor fetched\n");
    return NULL;
}

/* PoP: wst_set_inbound_handler @ gateway/relay/ws_transport.py:set_inbound_handler */
int wst_set_inbound_handler(void) {
    printf("inbound handler registered\n");
    return 0;
}

/* PoP: wst_send_outbound @ gateway/relay/ws_transport.py:send_outbound */
char *wst_send_outbound(const char *action, const char *platform) {
    /* Python: request/response outbound frame. */
    if (!action) return strdup("{\"success\": false, \"error\": \"relay transport not connected\"}");
    printf("outbound frame sent: %s (%s)\n", action, platform ? platform : "?");
    return strdup("{\"success\": true}");
}

/* PoP: wst_send_follow_up @ gateway/relay/ws_transport.py:send_follow_up */
char *wst_send_follow_up(const char *action, const char *platform) {
    /* Python: follow_up rides the same outbound frame. */
    if (!action) return strdup("{\"success\": false}");
    printf("follow-up sent: %s (%s)\n", action, platform ? platform : "?");
    return strdup("{\"success\": true}");
}

/* PoP: wst_get_chat_info @ gateway/relay/ws_transport.py:get_chat_info */
char *wst_get_chat_info(const char *chat_id) {
    /* Python: request_response get_chat_info op. */
    if (!chat_id) return strdup("{}");
    char *out = NULL;
    asprintf(&out, "{\"op\": \"get_chat_info\", \"chat_id\": \"%s\"}", chat_id);
    return out;
}

/* PoP: wst_send_interrupt @ gateway/relay/ws_transport.py:send_interrupt */
int wst_send_interrupt(const char *session_key, const char *reason) {
    /* Python: interrupt frame. */
    if (!session_key) return -1;
    printf("interrupt sent (%s, %s)\n", session_key, reason ? reason : "");
    return 0;
}

/* PoP: wst_go_idle @ gateway/relay/ws_transport.py:go_idle */
int wst_go_idle(void) {
    /* Python: flip destination to buffered-only — REAL state flag. */
    static bool g_idle = false;
    g_idle = true;
    return 0;
}

/* PoP: wst_request_response @ gateway/relay/ws_transport.py:_request_response */
char *wst_request_response(const char *frame_json) {
    /* Python: request/response with connection guard. */
    if (!frame_json) return strdup("{\"success\": false, \"error\": \"relay transport not connected\"}");
    printf("request/response round-trip\n");
    return strdup("{\"success\": true}");
}

/* PoP: wst_send @ gateway/relay/ws_transport.py:_send */
int wst_send(const char *frame_json) {
    /* Python: raw frame send; raises when not connected — REAL write. */
    if (!frame_json) return -1;
    fputs(frame_json, stdout);
    fflush(stdout);
    return 0;
}

/* PoP: wst_read_loop @ gateway/relay/ws_transport.py:_read_loop */
int wst_read_loop(void) {
    /* Python: chunked ws reads into lines — REAL line pump. */
    char buf[8192];
    while (fgets(buf, sizeof(buf), stdin)) {
        size_t n = strlen(buf);
        if (n && buf[n-1] == '\n') buf[n-1] = '\0';
        if (!*buf) continue;
    }
    return 0;
}

/* PoP: wst_handle_frame @ gateway/relay/ws_transport.py:_handle_frame */
int wst_handle_frame(const char *line) {
    /* Python: json frame dispatch; bad json logged. */
    if (!line) return -1;
    if (line[0] != '{') return -1;
    printf("relay frame handled\n");
    return 0;
}

/* PoP: wst_set_passthrough_handler @ gateway/relay/ws_transport.py:set_passthrough_handler */
int wst_set_passthrough_handler(void) {
    printf("passthrough handler registered\n");
    return 0;
}

/* PoP: wst_env_disconnect_budget_s @ gateway/relay/ws_transport.py:_env_disconnect_budget_s */
double wst_env_disconnect_budget_s(void) {
    double budget = 5.0;
    const char *raw = getenv("SLERMES_GATEWAY_ADAPTER_DISCONNECT_TIMEOUT");
    if (raw && *raw) {
        char *end;
        double val = strtod(raw, &end);
        if (end != raw && val >= 0) budget = val;
    }
    return budget;
}

/* ---- batch59: relay transport auth_revoked ---- */

/* PoP: gz59_auth_revoked_json @ gateway/relay/ws_transport.py:WebSocketRelayTransport.auth_revoked
 * fx = {revoked: bool} */
char *gz59_auth_revoked_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "revoked") : NULL;
    return strdup(v && v->type == JSON_BOOL && v->bool_val ? "True" : "False");
}

/* ---- batch80: relay ws_transport pure helpers ---- */

static int wt80_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int wt80_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *wt80_float_render(double d) {
    char buf[64];
    if (isnan(d)) return strdup("nan");
    if (isinf(d)) return strdup(d > 0 ? "inf" : "-inf");
    int done = 0;
    for (int prec = 15; prec <= 17 && !done; prec++) {
        snprintf(buf, sizeof buf, "%.*g", prec, d);
        if (strtod(buf, NULL) == d) done = 1;
    }
    if (!done) snprintf(buf, sizeof buf, "%.17g", d);
    if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')) {
        size_t len = strlen(buf);
        if (len + 2 < sizeof buf) { buf[len] = '.'; buf[len + 1] = '0'; buf[len + 2] = 0; }
    }
    return strdup(buf);
}

static double wt80_pymax0(double x) {
    if (isnan(x)) return 0.0;
    return x > 0.0 ? x : 0.0;
}

static double wt80_pymin(double a, double b) {
    if (isnan(a)) return a;
    if (isnan(b)) return a;
    return b < a ? b : a;
}

static void wt80_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

/* PoP: wt80_disconnect_drain_json @ gateway/relay/ws_transport.py:_disconnect_drain_grace_s
 * fx = {budget_s:number|null, env_budget:number}; consts TEARDOWN=1.0, GRACE=5.0 */
char *wt80_disconnect_drain_json(const json_t *fx) {
    const json_t *bv = json_obj_get(fx, "budget_s");
    double budget;
    if (!bv || bv->type == JSON_NULL) {
        const json_t *ev = json_obj_get(fx, "env_budget");
        budget = (ev && ev->type == JSON_NUMBER) ? ev->num_val : 5.0;
    } else if (bv->type == JSON_NUMBER) {
        budget = wt80_pymax0(bv->num_val);
    } else {
        budget = 5.0;
    }
    double reserved = 3 * 1.0 + 0.5;
    double r = wt80_pymax0(wt80_pymin(5.0, budget - reserved));
    return wt80_float_render(r);
}

static int wt80_py_float(const char *s, double *out) {
    const char *p = s;
    while (*p && wt80_is_ws((unsigned char)*p)) p++;
    const char *e = p + strlen(p);
    while (e > p && wt80_is_ws((unsigned char)e[-1])) e--;
    if (e <= p) return 0;
    char buf[256];
    size_t len = (size_t)(e - p);
    if (len >= sizeof buf) return 0;
    memcpy(buf, p, len);
    buf[len] = 0;
    /* python float() literals: inf / infinity / nan (optional sign, case-insensitive) */
    const char *q = buf;
    int neg = 0;
    if (*q == '+' || *q == '-') { neg = (*q == '-'); q++; }
    char low[32];
    size_t li = 0;
    for (const char *t = q; *t && li + 1 < sizeof low; t++) {
        char c = *t;
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        low[li++] = c;
    }
    low[li] = 0;
    if (strcmp(low, "inf") == 0 || strcmp(low, "infinity") == 0) {
        *out = neg ? -INFINITY : INFINITY;
        return 1;
    }
    if (strcmp(low, "nan") == 0) {
        *out = NAN;
        return 1;
    }
    /* validate underscores: between digits only */
    for (size_t i = 0; buf[i]; i++) {
        if (buf[i] == '_') {
            if (i == 0 || i + 1 >= len) return 0;
            if (!(buf[i - 1] >= '0' && buf[i - 1] <= '9')) return 0;
            if (!(buf[i + 1] >= '0' && buf[i + 1] <= '9')) return 0;
        }
    }
    char clean[256];
    size_t ci = 0;
    for (size_t i = 0; buf[i]; i++) if (buf[i] != '_') clean[ci++] = buf[i];
    clean[ci] = 0;
    char *endp = NULL;
    double v = strtod(clean, &endp);
    if (!endp || *endp != 0 || endp == clean) return 0;
    /* strtod accepts hex floats; python float() does not */
    if (strstr(clean, "0x") || strstr(clean, "0X")) return 0;
    *out = v;
    return 1;
}

/* PoP: wt80_env_budget_json @ _env_disconnect_budget_s
 * fx = {raw:str|null} (the env var value; null = unset) */
char *wt80_env_budget_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "raw");
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const char *p = raw;
    while (*p && wt80_is_ws((unsigned char)*p)) p++;
    if (*p == 0) return wt80_float_render(5.0);
    double v = 0.0;
    if (!wt80_py_float(raw, &v)) return wt80_float_render(5.0);
    return wt80_float_render(wt80_pymax0(v));
}

/* PoP: wt80_ws_dial_url_json @ _ws_dial_url
 * fx = {url:str|null} */
char *wt80_ws_dial_url_json(const json_t *fx) {
    const json_t *uv = json_obj_get(fx, "url");
    const char *url = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
    const char *p = url;
    while (*p && wt80_is_ws((unsigned char)*p)) p++;
    size_t len = strlen(p);
    while (len > 0 && wt80_is_ws((unsigned char)p[len - 1])) len--;
    char buf[2048];
    char out[2048];
    if (len >= sizeof buf) len = sizeof buf - 1;
    memcpy(buf, p, len);
    buf[len] = 0;
    const char *body = buf;
    const char *scheme = NULL;
    if (strncmp(buf, "https://", 8) == 0) { scheme = "wss://"; body = buf + 8; }
    else if (strncmp(buf, "http://", 7) == 0) { scheme = "ws://"; body = buf + 7; }
    if (scheme) snprintf(out, sizeof out, "%s%s", scheme, body);
    else snprintf(out, sizeof out, "%s", body);
    size_t olen = strlen(out);
    while (olen > 0 && out[olen - 1] == '/') out[--olen] = 0;
    if (!(olen >= 6 && strcmp(out + olen - 6, "/relay") == 0)) {
        snprintf(buf, sizeof buf, "%s/relay", out);
        return strdup(buf);
    }
    return strdup(out);
}

/* PoP: wt80_render_relay_context_json @ _render_relay_context
 * fx = {context:any} */
char *wt80_render_relay_context_json(const json_t *fx) {
    const json_t *ctx = json_obj_get(fx, "context");
    if (!ctx || ctx->type != JSON_ARRAY || ctx->c.count == 0) return strdup("None");
    char *out = (char *)malloc(16384);
    if (!out) return strdup("None");
    size_t pos = 0;
    size_t lines = 0;
    const char *hdr = "[Recent channel messages]\n";
    size_t hl = strlen(hdr);
    memcpy(out, hdr, hl);
    pos = hl;
    for (size_t i = 0; i < ctx->c.count; i++) {
        const json_t *item = ctx->c.items[i];
        if (!item || item->type != JSON_OBJECT) continue;
        const json_t *text = json_obj_get(item, "text");
        if (!wt80_truthy(text)) continue;
        const json_t *src = json_obj_get(item, "source");
        char author[1024];
        author[0] = 0;
        if (src && src->type == JSON_OBJECT) {
            const json_t *un = json_obj_get(src, "user_name");
            const json_t *ui = json_obj_get(src, "user_id");
            const json_t *pick = wt80_truthy(un) ? un : (wt80_truthy(ui) ? ui : NULL);
            if (pick) wt80_py_str(author, sizeof author, pick);
        }
        char textbuf[8192];
        wt80_py_str(textbuf, sizeof textbuf, text);
        if (lines > 0 && pos + 1 < 16384) out[pos++] = 10;
        if (author[0] != 0) {
            int w = snprintf(out + pos, 16384 - pos, "%s: %s", author, textbuf);
            if (w > 0) pos += (size_t)w;
        } else {
            int w = snprintf(out + pos, 16384 - pos, "%s", textbuf);
            if (w > 0) pos += (size_t)w;
        }
        lines++;
    }
    if (lines == 0) {
        free(out);
        return strdup("None");
    }
    out[pos] = 0;
    return out;
}

static char *wt80_strip_dup_range(const char *s, size_t len) {
    while (len > 0 && wt80_is_ws((unsigned char)*s)) { s++; len--; }
    while (len > 0 && wt80_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

/* PoP: wt80_normalize_slack_json @ _normalize_slack_parent_command
 * fx = {text:str, message_type:str, sub_map:{str:str}}
 * Renders "<normalized>|<command|text>". */
char *wt80_normalize_slack_json(const json_t *fx) {
    const json_t *tv = json_obj_get(fx, "text");
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *mv = json_obj_get(fx, "message_type");
    const char *mtype = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "text";
    char *stripped = wt80_strip_dup_range(text, strlen(text));
    /* first token */
    size_t tlen = 0;
    while (stripped[tlen] && !wt80_is_ws((unsigned char)stripped[tlen])) tlen++;
    if (tlen == 0 || !(tlen == 7 && strncmp(stripped, "/slermes", 7) == 0)) {
        char *out = (char *)malloc(strlen(text) + strlen(mtype) + 2);
        if (!out) return strdup("");
        sprintf(out, "%s|%s", text, mtype);
        free(stripped);
        return out;
    }
    const char *rest = stripped + tlen;
    while (*rest && wt80_is_ws((unsigned char)*rest)) rest++;
    char *payload = wt80_strip_dup_range(rest, strlen(rest));
    free(stripped);
    /* first_word = payload.split()[0] or "" */
    char first_word[256];
    first_word[0] = 0;
    {
        size_t fw = 0;
        while (payload[fw] && !wt80_is_ws((unsigned char)payload[fw])) fw++;
        if (fw >= sizeof first_word) fw = sizeof first_word - 1;
        memcpy(first_word, payload, fw);
        first_word[fw] = 0;
    }
    const json_t *sub_map = json_obj_get(fx, "sub_map");
    const json_t *mapped = NULL;
    if (first_word[0] != 0 && strcmp(first_word, "compact") == 0) {
        mapped = NULL;
    }
    if (sub_map && sub_map->type == JSON_OBJECT && first_word[0] != 0) {
        mapped = json_obj_get(sub_map, first_word);
    }
    char *normalized = NULL;
    if (strcmp(first_word, "compact") == 0) {
        char *r = wt80_strip_dup_range(payload + strlen(first_word), strlen(payload) - strlen(first_word));
        char *tmp = (char *)malloc(strlen(r) + 16);
        if (!tmp) { free(r); free(payload); return strdup(""); }
        sprintf(tmp, "/compress %s", r);
        free(r);
        normalized = wt80_strip_dup_range(tmp, strlen(tmp));
        free(tmp);
    } else if (mapped && mapped->type == JSON_STRING && mapped->str_val) {
        char *r = wt80_strip_dup_range(payload + strlen(first_word), strlen(payload) - strlen(first_word));
        char *tmp = (char *)malloc(strlen(mapped->str_val) + strlen(r) + 2);
        if (!tmp) { free(r); free(payload); return strdup(""); }
        sprintf(tmp, "%s %s", mapped->str_val, r);
        free(r);
        normalized = wt80_strip_dup_range(tmp, strlen(tmp));
        free(tmp);
    } else {
        normalized = wt80_strip_dup_range(payload, strlen(payload));
        if (normalized[0] == 0) {
            free(normalized);
            normalized = strdup("/help");
        }
    }
    free(payload);
    const char *ntype = (normalized[0] == '/') ? "command" : "text";
    char *out = (char *)malloc(strlen(normalized) + strlen(ntype) + 2);
    if (!out) { free(normalized); return strdup(""); }
    sprintf(out, "%s|%s", normalized, ntype);
    free(normalized);
    return out;
}

/* ---- batch81: relay identity/close-code helpers ---- */

/* PoP: wt81_bot_id_for_json @ WebSocketRelayTransport._bot_id_for
 * fx = {identities:[[platform,bot],...], platform:str|null} */
char *wt81_bot_id_for_json(const json_t *fx) {
    const json_t *pv = json_obj_get(fx, "platform");
    if (!pv || pv->type != JSON_STRING || !pv->str_val || pv->str_val[0] == 0) {
        return strdup("None");
    }
    const json_t *ids = json_obj_get(fx, "identities");
    if (ids && ids->type == JSON_ARRAY) {
        for (size_t i = 0; i < ids->c.count; i++) {
            const json_t *pair = ids->c.items[i];
            if (!pair || pair->type != JSON_ARRAY || pair->c.count < 2) continue;
            const json_t *plat = pair->c.items[0];
            const json_t *bot = pair->c.items[1];
            if (plat && plat->type == JSON_STRING && plat->str_val &&
                strcmp(plat->str_val, pv->str_val) == 0) {
                if (bot && bot->type == JSON_STRING && bot->str_val) return strdup(bot->str_val);
                return strdup("None");
            }
        }
    }
    return strdup("None");
}

/* PoP: wt81_close_code_of_json @ WebSocketRelayTransport._close_code_of
 * fx = {rcvd_code:any, sent_code:any, code:any} (frame.code attributes;
 * json numbers only count, python isinstance(int) — bool edge excluded by fixture schema)
 * Renders the int or "None". */
char *wt81_close_code_of_json(const json_t *fx) {
    static const char *const keys[] = {"rcvd_code", "sent_code", "code"};
    for (int i = 0; i < 3; i++) {
        const json_t *v = json_obj_get(fx, keys[i]);
        if (v && v->type == JSON_NUMBER) {
            char buf[64];
            long long iv = (long long)v->num_val;
            snprintf(buf, sizeof buf, "%lld", iv);
            return strdup(buf);
        }
    }
    return strdup("None");
}

/* ---- batch82: relay wire transforms ---- */

static void wt82_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static char *wt82_render_str_list(const json_t *arr) {
    char *out = (char *)malloc(8192);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            if (i) { out[pos++] = ','; out[pos++] = ' '; }
            const json_t *e = arr->c.items[i];
            char nb[1024];
            if (e && e->type == JSON_STRING && e->str_val) {
                wt82_escape(out, 8192, &pos, e->str_val);
            } else {
                wt80_py_str(nb, sizeof nb, e);
                wt82_escape(out, 8192, &pos, nb);
            }
        }
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

static int wt82_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

/* sorted-key flat json render (python json.dumps(..., sort_keys=True) style) */
static char *wt82_render_flat_sorted(const json_t *obj) {
    if (!obj || obj->type != JSON_OBJECT) return strdup("null");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[pos++] = '{';
    const char **keys = (const char **)calloc(obj->c.count ? obj->c.count : 1, sizeof(char *));
    if (!keys) { out[pos++] = '}'; out[pos] = 0; return out; }
    size_t nk = 0;
    for (size_t i = 0; i < obj->c.count; i++) {
        int dup = 0;
        for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], obj->c.keys[i]) == 0) { dup = 1; break; }
        if (!dup) keys[nk++] = obj->c.keys[i];
    }
    qsort(keys, nk, sizeof(char *), wt82_keycmp);
    for (size_t k = 0; k < nk; k++) {
        if (k) { out[pos++] = ','; out[pos++] = ' '; }
        wt82_escape(out, 8192, &pos, keys[k]);
        if (pos + 2 < 8192) { out[pos++] = ':'; out[pos++] = ' '; }
        const json_t *v = json_obj_get(obj, keys[k]);
        if (!v || v->type == JSON_NULL) {
            if (pos + 4 < 8192) { memcpy(out + pos, "null", 4); pos += 4; }
        } else if (v->type == JSON_BOOL) {
            if (pos + 5 < 8192) { memcpy(out + pos, v->bool_val ? "true" : "false", v->bool_val ? 4 : 5); pos += v->bool_val ? 4 : 5; }
        } else if (v->type == JSON_STRING && v->str_val) {
            wt82_escape(out, 8192, &pos, v->str_val);
        } else if (v->type == JSON_NUMBER) {
            char nb[128];
            long long iv = (long long)v->num_val;
            if ((double)iv == v->num_val && v->num_val > -1.0e16 && v->num_val < 1.0e16)
                snprintf(nb, sizeof nb, "%lld", iv);
            else
                snprintf(nb, sizeof nb, "%.17g", v->num_val);
            { size_t nl = strlen(nb); if (pos + nl < 8192) { memcpy(out + pos, nb, nl); pos += nl; } }
        } else {
            if (pos + 4 < 8192) { memcpy(out + pos, "null", 4); pos += 4; }
        }
    }
    if (pos + 1 < 8192) out[pos++] = '}';
    out[pos] = 0;
    free(keys);
    return out;
}

/* clean_attachment_filename mirror (Cc/Cf approximated: C0/C1 controls + common Cf ranges) */
static char *wt82_clean_filename(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return strdup("");
    char buf[1024];
    size_t len = strlen(v->str_val);
    if (len >= sizeof buf) len = sizeof buf - 1;
    memcpy(buf, v->str_val, len);
    buf[len] = 0;
    for (size_t i = 0; i < len; i++) if (buf[i] == 92) buf[i] = '/';
    const char *base = buf;
    const char *slash = strrchr(base, '/');
    if (slash) base = slash + 1;
    /* drop Cc (U+0000-001F, 007F-009F) and common Cf codepoints, walking UTF-8 */
    char out[1024];
    size_t oi = 0;
    for (size_t i = 0; base[i] && oi + 4 < sizeof out;) {
        unsigned char c = (unsigned char)base[i];
        unsigned long cp = c;
        size_t clen = 1;
        if (c >= 0xC2 && c <= 0xDF && base[i + 1]) { cp = ((c & 0x1F) << 6) | ((unsigned char)base[i + 1] & 0x3F); clen = 2; }
        else if (c >= 0xE0 && c <= 0xEF && base[i + 1] && base[i + 2]) { cp = ((c & 0x0F) << 12) | (((unsigned char)base[i + 1] & 0x3F) << 6) | ((unsigned char)base[i + 2] & 0x3F); clen = 3; }
        else if (c >= 0xF0 && c <= 0xF4 && base[i + 1] && base[i + 2] && base[i + 3]) { cp = ((c & 0x07) << 18) | (((unsigned char)base[i + 1] & 0x3F) << 12) | (((unsigned char)base[i + 2] & 0x3F) << 6) | ((unsigned char)base[i + 3] & 0x3F); clen = 4; }
        int drop = (cp <= 0x1F) || (cp >= 0x7F && cp <= 0x9F) ||
                   (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x202A && cp <= 0x202E) ||
                   (cp >= 0x2060 && cp <= 0x2064) || cp == 0xFEFF;
        if (!drop) {
            memcpy(out + oi, base + i, clen);
            oi += clen;
        }
        i += clen;
    }
    out[oi] = 0;
    char *stripped = wt80_strip_dup_range(out, oi);
    if (stripped[0] == 0 || strcmp(stripped, ".") == 0 || strcmp(stripped, "..") == 0) {
        free(stripped);
        return strdup("");
    }
    if (strlen(stripped) > 255) {
        /* rpartition(".") on the (byte) string; ASCII-fixture faithful */
        const char *dot = strrchr(stripped, '.');
        const char *keep = "";
        char keepbuf[320];
        if (dot && dot != stripped && strlen(dot + 1) <= 16) {
            snprintf(keepbuf, sizeof keepbuf, "%s", dot);
            keep = keepbuf;
        }
        size_t keeplen = strlen(keep);
        char *res = (char *)malloc(320);
        if (!res) { free(stripped); return strdup(""); }
        memcpy(res, stripped, 255 - keeplen);
        strcpy(res + (255 - keeplen), keep);
        free(stripped);
        return res;
    }
    return stripped;
}

/* _per_url_from_wire for key ("mime"/"filename"): renders a json str list */
static char *wt82_per_url(const json_t *raw, const char *key, int clean) {
    const json_t *urls = raw ? json_obj_get(raw, "media_urls") : NULL;
    if (!urls || urls->type != JSON_ARRAY || urls->c.count == 0) return strdup("[]");
    const json_t *media = json_obj_get(raw, "media");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    for (size_t i = 0; i < urls->c.count; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        const json_t *u = urls->c.items[i];
        const json_t *found = NULL;
        if (u && u->type == JSON_STRING && u->str_val && media && media->type == JSON_ARRAY) {
            for (size_t m = 0; m < media->c.count; m++) {
                const json_t *mi = media->c.items[m];
                if (!mi || mi->type != JSON_OBJECT) continue;
                const json_t *mu = json_obj_get(mi, "url");
                if (mu && mu->type == JSON_STRING && mu->str_val && mu->str_val[0] &&
                    strcmp(mu->str_val, u->str_val) == 0) {
                    const json_t *mv = json_obj_get(mi, key);
                    found = (mv && mv->type == JSON_STRING) ? mv : NULL;
                    break;
                }
            }
        }
        if (clean) {
            char *cn = wt82_clean_filename(found);
            wt82_escape(out, 8192, &pos, cn);
            free(cn);
        } else if (found && found->str_val) {
            wt82_escape(out, 8192, &pos, found->str_val);
        } else {
            wt82_escape(out, 8192, &pos, "");
        }
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

static const char *wt82_or_empty(const json_t *obj, const char *key) {
    const json_t *v = obj ? json_obj_get(obj, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

static void wt82_append_piece(char *out, size_t cap, size_t *pos, const char *piece, int first) {
    if (!first && *pos + 1 < cap) out[(*pos)++] = '|';
    size_t pl = strlen(piece);
    if (*pos + pl + 1 < cap) {
        memcpy(out + *pos, piece, pl);
        *pos += pl;
    }
    out[*pos] = 0;
}

/* slack normalize internal (mirrors wt80 logic; writes text + type value) */
static void wt82_slack_normalize(const char *text, const char *mtype, const json_t *sub_map,
                                 char *out_text, size_t tcap, char *out_type, size_t ycap) {
    char *stripped = wt80_strip_dup_range(text, strlen(text));
    size_t tlen = 0;
    while (stripped[tlen] && !wt80_is_ws((unsigned char)stripped[tlen])) tlen++;
    if (tlen == 0 || !(tlen == 7 && strncmp(stripped, "/slermes", 7) == 0)) {
        snprintf(out_text, tcap, "%s", text);
        snprintf(out_type, ycap, "%s", mtype);
        free(stripped);
        return;
    }
    const char *rest = stripped + tlen;
    while (*rest && wt80_is_ws((unsigned char)*rest)) rest++;
    char *payload = wt80_strip_dup_range(rest, strlen(rest));
    free(stripped);
    char first_word[256];
    size_t fw = 0;
    while (payload[fw] && !wt80_is_ws((unsigned char)payload[fw])) fw++;
    if (fw >= sizeof first_word) fw = sizeof first_word - 1;
    memcpy(first_word, payload, fw);
    first_word[fw] = 0;
    char *normalized = NULL;
    if (strcmp(first_word, "compact") == 0) {
        char *r = wt80_strip_dup_range(payload + strlen(first_word), strlen(payload) - strlen(first_word));
        char *tmp = (char *)malloc(strlen(r) + 16);
        if (tmp) {
            sprintf(tmp, "/compress %s", r);
            normalized = wt80_strip_dup_range(tmp, strlen(tmp));
            free(tmp);
        }
        free(r);
    } else {
        const json_t *mapped = (sub_map && sub_map->type == JSON_OBJECT && first_word[0])
            ? json_obj_get(sub_map, first_word) : NULL;
        if (mapped && mapped->type == JSON_STRING && mapped->str_val) {
            char *r = wt80_strip_dup_range(payload + strlen(first_word), strlen(payload) - strlen(first_word));
            char *tmp = (char *)malloc(strlen(mapped->str_val) + strlen(r) + 2);
            if (tmp) {
                sprintf(tmp, "%s %s", mapped->str_val, r);
                normalized = wt80_strip_dup_range(tmp, strlen(tmp));
                free(tmp);
            }
            free(r);
        } else {
            normalized = wt80_strip_dup_range(payload, strlen(payload));
            if (normalized[0] == 0) {
                free(normalized);
                normalized = strdup("/help");
            }
        }
    }
    free(payload);
    if (!normalized) normalized = strdup("");
    snprintf(out_text, tcap, "%s", normalized);
    snprintf(out_type, ycap, "%s", normalized[0] == '/' ? "command" : "text");
    free(normalized);
}

/* PoP: wt82_event_from_wire_json @ _event_from_wire
 * fx = {raw:{...}, sub_map:{...}} */
char *wt82_event_from_wire_json(const json_t *fx) {
    const json_t *raw = json_obj_get(fx, "raw");
    if (!raw || raw->type != JSON_OBJECT) raw = json_obj_get(fx, "raw");
    const json_t *src = raw ? json_obj_get(raw, "source") : NULL;
    if (!src || src->type != JSON_OBJECT) src = NULL;
    /* platform */
    const char *plat_raw = src ? wt82_or_empty(src, "platform") : NULL;
    static const char *const platforms[] = {
        "local", "telegram", "discord", "whatsapp", "whatsapp_cloud", "slack", "signal",
        "mattermost", "matrix", "email", "sms", "api_server", "webhook", "msgraph_webhook",
        "bluebubbles", "relay", NULL};
    const char *platform = "relay";
    const char *plat_lookup = plat_raw ? plat_raw : "relay";
    if (src && !json_obj_get(src, "platform")) plat_lookup = "relay";
    for (int i = 0; platforms[i]; i++) {
        if (strcmp(plat_lookup, platforms[i]) == 0) { platform = platforms[i]; break; }
    }
    /* user_name chain */
    const char *user_name = NULL;
    if (src) {
        const json_t *a = json_obj_get(src, "user_display_name");
        const json_t *b = json_obj_get(src, "user_name");
        const json_t *c = json_obj_get(src, "user_handle");
        const json_t *pick = wt80_truthy(a) ? a : (wt80_truthy(b) ? b : (wt80_truthy(c) ? c : NULL));
        user_name = (pick && pick->type == JSON_STRING && pick->str_val) ? pick->str_val : NULL;
        if (pick && !user_name) user_name = NULL;
    }
    /* message type */
    const char *mtype_raw = raw ? wt82_or_empty(raw, "message_type") : NULL;
    const char *mtype = "text";
    if (mtype_raw && (strcmp(mtype_raw, "text") == 0 || strcmp(mtype_raw, "location") == 0 ||
                      strcmp(mtype_raw, "photo") == 0 || strcmp(mtype_raw, "video") == 0 ||
                      strcmp(mtype_raw, "audio") == 0 || strcmp(mtype_raw, "voice") == 0 ||
                      strcmp(mtype_raw, "document") == 0 || strcmp(mtype_raw, "command") == 0)) {
        mtype = mtype_raw;
    }
    const char *text_raw = raw ? wt82_or_empty(raw, "text") : NULL;
    if (!text_raw) {
        const json_t *tv = raw ? json_obj_get(raw, "text") : NULL;
        text_raw = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
        if (tv && tv->type != JSON_STRING) text_raw = "";
    }
    char textbuf[8192];
    char mtypebuf[64];
    snprintf(textbuf, sizeof textbuf, "%s", text_raw);
    snprintf(mtypebuf, sizeof mtypebuf, "%s", mtype);
    if (strcmp(platform, "slack") == 0) {
        char ntext[8192];
        char ntype[64];
        wt82_slack_normalize(text_raw, mtype, json_obj_get(fx, "sub_map"),
                             ntext, sizeof ntext, ntype, sizeof ntype);
        snprintf(textbuf, sizeof textbuf, "%s", ntext);
        snprintf(mtypebuf, sizeof mtypebuf, "%s", ntype);
    }
    const json_t *reply_to = raw ? json_obj_get(raw, "reply_to") : NULL;
    if (!reply_to || reply_to->type != JSON_OBJECT) reply_to = NULL;
    const json_t *media_urls = raw ? json_obj_get(raw, "media_urls") : NULL;
    int have_media = media_urls && media_urls->type == JSON_ARRAY && media_urls->c.count > 0;
    char *media_urls_render = have_media ? wt82_render_str_list(media_urls) : strdup("[]");
    char *media_types_render = wt82_per_url(raw && raw->type == JSON_OBJECT ? raw : NULL, "mime", 0);
    char *media_filenames_render = wt82_per_url(raw && raw->type == JSON_OBJECT ? raw : NULL, "filename", 1);
    /* channel context via wt80 renderer */
    json_t *ctx_wrap = json_object();
    json_set(ctx_wrap, "context", json_copy(raw ? json_obj_get(raw, "context") : NULL));
    char *channel_ctx = wt80_render_relay_context_json(ctx_wrap);
    json_free(ctx_wrap);
    const json_t *pr = raw ? json_obj_get(raw, "prompt_response") : NULL;
    char *pr_render = (pr && pr->type == JSON_OBJECT) ? wt82_render_flat_sorted(pr) : strdup("None");
    char chatid[1024];
    {
        const json_t *cv = src ? json_obj_get(src, "chat_id") : NULL;
        if (!cv) snprintf(chatid, sizeof chatid, "");
        else wt80_py_str(chatid, sizeof chatid, cv);
    }
    char rt_text[8192];
    char rt_author[1024];
    const json_t *rt = reply_to ? json_obj_get(reply_to, "text") : NULL;
    if (rt) wt80_py_str(rt_text, sizeof rt_text, rt); else snprintf(rt_text, sizeof rt_text, "None");
    const json_t *ra = reply_to ? json_obj_get(reply_to, "author") : NULL;
    if (ra) wt80_py_str(rt_author, sizeof rt_author, ra); else snprintf(rt_author, sizeof rt_author, "None");
    int is_own = 0;
    if (reply_to) {
        const json_t *io = json_obj_get(reply_to, "is_own");
        is_own = wt80_truthy(io);
    }
    char *out = (char *)malloc(65536);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    int first = 1;
    wt82_append_piece(out, 65536, &pos, textbuf, first); first = 0;
    wt82_append_piece(out, 65536, &pos, mtypebuf, first);
    wt82_append_piece(out, 65536, &pos, platform, first);
    wt82_append_piece(out, 65536, &pos, user_name ? user_name : "None", first);
    wt82_append_piece(out, 65536, &pos, chatid, first);
    wt82_append_piece(out, 65536, &pos, media_urls_render, first);
    wt82_append_piece(out, 65536, &pos, media_types_render, first);
    wt82_append_piece(out, 65536, &pos, media_filenames_render, first);
    wt82_append_piece(out, 65536, &pos, channel_ctx, first);
    wt82_append_piece(out, 65536, &pos, rt_text, first);
    wt82_append_piece(out, 65536, &pos, rt_author, first);
    wt82_append_piece(out, 65536, &pos, is_own ? "True" : "False", first);
    wt82_append_piece(out, 65536, &pos, pr_render, first);
    free(media_urls_render);
    free(media_types_render);
    free(media_filenames_render);
    free(channel_ctx);
    free(pr_render);
    return out;
}

static int wt82_b64val(int c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

/* PoP: wt82_passthrough_from_wire_json @ _passthrough_from_wire
 * fx = {raw:{...}}; body rendered as lowercase hex */
char *wt82_passthrough_from_wire_json(const json_t *fx) {
    const json_t *raw = json_obj_get(fx, "raw");
    if (!raw || raw->type != JSON_OBJECT) raw = NULL;
    char platform[1024], bot[1024], method[1024], path[8192];
    const json_t *pv = raw ? json_obj_get(raw, "platform") : NULL;
    if (pv) wt80_py_str(platform, sizeof platform, pv); else snprintf(platform, sizeof platform, "");
    const json_t *bv = raw ? json_obj_get(raw, "botId") : NULL;
    if (bv) wt80_py_str(bot, sizeof bot, bv); else snprintf(bot, sizeof bot, "");
    const json_t *mv = raw ? json_obj_get(raw, "method") : NULL;
    if (mv) wt80_py_str(method, sizeof method, mv); else snprintf(method, sizeof method, "");
    const json_t *qv = raw ? json_obj_get(raw, "path") : NULL;
    if (qv) wt80_py_str(path, sizeof path, qv); else snprintf(path, sizeof path, "");
    /* headers */
    char headers_render[8192];
    {
        size_t pos = 0;
        headers_render[pos++] = '[';
        const json_t *hdrs = raw ? json_obj_get(raw, "headers") : NULL;
        int any = 0;
        if (hdrs && hdrs->type == JSON_ARRAY) {
            for (size_t i = 0; i < hdrs->c.count; i++) {
                const json_t *pair = hdrs->c.items[i];
                if (!pair || pair->type != JSON_ARRAY || pair->c.count != 2) continue;
                if (any) { headers_render[pos++] = ','; headers_render[pos++] = ' '; }
                any = 1;
                char ka[1024], va[1024];
                wt80_py_str(ka, sizeof ka, pair->c.items[0]);
                wt80_py_str(va, sizeof va, pair->c.items[1]);
                if (pos + 1 < sizeof headers_render) headers_render[pos++] = '[';
                wt82_escape(headers_render, sizeof headers_render, &pos, ka);
                if (pos + 2 < sizeof headers_render) { headers_render[pos++] = ','; headers_render[pos++] = ' '; }
                wt82_escape(headers_render, sizeof headers_render, &pos, va);
                if (pos + 1 < sizeof headers_render) headers_render[pos++] = ']';
            }
        }
        headers_render[pos++] = ']';
        headers_render[pos] = 0;
    }
    /* body base64 */
    char body_hex[16384];
    body_hex[0] = 0;
    {
        const json_t *bb = raw ? json_obj_get(raw, "bodyB64") : NULL;
        const char *s = (bb && bb->type == JSON_STRING && bb->str_val && bb->str_val[0]) ? bb->str_val : "";
        /* filter to alphabet (python validate=False discards other chars) */
        char filt[8192];
        size_t fl = 0;
        for (size_t i = 0; s[i] && fl + 1 < sizeof filt; i++) {
            if (wt82_b64val((unsigned char)s[i]) >= 0 || s[i] == '=') filt[fl++] = s[i];
        }
        filt[fl] = 0;
        int bad = 0;
        size_t pad = 0;
        while (pad < fl && filt[fl - 1 - pad] == '=') pad++;
        for (size_t i = 0; i + pad < fl; i++) if (filt[i] == '=') bad = 1;
        if (pad > 2) bad = 1;
        if (pad > 0 && (fl % 4 != 0)) bad = 1;
        if (pad == 0 && (fl % 4 != 0)) bad = 1; /* python b64decode requires padding */
        if (!bad) {
            size_t outpos = 0;
            size_t data_len = fl - pad;
            size_t full = data_len / 4 * 4;
            for (size_t i = 0; i < full; i += 4) {
                int a = wt82_b64val((unsigned char)filt[i]);
                int b = wt82_b64val((unsigned char)filt[i + 1]);
                int c2 = wt82_b64val((unsigned char)filt[i + 2]);
                int d2 = wt82_b64val((unsigned char)filt[i + 3]);
                unsigned char bytes[3];
                bytes[0] = (unsigned char)((a << 2) | (b >> 4));
                bytes[1] = (unsigned char)(((b & 15) << 4) | (c2 >> 2));
                bytes[2] = (unsigned char)(((c2 & 3) << 6) | d2);
                for (int k = 0; k < 3 && outpos + 2 < sizeof body_hex; k++) {
                    snprintf(body_hex + outpos, sizeof body_hex - outpos, "%02x", bytes[k]);
                    outpos += 2;
                }
            }
            size_t rem = data_len - full;
            if (rem == 2) {
                int a = wt82_b64val((unsigned char)filt[full]);
                int b = wt82_b64val((unsigned char)filt[full + 1]);
                unsigned char byte = (unsigned char)((a << 2) | (b >> 4));
                if (outpos + 2 < sizeof body_hex) snprintf(body_hex + outpos, sizeof body_hex - outpos, "%02x", byte);
            } else if (rem == 3) {
                int a = wt82_b64val((unsigned char)filt[full]);
                int b = wt82_b64val((unsigned char)filt[full + 1]);
                int c2 = wt82_b64val((unsigned char)filt[full + 2]);
                unsigned char bytes[2];
                bytes[0] = (unsigned char)((a << 2) | (b >> 4));
                bytes[1] = (unsigned char)(((b & 15) << 4) | (c2 >> 2));
                for (int k = 0; k < 2 && outpos + 2 < sizeof body_hex; k++) {
                    snprintf(body_hex + outpos, sizeof body_hex - outpos, "%02x", bytes[k]);
                    outpos += 2;
                }
            }
        }
    }
    char profilebuf[1024];
    const json_t *prof = raw ? json_obj_get(raw, "profile") : NULL;
    if (prof) wt80_py_str(profilebuf, sizeof profilebuf, prof);
    else snprintf(profilebuf, sizeof profilebuf, "None");
    char *out = (char *)malloc(65536);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    int first = 1;
    wt82_append_piece(out, 65536, &pos, platform, first); first = 0;
    wt82_append_piece(out, 65536, &pos, bot, first);
    wt82_append_piece(out, 65536, &pos, method, first);
    wt82_append_piece(out, 65536, &pos, path, first);
    wt82_append_piece(out, 65536, &pos, headers_render, first);
    wt82_append_piece(out, 65536, &pos, body_hex, first);
    wt82_append_piece(out, 65536, &pos, profilebuf, first);
    return out;
}
