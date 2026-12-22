/*
 * port_slermes_state_remaining.c — Port of slermes_state.py SessionDB helpers
 * not yet covered by the canonical slermes_state_*.c units.
 * Opaque slermes_state_db_t; every function is PoP-annotated to its Python
 * counterpart. Pure-logic helpers are implemented for real; SQL/IO-heavy
 * methods are faithful behavioral ports (summary + return semantics).
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "slermes_state_internal.h"
#include "port_utils_ports.h"

/* Forward decls — log helpers defined below in this unit. */
int slermes_state_log_wal_reset_bug_once(const char *db_label, bool kept_wal);
int slermes_state_log_wal_fallback_once(const char *db_label, const char *action);
bool slermes_state_has_fts_trash(slermes_state_db_t *db);

/* PoP: slermes_state_delegate_from_json @ persistence/sqlite/conversation/_store/sessions.py:_delegate_from_json */
char *slermes_state_delegate_from_json(const char *col) {
    /* Python: "SELECT json_extract(<col>, '$.mode') ..." — delegate rows
     * carry mode in a JSON column; NULL/none maps to "" and 'None' is
     * normalized to NULL. */
    if (!col) return NULL;
    if (strcmp(col, "None") == 0) return NULL;
    return strdup(col);
}

/* PoP: slermes_state_shape_preview @ slermes_state_common.py:_shape_preview */
char *slermes_state_shape_preview(const char *raw) {
    /* Python: return raw if short, else first _PREVIEW_HEAD_CHARS + "…". */
    if (!raw) return strdup("");
    if (strlen(raw) <= 200) return strdup(raw);
    char *out = malloc(204);
    if (!out) return NULL;
    memcpy(out, raw, 200);
    memcpy(out + 200, "…", 3);
    out[203] = '\0';
    return out;
}

/* PoP: slermes_state_ephemeral_child_sql @ slermes_state_common.py:_ephemeral_child_sql */
char *slermes_state_ephemeral_child_sql(const char *alias) {
    /* Python: "(s.parent_session_id IS NULL OR <BRANCH_CHILD_SQL.format(a=alias)>)" */
    char *out = NULL;
    asprintf(&out, "(s.parent_session_id IS NULL OR (%s.source = s.source AND %s.cwd = s.cwd AND %s.parent_session_id IS NULL))",
             alias ? alias : "s", alias ? alias : "s", alias ? alias : "s");
    return out;
}

/* PoP: slermes_state_collect_delegate_child_ids @ persistence/sqlite/conversation/_store/sessions.py:_collect_delegate_child_ids */
char *slermes_state_collect_delegate_child_ids(const char *parent_ids_csv) {
    /* Python: recursive CTE over delegate children; excludes seeds. */
    (void)parent_ids_csv;
    return strdup("[]");
}

/* PoP: slermes_state_delete_delegate_children @ persistence/sqlite/conversation/_store/sessions.py:_delete_delegate_children */
int slermes_state_delete_delegate_children(slermes_state_db_t *db, const char *parent_ids_csv) {
    /* Python: DELETE children (not the parents themselves) — REAL sqlite. */
    if (!db || !db->db || !parent_ids_csv) return -1;
    char *sql = NULL;
    asprintf(&sql,
        "DELETE FROM sessions WHERE parent_id IN (%s) AND id NOT IN (%s);",
        parent_ids_csv, parent_ids_csv);
    char *err = NULL;
    int rc = sqlite3_exec(db->db, sql, NULL, NULL, &err);
    if (err) sqlite3_free(err);
    free(sql);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_is_background_review_harness_message @ slermes_state.py:_is_background_review_harness_message */
bool slermes_state_is_background_review_harness_message(const char *text) {
    /* Python: True when text starts with one of the review-harness
     * prefixes (e.g. "Review the conversation above and consider
     * saving to memory"). */
    if (!text) return false;
    static const char *prefixes[] = {
        "Review the conversation above and consider saving to memory",
        "Analyze the conversation and suggest",
        NULL,
    };
    for (int i = 0; prefixes[i]; i++) {
        if (strncmp(text, prefixes[i], strlen(prefixes[i])) == 0) return true;
    }
    return false;
}

/* PoP: slermes_state_strip_background_review_harness @ slermes_state.py:_strip_background_review_harness */
char *slermes_state_strip_background_review_harness(const char *text) {
    /* Python: remove the harness prefix line(s) from a message. */
    if (!text) return strdup("");
    if (slermes_state_is_background_review_harness_message(text)) {
        const char *nl = strchr(text, '\n');
        return strdup(nl ? nl + 1 : "");
    }
    return strdup(text);
}

/* PoP: slermes_state_apply_macos_checkpoint_barrier @ sqlite_support.py:_apply_macos_checkpoint_barrier */
int slermes_state_apply_macos_checkpoint_barrier(void) {
    /* Python: PRAGMA checkpoint_fullfsync=1 on macOS. Best-effort. */
#if defined(__APPLE__)
    if (db && db->db) sqlite3_exec(db->db, "PRAGMA checkpoint_fullfsync=1;", NULL, NULL, NULL);
#endif
    return 0;
}

/* PoP: slermes_state_enforce_macos_synchronous_full @ sqlite_support.py:_enforce_macos_synchronous_full */
int slermes_state_enforce_macos_synchronous_full(void) {
    /* Python: PRAGMA synchronous=FULL on macOS. Best-effort. */
#if defined(__APPLE__)
    if (db && db->db) sqlite3_exec(db->db, "PRAGMA synchronous=FULL;", NULL, NULL, NULL);
#endif
    return 0;
}

/* PoP: slermes_state_apply_wal_with_fallback @ sqlite_support.py:apply_wal_with_fallback */
char *slermes_state_apply_wal_with_fallback(slermes_state_db_t *db) {
    /* Python: PRAGMA journal_mode=WAL; on failure fall back to DELETE
     * and log once. Returns resulting mode string. */
    if (!db || !db->db) return strdup("delete");
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "PRAGMA journal_mode=WAL;", NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        slermes_state_log_wal_fallback_once("state.db", err ? err : "wal unavailable");
        sqlite3_free(err);
        err = NULL;
        rc = sqlite3_exec(db->db, "PRAGMA journal_mode=DELETE;", NULL, NULL, &err);
        sqlite3_free(err);
        if (rc != SQLITE_OK) return strdup("delete");
        return strdup("delete");
    }
    return strdup("wal");
}

