/*
 * slermes_error.h — Typed error system for Slermes C.
 *
 * K01-K05: Structured error types with code, message, and context.
 * Replaces bare "return NULL" / "fprintf(stderr, ...)" patterns.
 */
/**
 * @defgroup slermes_error Error Types
 * @brief Typed error system (K01-K05).
 *
 *
ValueError, TypeError, RuntimeError, OSError,
TimeoutError with structured error info.
 *
 * @{
 */
#ifndef SLERMES_ERROR_H
#define SLERMES_ERROR_H

#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================
 *  Error Codes (K01-K05)
 * ================================================================ */
typedef enum {
    SLERMES_OK = 0,

    /* K01: Value errors — invalid arguments, config values */
    SLERMES_ERR_VALUE,           /* General invalid argument */
    SLERMES_ERR_OUT_OF_RANGE,    /* Value outside acceptable range */
    SLERMES_ERR_INVALID_CONFIG,  /* Config validation failure */

    /* K02: Type errors — type mismatches */
    SLERMES_ERR_TYPE,            /* General type mismatch */
    SLERMES_ERR_UNEXPECTED_TYPE, /* Expected different JSON/YAML type */

    /* K03: Runtime errors */
    SLERMES_ERR_RUNTIME,         /* General runtime failure */
    SLERMES_ERR_NOT_FOUND,       /* Resource/session/entity not found */
    SLERMES_ERR_ALREADY_EXISTS,  /* Duplicate creation */
    SLERMES_ERR_NOT_IMPLEMENTED, /* Stub/unimplemented feature */
    SLERMES_ERR_BUSY,            /* Resource in use */

    /* K04: I/O errors */
    SLERMES_ERR_IO,              /* General I/O failure */
    SLERMES_ERR_FILE_NOT_FOUND,  /* File does not exist */
    SLERMES_ERR_PERMISSION,      /* Permission denied */
    SLERMES_ERR_DISK_FULL,       /* No space left */

    /* K05: Timeout errors */
    SLERMES_ERR_TIMEOUT,         /* General timeout */
    SLERMES_ERR_NETWORK_TIMEOUT, /* Network request timed out */
    SLERMES_ERR_LLM_TIMEOUT,     /* LLM response timed out */

    /* K06: Configuration errors */
    SLERMES_ERR_CONFIG,          /* General configuration error */
    SLERMES_ERR_MISSING_KEY,     /* Required config key missing */

    /* K07: Connection errors */
    SLERMES_ERR_CONNECTION,      /* General connection failure */
    SLERMES_ERR_CONN_REFUSED,    /* Connection refused */
    SLERMES_ERR_CONN_RESET,      /* Connection reset */

    /* K08: Authentication errors */
    SLERMES_ERR_AUTH,            /* General authentication failure */
    SLERMES_ERR_INVALID_KEY,     /* Invalid API key */
    SLERMES_ERR_EXPIRED_KEY,     /* Expired API key */

    /* K09: Authorization errors */
    SLERMES_ERR_FORBIDDEN,       /* Permission denied */
    SLERMES_ERR_RATE_LIMITED,    /* Rate limited / quota exceeded */

    /* K10: Validation errors */
    SLERMES_ERR_VALIDATION,      /* General validation failure */
    SLERMES_ERR_INVALID_FORMAT,  /* Invalid data format */

    /* K11: Quota errors */
    SLERMES_ERR_QUOTA,           /* General quota exceeded */
    SLERMES_ERR_QUOTA_TOKENS,    /* Token quota exhausted */
    SLERMES_ERR_QUOTA_REQUESTS,  /* Request quota exhausted */

    /* K12: Model errors */
    SLERMES_ERR_MODEL,           /* General model error */
    SLERMES_ERR_MODEL_UNAVAIL,   /* Model unavailable */
    SLERMES_ERR_CONTEXT_LEN,     /* Context length exceeded */

    /* K13: Tool errors */
    SLERMES_ERR_TOOL,            /* General tool error */
    SLERMES_ERR_TOOL_NOT_FOUND,  /* Tool not registered */
    SLERMES_ERR_TOOL_TIMEOUT,    /* Tool execution timed out */

    /* K14: Plugin errors */
    SLERMES_ERR_PLUGIN,          /* General plugin error */
    SLERMES_ERR_PLUGIN_LOAD,     /* Plugin load failure */
    SLERMES_ERR_PLUGIN_INIT,     /* Plugin init failure */

    /* K15: Gateway errors */
    SLERMES_ERR_GATEWAY,         /* General gateway error */
    SLERMES_ERR_GATEWAY_SEND,    /* Gateway send failure */
    SLERMES_ERR_PLATFORM,        /* Platform-specific error */

    /* K16: Session errors */
    SLERMES_ERR_SESSION,         /* General session error */
    SLERMES_ERR_SESSION_LOST,    /* Session not found / expired */

    /* K17: Serialization errors */
    SLERMES_ERR_SERIALIZE,       /* General serialization error */
    SLERMES_ERR_DESERIALIZE,     /* Deserialization failure */
    SLERMES_ERR_ENCODE,          /* Encoding failure */

    /* K18: Internal errors */
    SLERMES_ERR_INTERNAL,        /* General internal error */
    SLERMES_ERR_ASSERTION,       /* Internal assertion failure */
    SLERMES_ERR_MEMORY,          /* Memory allocation failure */

    /* K19: Abort errors */
    SLERMES_ERR_ABORT,           /* General abort */
    SLERMES_ERR_CANCELLED,       /* Operation cancelled */
    SLERMES_ERR_INTERRUPTED,     /* Interrupted by user */

    /* K20: I/O extended */
    SLERMES_ERR_STREAM,          /* Stream error */
    SLERMES_ERR_PIPE,            /* Pipe error */
    SLERMES_ERR_PROTOCOL,        /* Protocol violation */

    /* K21: Domain errors — port of Python agent/errors.py */
    SLERMES_ERR_SSL_CONFIG,      /* SSLConfigurationError */
    SLERMES_ERR_EMPTY_STREAM,    /* EmptyStreamError */
    SLERMES_ERR_MOA_PRESET_NOT_FOUND, /* MoAPresetNotFoundError */
    SLERMES_ERR_INVALID_PROVIDER_RESPONSE, /* InvalidProviderResponseError: agent/errors.py:9, and
                                           * already named by error_classifier_flow, but the code was
                                           * never added here, so the harness could not emit it */
} slermes_error_code_t;

