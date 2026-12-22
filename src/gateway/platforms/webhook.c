/*
 * webhook.c — Gateway platform adapter.
 * Port of Python gateway/platforms/webhook.py, slermes_cli/webhook.py.
 */

#include "libcrypto/crypto.h"
#include "hive.h"
#include "slermes_core_types.h"
#include "slermes_agent.h"
#include "slermes_json.h"
#include "slermes_gateway_webhook.h"
#include "slermes_gateway_core.h"
#include "slermes_gateway_whatsapp.h"
#include "slermes_gateway_sms.h"
#include "slermes_db.h"
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <signal.h>
#include <math.h>
#include <time.h>
#include <ctype.h>

/* SHA-256 hash is 32 bytes */
#define WH_SHA256_LEN 32

/* ================================================================
 *  P112: Standalone hex encoding (avoid pulling in crypto.h directly)
 * ================================================================ */

static char *wh_hex_encode(const unsigned char *data, size_t len) {
    if (!data || len == 0) return NULL;
    char *out = (char *)malloc(len * 2 + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < len; i++)
        snprintf(out + i * 2, 3, "%02x", data[i]);
    return out;
}

/* ================================================================
 *  P112: Standalone rate limiter helpers (operate on gw_rate_limiter_t*)
 * ================================================================ */

static double wh_mono_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void wh_rate_limit_init(gw_rate_limiter_t *rl,
                                double tokens_per_sec, double max_burst) {
    if (!rl) return;
    rl->tokens_per_sec = tokens_per_sec;
    rl->max_tokens = max_burst;
    rl->tokens = max_burst;
    rl->last_refill = wh_mono_time();
}

static bool wh_rate_limit_check(gw_rate_limiter_t *rl) {
    if (!rl) return true;
    double now = wh_mono_time();
    double elapsed = now - rl->last_refill;
    rl->tokens += elapsed * rl->tokens_per_sec;
    if (rl->tokens > rl->max_tokens)
        rl->tokens = rl->max_tokens;
    rl->last_refill = now;
    if (rl->tokens >= 1.0) {
        rl->tokens -= 1.0;
        return true;
    }
    return false;
}

/* ================================================================
 *  P112: Static state
 * ================================================================ */

/* HMAC secret for incoming webhook verification */
static char g_verify_secret[128] = {0};
static bool g_verify_enabled = false;

/* Subscription table — hive-backed (lib/libhive): stable handles, no
 * 342KB landlocked static. With block_cap=64, block-0 handles 0..31 are
 * numerically equal to the legacy dense indices, so the public idx-based
 * API (webhook_subscription_remove/add_header/deliver) keeps its contract. */
static hive_t *g_subscriptions = NULL;
static int g_sub_count = 0;
static pthread_mutex_t g_sub_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Default rate limit for subscriptions (10 req/s, burst 20) */
#define WEBHOOK_DEFAULT_RATE   10.0
#define WEBHOOK_DEFAULT_BURST  20.0

/* ================================================================
 *  Safe write wrapper (discards return value to suppress warnings)
 * ================================================================ */

static inline void safe_write(int fd, const void *buf, size_t count) {
    ssize_t r = write(fd, buf, count);
    (void)r;
}

/* ================================================================
 *  HTTP response builder
 * ================================================================ */

static char *build_http_response(int status, const char *status_text,
                                  const char *content_type,
                                  const char *body) {
    int blen = strlen(body);
    /* header: ~256 bytes + body */
    int total = 256 + blen + 1;
    char *resp = malloc(total);
    if (!resp) return NULL;

    int n = snprintf(resp, total,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: POST, GET, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type, X-Hub-Signature-256\r\n"
        "\r\n"
        "%s",
        status, status_text,
        content_type,
        blen,
        body);
    if (n < 0) { free(resp); return NULL; }
    return resp;
}

/* ================================================================
 *  HTTP request body extractor
 * ================================================================
 * Returns pointer to body within buf (after \r\n\r\n), or NULL.
 */

static const char *extract_http_body(const char *buf) {
    const char *body = strstr(buf, "\r\n\r\n");
    return body ? body + 4 : NULL;
}

/* ================================================================
 *  Extract HTTP method + path
 * ================================================================
 * Parses "POST /webhook HTTP/1.1" from buf.
 * Returns -1 on error.
 */

static int parse_http_request_line(const char *buf, char *method, size_t msize,
                                    char *path, size_t psize) {
    /* Skip leading whitespace */
    while (*buf == ' ' || *buf == '\t' || *buf == '\r' || *buf == '\n') buf++;
    if (!*buf) return -1;

    /* Read method up to space */
    size_t i = 0;
    while (*buf && *buf != ' ' && *buf != '\r' && i < msize - 1) {
        method[i++] = *buf++;
    }
    method[i] = '\0';
    if (*buf != ' ') return -1;
    buf++; /* skip space */

    /* Read path up to space */
    i = 0;
    while (*buf && *buf != ' ' && *buf != '\r' && i < psize - 1) {
        path[i++] = *buf++;
    }
    path[i] = '\0';
    return 0;
}

/* ================================================================
 *  P112: Extract a specific header value from raw HTTP request
 * ================================================================
 * Scans buf for "Header-Name: value\r\n" after the request line.
 * Returns malloc'd value string, or NULL if not found.
 */

static char *extract_header(const char *buf, const char *header_name) {
    if (!buf || !header_name) return NULL;

    const char *p = buf;
    /* Skip the request line (first line) */
    p = strstr(p, "\r\n");
    if (!p) return NULL;
    p += 2; /* skip \r\n */

    size_t name_len = strlen(header_name);

    while (*p) {
        /* Check for end of headers */
        if (p[0] == '\r' && p[1] == '\n') break;

        /* Case-insensitive prefix check */
        bool match = true;
        for (size_t i = 0; i < name_len; i++) {
            char a = (char)tolower((unsigned char)p[i]);
            char b = (char)tolower((unsigned char)header_name[i]);
            if (a != b) { match = false; break; }
        }
        if (match && p[name_len] == ':') {
            p += name_len + 1;
            /* Skip whitespace after colon */
            while (*p == ' ' || *p == '\t') p++;
            /* Read value up to \r\n */
            const char *end = strstr(p, "\r\n");
            if (!end) return NULL;
            size_t val_len = (size_t)(end - p);
            char *val = (char *)malloc(val_len + 1);
            if (!val) return NULL;
            memcpy(val, p, val_len);
            val[val_len] = '\0';
            return val;
        }

        /* Skip to next line */
        p = strstr(p, "\r\n");
        if (!p) break;
        p += 2;
    }
    return NULL;
}

/* ================================================================
 *  P112: HMAC verification
 * ================================================================ */