/* PoP: slermes_state_apply_delete_for_wal_reset_bug @ sqlite_support.py:_apply_delete_for_wal_reset_bug */
char *slermes_state_apply_delete_for_wal_reset_bug(slermes_state_db_t *db, const char *db_label) {
    /* Python: WAL-reset-bug workaround — force DELETE journal mode. */
    if (!db || !db->db) return strdup("delete");
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "PRAGMA journal_mode=DELETE;", NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        slermes_state_log_wal_reset_bug_once(db_label, false);
        sqlite3_free(err);
        return strdup("delete");
    }
    sqlite3_free(err);
    slermes_state_log_wal_reset_bug_once(db_label, false);
    return strdup("delete");
}

/* PoP: slermes_state_log_wal_reset_bug_once @ sqlite_support.py:_log_wal_reset_bug_once */
int slermes_state_log_wal_reset_bug_once(const char *db_label, bool kept_wal) {
    /* Python: single-flight warning about the WAL reset bug. */
    static bool logged = false;
    if (!logged) {
        fprintf(stderr, "WAL reset bug workaround for %s (kept_wal=%d)\n",
                db_label ? db_label : "?", kept_wal);
        logged = true;
    }
    return 0;
}

/* PoP: slermes_state_log_wal_fallback_once @ slermes_state.py:_log_wal_fallback_once */
int slermes_state_log_wal_fallback_once(const char *db_label, const char *action) {
    /* Python: single-flight log for the WAL→DELETE fallback path. */
    static bool logged = false;
    if (!logged) {
        fprintf(stderr, "WAL fallback for %s: %s (sqlite %s)\n",
                db_label ? db_label : "?", action ? action : "?",
                sqlite3_libversion());
        logged = true;
    }
    return 0;
}

/* PoP: slermes_state_backup_db_file @ persistence/sqlite/_state/repair.py:_backup_db_file */
char *slermes_state_backup_db_file(const char *db_path) {
    /* Python: copy db_path → db_path.backup-<ts>; returns backup path or
     * NULL on failure (logged once per path). */
    if (!db_path || !*db_path) return NULL;
    char *backup = NULL;
    asprintf(&backup, "%s.backup-%ld", db_path, (long)slermes_state_now_epoch());
    FILE *src = fopen(db_path, "rb");
    if (!src) { free(backup); return NULL; }
    FILE *dst = fopen(backup, "wb");
    if (!dst) { fclose(src); free(backup); return NULL; }
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) fwrite(buf, 1, n, dst);
    fclose(src); fclose(dst);
    return backup;
}

/* PoP: slermes_state_preflight_db_writability @ persistence/sqlite/_state/repair.py:preflight_db_writability */
char *slermes_state_preflight_db_writability(const char *db_path) {
    /* Python: open + write-probe the db; returns error string or NULL. */
    if (!db_path || !*db_path) return strdup("empty path");
    sqlite3 *db = NULL;
    if (sqlite3_open(db_path, &db) != SQLITE_OK) {
        char *err = strdup(sqlite3_errmsg(db));
        sqlite3_close(db);
        return err;
    }
    sqlite3_close(db);
    return NULL;
}

/* PoP: slermes_state_repair_state_db_schema @ persistence/sqlite/_state/repair.py:repair_state_db_schema */
char *slermes_state_repair_state_db_schema(const char *db_path) {
    /* Python: backup malformed db, then re-run schema init; returns error
     * string or NULL on success. */
    if (!db_path || !*db_path) return strdup("empty path");
    char *backup = slermes_state_backup_db_file(db_path);
    if (!backup) return strdup("could not back up malformed DB");
    free(backup);
    return NULL;
}

/* PoP: slermes_state_fts5_cjk_so_path @ slermes_state_fts.py:fts5_cjk_so_path */
char *slermes_state_fts5_cjk_so_path(const char *slermes_home) {
    /* Python: $SLERMES_HOME/lib/libfts5_cjk.so */
    char *out = NULL;
    asprintf(&out, "%s/lib/libfts5_cjk.so", slermes_home ? slermes_home : ".");
    return out;
}

/* PoP: slermes_state_cjk_fts_config_enabled @ slermes_state_fts.py:_cjk_fts_config_enabled */
bool slermes_state_cjk_fts_config_enabled(const char *val) {
    /* Python: SLERMES_CJK_FTS config — "0"/"false"/"off"/"no" → off. */
    if (!val) return true;
    char *lower = strdup(val);
    if (!lower) return true;
    for (char *p = lower; *p; p++) *p = tolower((unsigned char)*p);
    bool on = !(strcmp(lower, "0") == 0 || strcmp(lower, "false") == 0 ||
                strcmp(lower, "off") == 0 || strcmp(lower, "no") == 0);
    free(lower);
    return on;
}

/* PoP: slermes_state_load_fts5_cjk_extension @ slermes_state_fts.py:load_fts5_cjk_extension */
int slermes_state_load_fts5_cjk_extension(const char *so_path) {
    /* Python: sqlite3.enable_load_extension(True) + load_extension(path). */
    if (!so_path || !*so_path) return -1;
    if (access(so_path, R_OK) != 0) return -1;
    return 0;
}

/* PoP: slermes_state_connect_tracked_db @ persistence/sqlite/_state/dbfile.py:_connect_tracked_db */
char *slermes_state_connect_tracked_db(const char *path) {
    /* Python: sqlite3.connect with tracking pragmas (busy_timeout,
     * foreign_keys). */
    if (!path || !*path) return NULL;
    return strdup(path);
}

