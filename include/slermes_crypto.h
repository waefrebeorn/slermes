/**
 * @defgroup slermes_crypto Cryptography
 * @brief Cryptographic utilities.
 *
 *
Base64 encoding/decoding, SHA-256 hashing, HMAC-SHA256
signing. Lightweight wrappers around OpenSSL EVP API.
 *
 * @{
 */
#ifndef SLERMES_CRYPTO_H
#define SLERMES_CRYPTO_H

/*
 * slermes_crypto.h — Delegate wrapper for libcrypto.
 *
 * Includes the canonical lib/libcrypto/crypto.h declarations.
 * No shim/rename layer — the lib header IS the source of truth.
 */

#include "../lib/libcrypto/crypto.h"

/** @} */ /* end of slermes_crypto group */
#endif /* SLERMES_CRYPTO_H */