void webhook_set_verify_secret(const char *secret) {
    pthread_mutex_lock(&g_sub_mutex);
    if (secret && *secret) {
        strncpy(g_verify_secret, secret, sizeof(g_verify_secret) - 1);
        g_verify_secret[sizeof(g_verify_secret) - 1] = '\0';
        g_verify_enabled = true;
    } else {
        g_verify_secret[0] = '\0';
        g_verify_enabled = false;
    }
    pthread_mutex_unlock(&g_sub_mutex);
}

bool webhook_verify_hmac(const char *signature, const unsigned char *body, size_t body_len) {
    if (!signature || !body) return false;

    /* Expected format: "sha256=<hex>" or "sha1=<hex>" or "md5=<hex>" (G18) */
    size_t prefix_len = 0;
    int expected_hex_len = 0;
    unsigned char expected[32]; /* max across SHA256(32), SHA1(20), MD5(16) */
    int hash_len = 0;

    if (strncmp(signature, "sha256=", 7) == 0) {
        prefix_len = 7; expected_hex_len = 64; hash_len = 32;
    } else if (strncmp(signature, "sha1=", 5) == 0) {
        prefix_len = 5; expected_hex_len = 40; hash_len = 20;
    } else if (strncmp(signature, "md5=", 4) == 0) {
        prefix_len = 4; expected_hex_len = 32; hash_len = 16;
    } else {
        printf("[webhook:hmac] Invalid signature format (expected sha256=/sha1=/md5=)\n");
        return false;
    }

    const char *hex_sig = signature + prefix_len;
    size_t hex_len = strlen(hex_sig);

    if ((int)hex_len != expected_hex_len) {
        printf("[webhook:hmac] Invalid signature length: %zu (expected %d)\n",
               hex_len, expected_hex_len);
        return false;
    }

    pthread_mutex_lock(&g_sub_mutex);
    const char *secret = g_verify_secret;
    size_t secret_len = strlen(secret);
    if (hash_len == 32)
        crypto_hmac_sha256((const unsigned char *)secret, secret_len,
                           body, body_len, expected);
    else if (hash_len == 20)
        crypto_hmac_sha1((const unsigned char *)secret, secret_len,
                         body, body_len, expected);
    else
        crypto_hmac_md5((const unsigned char *)secret, secret_len,
                        body, body_len, expected);
    pthread_mutex_unlock(&g_sub_mutex);

    char *expected_hex = wh_hex_encode(expected, (size_t)hash_len);
    if (!expected_hex) return false;

    int result = 0;
    for (int i = 0; i < expected_hex_len; i++) {
        result |= (expected_hex[i] ^ hex_sig[i]);
    }

free(expected_hex);
    return result == 0;
}

/* ================================================================
 *  P112: Subscription management
 * ================================================================ */

int webhook_subscription_add(const char *endpoint, const char *secret,
                              int max_retries, int backoff_ms) {
    if (!endpoint || !*endpoint) return -1;

    pthread_mutex_lock(&g_sub_mutex);
    if (!g_subscriptions) g_subscriptions = hive_new(64);

    if (g_sub_count >= WEBHOOK_SUBS_MAX) {
        pthread_mutex_unlock(&g_sub_mutex);
        printf("[webhook] Subscription table full (%d max)\n", WEBHOOK_SUBS_MAX);
        return -1;
    }

    webhook_subscription_t *sub = calloc(1, sizeof(*sub));
    if (!sub) {
        pthread_mutex_unlock(&g_sub_mutex);
        return -1;
    }

    strncpy(sub->endpoint, endpoint, sizeof(sub->endpoint) - 1);
    if (secret && *secret) {
        strncpy(sub->hmac_secret, secret, sizeof(sub->hmac_secret) - 1);
    }

    sub->max_retries = (max_retries > 0) ? max_retries : 3;
    sub->backoff_ms = (backoff_ms > 0) ? backoff_ms : 1000;
    sub->header_count = 0;
    sub->in_use = true;

    /* Initialize rate limiter: 10 req/s, burst 20 */
    wh_rate_limit_init(&sub->rate_limiter, WEBHOOK_DEFAULT_RATE, WEBHOOK_DEFAULT_BURST);

    bool ok = false;
    hive_handle_t hnd = hive_insert(g_subscriptions, sub, &ok);
    if (!ok || hnd.slot >= WEBHOOK_SUBS_MAX || hnd.block != 0) {
        /* Handle overflowed the legacy idx range: free and reject. */
        if (ok) hive_erase(g_subscriptions, hnd);
        free(sub);
        pthread_mutex_unlock(&g_sub_mutex);
        printf("[webhook] Subscription table full (%d max)\n", WEBHOOK_SUBS_MAX);
        return -1;
    }

    g_sub_count++;
    pthread_mutex_unlock(&g_sub_mutex);

    printf("[webhook] Subscription #%zu added: %s (retries=%d, backoff=%dms)\n",
           hnd.slot, endpoint, sub->max_retries, sub->backoff_ms);

    return (int)hnd.slot;
}

bool webhook_subscription_remove(int idx) {
    if (idx < 0 || idx >= WEBHOOK_SUBS_MAX) return false;

    pthread_mutex_lock(&g_sub_mutex);
    if (!g_subscriptions) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }
    webhook_subscription_t *sub = hive_get(g_subscriptions, (hive_handle_t){ 0, (size_t)idx });
    if (!sub || !sub->in_use) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }
    hive_erase(g_subscriptions, (hive_handle_t){ 0, (size_t)idx });
    free(sub);
    g_sub_count--;
    pthread_mutex_unlock(&g_sub_mutex);

    printf("[webhook] Subscription #%d removed\n", idx);
    return true;
}

bool webhook_subscription_add_header(int idx, const char *key, const char *value) {
    if (idx < 0 || idx >= WEBHOOK_SUBS_MAX || !key || !*key) return false;

    pthread_mutex_lock(&g_sub_mutex);
    if (!g_subscriptions) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }
    webhook_subscription_t *sub = hive_get(g_subscriptions, (hive_handle_t){ 0, (size_t)idx });
    if (!sub || !sub->in_use || sub->header_count >= WEBHOOK_HEADERS_MAX) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }

    webhook_header_t *h = &sub->headers[sub->header_count];
    strncpy(h->key, key, sizeof(h->key) - 1);
    if (value) {
        strncpy(h->value, value, sizeof(h->value) - 1);
    } else {
        h->value[0] = '\0';
    }
    sub->header_count++;
    pthread_mutex_unlock(&g_sub_mutex);

    return true;
}

int webhook_subscription_count(void) {
    return g_sub_count;
}