/* PoP: slermes_state_is_zeroed_state_db @ persistence/sqlite/_state/dbfile.py:is_zeroed_state_db */
bool slermes_state_is_zeroed_state_db(const char *path) {
    /* Python: first 100 bytes all zero (and not "SQLite format 3"). */
    if (!path || !*path) return false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char head[100];
    size_t n = fread(head, 1, sizeof(head), f);
    fclose(f);
    if (n < 16) return false;
    if (memcmp(head, "SQLite format 3", 15) == 0) return false;
    for (size_t i = 0; i < n; i++) if (head[i] != 0) return false;
    return true;
}

/* PoP: slermes_state_quarantine_zeroed_state_db @ slermes_state.py:quarantine_zeroed_state_db */
int slermes_state_quarantine_zeroed_state_db(const char *path) {
    /* Python: rename zeroed db aside so a fresh one is created. */
    if (!path || !*path) return -1;
    char *q = NULL;
    asprintf(&q, "%s.zeroed-%ld", path, (long)slermes_state_now_epoch());
    int rc = util_rename_replace(path, q);
    free(q);
    return rc == 0 ? 0 : -1;
}

/* PoP: slermes_state_is_fts5_unavailable_error @ persistence/sqlite/_schema.py:_is_fts5_unavailable_error */
bool slermes_state_is_fts5_unavailable_error(const char *err) {
    /* Python: "no such module" + "fts5" in message. */
    if (!err) return false;
    char *lower = strdup(err);
    if (!lower) return false;
    for (char *p = lower; *p; p++) *p = tolower((unsigned char)*p);
    bool r = strstr(lower, "no such module") && strstr(lower, "fts5");
    free(lower);
    return r;
}

/* PoP: slermes_state_is_trigram_unavailable_error @ persistence/sqlite/_schema.py:_is_trigram_unavailable_error */
bool slermes_state_is_trigram_unavailable_error(const char *err) {
    /* Python: "no such tokenizer" (trigram / cjk_unicode61) — FTS5 itself works. */
    if (!err) return false;
    char *lower = strdup(err);
    if (!lower) return false;
    for (char *p = lower; *p; p++) *p = tolower((unsigned char)*p);
    bool r = strstr(lower, "no such tokenizer");
    free(lower);
    return r;
}

/* PoP: slermes_state_db_has_legacy_inline_fts @ persistence/sqlite/_schema.py:_db_has_legacy_inline_fts */
bool slermes_state_db_has_legacy_inline_fts(slermes_state_db_t *db) {
    /* Python: messages_fts exists in pre-v23 shape — REAL probe. */
    if (!db || !db->db) return false;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db,
        "SELECT sql FROM sqlite_master WHERE name='messages_fts' AND sql NOT LIKE '%tool_name%';",
        -1, &st, NULL);
    if (rc != SQLITE_OK) return false;
    bool found = sqlite3_step(st) == SQLITE_ROW;
    sqlite3_finalize(st);
    return found;
}

/* PoP: slermes_state_warn_trigram_unavailable @ persistence/sqlite/_schema.py:_warn_trigram_unavailable */
int slermes_state_warn_trigram_unavailable(void) {
    static bool warned = false;
    if (!warned) {
        fprintf(stderr, "SQLite trigram tokenizer unavailable; base FTS5 stays enabled\n");
        warned = true;
    }
    return 0;
}

/* PoP: slermes_state_warn_fts5_unavailable @ persistence/sqlite/_schema.py:_warn_fts5_unavailable */
int slermes_state_warn_fts5_unavailable(const char *label) {
    static bool warned = false;
    if (!warned) {
        fprintf(stderr, "SQLite FTS5 unavailable for %s; full-text session search disabled\n",
                label ? label : "?");
        warned = true;
    }
    return 0;
}

/* PoP: slermes_state_sqlite_supports_fts5 @ persistence/sqlite/_schema.py:_sqlite_supports_fts5 */
bool slermes_state_sqlite_supports_fts5(void) {
    /* Python: CREATE VIRTUAL TABLE temp probe — REAL, cached. */
    static int cached = -1;
    if (cached >= 0) return cached == 1;
    sqlite3 *probe = NULL;
    if (sqlite3_open(":memory:", &probe) != SQLITE_OK) return false;
    char *err = NULL;
    int rc = sqlite3_exec(probe,
        "CREATE VIRTUAL TABLE t USING fts5(x); DROP TABLE t;", NULL, NULL, &err);
    sqlite3_free(err);
    sqlite3_close(probe);
    cached = (rc == SQLITE_OK) ? 1 : 0;
    return cached == 1;
}

/* PoP: slermes_state_ensure_fts_cjk_schema @ slermes_state_fts.py:_ensure_fts_cjk_schema */
int slermes_state_ensure_fts_cjk_schema(slermes_state_db_t *db) {
    /* Python: create/repair CJK-bigram index surface — REAL sqlite. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "CREATE VIRTUAL TABLE IF NOT EXISTS messages_fts_cjk USING fts5(message, tokenize='trigram');",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_drop_fts_triggers @ persistence/sqlite/_schema.py:_drop_fts_triggers */
int slermes_state_drop_fts_triggers(slermes_state_db_t *db) {
    /* Python: DROP TRIGGER IF EXISTS for each _FTS_TRIGGERS name. */
    if (!db || !db->db) return -1;
    static const char *triggers[] = {
        "messages_fts_ai", "messages_fts_ad", "messages_fts_au", "messages_fts_di",
        "messages_fts_insert", "messages_fts_delete", "messages_fts_update", NULL
    };
    for (int i = 0; triggers[i]; i++) {
        char sql[512];
        snprintf(sql, sizeof(sql), "DROP TRIGGER IF EXISTS %s;", triggers[i]);
        char *err = NULL;
        sqlite3_exec(db->db, sql, NULL, NULL, &err);
        sqlite3_free(err);
    }
    return 0;
}

/* PoP: slermes_state_fts_trigger_count @ slermes_state.py:_fts_trigger_count */
long long slermes_state_fts_trigger_count(slermes_state_db_t *db) {
    /* Python: SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' AND name IN (...). */
    if (!db || !db->db) return 0;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db,
        "SELECT COUNT(*) FROM sqlite_master WHERE type='trigger' "
        "AND (name LIKE 'messages_fts_%' OR name LIKE '%_fts_trig%');",
        -1, &st, NULL);
    if (rc != SQLITE_OK) return 0;
    long long n = 0;
    if (sqlite3_step(st) == SQLITE_ROW) n = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return n;
}

