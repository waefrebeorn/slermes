/*
 * slermes_state_search.c — organization twin of slermes_state_search.py.
 *
 * Session search (FTS5 + CJK + LIKE-fallback routing) and FTS rebuild
 * lifecycle. The core implementations were ported BEFORE the Python module
 * split, living in slermes_state_ports.c / slermes_state_open.c /
 * slermes_state_messages.c credited to slermes_state.py. This module re-exports
 * them under their search-module names for new callers
 * (extend-don't-duplicate: implementations stay where they are).
 */

#include "slermes_json.h"
#include <stddef.h>

/* Implementations live in slermes_state_ports.c */
extern char *slermes_state_search_messages(void *db, const char *query);
extern char *slermes_state_search_messages_impl(void *db, const char *query);
extern char *slermes_state_sanitize_fts5_query(const char *query);

/* PoP: hs_search_messages @ slermes_state_search.py:search_messages */
char *hs_search_messages(void *db, const char *query) {
    return slermes_state_search_messages(db, query);
}

/* PoP: hs_search_messages_impl @ persistence/sqlite/conversation/_store/search.py:_search_messages_impl */
char *hs_search_messages_impl(void *db, const char *query) {
    return slermes_state_search_messages_impl(db, query);
}

/*
 * Sanitize user input into a safe FTS5 query string. Ported alongside the
 * PoP: hs_search_sanitize_fts5_query @ slermes_state_search.py:_sanitize_fts5_query
 */
extern char *hs_sanitize_fts5_query(const char *raw);
char *hs_search_sanitize_fts5_query(const char *raw) {
    return slermes_state_sanitize_fts5_query(raw);
}

/* PoP: hs_search_contains_cjk @ persistence/sqlite/conversation/_store/search.py:_contains_cjk */
int hs_search_contains_cjk(const char *s) {
    if (!s) return 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        /* CJK Unified Ideographs + common extensions (3-byte UTF-8 ranges) */
        unsigned c = *p;
        if (c >= 0xE0) {
            /* decode 3-byte codepoint roughly */
            unsigned cp = 0;
            if ((c & 0xF0) == 0xE0 && p[1] && p[2]) {
                cp = ((c & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
                if ((cp >= 0x4E00 && cp <= 0x9FFF) ||   /* CJK Unified */
                    (cp >= 0x3400 && cp <= 0x4DBF) ||   /* Extension A */
                    (cp >= 0xF900 && cp <= 0xFAFF))     /* Compatibility */
                    return 1;
                p += 2;
            }
        }
    }
    return 0;
}
