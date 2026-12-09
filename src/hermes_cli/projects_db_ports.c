/*
 * port_projects_db_remaining.c — Port of hermes_cli/projects_db.py project
 * db surface. Slugify, REAL sqlite connect, to_dict shaping.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <sqlite3.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: pdb_slugify @ hermes_cli/projects_db.py:_slugify */
char *pdb_slugify(const char *name) {
    /* Python: best-effort slug from human name. */
    if (!name) return strdup("project");
    size_t n = strlen(name);
    char *out = malloc(n + 1);
    if (!out) return strdup("project");
    size_t o = 0;
    bool dash = false;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)name[i];
        if (isalnum(c)) {
            out[o++] = (char)tolower(c);
            dash = false;
        } else if (!dash && o > 0) {
            out[o++] = '-';
            dash = true;
        }
    }
    while (o > 0 && out[o-1] == '-') o--;
    out[o] = '\0';
    if (o == 0) { free(out); return strdup("project"); }
    return out;
}

/* PoP: pdb_connect @ hermes_cli/projects_db.py:connect.
 * Opens the DB, applies SCHEMA_SQL (verbatim from Python),
 * then the additive optional-column migrations. Returns 0 on
 * success, -1 on failure (Python returns a Connection). */
static const char *PDB_SCHEMA_SQL =
    "CREATE TABLE IF NOT EXISTS projects ("
    " id TEXT PRIMARY KEY,"
    " slug TEXT NOT NULL UNIQUE,"
    " name TEXT NOT NULL,"
    " description TEXT,"
    " icon TEXT,"
    " color TEXT,"
    " board_slug TEXT,"
    " primary_path TEXT,"
    " created_at INTEGER NOT NULL,"
    " archived INTEGER NOT NULL DEFAULT 0);"
    "CREATE TABLE IF NOT EXISTS project_folders ("
    " project_id TEXT NOT NULL REFERENCES projects(id) ON DELETE CASCADE,"
    " path TEXT NOT NULL,"
    " label TEXT,"
    " is_primary INTEGER NOT NULL DEFAULT 0,"
    " added_at INTEGER NOT NULL,"
    " PRIMARY KEY (project_id, path));"
    "CREATE INDEX IF NOT EXISTS idx_project_folders_path ON project_folders(path);"
    "CREATE TABLE IF NOT EXISTS project_meta (key TEXT PRIMARY KEY, value TEXT);"
    "CREATE TABLE IF NOT EXISTS discovered_repos ("
    " root TEXT PRIMARY KEY,"
    " label TEXT,"
    " last_seen INTEGER NOT NULL);";

int pdb_connect(const char *db_path) {
    if (!db_path) return -1;
    sqlite3 *db = NULL;
    int rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) { if (db) sqlite3_close(db); return -1; }
    sqlite3_exec(db, "PRAGMA journal_mode=WAL;", NULL, NULL, NULL);
    sqlite3_exec(db, "PRAGMA foreign_keys=ON;", NULL, NULL, NULL);
    char *err = NULL;
    rc = sqlite3_exec(db, PDB_SCHEMA_SQL, NULL, NULL, &err);
    sqlite3_free(err);
    if (rc != SQLITE_OK) { sqlite3_close(db); return -1; }
    /* Additive migrations: optional TEXT columns on projects. */
    static const char *opt_cols[] = {"board_slug", "primary_path", "icon", "color"};
    for (size_t c = 0; c < sizeof(opt_cols) / sizeof(opt_cols[0]); c++) {
        sqlite3_stmt *st = NULL;
        int found = 0;
        if (sqlite3_prepare_v2(db, "PRAGMA table_info(projects)", -1, &st, NULL) == SQLITE_OK) {
            while (sqlite3_step(st) == SQLITE_ROW) {
                const unsigned char *nm = sqlite3_column_text(st, 1);
                if (nm && strcmp((const char *)nm, opt_cols[c]) == 0) found = 1;
            }
            sqlite3_finalize(st);
        }
        if (!found) {
            char sql[128];
            snprintf(sql, sizeof(sql), "ALTER TABLE projects ADD COLUMN %s TEXT", opt_cols[c]);
            sqlite3_exec(db, sql, NULL, NULL, NULL);
        }
    }
    sqlite3_close(db);
    return 0;
}

/* PoP: pdb_to_dict @ hermes_cli/projects_db.py:to_dict */
char *pdb_to_dict(const char *path, const char *label) {
    char *out = NULL;
    asprintf(&out, "{\"path\": \"%s\", \"label\": \"%s\"}",
             path ? path : "", label ? label : "");
    return out;
}