/* Human-readable error code names */
const char *slermes_error_name(slermes_error_code_t code);

/* ================================================================
 *  Error Result (K01-K05)
 * ================================================================ */
typedef struct {
    slermes_error_code_t code;  /* Error code */
    char message[1024];        /* Human-readable error description */
    char context[256];         /* Context: function name, file:line, or tag */
} slermes_error_t;

/* Create a simple error */
static inline slermes_error_t slermes_error(slermes_error_code_t code, const char *msg) {
    slermes_error_t e = {code, {0}, {0}};
    if (msg) {
        size_t len = strlen(msg);
        if (len >= sizeof(e.message)) len = sizeof(e.message) - 1;
        memcpy(e.message, msg, len);
        e.message[len] = '\0';
    }
    return e;
}

/* Create an error with context tag */
static inline slermes_error_t slermes_error_ctx(slermes_error_code_t code, const char *msg, const char *ctx) {
    slermes_error_t e = slermes_error(code, msg);
    if (ctx) {
        size_t len = strlen(ctx);
        if (len >= sizeof(e.context)) len = sizeof(e.context) - 1;
        memcpy(e.context, ctx, len);
        e.context[len] = '\0';
    }
    return e;
}

/* Check if error indicates success */
static inline bool slermes_ok(slermes_error_t e) { return e.code == SLERMES_OK; }

/* Check if error indicates failure */
static inline bool slermes_failed(slermes_error_t e) { return e.code != SLERMES_OK; }

/* Format error as string (truncated to buf) */
void slermes_error_format(const slermes_error_t *e, char *buf, size_t buf_size);

/* ================================================================
 *  Domain error constructors — Port of Python agent/errors.py
 * ================================================================
 * Python defines three domain exception classes used by callers such as
 * agent/ssl_guard.py (_ssl_err -> SSLConfigurationError),
 * agent/chat_completion_helpers.py (EmptyStreamError), and
 * agent/error_classifier.py (MoAPresetNotFoundError). They are faithful
 * aliases onto the canonical slermes_error_t system — reuse, not duplication.
 */
static inline slermes_error_t slermes_error_ssl_config(const char *msg) {
    return slermes_error(SLERMES_ERR_SSL_CONFIG, msg);
}
static inline slermes_error_t slermes_error_empty_stream(const char *msg) {
    return slermes_error(SLERMES_ERR_EMPTY_STREAM, msg);
}
static inline slermes_error_t slermes_error_moa_preset_not_found(const char *msg) {
    return slermes_error(SLERMES_ERR_MOA_PRESET_NOT_FOUND, msg);
}

#ifdef __cplusplus
}
#endif

/** @} */ /* end of slermes_error group */
#endif /* SLERMES_ERROR_H */