int webhook_subscription_list(webhook_subscription_t *out, int max_out) {
    if (!out || max_out <= 0) return 0;

    pthread_mutex_lock(&g_sub_mutex);
    int written = 0;
    if (g_subscriptions) {
        for (int i = 0; i < WEBHOOK_SUBS_MAX && written < max_out; i++) {
            webhook_subscription_t *sub = hive_get(g_subscriptions,
                                                   (hive_handle_t){ 0, (size_t)i });
            if (sub && sub->in_use) {
                memcpy(&out[written], sub, sizeof(webhook_subscription_t));
                written++;
            }
        }
    }
    pthread_mutex_unlock(&g_sub_mutex);
    return written;
}

/* ================================================================
 *  P112: Build custom headers string from subscription
 * ================================================================
 * Returns a malloc'd string like "Key1: Val1\r\nKey2: Val2\r\n"
 * or NULL if no custom headers. Caller must free().
 */

static char *build_custom_headers_str(const webhook_subscription_t *sub) {
    if (!sub || sub->header_count == 0) return NULL;

    /* Estimate: each header ~ key(128) + ": " + value(512) + "\r\n" = ~650 */
    size_t cap = sub->header_count * 650 + 1;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    out[0] = '\0';
    size_t pos = 0;

    for (int i = 0; i < sub->header_count; i++) {
        int n = snprintf(out + pos, cap - pos, "%s: %s\r\n",
                         sub->headers[i].key, sub->headers[i].value);
        if (n < 0 || (size_t)n >= cap - pos) {
            free(out);
            return NULL;
        }
        pos += (size_t)n;
    }
    return out;
}

/* ================================================================
 *  P112: Build HMAC signature header for outgoing webhook
 * ================================================================
 * Returns a malloc'd header line like "X-Hub-Signature-256: sha256=<hex>\r\n"
 * or NULL if no secret configured. Caller must free().
 */

static char *build_hmac_header_line(const webhook_subscription_t *sub,
                                     const char *payload) {
    if (!sub || !sub->hmac_secret[0] || !payload) return NULL;

    unsigned char sig[WH_SHA256_LEN];
    size_t secret_len = strlen(sub->hmac_secret);
    size_t pay_len = strlen(payload);

    crypto_hmac_sha256((const unsigned char *)sub->hmac_secret, secret_len,
                       (const unsigned char *)payload, pay_len, sig);

    char *hex = wh_hex_encode(sig, WH_SHA256_LEN);
    if (!hex) return NULL;

    /* "X-Hub-Signature-256: sha256=" + 64 hex chars + "\r\n" = ~95 */
    char *line = (char *)malloc(128);
    if (!line) { free(hex); return NULL; }
    snprintf(line, 128, "X-Hub-Signature-256: sha256=%s\r\n", hex);
    free(hex);
    return line;
}

/* ================================================================
 *  P112: One-shot webhook send
 * ================================================================
 * Sends payload to endpoint with optional retry.
 * custom_headers is optional raw header string (e.g. "Auth: Bearer x\r\n").
 */

bool webhook_send_payload(const char *endpoint, const char *payload,
                           const char *custom_headers, int timeout_sec,
                           int max_retries, int backoff_ms) {
    if (!endpoint || !payload) return false;

    if (timeout_sec <= 0) timeout_sec = 10;
    if (max_retries <= 0) max_retries = 3;
    if (backoff_ms <= 0) backoff_ms = 1000;

    /* Build combined headers */
    char headers_buf[4096];
    int hlen = snprintf(headers_buf, sizeof(headers_buf),
                        "Content-Type: application/json\r\n");
    if (hlen < 0) return false;

    if (custom_headers && *custom_headers) {
        size_t clen = strlen(custom_headers);
        if ((size_t)hlen + clen < sizeof(headers_buf)) {
            memcpy(headers_buf + hlen, custom_headers, clen);
            hlen += (int)clen;
        }
    }

    headers_buf[hlen] = '\0';

    for (int attempt = 0; attempt <= max_retries; attempt++) {
        http_t *client = http_new(timeout_sec);
        if (!client) return false;

        http_resp_t *resp = http_request(client, HTTP_POST, endpoint,
                                          headers_buf, payload, strlen(payload));

        if (resp && resp->status >= 200 && resp->status < 300) {
            printf("[webhook] Sent to %s: status %d (attempt %d/%d)\n",
                   endpoint, resp->status, attempt + 1, max_retries + 1);
            http_resp_free(resp);
            http_free(client);
            return true;
        }

        int status = resp ? resp->status : -1;
        printf("[webhook] Send to %s failed: status %d (attempt %d/%d)\n",
               endpoint, status, attempt + 1, max_retries + 1);
        http_resp_free(resp);
        http_free(client);

        if (attempt < max_retries) {
            /* Exponential backoff with jitter */
            int delay = backoff_ms * (1 << attempt);
            /* Add ~25% jitter */
            int jitter = rand() % (delay / 4 + 1);
            delay += jitter;
            usleep((useconds_t)delay * 1000);
        }
    }

    printf("[webhook] All %d attempts to %s failed\n", max_retries + 1, endpoint);
    return false;
}

/* ================================================================
 *  P112: Subscription-based delivery with rate limiting
 * ================================================================ */

bool webhook_subscription_deliver(int idx, const char *payload) {
    if (idx < 0 || idx >= WEBHOOK_SUBS_MAX || !payload) return false;

    pthread_mutex_lock(&g_sub_mutex);
    if (!g_subscriptions) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }
    webhook_subscription_t *sub = hive_get(g_subscriptions, (hive_handle_t){ 0, (size_t)idx });
    if (!sub || !sub->in_use) {
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }

    /* Rate limit check */
    if (!wh_rate_limit_check(&sub->rate_limiter)) {
        printf("[webhook] Rate limited: subscription #%d (%s) — skipping delivery\n",
               idx, sub->endpoint);
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }

    /* Build headers: custom headers + optional HMAC signature */
    char *custom_hdrs = build_custom_headers_str(sub);
    char *hmac_line = build_hmac_header_line(sub, payload);

    /* Combine into a single header string */
    char headers_buf[8192];
    int hlen = snprintf(headers_buf, sizeof(headers_buf),
                        "Content-Type: application/json\r\n");
    if (hlen < 0) {
        free(custom_hdrs);
        free(hmac_line);
        pthread_mutex_unlock(&g_sub_mutex);
        return false;
    }

    if (hmac_line) {
        size_t hlen2 = strlen(hmac_line);
        if ((size_t)hlen + hlen2 < sizeof(headers_buf)) {
            memcpy(headers_buf + hlen, hmac_line, hlen2);
            hlen += (int)hlen2;
        }
    }

    if (custom_hdrs) {
        size_t clen = strlen(custom_hdrs);
        if ((size_t)hlen + clen < sizeof(headers_buf)) {
            memcpy(headers_buf + hlen, custom_hdrs, clen);
            hlen += (int)clen;
        }
    }
    headers_buf[hlen] = '\0';

    int max_retries = sub->max_retries;
    int backoff_ms = sub->backoff_ms;
    char endpoint[512];
    strncpy(endpoint, sub->endpoint, sizeof(endpoint) - 1);
    endpoint[sizeof(endpoint) - 1] = '\0';
    pthread_mutex_unlock(&g_sub_mutex);

    free(custom_hdrs);
    free(hmac_line);

    /* Perform delivery with retries */
    for (int attempt = 0; attempt <= max_retries; attempt++) {
        http_t *client = http_new(10);
        if (!client) continue;

        http_resp_t *resp = http_request(client, HTTP_POST, endpoint,
                                          headers_buf, payload, strlen(payload));

        if (resp && resp->status >= 200 && resp->status < 300) {
            printf("[webhook] Subscription #%d delivered: status %d (attempt %d/%d)\n",
                   idx, resp->status, attempt + 1, max_retries + 1);
            http_resp_free(resp);
            http_free(client);
            return true;
        }

        int status = resp ? resp->status : -1;
        printf("[webhook] Subscription #%d delivery failed: status %d (attempt %d/%d)\n",
               idx, status, attempt + 1, max_retries + 1);
        http_resp_free(resp);
        http_free(client);

        if (attempt < max_retries) {
            /* Exponential backoff with jitter */
            int delay = backoff_ms * (1 << attempt);
            int jitter = rand() % (delay / 4 + 1);
            delay += jitter;
            usleep((useconds_t)delay * 1000);
        }
    }

    printf("[webhook] Subscription #%d all %d attempts failed\n",
           idx, max_retries + 1);
    return false;
}

