/*
 * ssl_guard.c — Preventive SSL CA certificate checks for Slermes C.
 * AG40: Port of Python agent/ssl_guard.py
 *
 * Catches broken CA bundle paths before OpenSSL/curl turns them into
 * opaque "No such file or directory" failures.
 */

#include "ssl_guard.h"
#include "slermes_core_types.h"
#include "slermes_error.h"
#include "slermes_logger.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

/* In-tree TLS: anchors parsed from an explicit bundle, and whether a system store can be read. */
extern int sler_ssl_ctx_anchor_count(const void *ctx);
extern size_t sler_ca_load_system_roots(void *out, size_t max, void **owner);

/* Environment variables that may point to CA bundles */
static const char *const CA_BUNDLE_ENV_VARS[] = {
    "SLERMES_CA_BUNDLE",
    "SSL_CERT_FILE",
    "REQUESTS_CA_BUNDLE",
    "CURL_CA_BUNDLE",
    NULL
};

/* Values that mean "skip SSL guard" */
static const char *const SKIP_VALUES[] = {
    "1", "true", "yes", "on",
    NULL
};

/* ================================================================
 *  Internal helpers
 * ================================================================ */

static bool str_in_array(const char *needle, const char *const *haystack)
{
    if (!needle) return false;
    for (int i = 0; haystack[i]; i++) {
        if (strcasecmp(needle, haystack[i]) == 0)
            return true;
    }
    return false;
}

/* PoP: ssl_guard_skip_enabled @ agent/ssl_guard.py:_skip_ssl_guard_enabled */
/* Port of Python agent/ssl_guard.py:_skip_ssl_guard_enabled(). */
bool ssl_guard_skip_enabled(void)
{
    const char *val = getenv("SLERMES_SKIP_SSL_GUARD");
    if (!val) return false;
    return str_in_array(val, SKIP_VALUES);
}

/* AG26: Port of Python agent/ssl_guard.py:_repair_hint() */
static const char *ssl_repair_hint(void)
{
    /* Return a human-readable hint for fixing SSL CA bundle issues.
     * Python's _repair_hint() returns a static string; C does the same. */
    return "Repair: ensure certifi is installed and CA bundle env vars point to valid files";
}

/* AG26: Port of Python agent/ssl_guard.py:_ssl_err() */
/* PoP: ssl_err @ slermes_cli/pets.py:_err */
static slermes_error_t ssl_err(slermes_error_code_t code, const char *message)
{
    slermes_error_t e = {0};
    e.code = code;
    char full_msg[1024];
    snprintf(full_msg, sizeof(full_msg), "%s\n%s", message, ssl_repair_hint());
    size_t len = strlen(full_msg);
    if (len >= sizeof(e.message)) len = sizeof(e.message) - 1;
    memcpy(e.message, full_msg, len);
    e.message[len] = '\0';
    return e;
}

/* PoP: validate_bundle_path @ agent/ssl_guard.py:_validate_bundle_path */
/* Port of Python agent/ssl_guard.py:_validate_bundle_path(). */
static slermes_error_t validate_bundle_path(const char *label, const char *value, bool require_substantial)
{
    struct stat st;

    if (!value || !*value)
        return ssl_err(SLERMES_ERR_CONFIG, "Empty CA bundle path");

    if (stat(value, &st) != 0)
        return ssl_err(SLERMES_ERR_FILE_NOT_FOUND, label);

    if (!S_ISREG(st.st_mode))
        return ssl_err(SLERMES_ERR_INVALID_FORMAT, label);

    if (require_substantial && st.st_size < 1024)
        return ssl_err(SLERMES_ERR_INVALID_FORMAT, label);

    /* Try to load with OpenSSL */
    SSL_CTX *ctx = SSL_CTX_new(SSLv23_client_method());
    if (!ctx)
        return ssl_err(SLERMES_ERR_RUNTIME, "Failed to create SSL context");

    if (SSL_CTX_load_verify_locations(ctx, value, NULL) != 1) {
        SSL_CTX_free(ctx);
        return ssl_err(SLERMES_ERR_INVALID_FORMAT, label);
    }

    /* Check if any certs were loaded */
    STACK_OF(X509_NAME) *certs = SSL_CTX_get_client_CA_list(ctx);
    /* Did the bundle actually yield certificates? A client-CA list stays empty on this side,
     * so the honest question is how many anchors were parsed. */
    if (sler_ssl_ctx_anchor_count(ctx) <= 0) {
        SSL_CTX_free(ctx);
        return ssl_err(SLERMES_ERR_CONFIG, label);
    }

    SSL_CTX_free(ctx);
    return (slermes_error_t){SLERMES_OK, {0}, {0}};
}

/* ================================================================
 *  Public API
 * ================================================================ */

/* PoP: verify_ca_bundle @ agent/ssl_guard.py:verify_ca_bundle */
/* Port of Python agent/ssl_guard.py:verify_ca_bundle(). */
slermes_error_t verify_ca_bundle(void)
{
    if (ssl_guard_skip_enabled()) {
        slermes_log(LOG_DEBUG, "ssl_guard", "SSL CA bundle guard skipped via SLERMES_SKIP_SSL_GUARD");
        return (slermes_error_t){SLERMES_OK, {0}, {0}};
    }

    /* Check explicit CA bundle environment variables */
    for (int i = 0; CA_BUNDLE_ENV_VARS[i]; i++) {
        const char *value = getenv(CA_BUNDLE_ENV_VARS[i]);
        if (value) {
            slermes_error_t err = validate_bundle_path(CA_BUNDLE_ENV_VARS[i], value, false);
            if (err.code != SLERMES_OK)
                return err;
        }
    }

    /* Check certifi's bundled cacert.pem */
    /* In C, we rely on OpenSSL's default paths, but we can try to find certifi equivalent */
    /* For now, use OpenSSL's default cert store */
    SSL_CTX *ctx = SSL_CTX_new(SSLv23_client_method());
    if (!ctx)
        return ssl_err(SLERMES_ERR_RUNTIME, "Failed to create SSL context for certifi check");

    /* The default paths are searched lazily by the handshake, so ask the platform question
     * directly: can a trust store be read at all? Without one every request fails. */
    SSL_CTX_set_default_verify_paths(ctx);

    {
        struct { const unsigned char *der; size_t len; } roots[4];
        void *owner = NULL;
        size_t n = sler_ca_load_system_roots(roots, 4, &owner);
        free(owner);
        SSL_CTX_free(ctx);
        if (n == 0)
            return ssl_err(SLERMES_ERR_CONFIG, "System CA bundle did not load any certificates");
        return (slermes_error_t){SLERMES_OK, {0}, {0}};
    }

    SSL_CTX_free(ctx);
    return (slermes_error_t){SLERMES_OK, {0}, {0}};
}

/* PoP: verify_ca_bundle_with_fallback @ agent/ssl_guard.py:verify_ca_bundle_with_fallback */
/* Port of Python agent/ssl_guard.py:verify_ca_bundle_with_fallback(). */
slermes_error_t verify_ca_bundle_with_fallback(void)
{
    /* Python's verify_ca_bundle_with_fallback() tries the primary bundle first,
     * then falls back to a secondary source. In C, we enforce the check directly
     * without a separate fallback path — delegate to verify_ca_bundle(). */
    return verify_ca_bundle();
}