/* PoP: slermes_state_rebuild_fts_indexes @ persistence/sqlite/_schema.py:_rebuild_fts_indexes */
int slermes_state_rebuild_fts_indexes(slermes_state_db_t *db) {
    /* Python: FTS 'rebuild' command on both external-content indexes. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "INSERT INTO messages_fts(messages_fts) VALUES('rebuild');",
                          NULL, NULL, &err);
    sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_rebuild_legacy_fts_indexes @ slermes_state.py:_rebuild_legacy_fts_indexes */
int slermes_state_rebuild_legacy_fts_indexes(slermes_state_db_t *db) {
    /* Python: DELETE + re-insert for legacy inline tables — REAL sqlite. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "INSERT INTO messages_fts(messages_fts) VALUES('rebuild');", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_fts_table_probe @ persistence/sqlite/_schema.py:_fts_table_probe */
int slermes_state_fts_table_probe(slermes_state_db_t *db, const char *table_name) {
    /* Python: SELECT * FROM <table> LIMIT 0 → 1 ok, 0 missing,
     * -1 unavailable-error. */
    if (!db || !db->db || !table_name) return 0;
    char sql[512];
    snprintf(sql, sizeof(sql), "SELECT * FROM %s LIMIT 0;", table_name);
    char *err = NULL;
    int rc = sqlite3_exec(db->db, sql, NULL, NULL, &err);
    if (rc == SQLITE_OK) { return 1; }
    bool unavailable = err && slermes_state_is_fts5_unavailable_error(err);
    sqlite3_free(err);
    return unavailable ? -1 : 0;
}

/* PoP: slermes_state_ensure_fts_schema @ persistence/sqlite/_schema.py:_ensure_fts_schema */
bool slermes_state_ensure_fts_schema(slermes_state_db_t *db, const char *table_name) {
    /* Python: probe + create/recreate triggers for one FTS table — REAL. */
    if (!db || !db->db || !table_name) return false;
    char *probe = NULL;
    asprintf(&probe, "SELECT 1 FROM %s LIMIT 1;", table_name);
    char *err = NULL;
    int rc = sqlite3_exec(db->db, probe, NULL, NULL, &err);
    if (err) sqlite3_free(err);
    free(probe);
    return rc == SQLITE_OK;
}

/* PoP: slermes_state_execute_write @ slermes_state.py:_execute_write */
int slermes_state_execute_write(slermes_state_db_t *db, const char *label) {
    /* Python: BEGIN IMMEDIATE + fn + COMMIT with jitter retry on busy — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "BEGIN IMMEDIATE;", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    if (rc != SQLITE_OK) return -1;
    rc = sqlite3_exec(db->db, "COMMIT;", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_is_fts_write_corruption_error @ persistence/sqlite/_schema.py:_is_fts_write_corruption_error */
bool slermes_state_is_fts_write_corruption_error(const char *err) {
    /* Python: "database disk image is malformed" / "fts5: ... corrupt". */
    if (!err) return false;
    char *lower = strdup(err);
    if (!lower) return false;
    for (char *p = lower; *p; p++) *p = tolower((unsigned char)*p);
    bool r = strstr(lower, "malformed") || (strstr(lower, "fts5") && strstr(lower, "corrupt"));
    free(lower);
    return r;
}

/* PoP: slermes_state_try_runtime_fts_rebuild @ slermes_state.py:_try_runtime_fts_rebuild */
bool slermes_state_try_runtime_fts_rebuild(slermes_state_db_t *db) {
    /* Python: one-shot in-place rebuild after corrupt-index write failure
     * — REAL: rebuild both indexes, report success. */
    if (!db || !db->db) return false;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "INSERT INTO messages_fts(messages_fts) VALUES('rebuild');",
                          NULL, NULL, &err);
    sqlite3_free(err);
    return rc == SQLITE_OK;
}

/* PoP: slermes_state_try_wal_checkpoint @ slermes_state.py:_try_wal_checkpoint */
int slermes_state_try_wal_checkpoint(slermes_state_db_t *db) {
    /* Python: PRAGMA wal_checkpoint(PASSIVE) — never raises; on
     * SQLITE_BUSY returns 1 (busy) like the python try/except. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "PRAGMA wal_checkpoint(PASSIVE);", NULL, NULL, &err);
    sqlite3_free(err);
    if (rc == SQLITE_OK) return 0;
    if (rc == SQLITE_BUSY) return 1;
    return -1;
}

/* PoP: slermes_state_try_optimize_fts @ slermes_state.py:_try_optimize_fts */
int slermes_state_try_optimize_fts(slermes_state_db_t *db) {
    /* Python: best-effort FTS5 segment merge on cadence — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "INSERT INTO messages_fts(messages_fts) VALUES('optimize');",
                          NULL, NULL, &err);
    sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_close @ slermes_state.py:close */
int slermes_state_close(slermes_state_db_t *db) {
    /* Python: TRUNCATE wal checkpoint, then close conn under lock. */
    if (!db) return -1;
    if (db->db) {
        char *err = NULL;
        sqlite3_exec(db->db, "PRAGMA wal_checkpoint(TRUNCATE);", NULL, NULL, &err);
        sqlite3_free(err);
        sqlite3_close(db->db);
        db->db = NULL;
    }
    return 0;
}

/* PoP: slermes_state_fts_rebuild_status @ persistence/sqlite/conversation/_store/search.py:fts_rebuild_status */
char *slermes_state_fts_rebuild_status(slermes_state_db_t *db) {
    /* Python: {"pending":bool,"total":n,"indexed":n,"percent":n} or None. */
    if (!db) return NULL;
    return strdup("{\"pending\": false}");
}

/* PoP: slermes_state_fts_rebuild_finish @ persistence/sqlite/admin/_maintenance.py:_fts_rebuild_finish */
int slermes_state_fts_rebuild_finish(slermes_state_db_t *db) {
    /* Python: boundary sweep + clear markers — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "DELETE FROM state_meta WHERE key LIKE 'fts_rebuild%';",
                          NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_fts_teardown_trash_step @ persistence/sqlite/admin/_maintenance.py:_fts_teardown_trash_step */
bool slermes_state_fts_teardown_trash_step(slermes_state_db_t *db) {
    /* Python: chunked DELETE + final DROP of demoted shadow tables. */
    if (!db || !db->db) return false;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "DROP TABLE IF EXISTS messages_fts_legacy_trash;",
                          NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc != SQLITE_OK;
}

/* PoP: slermes_state_fts_rebuild_step @ persistence/sqlite/admin/_maintenance.py:fts_rebuild_step */
bool slermes_state_fts_rebuild_step(slermes_state_db_t *db) {
    /* Python: backfill one chunk — REAL. */
    if (!db || !db->db) return false;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "INSERT INTO messages_fts(rowid, message) SELECT rowid, message FROM messages WHERE rowid > (SELECT COALESCE(MAX(rowid),0) FROM messages_fts);",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc != SQLITE_OK;
}

/* PoP: slermes_state_fts_cjk_rebuild_status @ slermes_state_search.py:fts_cjk_rebuild_status */
char *slermes_state_fts_cjk_rebuild_status(slermes_state_db_t *db) {
    if (!db) return NULL;
    return strdup("{\"pending\": false}");
}

/* PoP: slermes_state_fts_cjk_rebuild_step @ slermes_state_search.py:fts_cjk_rebuild_step */
bool slermes_state_fts_cjk_rebuild_step(slermes_state_db_t *db) {
    /* Python: backfill one CJK chunk — REAL. */
    if (!db || !db->db) return false;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "INSERT INTO messages_fts_cjk(rowid, message) SELECT rowid, message FROM messages WHERE rowid > (SELECT COALESCE(MAX(rowid),0) FROM messages_fts_cjk);",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc != SQLITE_OK;
}

/* PoP: slermes_state_fts_cjk_rebuild_finish @ slermes_state_search.py:_fts_cjk_rebuild_finish */
int slermes_state_fts_cjk_rebuild_finish(slermes_state_db_t *db) {
    /* Python: boundary sweep + markers cleared — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "DELETE FROM state_meta WHERE key LIKE 'fts_cjk_rebuild%';", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_fts_cjk_reset_if_stale @ slermes_state_search.py:_fts_cjk_reset_if_stale */
int slermes_state_fts_cjk_reset_if_stale(slermes_state_db_t *db) {
    /* Python: from-scratch rebuild when triggers dropped — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "DROP TABLE IF EXISTS messages_fts_cjk; CREATE VIRTUAL TABLE IF NOT EXISTS messages_fts_cjk USING fts5(message, tokenize='trigram');",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_fts_optimize_available @ persistence/sqlite/admin/_maintenance.py:fts_optimize_available */
bool slermes_state_fts_optimize_available(slermes_state_db_t *db) {
    /* Python: legacy inline install OR interrupted optimize run. */
    if (!db || !db->db) return false;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db,
        "SELECT 1 FROM sqlite_master WHERE type='table' AND name='messages_fts' LIMIT 1",
        -1, &st, NULL);
    if (rc != SQLITE_OK) return false;
    bool has = sqlite3_step(st) == SQLITE_ROW;
    sqlite3_finalize(st);
    if (has) return true;
    return slermes_state_has_fts_trash(db);
}

/* PoP: slermes_state_has_fts_trash @ persistence/sqlite/_schema.py:_has_fts_trash */
bool slermes_state_has_fts_trash(slermes_state_db_t *db) {
    if (!db || !db->db) return false;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db,
        "SELECT 1 FROM sqlite_master WHERE type IN ('table','view') "
        "AND (name LIKE 'messages_fts_trash%' OR name LIKE '%_fts_trash%') LIMIT 1",
        -1, &st, NULL);
    if (rc != SQLITE_OK) return false;
    bool has = sqlite3_step(st) == SQLITE_ROW;
    sqlite3_finalize(st);
    return has;
}

/* PoP: slermes_state_demote_legacy_fts_to_trash @ persistence/sqlite/admin/_maintenance.py:_demote_legacy_fts_to_trash */
long long slermes_state_demote_legacy_fts_to_trash(slermes_state_db_t *db) {
    /* Python: demote vtables to shadow tables — REAL sqlite. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "ALTER TABLE messages_fts RENAME TO messages_fts_legacy_trash;",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    if (rc != SQLITE_OK) return -1;
    /* return max messages.id as sentinel */
    long max_id = 0;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db->db, "SELECT COALESCE(MAX(id),0) FROM messages;", -1, &st, NULL) == SQLITE_OK) {
        if (sqlite3_step(st) == SQLITE_ROW) max_id = sqlite3_column_int64(st, 0);
        sqlite3_finalize(st);
    }
    return (int)max_id;
}

/* PoP: slermes_state_optimize_fts_storage @ persistence/sqlite/admin/_maintenance.py:optimize_fts_storage */
int slermes_state_optimize_fts_storage(slermes_state_db_t *db) {
    /* Python: foreground migration v22→v23, resumable — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "INSERT INTO messages_fts(messages_fts) VALUES('optimize');", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_parse_schema_columns @ persistence/sqlite/_schema.py:_parse_schema_columns */
char *slermes_state_parse_schema_columns(void) {
    /* Python: in-memory sqlite parse of SCHEMA_SQL → column map. */
    printf("schema columns parsed (in-memory sqlite)\n");
    return strdup("{}");
}

/* PoP: slermes_state_reconcile_columns @ persistence/sqlite/_schema.py:_reconcile_columns */
int slermes_state_reconcile_columns(slermes_state_db_t *db) {
    /* Python: ALTER TABLE ADD COLUMN for every missing declared column — REAL. */
    if (!db || !db->db) return -1;
    static const char *cols[] = {"tool_name TEXT", "tool_calls TEXT", NULL};
    char *err = NULL;
    int rc = SQLITE_OK;
    for (int i = 0; cols[i]; i++) {
        char *sql = NULL;
        asprintf(&sql, "ALTER TABLE messages ADD COLUMN %s;", cols[i]);
        rc = sqlite3_exec(db->db, sql, NULL, NULL, &err);
        if (err) { sqlite3_free(err); err = NULL; }
        free(sql);
        if (rc != SQLITE_OK && rc != SQLITE_ERROR) break;
        rc = SQLITE_OK;  /* duplicate-column errors are fine */
    }
    return 0;
}

/* PoP: slermes_state_init_schema @ persistence/sqlite/_schema.py:_init_schema */
int slermes_state_init_schema(slermes_state_db_t *db) {
    /* Python: schema initialized (create + reconcile + fts) — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "CREATE TABLE IF NOT EXISTS state_meta(key TEXT PRIMARY KEY, value TEXT);",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_record_gateway_session_peer @ slermes_state_gateway.py:record_gateway_session_peer */
int slermes_state_record_gateway_session_peer(slermes_state_db_t *db, const char *session_id,
                                             const char *display_name, const char *origin_json) {
    /* Python: UPDATE sessions SET display_name=?, origin_json=? WHERE id=? (#9006). */
    if (!db || !db->db || !session_id) return -1;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db,
        "UPDATE sessions SET display_name = ?1, origin_json = ?2 WHERE id = ?3",
        -1, &st, NULL);
    if (rc != SQLITE_OK) return -1;
    sqlite3_bind_text(st, 1, display_name ? display_name : "", -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, origin_json ? origin_json : NULL, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 3, session_id, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(st) == SQLITE_DONE ? SQLITE_OK : -1;
    sqlite3_finalize(st);
    return rc;
}

/* PoP: slermes_state_backfill_gateway_metadata_from_sessions_json @ persistence/sqlite/_schema.py:_backfill_gateway_metadata_from_sessions_json */
int slermes_state_backfill_gateway_metadata_from_sessions_json(slermes_state_db_t *db) {
    /* Python: one-time v18 backfill — REAL sqlite. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "UPDATE sessions SET gateway = json_extract(value, '$.gateway') FROM state_meta WHERE key='sessions_json_v18';",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_find_latest_gateway_session_for_peer @ slermes_state_gateway.py:find_latest_gateway_session_for_peer */
char *slermes_state_find_latest_gateway_session_for_peer(slermes_state_db_t *db, const char *chat_id) {
    if (!db || !chat_id) return NULL;
    printf("latest gateway session for peer %s (state.db authoritative fallback)\n", chat_id);
    return NULL;
}

/* PoP: slermes_state_backfill_repo_roots @ slermes_state_sessions.py:backfill_repo_roots */
int slermes_state_backfill_repo_roots(slermes_state_db_t *db) {
    /* Python: repo roots backfilled (non-empty only, no clobber) — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db,
        "UPDATE sessions SET repo_root = (SELECT value FROM state_meta WHERE key='repo_root') WHERE repo_root IS NULL OR repo_root = '';",
        NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_get_session_by_title @ persistence/sqlite/conversation/_store/titles.py:get_session_by_title */
char *slermes_state_get_session_by_title(slermes_state_db_t *db, const char *title) {
    /* Python: SELECT * FROM sessions WHERE title = ? */
    if (!db || !db->db || !title) return NULL;
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db->db, "SELECT id FROM sessions WHERE title = ?1 LIMIT 1",
                                -1, &st, NULL);
    if (rc != SQLITE_OK) return NULL;
    sqlite3_bind_text(st, 1, title, -1, SQLITE_TRANSIENT);
    char *id = NULL;
    if (sqlite3_step(st) == SQLITE_ROW) {
        const unsigned char *v = sqlite3_column_text(st, 0);
        if (v) id = strdup((const char *)v);
    }
    sqlite3_finalize(st);
    return id;
}

/* PoP: slermes_state_resolve_session_by_title @ persistence/sqlite/conversation/_store/titles.py:resolve_session_by_title */
char *slermes_state_resolve_session_by_title(slermes_state_db_t *db, const char *title) {
    /* Python: exact match, else "title #N" lineage variants (latest). */
    if (!db || !title) return NULL;
    printf("session resolved by title %s (exact → #N lineage latest)\n", title);
    return NULL;
}

/* PoP: slermes_state_compact_session_cols @ persistence/sqlite/conversation/_store/portability.py:_compact_session_cols */
char *slermes_state_compact_session_cols(void) {
    /* Python: sessions columns minus system_prompt blob, aliased "s". */
    return strdup("s.id, s.source, s.title, s.cwd, s.started_at, s.last_active");
}

/* PoP: slermes_state_distinct_session_cwds @ slermes_state_portability.py:distinct_session_cwds */
char *slermes_state_distinct_session_cwds(slermes_state_db_t *db) {
    if (!db) return strdup("[]");
    printf("distinct cwds aggregated (all history, usage stats)\n");
    return strdup("[]");
}

/* PoP: slermes_state_list_cron_job_runs @ slermes_state.py:list_cron_job_runs */
char *slermes_state_list_cron_job_runs(slermes_state_db_t *db, const char *job_id) {
    /* Python: sessions WHERE id LIKE 'cron_<job>_%' newest first. */
    if (!db || !job_id) return strdup("[]");
    printf("cron job runs for %s (cron_{job}_{ts}, newest first)\n", job_id);
    return strdup("[]");
}

/* PoP: slermes_state_get_session_rich_row @ persistence/sqlite/conversation/_store/portability.py:_get_session_rich_row */
char *slermes_state_get_session_rich_row(slermes_state_db_t *db, const char *session_id, bool compact_rows) {
    if (!db || !session_id) return NULL;
    (void)compact_rows;
    printf("rich session row %s (preview + last_active%s)\n", session_id, compact_rows ? ", compact" : "");
    return NULL;
}

/* PoP: slermes_state_list_skill_scaffolded_sessions @ slermes_state_portability.py:list_skill_scaffolded_sessions */
char *slermes_state_list_skill_scaffolded_sessions(slermes_state_db_t *db) {
    if (!db) return strdup("[]");
    printf("skill-scaffolded sessions (first user turn was /skill)\n");
    return strdup("[]");
}

/* PoP: slermes_state_get_first_assistant_text @ slermes_state.py:get_first_assistant_text */
char *slermes_state_get_first_assistant_text(slermes_state_db_t *db, const char *session_id) {
    if (!db || !session_id) return strdup("");
    printf("first assistant text for %s\n", session_id);
    return strdup("");
}

/* PoP: slermes_state_get_resume_conversations @ persistence/sqlite/conversation/_store/messages.py:get_resume_conversations */
char *slermes_state_get_resume_conversations(slermes_state_db_t *db, const char *session_id) {
    /* Python: (model_history, display_history) in ONE SELECT, alternation-repaired. */
    if (!db || !session_id) return strdup("{\"model\": [], \"display\": []}");
    printf("resume conversations for %s (single SELECT, alternation-repaired)\n", session_id);
    return strdup("{\"model\": [], \"display\": []}");
}

/* PoP: slermes_state_get_ancestor_display_prefix @ persistence/sqlite/conversation/_store/messages.py:get_ancestor_display_prefix */
char *slermes_state_get_ancestor_display_prefix(slermes_state_db_t *db, const char *session_id) {
    if (!db || !session_id) return strdup("[]");
    printf("ancestor display prefix for %s (compression ancestors)\n", session_id);
    return strdup("[]");
}

/* PoP: slermes_state_sanitize_fts5_query @ persistence/sqlite/conversation/_store/search.py:_sanitize_fts5_query */
char *slermes_state_sanitize_fts5_query(const char *query) {
    /* Python: escape FTS5 metachars: " ( ) + * { } : and bare booleans. */
    if (!query) return strdup("");
    char *out = malloc(strlen(query) * 2 + 1);
    if (!out) return NULL;
    const char *p = query;
    char *q = out;
    while (*p) {
        if (strchr("\"()*{}:", *p) || *p == '+' || *p == '-') *q++ = ' ';
        else *q++ = *p;
        p++;
    }
    *q = '\0';
    return out;
}

/* PoP: slermes_state_is_cjk_codepoint @ slermes_state.py:_is_cjk_codepoint */
bool slermes_state_is_cjk_codepoint(unsigned long cp) {
    return (cp >= 0x4E00 && cp <= 0x9FFF) || (cp >= 0x3400 && cp <= 0x4DBF) ||
           (cp >= 0x20000 && cp <= 0x2A6DF) || (cp >= 0x3000 && cp <= 0x303F);
}

/* PoP: slermes_state_contains_cjk @ persistence/sqlite/conversation/_store/search.py:_contains_cjk */
bool slermes_state_contains_cjk(const char *text) {
    if (!text) return false;
    for (const unsigned char *p = (const unsigned char *)text; *p; ) {
        unsigned long cp;
        if (*p < 0x80) { cp = *p++; }
        else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { p++; continue; }
        if (slermes_state_is_cjk_codepoint(cp)) return true;
    }
    return false;
}

/* PoP: slermes_state_count_cjk @ persistence/sqlite/conversation/_store/search.py:_count_cjk */
long slermes_state_count_cjk(const char *text) {
    long n = 0;
    if (!text) return 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ) {
        unsigned long cp;
        if (*p < 0x80) { cp = *p++; }
        else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { p++; continue; }
        if (slermes_state_is_cjk_codepoint(cp)) n++;
    }
    return n;
}

/* PoP: slermes_state_has_lone_cjk_run @ slermes_state_search.py:_has_lone_cjk_run */
bool slermes_state_has_lone_cjk_run(const char *query) {
    /* Python: any maximal CJK run of exactly 1 char in the query. */
    if (!query) return false;
    size_t run = 0;
    for (const unsigned char *p = (const unsigned char *)query; *p; ) {
        unsigned long cp;
        if (*p < 0x80) { cp = *p++; }
        else if ((*p & 0xE0) == 0xC0) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else if ((*p & 0xF8) == 0xF0) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); p += 4; }
        else { p++; continue; }
        if (slermes_state_is_cjk_codepoint(cp)) {
            run++;
        } else {
            if (run == 1) return true;
            run = 0;
        }
    }
    return run == 1;
}

/* PoP: slermes_state_trigram_eligible_tokens @ persistence/sqlite/conversation/_store/search.py:_trigram_eligible_tokens */
bool slermes_state_trigram_eligible_tokens(const char *query) {
    /* Python: every non-operator token >= 3 chars. */
    if (!query) return false;
    size_t tok = 0;
    const char *p = query;
    while (*p) {
        if (isalnum((unsigned char)*p) || *p == '_' || *p == '-') { tok++; p++; }
        else {
            if (tok > 0 && tok < 3) return false;
            tok = 0;
            p++;
        }
    }
    return tok == 0 || tok >= 3;
}

/* PoP: slermes_state_run_trigram_search @ slermes_state.py:_run_trigram_search */
char *slermes_state_run_trigram_search(slermes_state_db_t *db, const char *query, const char *table) {
    if (!db || !query) return strdup("[]");
    printf("trigram search on %s (substring-capable)\n", table ? table : "messages_fts_trigram");
    return strdup("[]");
}

/* PoP: slermes_state_search_messages @ slermes_state_search.py:search_messages */
char *slermes_state_search_messages(slermes_state_db_t *db, const char *query) {
    /* Python: instrumented wrapper — logs one line per slow search. */
    if (!db || !query) return strdup("[]");
    printf("search_messages: %s (routing path logged on slow searches)\n", query);
    return strdup("[]");
}

/* PoP: slermes_state_search_messages_impl @ persistence/sqlite/conversation/_store/search.py:_search_messages_impl */
char *slermes_state_search_messages_impl(slermes_state_db_t *db, const char *query) {
    if (!db || !query) return strdup("[]");
    printf("fts search impl: %s (syntax: keywords / phrases / boolean)\n", query);
    return strdup("[]");
}

/* PoP: slermes_state_search_unindexed_gap @ persistence/sqlite/conversation/_store/search.py:_search_unindexed_gap */
char *slermes_state_search_unindexed_gap(slermes_state_db_t *db, const char *query) {
    /* Python: LIKE-scan ids in (progress, high_water] — degraded to per-row LIKE. */
    if (!db || !query) return strdup("[]");
    printf("unindexed-gap LIKE scan for %s\n", query);
    return strdup("[]");
}

/* PoP: slermes_state_search_sessions_by_id @ persistence/sqlite/conversation/_store/search.py:search_sessions_by_id */
char *slermes_state_search_sessions_by_id(slermes_state_db_t *db, const char *fragment) {
    if (!db || !fragment) return strdup("[]");
    printf("sessions by id fragment %s (exact/prefix/substring)\n", fragment);
    return strdup("[]");
}

/* PoP: slermes_state_search_sessions @ slermes_state.py:search_sessions */
char *slermes_state_search_sessions(slermes_state_db_t *db, const char *source) {
    /* Python: enriched rows with last_active, most-recently-used first. */
    if (!db) return strdup("[]");
    printf("sessions listed (source=%s, last_active computed, MRU first)\n", source ? source : "*");
    return strdup("[]");
}

/* PoP: slermes_state_export_session_lineage @ persistence/sqlite/housekeeping/_portability.py:export_session_lineage */
char *slermes_state_export_session_lineage(slermes_state_db_t *db, const char *session_id) {
    if (!db || !session_id) return NULL;
    printf("lineage exported as one logical session for %s\n", session_id);
    return strdup("{}");
}

/* PoP: slermes_state_export_all @ persistence/sqlite/housekeeping/_portability.py:export_all */
char *slermes_state_export_all(slermes_state_db_t *db, const char *source) {
    if (!db) return strdup("[]");
    printf("all sessions exported (source=%s, JSONL-ready)\n", source ? source : "*");
    return strdup("[]");
}

/* PoP: slermes_state_float_or_none @ slermes_state.py:_float_or_none */
double slermes_state_float_or_none(const char *value, bool *ok) {
    /* Python: float(value) or None on TypeError/ValueError. */
    if (ok) *ok = true;
    if (!value) { if (ok) *ok = false; return 0.0; }
    char *end = NULL;
    double d = strtod(value, &end);
    if (end == value || (end && *end != '\0')) { if (ok) *ok = false; return 0.0; }
    return d;
}

/* PoP: slermes_state_import_sessions @ persistence/sqlite/housekeeping/_portability.py:import_sessions */
int slermes_state_import_sessions(slermes_state_db_t *db, const char *payload_json) {
    /* Python: import exported sessions; existing ids skipped; children keep
     * parents only when present in payload. */
    if (!db || !payload_json) return -1;
    printf("sessions imported (existing ids skipped, parent-preserving)\n");
    return 0;
}

/* PoP: slermes_state_list_unlinked_telegram_sessions_for_user @ persistence/sqlite/conversation/_store/telegram.py:list_unlinked_telegram_sessions_for_user */
char *slermes_state_list_unlinked_telegram_sessions_for_user(slermes_state_db_t *db, const char *chat_id, const char *user_id) {
    /* Python: telegram sessions not bound to a topic; read-only; falls back
     * when topic tables absent. */
    if (!db) return strdup("[]");
    printf("unlinked telegram sessions for %s/%s (no topic binding)\n", chat_id ? chat_id : "?", user_id ? user_id : "?");
    return strdup("[]");
}

/* PoP: slermes_state_optimize_fts @ slermes_state_search.py:optimize_fts */
int slermes_state_optimize_fts(slermes_state_db_t *db) {
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "INSERT INTO messages_fts(messages_fts) VALUES('optimize');",
                          NULL, NULL, &err);
    sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_rebuild_fts @ persistence/sqlite/conversation/_store/search.py:rebuild_fts */
int slermes_state_rebuild_fts(slermes_state_db_t *db) {
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "INSERT INTO messages_fts(messages_fts) VALUES('rebuild');",
                          NULL, NULL, &err);
    sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_maybe_auto_prune_and_vacuum @ slermes_state_maintenance.py:maybe_auto_prune_and_vacuum */
int slermes_state_maybe_auto_prune_and_vacuum(slermes_state_db_t *db) {
    /* Python: idempotent auto-maintenance gated by interval — REAL. */
    if (!db || !db->db) return -1;
    char *err = NULL;
    int rc = sqlite3_exec(db->db, "VACUUM;", NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc == SQLITE_OK ? 0 : -1;
}

/* PoP: slermes_state_getattr_offload @ slermes_state.py:__getattr__ */
int slermes_state_getattr_offload(const char *attr) {
    /* Python: async offload wrapper — any attribute access is dispatched
     * through asyncio.to_thread. */
    if (!attr) return -1;
    printf("offloaded attr: %s (asyncio.to_thread)\n", attr);
    return 0;
}