/* Port of Python plugins/platforms/feishu/adapter.py:_handle_webhook_request(). */
/* ================================================================
 *  Handle a single webhook request
 * ================================================================ */

static void handle_webhook_request(int client_fd) {
    char buf[65536];
    int n = (int)read(client_fd, buf, sizeof(buf) - 1);
    if (n <= 0) {
        close(client_fd);
        return;
    }
    buf[n] = '\0';

    char method[16], path[512];
    if (parse_http_request_line(buf, method, sizeof(method),
                                 path, sizeof(path)) < 0) {
        char *r = build_http_response(400, "Bad Request",
                                       "text/plain", "Bad Request");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    /* CORS preflight */
    if (strcmp(method, "OPTIONS") == 0) {
        char *r = build_http_response(204, "No Content",
                                       "text/plain", "");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    /* GET /health — simple health check */
    if (strcmp(method, "GET") == 0 && strcmp(path, "/health") == 0) {
        char *r = build_http_response(200, "OK",
                                       "application/json",
                                       "{\"status\":\"ok\",\"service\":\"slermes-webhook\"}");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    /* Only POST /webhook */
    if (strcmp(method, "POST") != 0 || strcmp(path, "/webhook") != 0) {
        /* Check for WhatsApp webhook callback on GET /whatsapp-webhook */
        if (strcmp(method, "GET") == 0 && strcmp(path, "/whatsapp-webhook") == 0) {
            const char *qs = strchr(buf, '?');
            if (qs) qs++; else qs = "";
            const char *challenge = whatsapp_verify_webhook(qs);
            if (challenge) {
                char *r = build_http_response(200, "OK",
                                               "text/plain", challenge);
                if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            } else {
                char *r = build_http_response(403, "Forbidden",
                                               "text/plain", "Verification failed");
                if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            }
            close(client_fd);
            return;
        }

        /* Check for WhatsApp POST callback */
        if (strcmp(method, "POST") == 0 && strcmp(path, "/whatsapp-webhook") == 0) {
            const char *body = extract_http_body(buf);
            if (body) {
                json_node_t *updates = whatsapp_parse_webhook(body);
                if (updates && json_len(updates) > 0) {
                    size_t n = json_len(updates);
                    for (size_t i = 0; i < n; i++) {
                        json_node_t *update = json_get(updates, i);
                        const char *from = whatsapp_get_chat_id(update);
                        const char *text = whatsapp_get_text(update);
                        if (from && text) {
                            printf("[gateway:whatsapp] Message from %s: %s\n",
                                   from, text);
                            char *resp = agent_chat(&g_gw.agent, text);
                            if (resp) {
                                whatsapp_send_message(g_gw.http, from, resp);
                                free(resp);
                            }
                        }
                    }
                    json_free(updates);
                }
            }
            char *r = build_http_response(200, "OK",
                                           "application/json",
                                           "{\"status\":\"ok\"}");
            if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            close(client_fd);
            return;
        }

        /* P111: SMS webhook — GET for Twilio number verification */
        if (strcmp(method, "GET") == 0 && strcmp(path, "/sms-webhook") == 0) {
            const char *qs = strchr(buf, '?');
            if (qs) qs++; else qs = "";
            const char *challenge = sms_verify_webhook(qs);
            if (challenge) {
                char *r = build_http_response(200, "OK",
                                               "text/xml",
                                               "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                                               "<Response></Response>");
                if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            } else {
                char *r = build_http_response(403, "Forbidden",
                                               "text/plain", "Verification failed");
                if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            }
            close(client_fd);
            return;
        }

        /* P111: SMS webhook — POST for inbound SMS/MMS + delivery callbacks */
        if (strcmp(method, "POST") == 0 && strcmp(path, "/sms-webhook") == 0) {
            const char *body = extract_http_body(buf);
            if (body) {
                json_node_t *updates = sms_parse_webhook(body);
                if (updates && json_len(updates) > 0) {
                    size_t n = json_len(updates);
                    for (size_t i = 0; i < n; i++) {
                        json_node_t *update = json_get(updates, i);
                        const char *from = sms_get_chat_id(update);
                        const char *text = sms_get_text(update);
                        const char *status = sms_get_status(update);
                        const char *msg_sid = sms_get_message_sid(update);
                        size_t num_media = sms_get_num_media(update);

                        /* Status callback — just log delivery status */
                        if (status && status[0]) {
                            printf("[gateway:sms] Status callback: SID=%s status=%s from=%s\n",
                                   msg_sid, status, from);
                            continue;
                        }

                        /* Inbound message — respond */
                        if (from && text) {
                            printf("[gateway:sms] Message from %s: %s",
                                   from, text);
                            if (num_media > 0) {
                                const char *murl = sms_get_media_url(update, 0);
                                printf(" + %zu media (first: %s)", num_media, murl ? murl : "?");
                            }
                            printf("\n");

                            char *resp = agent_chat(&g_gw.agent, text);
                            if (resp) {
                                sms_send_message(g_gw.http, from, resp);
                                free(resp);
                            }
                        }
                    }
                    json_free(updates);
                }
            }
            /* Twilio expects TwiML response for SMS webhooks */
            char *r = build_http_response(200, "OK",
                                           "text/xml",
                                           "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                                           "<Response></Response>");
            if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            close(client_fd);
            return;
        }

        char *r = build_http_response(404, "Not Found",
                                       "application/json",
                                       "{\"error\":\"Not Found. Use POST /webhook\"}");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    const char *body = extract_http_body(buf);
    if (!body) {
        char *r = build_http_response(400, "Bad Request",
                                       "application/json",
                                       "{\"error\":\"No request body\"}");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    /* P112: HMAC signature verification for incoming webhooks */
    if (g_verify_enabled) {
        char *signature = extract_header(buf, "x-hub-signature-256");
        if (!signature) {
            printf("[webhook] HMAC verification enabled but no X-Hub-Signature-256 header\n");
            char *r = build_http_response(401, "Unauthorized",
                                           "application/json",
                                           "{\"error\":\"Missing signature header\"}");
            if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            close(client_fd);
            return;
        }

        if (!webhook_verify_hmac(signature,
                                  (const unsigned char *)body, strlen(body))) {
            printf("[webhook] HMAC signature verification failed\n");
            free(signature);
            char *r = build_http_response(403, "Forbidden",
                                           "application/json",
                                           "{\"error\":\"Invalid signature\"}");
            if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
            close(client_fd);
            return;
        }
        free(signature);
        printf("[webhook] HMAC signature verified\n");
    }

    json_node_t *root = json_parse(body, NULL);
    if (!root) {
        char *r = build_http_response(400, "Bad Request",
                                       "application/json",
                                       "{\"error\":\"Invalid JSON\"}");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    const char *text = json_get_str(root, "text", "");
    const char *chat_id = json_get_str(root, "chat_id", "");

    if (!*text) {
        json_free(root);
        char *r = build_http_response(400, "Bad Request",
                                       "application/json",
                                       "{\"error\":\"Missing 'text' field\"}");
        if (r) { safe_write(client_fd, r, strlen(r)); free(r); }
        close(client_fd);
        return;
    }

    printf("[gateway:webhook] POST /webhook from '%s': %s\n",
           *chat_id ? chat_id : "(anonymous)", text);

    /* Get agent state via gateway extern — defined in server.c */
    extern gateway_state_t g_gw;
    char *agent_resp = agent_chat(&g_gw.agent, text);

    /* Build JSON response — json_escape_string from libjson returns a quoted
     * JSON string literal; NULL inputs embed as bare JSON null. */
    char *escaped_resp = json_escape_string(agent_resp ? agent_resp : "");
    char *escaped_chat = chat_id ? json_escape_string(chat_id) : strdup("null");

    char json_buf[65536];
    snprintf(json_buf, sizeof(json_buf),
        "{\"status\":\"ok\",\"response\":%s,\"chat_id\":%s}",
        escaped_resp, escaped_chat);

    char *http_resp = build_http_response(200, "OK",
                                           "application/json", json_buf);
    if (http_resp) {
        safe_write(client_fd, http_resp, strlen(http_resp));
        free(http_resp);
    }

    free(escaped_resp);
    free(escaped_chat);
    json_free(root);
    free(agent_resp);
    close(client_fd);
}

/* ================================================================
 *  Main webhook server loop
 * ================================================================
 * Creates TCP server socket, accepts connections, handles requests.
 * Blocks until g_gw.running is set to false.
 */

void webhook_server_run(int port) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("[webhook] socket");
        return;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("[webhook] bind");
        close(server_fd);
        return;
    }

    if (listen(server_fd, 10) < 0) {
        perror("[webhook] listen");
        close(server_fd);
        return;
    }

    printf("[webhook] HTTP API server listening on port %d\n", port);
    printf("[webhook] HMAC verification: %s\n",
           g_verify_enabled ? "enabled" : "disabled");

    /* Seed random for jitter */
    srand((unsigned int)(time(NULL) ^ (time_t)port));

    /* Make server socket non-blocking so we can check g_gw.running */
    int flags = fcntl(server_fd, F_GETFL, 0);
    fcntl(server_fd, F_SETFL, flags | O_NONBLOCK);

    extern gateway_state_t g_gw;

    while (g_gw.running) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd,
                               (struct sockaddr*)&client_addr, &addr_len);

        if (client_fd >= 0) {
            handle_webhook_request(client_fd);
        } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
            /* Real error, not just no connection waiting */
            if (g_gw.running) {
                perror("[webhook] accept");
                sleep(1);
            }
        } else {
            /* No pending connection — sleep briefly to avoid busy-wait */
            usleep(100000); /* 100ms */
        }
    }

    close(server_fd);
    printf("[webhook] Server stopped\n");
}

/* ================================================================
 *  WebhookAdapter (faithful C11 port of gateway/platforms/webhook.py).
 *  Real JSON API (json_t), crypto HMAC-SHA256, base64 (Svix), templating.
 * ================================================================ */

#include "slermes_gateway_telegram.h"
#include "slermes_gateway_discord.h"
#include "slermes_gateway_slack.h"
#include "slermes_gateway_matrix.h"
#include "slermes_gateway_mattermost.h"
#include "slermes_gateway_feishu.h"
#include "slermes_gateway_whatsapp.h"
#include "slermes_gateway_email.h"
#include "slermes_gateway_sms.h"
#include <sys/stat.h>
#include "libbase64/base64.h"

#define WH_RATE_WINDOW_SECONDS 60.0
#define WH_RATE_LIMIT          10
#define WH_IDEMPOTENCY_TTL     300.0
#define WH_SVIX_TOLERANCE      300

typedef struct {
    char  name[128];
    double timestamps[64];
    int   count;
} wh_rate_win_t;

typedef struct {
    char  id[256];
    double at;
} wh_delivery_t;

static wh_rate_win_t g_wh_rates[32];
static int           g_wh_rate_n = 0;
static hive_t *g_wh_seen = NULL;
static int           g_wh_seen_n = 0;
static wh_delivery_t g_wh_info[256];
static int           g_wh_info_n = 0;
static double        g_wh_next_prune = 0.0;


static struct { char name[128]; char secret[256]; } g_wh_dyn[64];
static int g_wh_dyn_n = 0;
static double g_wh_dyn_mtime = 0.0;

/* ---- rate limiting ---- */
/* PoP: wh_record_rate_limit_hit @ plugins/platforms/feishu/adapter.py:_record_rate_limit_hit */
static bool wh_record_rate_limit_hit(const char *route_name, double now) {
    wh_rate_win_t *w = NULL;
    for (int i = 0; i < g_wh_rate_n; i++)
        if (strcmp(g_wh_rates[i].name, route_name) == 0) { w = &g_wh_rates[i]; break; }
    if (!w) {
        if (g_wh_rate_n >= 32) return false;
        w = &g_wh_rates[g_wh_rate_n++];
        memcpy(w->name, route_name, strlen(route_name) + 1); w->count = 0;
    }
    int j = 0;
    for (int i = 0; i < w->count; i++)
        if (now - w->timestamps[i] < WH_RATE_WINDOW_SECONDS) w->timestamps[j++] = w->timestamps[i];
    w->count = j;
    if (w->count >= WH_RATE_LIMIT) return false;
    if (w->count < 64) w->timestamps[w->count++] = now;
    return true;
}

/* PoP: wh_record_delivery_id @ plugins/platforms/feishu/adapter.py:_record_delivery_id */
static bool wh_record_delivery_id(const char *delivery_id, double now) {
    /* Ensure the hive is initialized. With block_cap=64, the first block's
     * slots 0..63 have numerically equal handles to the legacy dense indices,
     * so the public g_wh_seen_n count still works as before. */
    if (!g_wh_seen) g_wh_seen = hive_new(64);
    if (!g_wh_seen) return true; /* allocation failure: fail closed = skip dedup */

    /* Look for an existing entry with the same delivery_id. */
    hive_iter_t it;
    hive_iter_begin(g_wh_seen, &it);
    hive_handle_t hnd;
    wh_delivery_t *entry;
    while (hive_iter_next(g_wh_seen, &it, &hnd, (void **)&entry)) {
        if (strcmp(entry->id, delivery_id) == 0) {
            if (now - entry->at < WH_IDEMPOTENCY_TTL) return false;
            /* Refresh the timestamp in place (stable pointer). */
            memcpy(entry->id, delivery_id, strlen(delivery_id) + 1);
            entry->at = now;
            return true;
        }
    }

    /* New entry — heap-allocate so the hive stores a stable pointer. */
    wh_delivery_t *nd = malloc(sizeof(*nd));
    if (!nd) return true;
    memcpy(nd->id, delivery_id, strlen(delivery_id) + 1);
    nd->at = now;
    bool ok = false;
    hive_handle_t h = hive_insert(g_wh_seen, nd, &ok);
    if (ok) g_wh_seen_n++;
    else free(nd);
    (void)h;
    return true;
}

/* PoP: wh_prune_seen_deliveries @ plugins/platforms/feishu/adapter.py:_prune_seen_deliveries */
static void wh_prune_seen_deliveries(double now) {
    if (now < g_wh_next_prune) return;
    if (!g_wh_seen) return;
    /* Iterate and free entries that have expired. hive_erase is safe during
     * iteration because we get the handle from hive_iter_next and erase that
     * specific handle. */
    hive_iter_t it;
    hive_iter_begin(g_wh_seen, &it);
    hive_handle_t hnd;
    wh_delivery_t *entry;
    int kept = 0;
    while (hive_iter_next(g_wh_seen, &it, &hnd, (void **)&entry)) {
        if (now - entry->at < WH_IDEMPOTENCY_TTL) {
            kept++;
        } else {
            /* Prune: remove from hive, free the heap entry. */
            hive_erase(g_wh_seen, hnd);
            free(entry);
        }
    }
    /* hive_iter doesn't give us a live count; compute from kept survivors.
     * Since prune is called periodically and the hive only loses entries,
     * we can estimate g_wh_seen_n by counting live entries. */
    g_wh_seen_n = 0;
    hive_iter_begin(g_wh_seen, &it);
    while (hive_iter_next(g_wh_seen, &it, NULL, NULL)) g_wh_seen_n++;
    g_wh_next_prune = now + 60.0;
}

/* PoP: wh_prune_delivery_info @ gateway/platforms/webhook.py:_prune_delivery_info
 * NOTE: g_wh_info is a bounded TTL cache that is never grown (g_wh_info_n only
 * ever goes down via pruning). Per the landlocked-statices backlog, this is
 * EXEMPT from hive conversion — it is a bounded, single-consumer, single-producer
 * cache where the worst case is 256 × ~384B ≈ 96KB .bss. Converting would add
 * heap allocation overhead with no benefit. Kept as static array. */
static void wh_prune_delivery_info(double now) {
    int j = 0;
    for (int i = 0; i < g_wh_info_n; i++)
        if (now - g_wh_info[i].at < WH_IDEMPOTENCY_TTL) g_wh_info[j++] = g_wh_info[i];
    g_wh_info_n = j;
}

/* PoP: wh_reload_dynamic_routes @ plugins/platforms/feishu/adapter.py:_reload_dynamic_routes */
static void wh_reload_dynamic_routes(void) {
    const char *home = getenv("SLERMES_HOME"); if (!home) home = getenv("SLERMES_HOME");
    if (!home) return;
    char path[2048];
    snprintf(path, sizeof(path), "%s/webhook_subscriptions.json", home);
    struct stat st;
    if (stat(path, &st) != 0) { g_wh_dyn_n = 0; return; }
    if (st.st_mtime <= (time_t)g_wh_dyn_mtime) return;
    g_wh_dyn_mtime = (double)st.st_mtime;
    FILE *f = fopen(path, "rb");
    if (!f) { g_wh_dyn_n = 0; return; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc(sz + 1); size_t rd = fread(buf, 1, sz, f); buf[rd] = '\0'; fclose(f);
    char *jerr = NULL;
    json_t *root = json_parse(buf, &jerr); free(buf);
    if (!root || !json_is_object(root)) { if (root) json_free(root); return; }
    g_wh_dyn_n = 0;
    for (size_t i = 0; i < json_object_size(root) && g_wh_dyn_n < 64; i++) {
        const char *k = json_object_get_key_at(root, i);
        json_t *v = json_object_get_at(root, i);
        if (!k) continue;
        const char *sec = json_get_str(v, "secret", NULL);
        if (!sec || !*sec) continue;
        memcpy(g_wh_dyn[g_wh_dyn_n].name, k, strlen(k) + 1);
        memcpy(g_wh_dyn[g_wh_dyn_n].secret, sec, strlen(sec) + 1);
        g_wh_dyn_n++;
    }
    json_free(root);
}

/* ---- signature validation ---- */
/* PoP: wh_validate_svix_signature @ plugins/platforms/feishu/adapter.py:_validate_svix_signature */
static bool wh_validate_svix_signature(const unsigned char *body, size_t body_len,
                                        const char *secret, const char *msg_id,
                                        const char *timestamp, const char *sig_header) {
    if (!msg_id || !timestamp || !sig_header || !secret || !*secret) return false;
    long ts; if (sscanf(timestamp, "%ld", &ts) != 1) return false;
    if (labs((long)time(NULL) - ts) > WH_SVIX_TOLERANCE) return false;
    const char *s = secret;
    if (strncmp(s, "whsec_", 6) == 0) s += 6;
    /* base64_decode RETURNS a malloc'd buffer; the result was discarded, so both the HMAC key and (below) the
     * expected signature were read from uninitialised stack. cppcheck named it "Uninitialized variable: exp"; the key
     * had the identical defect one line up. A Svix signature could therefore never validate. */
    size_t key_len = 0;
    unsigned char *key = base64_decode(s, &key_len);
    if (!key || key_len == 0) { free(key); return false; }
    char signed_content[8192];
    int n = snprintf(signed_content, sizeof(signed_content), "%s.%s.", msg_id, timestamp);
    if (n + body_len >= (int)sizeof(signed_content)) return false;
    memcpy(signed_content + n, body, body_len);
    signed_content[n + body_len] = '\0';
    unsigned char mac[32];
    crypto_hmac_sha256(key, key_len, signed_content, n + body_len, mac);
    const char *b64 = strchr(sig_header, ',');
    b64 = b64 ? b64 + 1 : sig_header;
    size_t exp_len = 0;
    unsigned char *exp = base64_decode(b64, &exp_len);
    bool ok = exp && exp_len == 32 && memcmp(exp, mac, 32) == 0;
    free(exp);
    free(key);
    return ok;
}

/* local: hex-encode 32 raw bytes into NUL-terminated string */
static void wh_to_hex(const unsigned char *bin, char *out) {
    static const char H[] = "0123456789abcdef";
    for (int i = 0; i < 32; i++) { out[i*2] = H[bin[i] >> 4]; out[i*2+1] = H[bin[i] & 0xf]; }
    out[32] = '\0';
}
/* PoP: wh_validate_signature @ plugins/platforms/feishu/adapter.py:_validate_signature */
static bool wh_validate_signature(const unsigned char *body, size_t body_len,
                                   const char *secret, const char *svix_id, const char *svix_ts,
                                   const char *svix_sig, const char *gh_sig) {
    if ((svix_id && *svix_id) || (svix_ts && *svix_ts) || (svix_sig && *svix_sig))
        return wh_validate_svix_signature(body, body_len, secret, svix_id, svix_ts, svix_sig);
    if (gh_sig && *gh_sig) {
        unsigned char mac[32];
        crypto_hmac_sha256(secret, strlen(secret), body, body_len, mac);
        char hexbuf[65]; wh_to_hex(mac, hexbuf);
        const char *eq = strchr(gh_sig, '=');
        bool ok = eq && strcasecmp(hexbuf, eq + 1) == 0;
        return ok;
    }
    return false;
}

/* ---- templating ---- */
static char *wh_resolve(json_t *payload, const char *key);

/* PoP: wh_render_prompt @ plugins/platforms/feishu/adapter.py:_render_prompt */
static char *wh_render_prompt(const char *template, json_t *payload,
                               const char *event_type, const char *route_name) {
    if (!template || !*template) {
        char *raw = payload ? json_dumps(payload, 0) : strdup("{}");
        size_t need = (raw ? strlen(raw) : 2) + strlen(event_type ? event_type : "") +
                      strlen(route_name ? route_name : "") + 96;
        char *out = malloc(need);
        if (out) snprintf(out, need, "Webhook event '%s' on route '%s':\n\n```json\n%s\n```",
                          event_type ? event_type : "", route_name ? route_name : "", raw ? raw : "");
        free(raw);
        return out;
    }
    size_t tlen = strlen(template);
    char *out = malloc(tlen * 2 + 1);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = 0; i < tlen; i++) {
        if (template[i] == '{') {
            size_t j = i + 1;
            while (j < tlen && template[j] != '}') j++;
            if (j < tlen) {
                char key[256]; size_t kl = j - i - 1;
                if (kl < sizeof(key)) {
                    memcpy(key, template + i + 1, kl); key[kl] = '\0';
                    char *val = NULL;
                    if (strcmp(key, "__raw__") == 0 && payload) {
                        val = json_dumps(payload, 0);
                    } else if (strcmp(key, "event_type") == 0) {
                        val = strdup(event_type ? event_type : "");
                    } else {
                        val = wh_resolve(payload, key);
                    }
                    if (val) { size_t vl = strlen(val); memcpy(out + o, val, vl); o += vl; free(val); }
                    i = j; continue;
                }
            }
        }
        out[o++] = template[i];
    }
    out[o] = '\0';
    return out;
}

/* PoP: wh_render_delivery_extra @ plugins/platforms/feishu/adapter.py:_render_delivery_extra */
static json_t *wh_render_delivery_extra(json_t *extra, json_t *payload) {
    json_t *rendered = json_object();
    if (!rendered || !extra) return rendered;
    for (size_t i = 0; i < (size_t)json_array_size(extra); i++) {
        const char *k = json_object_get_key_at(extra, i);
        json_t *v = json_object_get_at(extra, i);
        if (v && json_is_string(v)) {
            char *s = wh_render_prompt(json_string_value(v), payload, "", "");
            json_set(rendered, k, json_string(s ? s : ""));
            free(s);
        } else {
            json_set(rendered, k, json_copy(v));
        }
    }
    return rendered;
}

/* PoP: DB @ plugins/platforms/feishu/adapter.py:_end_webhook_session */
/* Faithful port: resolve the per-delivery webhook session from g_gw by
 * chat_id and mark it ended in the session DB (first-writer-wins). Reuses the
 * real db_end_session port of SessionDB.end_session — no fake stub. */
static bool wh_end_webhook_session(const char *chat_id, const char *end_reason) {
    if (!chat_id || !*chat_id) return false;
    extern gateway_state_t g_gw;
    if (!g_gw.sessions) return false;
    hive_iter_t it;
    hive_iter_begin(g_gw.sessions, &it);
    gw_session_entry_t *s;
    while (hive_iter_next(g_gw.sessions, &it, NULL, (void **)&s)) {
        if (!s->in_use || !s->session_id[0]) continue;
        /* key is "platform:chat_id"; match the chat_id suffix. */
        const char *colon = strchr(s->key, ':');
        const char *sid = colon ? colon + 1 : s->key;
        if (strcmp(sid, chat_id) == 0) {
            return db_end_session(s->db, s->session_id, end_reason);
        }
    }
    return false;
}

/* ---- delivery dispatch ---- */
/* PoP: wh_direct_deliver @ plugins/platforms/feishu/adapter.py:_direct_deliver */
static bool wh_direct_deliver(const char *content, json_t *delivery) {
    if (!delivery) return false;
    const char *type = json_get_str(delivery, "deliver", "log");
    extern gateway_state_t g_gw;
    if (strcmp(type, "telegram") == 0) {
        const char *to = json_get_str(delivery, "chat_id", "");
        return telegram_send_message(g_gw.http, to, content, NULL, NULL, false, false, NULL);
    } else if (strcmp(type, "discord") == 0) {
        return discord_send_message(g_gw.http, content);
    } else if (strcmp(type, "slack") == 0) {
        return slack_send_message(g_gw.http, content);
    } else if (strcmp(type, "matrix") == 0) {
        return matrix_send_message(g_gw.http, content);
    } else if (strcmp(type, "mattermost") == 0) {
        return mattermost_send_message(g_gw.http, content);
    } else if (strcmp(type, "feishu") == 0) {
        return feishu_send_message(g_gw.http, content);
    } else if (strcmp(type, "whatsapp") == 0) {
        const char *to = json_get_str(delivery, "to", "");
        return whatsapp_send_message(g_gw.http, to, content);
    } else if (strcmp(type, "email") == 0) {
        const char *to = json_get_str(delivery, "to", "");
        return email_send_message(g_gw.http, to, "Webhook notification", content);
    } else if (strcmp(type, "sms") == 0) {
        const char *to = json_get_str(delivery, "to", "");
        return sms_send_message(g_gw.http, to, content);
    }
    printf("[webhook:direct_deliver:%s] %s\n", type, content ? content : "");
    return true;
}

/* PoP: wh_deliver_github_comment @ plugins/platforms/feishu/adapter.py:_deliver_github_comment */
static bool wh_deliver_github_comment(const char *content, json_t *delivery) {
    extern gateway_state_t g_gw;
    const char *repo = json_get_str(delivery, "repo", "");
    const char *pr   = json_get_str(delivery, "pull_request", "");
    if (!*repo || !*pr) { printf("[webhook:github_comment] missing repo/pr\n"); return false; }
    char url[1024];
    snprintf(url, sizeof(url), "https://api.github.com/repos/%s/issues/%s/comments", repo, pr);
    http_resp_t *r = http_request_json(g_gw.http, HTTP_POST, url, content);
    bool ok = r && r->status >= 200 && r->status < 300;
    if (r) http_resp_free(r);
    return ok;
}

/* PoP: wh_deliver_cross_platform @ plugins/platforms/feishu/adapter.py:_deliver_cross_platform */
static bool wh_deliver_cross_platform(const char *content, json_t *delivery) {
    json_t *targets = json_obj_get(delivery, "targets");
    if (targets && json_is_array(targets)) {
        bool any = true;
        for (size_t i = 0; i < json_array_size(targets); i++) {
            json_t *t = json_array_get(targets, i);
            if (json_is_object(t) && !wh_direct_deliver(content, t)) any = false;
        }
        return any;
    }
    return wh_direct_deliver(content, delivery);
}

/* wh_resolve: walk dot-notation segments through a json_t payload. */
static char *wh_resolve(json_t *payload, const char *key) {
    if (!payload || !key) return NULL;
    json_t *cur = payload;
    char seg[128]; size_t sl = 0;
    for (size_t k = 0; k <= strlen(key); k++) {
        if (k < strlen(key) && key[k] == '.') {
            if (sl) {
                seg[sl] = '\0';
                if (cur && json_is_object(cur)) cur = json_obj_get(cur, seg);
                sl = 0;
            }
        }
        if (sl < sizeof(seg) && k < strlen(key)) { seg[sl++] = key[k]; }
    }
    if (sl) { seg[sl] = '\0'; if (cur && json_is_object(cur)) cur = json_obj_get(cur, seg); }
    if (!cur || !json_is_object(cur)) return NULL;
    if (json_is_string(cur)) return strdup(cur->str_val);
    if (json_is_number(cur)) { char b[32]; snprintf(b, sizeof(b), "%g", cur->num_val); return strdup(b); }
    return NULL;
}

/* ─── Autonomous-lane silence + profile routing checks ───────────────── */

/* Shared autonomous-lane silence matcher (also used by cron).
 * Treats a "[SILENT]" marker on its own first or last line as silence while
 * still delivering prose that merely mentions the marker mid-sentence. */
static bool wh_is_autonomous_silence_response(const char *content) {
    if (!content || !*content) return true;  /* empty = silence */
    char *buf = strdup(content);
    char *p = buf;
    /* Find first non-empty line */
    while (*p == '\n') p++;
    char *first_nl = strchr(p, '\n');
    bool first_line_silent = false;
    if (first_nl) {
        char *end = first_nl;
        while (end > p && (end[-1] == '\r' || end[-1] == ' ')) end--;
        *end = '\0';
    }
    if (strcmp(p, "[SILENT]") == 0) first_line_silent = true;

    /* Last non-empty line */
    char *last = buf + strlen(buf);
    while (last > buf && (*last == '\0' || last[-1] == '\n' || last[-1] == '\r' ||
                           last[-1] == ' ' || last[-1] == '\t')) last--;
    char *last_nl = last;
    while (last_nl > buf && *last_nl != '\n') last_nl--;
    if (*last_nl == '\n') last_nl++;
    bool last_line_silent = (strcmp(last_nl, "[SILENT]") == 0);
    free(buf);
    return first_line_silent || last_line_silent;
}

/* PoP: wh_is_webhook_silence_response @ plugins/platforms/feishu/adapter.py:_is_webhook_silence_response */
bool wh_is_webhook_silence_response(const char *content) {
    return wh_is_autonomous_silence_response(content);
}

/* PoP: string @ plugins/platforms/feishu/adapter.py:_route_allows_profile */
/* Return whether a route is bound to the URL-selected profile.
 * route_config_json = serialized {"profile": "..."} (or {} for default).
 * request_profile = the profile string (or NULL for default).
 * Omitting profile keeps a route on "default". An explicit null/blank/
 * non-string value fails closed (returns false). */
bool wh_route_allows_profile(const char *route_config_json, const char *request_profile) {
    const char *configured = NULL;
    bool has_profile = false;
    if (route_config_json && *route_config_json) {
        json_t *cfg = json_parse(route_config_json, NULL);
        if (cfg && json_is_object(cfg)) {
            json_t *prof = json_object_get(cfg, "profile");
            if (prof) {
                has_profile = true;
                if (json_is_string(prof)) configured = prof->str_val;
            }
        }
        if (cfg) json_free(cfg);
    }
    if (!has_profile) configured = "default";
    if (!configured || !*configured) return false;
    const char *effective = (request_profile && *request_profile) ? request_profile : "default";
    return strcmp(configured, effective) == 0;
}

/* PoP: whk_is_loopback_host_json @ gateway/platforms/webhook.py:_is_loopback_host */
/* fx = {"host": str|null} */
bool whk_is_loopback_host_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "host") : NULL;
    const char *host = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : NULL;
    if (!host || !*host) return false;
    const char *q = host;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    char low[300];
    size_t pos = 0;
    for (size_t i = 0; i < len && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)q[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    return strcmp(low, "127.0.0.1") == 0 || strcmp(low, "localhost") == 0 ||
           strcmp(low, "ip6-localhost") == 0 || strcmp(low, "::1") == 0 ||
           strcmp(low, "ip6-loopback") == 0;
}
