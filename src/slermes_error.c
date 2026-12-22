/*
 * slermes_error.c — Typed error system implementation.
 *
 * K01-K05: Error code names, formatting, and utilities.
 */

/* PoP: error handling (C infrastructure) */

#include "slermes_error.h"
#include <string.h>
#include <stdio.h>

const char *slermes_error_name(slermes_error_code_t code) {
    switch (code) {
        case SLERMES_OK:               return "OK";
        case SLERMES_ERR_VALUE:        return "ValueError";
        case SLERMES_ERR_OUT_OF_RANGE: return "OutOfRangeError";
        case SLERMES_ERR_INVALID_CONFIG: return "InvalidConfigError";
        case SLERMES_ERR_TYPE:         return "TypeError";
        case SLERMES_ERR_UNEXPECTED_TYPE: return "UnexpectedTypeError";
        case SLERMES_ERR_RUNTIME:      return "RuntimeError";
        case SLERMES_ERR_NOT_FOUND:    return "NotFoundError";
        case SLERMES_ERR_ALREADY_EXISTS: return "AlreadyExistsError";
        case SLERMES_ERR_NOT_IMPLEMENTED: return "NotImplementedError";
        case SLERMES_ERR_BUSY:         return "BusyError";
        case SLERMES_ERR_IO:           return "IOError";
        case SLERMES_ERR_FILE_NOT_FOUND: return "FileNotFoundError";
        case SLERMES_ERR_PERMISSION:   return "PermissionError";
        case SLERMES_ERR_DISK_FULL:    return "DiskFullError";
        case SLERMES_ERR_TIMEOUT:      return "TimeoutError";
        case SLERMES_ERR_NETWORK_TIMEOUT: return "NetworkTimeoutError";
        case SLERMES_ERR_LLM_TIMEOUT:  return "LLMTimeoutError";
        case SLERMES_ERR_CONFIG:       return "ConfigError";
        case SLERMES_ERR_MISSING_KEY:  return "MissingKeyError";
        case SLERMES_ERR_CONNECTION:   return "ConnectionError";
        case SLERMES_ERR_CONN_REFUSED: return "ConnectionRefusedError";
        case SLERMES_ERR_CONN_RESET:   return "ConnectionResetError";
        case SLERMES_ERR_AUTH:         return "AuthenticationError";
        case SLERMES_ERR_INVALID_KEY:  return "InvalidKeyError";
        case SLERMES_ERR_EXPIRED_KEY:  return "ExpiredKeyError";
        case SLERMES_ERR_FORBIDDEN:    return "ForbiddenError";
        case SLERMES_ERR_RATE_LIMITED: return "RateLimitedError";
        case SLERMES_ERR_VALIDATION:   return "ValidationError";
        case SLERMES_ERR_INVALID_FORMAT: return "InvalidFormatError";
        case SLERMES_ERR_QUOTA:        return "QuotaError";
        case SLERMES_ERR_QUOTA_TOKENS: return "TokenQuotaError";
        case SLERMES_ERR_QUOTA_REQUESTS: return "RequestQuotaError";
        case SLERMES_ERR_MODEL:        return "ModelError";
        case SLERMES_ERR_MODEL_UNAVAIL: return "ModelUnavailableError";
        case SLERMES_ERR_CONTEXT_LEN:  return "ContextLengthError";
        case SLERMES_ERR_TOOL:         return "ToolError";
        case SLERMES_ERR_TOOL_NOT_FOUND: return "ToolNotFoundError";
        case SLERMES_ERR_TOOL_TIMEOUT: return "ToolTimeoutError";
        case SLERMES_ERR_PLUGIN:       return "PluginError";
        case SLERMES_ERR_PLUGIN_LOAD:  return "PluginLoadError";
        case SLERMES_ERR_PLUGIN_INIT:  return "PluginInitError";
        case SLERMES_ERR_GATEWAY:      return "GatewayError";
        case SLERMES_ERR_GATEWAY_SEND: return "GatewaySendError";
        case SLERMES_ERR_PLATFORM:     return "PlatformError";
        case SLERMES_ERR_SESSION:      return "SessionError";
        case SLERMES_ERR_SESSION_LOST: return "SessionLostError";
        case SLERMES_ERR_SERIALIZE:    return "SerializationError";
        case SLERMES_ERR_DESERIALIZE:  return "DeserializationError";
        case SLERMES_ERR_ENCODE:       return "EncodingError";
        case SLERMES_ERR_INTERNAL:     return "InternalError";
        case SLERMES_ERR_ASSERTION:    return "AssertionError";
        case SLERMES_ERR_MEMORY:       return "MemoryError";
        case SLERMES_ERR_ABORT:        return "AbortError";
        case SLERMES_ERR_CANCELLED:    return "CancelledError";
        case SLERMES_ERR_INTERRUPTED:  return "InterruptedError";
        case SLERMES_ERR_STREAM:       return "StreamError";
        case SLERMES_ERR_PIPE:         return "PipeError";
        case SLERMES_ERR_PROTOCOL:     return "ProtocolError";
        /* K21: domain errors — Port of Python agent/errors.py */
        case SLERMES_ERR_SSL_CONFIG:   return "SSLConfigurationError";
        case SLERMES_ERR_EMPTY_STREAM: return "EmptyStreamError";
        case SLERMES_ERR_MOA_PRESET_NOT_FOUND: return "MoAPresetNotFoundError";
        case SLERMES_ERR_INVALID_PROVIDER_RESPONSE: return "InvalidProviderResponseError";
        default:                      return "UnknownError";
    }
}

void slermes_error_format(const slermes_error_t *e, char *buf, size_t buf_size) {
    if (!e || !buf || buf_size == 0) return;
    if (e->code == SLERMES_OK) {
        snprintf(buf, buf_size, "OK");
        return;
    }
    if (e->context[0])
        snprintf(buf, buf_size, "[%s] %s: %s", slermes_error_name(e->code), e->context, e->message);
    else
        snprintf(buf, buf_size, "%s: %s", slermes_error_name(e->code), e->message);
}
