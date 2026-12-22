#ifndef SLERMES_BINARY_H
#define SLERMES_BINARY_H

/*
 * binary.h — Binary file extension detection for Slermes C.
 * Port of Python tools/binary_extensions.py.
 *
 * Checks if a file path has a binary (non-text) extension.
 * Used to skip binary files for text-based operations.
 */

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/* Port of Python tools/binary_extensions.py:has_binary_extension(). */
/**
 * Check if a file path has a binary extension.
 * Pure string check — no I/O.
 *
 * @param path  File path to check (full path or just filename).
 * @return true if the path ends with a recognized binary extension.
 */
bool has_binary_extension(const char *path);

/* PoP: tools_binary_extensions_has_opaque_document_extension @ tools/binary_extensions.py:has_opaque_document_extension */
bool has_opaque_document_extension(const char *path);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_BINARY_H */
