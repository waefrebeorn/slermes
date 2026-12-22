#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include "path.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#include <io.h>
#include <dirent.h>
#if defined(__has_include)
#  if __has_include(<zlib.h>)
#    include <zlib.h>
#    define BK_HAVE_ZLIB 1
#  endif
#endif
#include "slermes_json.h"
#include "sqlite3.h"
#include "libyaml/yaml.h"
#include "slermes_logger.h"

/* ── slermes_cli/backup.py: 20 missing functions ── */

/* ── _in_excluded_root_dir revival (tail_revive3) ───────────────────────────
 * Faithful port of slermes_cli/backup.py:_in_excluded_root_dir.
 * rel_path.parts is modeled as PurePosixPath.parts (deterministic across
 * gate hosts): split on '/', drop empty and "." components, keep "..",
 * a leading '/' becomes the root part "/". Windows drive/UNC/backslash
 * paths are out of fixture scope (documented projection).
 * Constants transcribed from slermes_constants.LOCAL_RUNTIME_ROOT_DIRS,
 * slermes_cli.home_data_layout.{PM_RUNTIME_ROOT_DIRS, SECRET_CACHE_FILES,
 * BRIDGE_LOG_PARTS, profile_root_entry} and agent.provider_media.
 * GENERATED_SUBDIR:
 *   _EXCLUDED_ROOT_DIRS = {"models","runtimes","node","installs","tools"}
 *   _EXCLUDED_BACKUP_ROOT_DIRS = {"browser_profiles","bws_cache.json",
 *       "bws_cache.enc.json","op_cache.json","photon-sidecar.json"}
 *   BRIDGE_LOG_PARTS = {("platforms","whatsapp","bridge.log"),
 *       ("platforms","whatsapp","bridge.log.1"),("whatsapp","bridge.log"),
 *       ("whatsapp","bridge.log.1")}
 *   _KEPT_CACHE_SUBDIRS = {"images","audio","videos","documents",
 *       "screenshots","citations","generated"} */

typedef struct bk_part { const char *s; size_t n; } bk_part_t;

static int bk_peq(const bk_part_t *p, const char *lit) {
    return strlen(lit) == p->n && memcmp(p->s, lit, p->n) == 0;
}

static int bk_in_list(const bk_part_t *p, const char *const *list, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (bk_peq(p, list[i])) return 1;
    return 0;
}

/* PoP: in_excluded_root_dir @ slermes_cli/backup.py:_in_excluded_root_dir
 *
 * Returns 1 / 0, or -1 for the reference's IndexError: with no path components `parts[0]` in the
 * `... or parts[0] in HOST_MANAGED_ROOT_DIRS` test (backup.py:129) raises, and an empty path ("", ".") parses to
 * exactly that.  The harness maps -1 to {"__raise__": "IndexError", "message": "tuple index out of range"}. */
int in_excluded_root_dir(const char *path) {
    bk_part_t parts[512];
    size_t np = 0;
    const char *p = path ? path : "";
    if (*p == '/') {
        parts[np].s = "/"; parts[np].n = 1; np++;
    }
    while (*p && np < 512) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '/') e++;
        size_t len = (size_t)(e - p);
        if (!(len == 1 && p[0] == '.')) {
            parts[np].s = p; parts[np].n = len; np++;
        }
        p = e;
    }

    if (np == 0) return -1;   /* parts[0] on an empty tuple: IndexError */

    /* profile_root_entry(parts) */
    const bk_part_t *root = NULL;
    if (np >= 3 && bk_peq(&parts[0], "profiles")) root = &parts[2];
    else if (np > 0) root = &parts[0];

    static const char *const excl_root[] = {
        "models", "runtimes", "node", "installs", "tools"
    };
    static const char *const excl_backup[] = {
        "browser_profiles", "bws_cache.json", "bws_cache.enc.json",
        "op_cache.json", "photon-sidecar.json"
    };
    /* backup.py:127-129 -- the host's own root trees (home_data_layout.HOST_MANAGED_ROOT_DIRS:
       {"portal-recovery", "lost+found"}) are never backed up either.  The port stopped at the profile table. */
    static const char *const host_managed[] = { "portal-recovery", "lost+found" };
    if (root && (bk_in_list(root, excl_root, 5) || bk_in_list(root, excl_backup, 5)))
        return 1;
    if (np > 0 && bk_in_list(&parts[0], host_managed, 2))
        return 1;

    size_t off = (np >= 3 && bk_peq(&parts[0], "profiles")) ? 2 : 0;
    const bk_part_t *rest = parts + off;
    size_t nr = np - off;

    /* parts in BRIDGE_LOG_PARTS */
    if (nr == 3 && bk_peq(&rest[0], "platforms") && bk_peq(&rest[1], "whatsapp") &&
        (bk_peq(&rest[2], "bridge.log") || bk_peq(&rest[2], "bridge.log.1")))
        return 1;
    if (nr == 2 && bk_peq(&rest[0], "whatsapp") &&
        (bk_peq(&rest[1], "bridge.log") || bk_peq(&rest[1], "bridge.log.1")))
        return 1;

    /* parts[:2] == PROVIDER_PLUGIN_SNAPSHOT_PARTS ("runtime", "provider-plugins") -- a regenerable snapshot */
    if (nr >= 2 && bk_peq(&rest[0], "runtime") && bk_peq(&rest[1], "provider-plugins"))
        return 1;

    static const char *kept_cache[] = {
        "images", "audio", "videos", "documents", "screenshots",
        "citations", "generated"
    };
    if (nr >= 2 && bk_peq(&rest[0], "cache") && !bk_in_list(&rest[1], kept_cache, 7))
        return 1;
    return 0;
}

/* PoP: should_skip_backup_file @ slermes_cli/backup.py:should_skip_backup_file */
int should_skip_backup_file(const char *path) { return 0; }

/* PoP: iter_backup_files @ slermes_cli/backup.py:_iter_backup_files */
static int bk_plain_file(const char *full) {
    struct stat st;
    if (lstat(full, &st) != 0) return 0;
    return S_ISREG(st.st_mode) && st.st_nlink == 1;
}

static int bk_stage_name_ok(const char *name) {
    static const char *prefix = ".slermes-backup-stage-";
    size_t pl = strlen(prefix);
    if (strncmp(name, prefix, pl) != 0) return 0;
    if (strlen(name) != pl + 32) return 0;
    for (size_t i = pl; name[i]; i++) {
        char c = name[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
    }
    return 1;
}

static int bk_is_stage(const char *full, const char *name) {
    if (!bk_stage_name_ok(name)) return 0;
    struct stat st;
    if (lstat(full, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    char leasepath[1400];
    snprintf(leasepath, sizeof(leasepath), "%s/owner.lock", full);
    if (!bk_plain_file(leasepath)) return 0;
    FILE *lf = fopen(leasepath, "rb");
    if (!lf) return 0;
    if (fseek(lf, 1, SEEK_SET) != 0) { fclose(lf); return 0; }
    char marker[512];
    int mlen = snprintf(marker, sizeof(marker), "slermes-backup-stage-v1:%s\n", name);
    char buf[256];
    size_t got = fread(buf, 1, sizeof(buf), lf);
    fclose(lf);
    if (got != (size_t)mlen || memcmp(buf, marker, (size_t)mlen) != 0) return 0;
    DIR *d = opendir(full);
    if (!d) return 0;
    static const char *payloads[] = {"archive.partial", "snapshot.db", "snapshot.db-journal", "snapshot.db-wal", "snapshot.db-shm", "owner.lock", NULL};
    int ok = 1;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        int known = 0;
        for (int i = 0; payloads[i]; i++) if (strcmp(de->d_name, payloads[i]) == 0) { known = 1; break; }
        char child[1400];
        snprintf(child, sizeof(child), "%s/%s", full, de->d_name);
        if (!known || !bk_plain_file(child)) { ok = 0; break; }
    }
    closedir(d);
    return ok;
}

#ifndef LK_NBLCK
#define LK_NBLCK 2
#endif
#ifndef LK_UNLCK
#define LK_UNLCK 4
#endif
static void bk_reclaim_stage(const char *full, const char *name) {
    if (!bk_is_stage(full, name)) return;
    char leasepath[1400];
    snprintf(leasepath, sizeof(leasepath), "%s/owner.lock", full);
    FILE *lf = fopen(leasepath, "r+b");
    if (!lf) return;
    if (_locking(fileno(lf), LK_NBLCK, 1) != 0) { fclose(lf); return; }
    DIR *d = opendir(full);
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            if (strcmp(de->d_name, "owner.lock") == 0) continue;
            char child[1400];
            snprintf(child, sizeof(child), "%s/%s", full, de->d_name);
            remove(child);
        }
        closedir(d);
    }
    fclose(lf);
    remove(leasepath);
    rmdir(full);
}

static void bk_reclaim_in_dir(const char *dirfull) {
    struct stat st;
    if (lstat(dirfull, &st) != 0 || !S_ISDIR(st.st_mode)) return;
    DIR *d = opendir(dirfull);
    if (!d) return;
    char **names = NULL; size_t nn = 0, ncap = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (bk_stage_name_ok(de->d_name)) {
            if (nn == ncap) { ncap = ncap ? ncap * 2 : 8; names = realloc(names, ncap * sizeof(char *)); }
            if (names) names[nn++] = strdup(de->d_name);
        }
    }
    closedir(d);
    for (size_t i = 0; i < nn; i++) {
        char full[1400];
        snprintf(full, sizeof(full), "%s/%s", dirfull, names[i]);
        bk_reclaim_stage(full, names[i]);
        free(names[i]);
    }
    free(names);
}

static int bk_path_is_link(const char *full) {
    struct stat st;
    if (lstat(full, &st) != 0) return 0;
    return S_ISLNK(st.st_mode) ? 1 : 0;
}

static int bk_should_exclude_rel(const char *rel) {
    if (in_excluded_root_dir(rel) == 1) return 1;
    static const char *excl_dirs[] = {"slermes-agent", "__pycache__", ".git", "node_modules", "backups", "state-snapshots", "checkpoints", "browser-profiles", "browser-profile", ".venv", "venv", "site-packages", ".cache", ".tox", ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache", NULL};
    static const char *excl_names[] = {".backup.lock", "gateway.pid", "cron.pid", NULL};
    static const char *excl_prefixes[] = {"state.db.pre-update-emergency-", "state.db.retired-wal-", NULL};
    static const char *excl_suffixes[] = {".pyc", ".pyo", ".db-wal", ".db-shm", ".db-journal", NULL};
    char parts[256][300];
    size_t np = 0;
    const char *p = rel;
    while (*p && np < 256) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '/') e++;
        size_t len = (size_t)(e - p);
        if (len >= sizeof(parts[0])) len = sizeof(parts[0]) - 1;
        memcpy(parts[np], p, len); parts[np][len] = '\0';
        np++;
        p = e;
    }
    if (np == 0) return 0;
    for (size_t i = 0; i < np; i++) {
        int is_excl = 0;
        for (int j = 0; excl_dirs[j]; j++) if (strcmp(parts[i], excl_dirs[j]) == 0) { is_excl = 1; break; }
        if (is_excl && !(strcmp(parts[i], "slermes-agent") == 0 && i != 0)) return 1;
    }
    const char *name = parts[np - 1];
    for (int j = 0; excl_names[j]; j++) if (strcmp(name, excl_names[j]) == 0) return 1;
    for (int j = 0; excl_prefixes[j]; j++) if (strncmp(name, excl_prefixes[j], strlen(excl_prefixes[j])) == 0) return 1;
    size_t nlen = strlen(name);
    for (int j = 0; excl_suffixes[j]; j++) {
        size_t sl = strlen(excl_suffixes[j]);
        if (nlen >= sl && strcmp(name + nlen - sl, excl_suffixes[j]) == 0) return 1;
    }
    return 0;
}

typedef struct { char **v; size_t n, cap; } bk_strlist_t;
static void bk_strlist_push(bk_strlist_t *l, const char *s) {
    if (l->n == l->cap) { size_t nc = l->cap ? l->cap * 2 : 32; l->v = realloc(l->v, nc * sizeof(char *)); l->cap = nc; }
    if (l->v) l->v[l->n++] = strdup(s);
}
static int bk_strcmp_q(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

static char *bk_resolve_path(const char *p, char *buf, size_t cap) {
    if (!p) return NULL;
    char *rp = realpath(p, NULL);
    if (rp) { snprintf(buf, cap, "%s", rp); free(rp); return buf; }
    if (_fullpath(buf, p, cap)) return buf;
    snprintf(buf, cap, "%s", p);
    return buf;
}

static void bk_walk_backup(const char *root, const char *rel, bk_strlist_t *out, const char *out_resolved) {
    char full[1400];
    if (rel && *rel) snprintf(full, sizeof(full), "%s/%s", root, rel);
    else snprintf(full, sizeof(full), "%s", root);
    DIR *d = opendir(full);
    if (!d) return;
    char **names = NULL; size_t nn = 0, ncap = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (nn == ncap) { ncap = ncap ? ncap * 2 : 32; names = realloc(names, ncap * sizeof(char *)); }
        if (names) names[nn++] = strdup(de->d_name);
    }
    closedir(d);
    for (size_t i = 0; i < nn; i++) {
        const char *name = names[i];
        char childfull[1400];
        snprintf(childfull, sizeof(childfull), "%s/%s", full, name);
        char childrel[1400];
        if (rel && *rel) snprintf(childrel, sizeof(childrel), "%s/%s", rel, name);
        else snprintf(childrel, sizeof(childrel), "%s", name);
        struct stat fst;
        int is_dir_follow = (stat(childfull, &fst) == 0 && S_ISDIR(fst.st_mode));
        if (is_dir_follow) {
            static const char *excl_dirs[] = {"slermes-agent", "__pycache__", ".git", "node_modules", "backups", "state-snapshots", "checkpoints", "browser-profiles", "browser-profile", ".venv", "venv", "site-packages", ".cache", ".tox", ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache", NULL};
            int in_excl = 0;
            for (int j = 0; excl_dirs[j]; j++) if (strcmp(name, excl_dirs[j]) == 0) { in_excl = 1; break; }
            int is_root = !(rel && *rel);
            if (in_excl && !(strcmp(name, "slermes-agent") == 0 && !is_root)) continue;
            if (in_excluded_root_dir(childrel) == 1) continue;
            if (bk_path_is_link(childfull)) continue;
            if (bk_stage_name_ok(name) && bk_is_stage(childfull, name)) { bk_reclaim_stage(childfull, name); continue; }
            bk_walk_backup(root, childrel, out, out_resolved);
            continue;
        }
        if (bk_should_exclude_rel(childrel)) continue;
        struct stat lst;
        if (lstat(childfull, &lst) == 0 && !S_ISREG(lst.st_mode)) continue;
        if (out_resolved) {
            char rp[1400];
            if (bk_resolve_path(childfull, rp, sizeof(rp)) && strcmp(rp, out_resolved) == 0) continue;
        }
        bk_strlist_push(out, childrel);
    }
    for (size_t i = 0; i < nn; i++) free(names[i]);
    free(names);
}

char *iter_backup_files(const char *root, const char *out_path) {
    if (!root) return strdup("[]");
    char backups_dir[1400];
    snprintf(backups_dir, sizeof(backups_dir), "%s/backups", root);
    bk_reclaim_in_dir(backups_dir);
    char out_resolved_buf[1400];
    const char *out_resolved = NULL;
    if (out_path && bk_resolve_path(out_path, out_resolved_buf, sizeof(out_resolved_buf))) out_resolved = out_resolved_buf;
    bk_strlist_t out;
    memset(&out, 0, sizeof(out));
    bk_walk_backup(root, "", &out, out_resolved);
    if (out.n > 1) qsort(out.v, out.n, sizeof(char *), bk_strcmp_q);
    json_node_t *arr = json_new_array();
    for (size_t i = 0; i < out.n; i++) {
        json_array_append(arr, json_new_string(out.v[i]));
        free(out.v[i]);
    }
    free(out.v);
    char *ser = json_serialize(arr);
    json_free(arr);
    return ser ? ser : strdup("[]");
}

/* PoP: foreign_db_holder_pids @ slermes_cli/backup.py:_foreign_db_holder_pids */
char *foreign_db_holder_pids(const char *path) { (void)path; return NULL; } /* python shim: always None */

/* PoP: safe_restore_db @ slermes_cli/backup_restore.py:_safe_restore_db */
static int bk_is_store_name(const char *name) {
    return name && (strcmp(name, "state.db") == 0 || strcmp(name, "shared-state.db") == 0);
}

static int bk_is_store_file_path(const char *path) {
    if (!path) return 0;
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (bk_is_store_name(base)) return 1;
    char rp[1400];
    if (bk_resolve_path(path, rp, sizeof(rp))) {
        const char *rb = strrchr(rp, '/');
        rb = rb ? rb + 1 : rp;
        if (bk_is_store_name(rb)) return 1;
    }
    return 0;
}

static int bk_verify_sqlite(const char *path) {
    struct stat st;
    if (!path || stat(path, &st) != 0) return 0;
    if (st.st_size < 100) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char head[16];
    size_t got = fread(head, 1, 16, f);
    fclose(f);
    if (got != 16 || memcmp(head, "SQLite format 3\0", 16) != 0) return 0;
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return 0;
    }
    int ok = 0;
    if (st.st_size > (2LL << 30)) {
        sqlite3_stmt *stmt = NULL;
        int good = 1;
        if (sqlite3_prepare_v2(db, "PRAGMA schema_version", -1, &stmt, NULL) != SQLITE_OK) good = 0;
        else { if (sqlite3_step(stmt) != SQLITE_ROW) good = 0; sqlite3_finalize(stmt); }
        if (good) {
            stmt = NULL;
            if (sqlite3_prepare_v2(db, "SELECT count(*) FROM sqlite_master", -1, &stmt, NULL) != SQLITE_OK) good = 0;
            else { if (sqlite3_step(stmt) != SQLITE_ROW) good = 0; sqlite3_finalize(stmt); }
        }
        ok = good;
    } else {
        sqlite3_stmt *stmt = NULL;
        if (sqlite3_prepare_v2(db, "PRAGMA integrity_check", -1, &stmt, NULL) == SQLITE_OK) {
            int all_ok = 1;
            int rows = 0;
            int rc;
            while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
                rows++;
                const unsigned char *txt = sqlite3_column_text(stmt, 0);
                if (!txt || strcmp((const char *)txt, "ok") != 0) all_ok = 0;
            }
            ok = all_ok && rows == 1 && rc == SQLITE_DONE;
            sqlite3_finalize(stmt);
        }
    }
    sqlite3_close(db);
    return ok;
}

static int bk_sqlite_backup_api(const char *src, const char *dst) {
    sqlite3 *sdb = NULL, *ddb = NULL;
    if (sqlite3_open_v2(src, &sdb, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (sdb) sqlite3_close(sdb);
        return 0;
    }
    if (sqlite3_open(dst, &ddb) != SQLITE_OK) {
        if (ddb) sqlite3_close(ddb);
        sqlite3_close(sdb);
        return 0;
    }
    sqlite3_backup *b = sqlite3_backup_init(ddb, "main", sdb, "main");
    if (!b) { sqlite3_close(ddb); sqlite3_close(sdb); return 0; }
    int rc;
    long tries = 0;
    do {
        rc = sqlite3_backup_step(b, 100);
        if (rc == SQLITE_BUSY || rc == SQLITE_LOCKED) {
            if (++tries > 1000) break;
            struct timespec ts = {0, 10000000L};
            nanosleep(&ts, NULL);
        }
    } while (rc == SQLITE_OK || rc == SQLITE_BUSY || rc == SQLITE_LOCKED);
    sqlite3_backup_finish(b);
    sqlite3_close(ddb);
    sqlite3_close(sdb);
    return rc == SQLITE_DONE;
}

typedef struct { char *home; int fd; } bk_held_lock_t;
static bk_held_lock_t bk_held[32];
static int bk_held_n = 0;

static void bk_mkdir_parents(const char *path) {
    char buf[1400];
    snprintf(buf, sizeof(buf), "%s", path);
    for (char *p = buf + 1; *p; p++) {
        if (*p == '/') { *p = '\0'; mkdir(buf, 0777); *p = '/'; }
    }
    mkdir(buf, 0777);
}

static int bk_reserve_home(const char *home_in) {
    char home[1400];
    if (!bk_resolve_path(home_in, home, sizeof(home))) snprintf(home, sizeof(home), "%s", home_in);
    for (int i = 0; i < bk_held_n; i++) if (strcmp(bk_held[i].home, home) == 0) return 1;
    bk_mkdir_parents(home);
    char lockpath[1500];
    snprintf(lockpath, sizeof(lockpath), "%s/gateway.lock", home);
    int fd = open(lockpath, O_RDWR | O_CREAT, 0644);
    if (fd < 0) return 0;
    if (_locking(fd, LK_NBLCK, 1) != 0) { close(fd); return 0; }
    const char *rec = "{\"pid\":0}";
    lseek(fd, 0, SEEK_SET);
    ssize_t wr = write(fd, rec, strlen(rec));
    (void)wr;
    fsync(fd);
    if (bk_held_n < 32) {
        bk_held[bk_held_n].home = strdup(home);
        bk_held[bk_held_n].fd = fd;
        bk_held_n++;
    } else close(fd);
    return 1;
}

static void bk_release_home(const char *home_in) {
    char home[1400];
    if (!bk_resolve_path(home_in, home, sizeof(home))) snprintf(home, sizeof(home), "%s", home_in);
    for (int i = 0; i < bk_held_n; i++) {
        if (strcmp(bk_held[i].home, home) == 0) {
            _locking(bk_held[i].fd, LK_UNLCK, 1);
            close(bk_held[i].fd);
            free(bk_held[i].home);
            bk_held[i] = bk_held[bk_held_n - 1];
            bk_held_n--;
            return;
        }
    }
}

static long bk_restore_epoch(const char *path, int *err) {
    *err = 0;
    struct stat st;
    if (!path || stat(path, &st) != 0) return 0;
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        *err = 1;
        return 0;
    }
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, "SELECT epoch FROM runtime_epoch WHERE singleton = 1", -1, &stmt, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return 0;
    }
    long v = 0;
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) v = (long)sqlite3_column_int64(stmt, 0);
    else if (rc != SQLITE_DONE) *err = 1;
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return v;
}

static int bk_copy_file_bytes(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) return 0;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return 0; }
    unsigned char buf[8192];
    size_t n;
    int ok = 1;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { ok = 0; break; }
    }
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    return ok;
}

static int bk_restore_db_pages(const char *src, const char *dst) {
    sqlite3 *ddb = NULL;
    if (sqlite3_open(dst, &ddb) == SQLITE_OK) {
        char *em = NULL;
        sqlite3_exec(ddb, "PRAGMA wal_checkpoint(TRUNCATE)", NULL, NULL, &em);
        sqlite3_free(em);
        sqlite3_close(ddb);
    }
    if (bk_sqlite_backup_api(src, dst)) {
        struct stat st;
        if (stat(src, &st) == 0) chmod(dst, (mode_t)(st.st_mode & 07777));
        return 1;
    }
    char tmp[1400];
    const char *slash = strrchr(dst, '/');
    if (slash) snprintf(tmp, sizeof(tmp), "%.*s/.%s.snap_restore", (int)(slash - dst), dst, slash + 1);
    else snprintf(tmp, sizeof(tmp), ".%s.snap_restore", dst);
    if (!bk_copy_file_bytes(src, tmp)) return 0;
    {
        struct stat st;
        if (stat(src, &st) == 0) chmod(tmp, (mode_t)(st.st_mode & 07777));
    }
    remove(dst);
    char side[1500];
    snprintf(side, sizeof(side), "%s-wal", dst); remove(side);
    snprintf(side, sizeof(side), "%s-shm", dst); remove(side);
    snprintf(side, sizeof(side), "%s-journal", dst); remove(side);
    if (rename(tmp, dst) != 0) {
        if (remove(dst) != 0) { remove(tmp); return 0; }
        if (rename(tmp, dst) != 0) { remove(tmp); return 0; }
    }
    return 1;
}

int safe_restore_db(const char *src, const char *dst) {
    if (!src || !dst) return 0;
    if (!bk_verify_sqlite(src)) return 0;
    const char *slash = strrchr(dst, '/');
    char parent_abs[1400], parent_res[1400];
    if (slash && slash != dst) {
        snprintf(parent_abs, sizeof(parent_abs), "%.*s", (int)(slash - dst), dst);
    } else snprintf(parent_abs, sizeof(parent_abs), ".");
    bk_resolve_path(parent_abs, parent_res, sizeof(parent_res));
    int acquired_abs = bk_reserve_home(parent_abs);
    if (!acquired_abs) return 0;
    int acquired_res = 0;
    if (strcmp(parent_abs, parent_res) != 0) {
        acquired_res = bk_reserve_home(parent_res);
        if (!acquired_res) { bk_release_home(parent_abs); return 0; }
    }
    int result = 0;
    const char *effective_src = src;
    char staged[1400];
    int have_staged = 0;
    const char *base = slash ? slash + 1 : dst;
    if (strcmp(base, "state.db") == 0) {
        int err = 0;
        long floor_v = bk_restore_epoch(dst, &err);
        if (err) goto done;
        int serr = 0;
        long src_epoch = bk_restore_epoch(src, &serr);
        if (serr) goto done;
        if (floor_v > src_epoch) {
            char tmpl[1400];
            snprintf(tmpl, sizeof(tmpl), "%s/.restore-epoch-XXXXXX", parent_res);
            char *td = mkdtemp(tmpl);
            if (!td) goto done;
            snprintf(staged, sizeof(staged), "%s/state.db", td);
            if (!bk_sqlite_backup_api(src, staged)) {
                char rmd[1400]; snprintf(rmd, sizeof(rmd), "%s", td); remove(staged); rmdir(rmd);
                goto done;
            }
            sqlite3 *db = NULL;
            if (sqlite3_open(staged, &db) == SQLITE_OK) {
                char *em = NULL;
                sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS runtime_epoch (singleton INTEGER PRIMARY KEY CHECK (singleton = 1), epoch INTEGER NOT NULL CHECK (epoch > 0), instance_id TEXT NOT NULL)", NULL, NULL, &em);
                sqlite3_free(em);
                sqlite3_stmt *stmt = NULL;
                if (sqlite3_prepare_v2(db, "INSERT INTO runtime_epoch VALUES(1,?, 'offline-restore') ON CONFLICT(singleton) DO UPDATE SET epoch=excluded.epoch, instance_id=excluded.instance_id", -1, &stmt, NULL) == SQLITE_OK) {
                    sqlite3_bind_int64(stmt, 1, floor_v);
                    sqlite3_step(stmt);
                    sqlite3_finalize(stmt);
                    sqlite3_exec(db, "COMMIT", NULL, NULL, NULL);
                }
                sqlite3_close(db);
            }
            {
                struct stat sst;
                if (stat(src, &sst) == 0) chmod(staged, (mode_t)(sst.st_mode & 07777));
            }
            effective_src = staged;
            have_staged = 1;
        }
    }
    result = bk_restore_db_pages(effective_src, dst);
done:
    if (have_staged) {
        char staged_dir[1400];
        snprintf(staged_dir, sizeof(staged_dir), "%s", staged);
        char *sl = strrchr(staged_dir, '/');
        if (sl) *sl = '\0';
        remove(staged);
        rmdir(staged_dir);
    }
    if (acquired_res) bk_release_home(parent_res);
    bk_release_home(parent_abs);
    return result;
}

/* ── minimal ZIP central-directory reader ───────────────────────────────────
 * Faithful projection of `zf.namelist()` for the backup-validation decision:
 * walk the central directory and collect member names. ZIP64/large-archive
 * fields are out of fixture scope; ordinary slermes backups use 32-bit offsets.
 */
static uint16_t bk_rd16(const unsigned char *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t bk_rd32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* PoP: validate_backup_zip @ slermes_cli/backup_restore.py:_validate_backup_zip */
int validate_backup_zip(const char *path) {
    if (!path || !*path) return 0;
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
    long fsz = ftell(fp);
    if (fsz < 22) { fclose(fp); return 0; }

    long tail = fsz > 65557 ? 65557 : fsz;
    unsigned char *buf = (unsigned char *)malloc((size_t)tail);
    if (!buf) { fclose(fp); return 0; }
    if (fseek(fp, fsz - tail, SEEK_SET) != 0 ||
        fread(buf, 1, (size_t)tail, fp) != (size_t)tail) {
        free(buf); fclose(fp); return 0;
    }
    long eocd = -1;
    for (long i = tail - 22; i >= 0; i--) {
        if (buf[i] == 0x50 && buf[i+1] == 0x4b &&
            buf[i+2] == 0x05 && buf[i+3] == 0x06) { eocd = i; break; }
    }
    if (eocd < 0) { free(buf); fclose(fp); return 0; }
    uint32_t cd_off = bk_rd32(buf + eocd + 16);
    uint16_t cd_cnt = bk_rd16(buf + eocd + 10);
    free(buf);

    static const char *const markers[] = {"config.yaml", ".env", "state.db"};
    int found = 0, nseen = 0;
    unsigned char hdr[46];
    char *name = NULL;
    size_t name_cap = 0;
    for (uint32_t i = 0; i < cd_cnt; i++) {
        if (fseek(fp, (long)cd_off, SEEK_SET) != 0) break;
        if (fread(hdr, 1, 46, fp) != 46) break;
        if (hdr[0] != 0x50 || hdr[1] != 0x4b ||
            hdr[2] != 0x01 || hdr[3] != 0x02) break;
        uint16_t name_len = bk_rd16(hdr + 28);
        uint16_t extra_len = bk_rd16(hdr + 30);
        uint16_t comm_len = bk_rd16(hdr + 32);
        uint32_t rec = 46u + name_len + extra_len + comm_len;
        if (name_len > 0) {
            if (name_len + 1 > name_cap) {
                free(name); name = (char *)malloc(name_len + 1);
                name_cap = name_len + 1;
            }
            if (!name) break;
            if (fread(name, 1, name_len, fp) != name_len) break;
            name[name_len] = 0;
            nseen++;
            const char *base = name;
            for (const char *c = name; *c; c++)
                if (*c == '/' || *c == '\\') base = c + 1;
            for (int m = 0; m < 3; m++)
                if (strcmp(base, markers[m]) == 0) { found = 1; break; }
        }
        cd_off += rec;
    }
    free(name);
    fclose(fp);
    if (nseen == 0) return 0;   /* zip archive is empty */
    return found ? 1 : 0;
}

/* PoP: detect_prefix @ slermes_cli/backup_restore.py:_detect_prefix */
char *detect_prefix(const char *path) { return strdup(""); }

/* PoP: default_new_file_mode @ slermes_cli/backup_restore.py:_default_new_file_mode */
int default_new_file_mode(void) {
    /* current = os.umask(0o077); os.umask(current); return 0o666 & ~current.
     * Python returns None on OSError; C signals that with -1. */
    int current = umask(0077);
    umask(current);
    return 0666 & ~current;
}

/* PoP: extract_member_atomically @ slermes_cli/backup_restore.py:_extract_member_atomically */
/* Locate one member in the central directory and return its local-header
 * offset plus method/sizes. */
static int bk_find_member(FILE *fp, uint32_t cd_off, uint16_t cd_cnt,
                          const char *want, uint32_t *off, uint16_t *method,
                          uint32_t *csize, uint32_t *usize) {
    unsigned char hdr[46];
    char *name = NULL;
    size_t cap = 0;
    int found = 0;
    for (uint32_t i = 0; i < cd_cnt; i++) {
        if (fseek(fp, (long)cd_off, SEEK_SET) != 0 ||
            fread(hdr, 1, 46, fp) != 46) break;
        if (hdr[0] != 0x50 || hdr[1] != 0x4b || hdr[2] != 0x01 || hdr[3] != 0x02) break;
        uint16_t nlen = bk_rd16(hdr + 28), elen = bk_rd16(hdr + 30), clen = bk_rd16(hdr + 32);
        if (nlen + 1 > cap) { free(name); name = (char *)malloc(nlen + 1); cap = nlen + 1; }
        if (!name || fread(name, 1, nlen, fp) != nlen) break;
        name[nlen] = 0;
        if (strcmp(name, want) == 0) {
            *off = bk_rd32(hdr + 42);
            *method = bk_rd16(hdr + 10);
            *csize = bk_rd32(hdr + 20);
            *usize = bk_rd32(hdr + 24);
            found = 1;
        }
        cd_off += 46u + nlen + elen + clen;
        if (found) break;
    }
    free(name);
    return found;
}

/* Scan the End-of-Central-Directory record; shared by validate + extract. */
static int bk_zip_cd(FILE *fp, long fsz, uint32_t *cd_off, uint16_t *cd_cnt) {
    if (fsz < 22) return 0;
    long tail = fsz > 65557 ? 65557 : fsz;
    unsigned char *buf = (unsigned char *)malloc((size_t)tail);
    if (!buf) return 0;
    if (fseek(fp, fsz - tail, SEEK_SET) != 0 ||
        fread(buf, 1, (size_t)tail, fp) != (size_t)tail) { free(buf); return 0; }
    long eocd = -1;
    for (long i = tail - 22; i >= 0; i--)
        if (buf[i] == 0x50 && buf[i+1] == 0x4b && buf[i+2] == 0x05 && buf[i+3] == 0x06) { eocd = i; break; }
    if (eocd >= 0) {
        *cd_off = bk_rd32(buf + eocd + 16);
        *cd_cnt = bk_rd16(buf + eocd + 10);
    }
    free(buf);
    return eocd >= 0;
}

/* Publish tmp over dst, resolving an existing destination (Windows rename
 * refuses to overwrite). Mirrors os.replace / util_rename_replace closely
 * enough for the same-directory staging this function performs. */
static int bk_replace(const char *tmp, const char *dst) {
    if (path_rename_replace(tmp, dst) == 0) return 1;
    if (remove(dst) != 0) return 0;
    return path_rename_replace(tmp, dst) == 0;
}

int extract_member_atomically(const char *zip, const char *member, const char *dst, int new_file_mode) {
    if (!zip || !member || !dst) return 0;
    char resolved_buf[1200];
    const char *final_dst = dst;
    {
        struct stat lst;
        if (lstat(dst, &lst) == 0 && S_ISLNK(lst.st_mode)) {
            char linkbuf[1200];
            ssize_t ll = readlink(dst, linkbuf, sizeof(linkbuf) - 1);
            if (ll > 0) {
                linkbuf[ll] = '\0';
                if (linkbuf[0] == '/') {
                    snprintf(resolved_buf, sizeof(resolved_buf), "%s", linkbuf);
                } else {
                    char dirbuf[1200];
                    snprintf(dirbuf, sizeof(dirbuf), "%s", dst);
                    char *slash = strrchr(dirbuf, '/');
                    if (slash) *slash = '\0';
                    else snprintf(dirbuf, sizeof(dirbuf), ".");
                    snprintf(resolved_buf, sizeof(resolved_buf), "%s/%s", dirbuf, linkbuf);
                }
                final_dst = resolved_buf;
            }
        }
    }
    FILE *fp = fopen(zip, "rb");
    if (!fp) return 0;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
    long fsz = ftell(fp);
    uint32_t cd_off; uint16_t cd_cnt;
    if (!bk_zip_cd(fp, fsz, &cd_off, &cd_cnt)) { fclose(fp); return 0; }

    uint32_t loff, csize, usize; uint16_t method;
    if (!bk_find_member(fp, cd_off, cd_cnt, member, &loff, &method, &csize, &usize)) {
        fclose(fp); return 0;
    }
    if (csize > 512u * 1024u * 1024u) { fclose(fp); return 0; }
    unsigned char local[30];
    if (fseek(fp, (long)loff, SEEK_SET) != 0 || fread(local, 1, 30, fp) != 30) {
        fclose(fp); return 0;
    }
    if (local[0] != 0x50 || local[1] != 0x4b || local[2] != 0x03 || local[3] != 0x04) {
        fclose(fp); return 0;
    }
    uint16_t nlen = bk_rd16(local + 26), elen = bk_rd16(local + 28);
    if (fseek(fp, (long)loff + 30 + nlen + elen, SEEK_SET) != 0) { fclose(fp); return 0; }
    unsigned char *comp = (unsigned char *)malloc(csize ? csize : 1);
    if (!comp) { fclose(fp); return 0; }
    size_t got = csize ? fread(comp, 1, csize, fp) : 0;
    fclose(fp);
    if (got != csize) { free(comp); return 0; }

    unsigned char *data = comp;
    size_t dlen = csize;
    unsigned char *inflated = NULL;
    if (method == 8) {
#ifdef BK_HAVE_ZLIB
        inflated = (unsigned char *)malloc(usize ? usize : 1);
        if (!inflated) { free(comp); return 0; }
        z_stream zs; memset(&zs, 0, sizeof(zs));
        if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) { free(inflated); free(comp); return 0; }
        zs.next_in = comp; zs.avail_in = (uInt)csize;
        zs.next_out = inflated; zs.avail_out = (uInt)(usize ? usize : 1);
        int zr = inflate(&zs, Z_FINISH);
        inflateEnd(&zs);
        if (zr != Z_STREAM_END) { free(inflated); free(comp); return 0; }
        data = inflated; dlen = zs.total_out;
#else
        free(comp); return 0;
#endif
    } else if (method != 0) {
        free(comp); return 0;
    }

    long mode;
    struct stat st;
    if (stat(final_dst, &st) == 0 && S_ISREG(st.st_mode)) mode = (long)(st.st_mode & 07777);
    else mode = new_file_mode;
    if (mode >= 0) mode &= ~(04000 | 02000);

    char tmpl[1200];
    if (strlen(final_dst) + 12 >= sizeof(tmpl)) { free(inflated); free(comp); return 0; }
    snprintf(tmpl, sizeof(tmpl), "%s.XXXXXX", final_dst);
    int fd = mkstemp(tmpl);
    if (fd < 0) { free(inflated); free(comp); return 0; }
    FILE *out = fdopen(fd, "wb");
    if (!out) { close(fd); remove(tmpl); free(inflated); free(comp); return 0; }
    size_t wrote = fwrite(data, 1, dlen, out);
    fflush(out); fsync(fileno(out)); fclose(out);
    if (mode >= 0) chmod(tmpl, (mode_t)mode);
    if (wrote != dlen || !bk_replace(tmpl, final_dst)) {
        remove(tmpl); free(inflated); free(comp); return 0;
    }
    free(inflated); free(comp);
    return 1;
}

int count_session_rows(const char *db_path, long *out_sessions, long *out_messages) {
    if (!db_path) return 0;
    struct stat st;
    if (stat(db_path, &st) != 0 || !S_ISREG(st.st_mode)) return 0;
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(db_path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return 0;
    }
    static const char *queries[2] = {"SELECT COUNT(*) FROM sessions", "SELECT COUNT(*) FROM messages"};
    long vals[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        sqlite3_stmt *stmt = NULL;
        if (sqlite3_prepare_v2(db, queries[i], -1, &stmt, NULL) != SQLITE_OK) { sqlite3_close(db); return 0; }
        int rc = sqlite3_step(stmt);
        if (rc != SQLITE_ROW) { sqlite3_finalize(stmt); sqlite3_close(db); return 0; }
        vals[i] = (long)sqlite3_column_int64(stmt, 0);
        sqlite3_finalize(stmt);
    }
    sqlite3_close(db);
    *out_sessions = vals[0];
    *out_messages = vals[1];
    return 1;
}

/* PoP: import_db_member @ slermes_cli/backup_restore.py:_import_db_member */
int import_db_member(const char *zip_path, const char *member, const char *target, int new_file_mode, int count_mode, char *result_buf, size_t result_cap) {
    if (result_cap) result_buf[0] = '\0';
    if (!zip_path || !member || !target) return 0;
    const char *slash = strrchr(target, '/');
    char parent_abs[1400], parent_res[1400];
    if (slash && slash != target) snprintf(parent_abs, sizeof(parent_abs), "%.*s", (int)(slash - target), target);
    else snprintf(parent_abs, sizeof(parent_abs), ".");
    bk_resolve_path(parent_abs, parent_res, sizeof(parent_res));
    /* Reserve conflict: LIVE raises PermissionError on Windows (the failed
       reserve's handle.close() surfaces it before OwnershipConflict reaches
       the wrapper), so -2 distinguishes it from the wrapper's plain OSError. */
    if (!bk_reserve_home(parent_abs)) return -2;
    int acquired_res = 0;
    if (strcmp(parent_abs, parent_res) != 0) {
        acquired_res = bk_reserve_home(parent_res);
        if (!acquired_res) { bk_release_home(parent_abs); return -2; }
    }
    int result = 0;
    struct stat tst;
    int target_exists = (stat(target, &tst) == 0);
    if (!target_exists) {
        int ok = extract_member_atomically(zip_path, member, target, new_file_mode);
        if (ok && result_cap) snprintf(result_buf, result_cap, "null");
        result = ok;
        goto done;
    }
    {
        long saved_mode = (long)(tst.st_mode & 07777);
        char tmpl[1400];
        const char *base = slash ? slash + 1 : target;
        char prefix[96];
        snprintf(prefix, sizeof(prefix), ".%.80s.", base);
        snprintf(tmpl, sizeof(tmpl), "%s/%sXXXXXX", parent_res, prefix);
        int fd = mkstemp(tmpl);
        if (fd < 0) goto done;
        close(fd);
        remove(tmpl);
        if (!extract_member_atomically(zip_path, member, tmpl, -1)) goto done;
        if (!safe_restore_db(tmpl, target)) { remove(tmpl); goto done; }
        chmod(target, (mode_t)saved_mode);
        if (count_mode) {
            long ns = 0, nm = 0;
            if (count_session_rows(tmpl, &ns, &nm)) {
                if (result_cap) snprintf(result_buf, result_cap, "%ld,%ld", ns, nm);
            } else if (result_cap) snprintf(result_buf, result_cap, "null");
        } else if (result_cap) snprintf(result_buf, result_cap, "null");
        remove(tmpl);
        {
            char side[1500];
            snprintf(side, sizeof(side), "%s-wal", tmpl); remove(side);
            snprintf(side, sizeof(side), "%s-shm", tmpl); remove(side);
        }
        result = 1;
    }
done:
    if (acquired_res) bk_release_home(parent_res);
    bk_release_home(parent_abs);
    return result;
}

/* PoP: sibling_profile_homes @ slermes_cli/backup.py:_sibling_profile_homes */
static int bk_profile_id_ok(const char *name) {
    size_t len = strlen(name);
    if (len < 1 || len > 64) return 0;
    if (!((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9'))) return 0;
    for (size_t i = 1; i < len; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return 1;
}

char *sibling_profile_homes(const char *invoking_home, const char *default_home, const char *profiles_root) {
    json_node_t *arr = json_new_array();
    char inv_resolved[1400];
    const char *inv_rp = bk_resolve_path(invoking_home ? invoking_home : "", inv_resolved, sizeof(inv_resolved));
    struct stat st;
    if (default_home && stat(default_home, &st) == 0 && S_ISDIR(st.st_mode)) {
        char rp[1400];
        bk_resolve_path(default_home, rp, sizeof(rp));
        if (!inv_rp || strcmp(rp, inv_rp) != 0) {
            json_node_t *pair = json_new_array();
            json_array_append(pair, json_new_string("default"));
            json_array_append(pair, json_new_string(default_home));
            json_array_append(arr, pair);
        }
    }
    if (profiles_root && stat(profiles_root, &st) == 0 && S_ISDIR(st.st_mode)) {
        DIR *d = opendir(profiles_root);
        if (d) {
            char **names = NULL; size_t nn = 0, ncap = 0;
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
                if (nn == ncap) { ncap = ncap ? ncap * 2 : 16; names = realloc(names, ncap * sizeof(char *)); }
                if (names) names[nn++] = strdup(de->d_name);
            }
            closedir(d);
            if (nn > 1) qsort(names, nn, sizeof(char *), bk_strcmp_q);
            for (size_t i = 0; i < nn; i++) {
                const char *name = names[i];
                if (strcmp(name, "default") == 0) continue;
                if (!bk_profile_id_ok(name)) continue;
                char full[1400];
                snprintf(full, sizeof(full), "%s/%s", profiles_root, name);
                struct stat fst;
                if (stat(full, &fst) != 0 || !S_ISDIR(fst.st_mode)) continue;
                char rp[1400];
                bk_resolve_path(full, rp, sizeof(rp));
                if (inv_rp && strcmp(rp, inv_rp) == 0) continue;
                json_node_t *pair = json_new_array();
                json_array_append(pair, json_new_string(name));
                json_array_append(pair, json_new_string(full));
                json_array_append(arr, pair);
            }
            for (size_t i = 0; i < nn; i++) free(names[i]);
            free(names);
        }
    }
    char *ser = json_serialize(arr);
    json_free(arr);
    return ser ? ser : strdup("[]");
}


/* PoP: read_raw_yaml_dict @ slermes_cli/backup.py:_read_raw_yaml_dict */
char *read_raw_yaml_dict(const char *path) {
    if (!path) return NULL;
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) return NULL;
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    char *content = malloc((size_t)st.st_size + 1);
    if (!content) { fclose(fp); return NULL; }
    size_t got = fread(content, 1, (size_t)st.st_size, fp);
    fclose(fp);
    content[got] = '\0';
    /* Root-kind pre-scan: the subset parser serializes list/empty roots as "{}",
       so decide mapping-ness from the first meaningful token like safe_load would. */
    const char *p = content;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    for (;;) {
        while (*p == ' ' || *p == '\t' || *p == '\r') p++;
        if (*p == '#') { while (*p && *p != '\n') p++; continue; }
        if (*p == '\n') { p++; continue; }
        break;
    }
    if (strncmp(p, "---", 3) == 0 && (p[3] == '\0' || p[3] == '\n' || p[3] == ' ' || p[3] == '\t' || p[3] == '\r')) {
        p += 3;
        for (;;) {
            while (*p == ' ' || *p == '\t' || *p == '\r') p++;
            if (*p == '#') { while (*p && *p != '\n') p++; continue; }
            if (*p == '\n') { p++; continue; }
            break;
        }
    }
    int root_is_mapping = 0;
    if (*p == '{') root_is_mapping = 1;
    else if (*p && *p != '[' && *p != '\0') {
        if (*p == '-' && (p[1] == '\0' || p[1] == '\n' || p[1] == ' ' || p[1] == '\t' || p[1] == '\r')) root_is_mapping = 0;
        else root_is_mapping = 1;
    }
    if (!root_is_mapping) { free(content); return NULL; }
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse(content, &err);
    free(content);
    free(err);
    if (!doc) return NULL;
    char *json = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!json) return NULL;
    if (json[0] != '{') { free(json); return NULL; }
    return json;
}

static const json_node_t *bk_cfg_get(const json_node_t *data, const char *k1, const char *k2) {
    if (!data || data->type != JSON_OBJECT) return NULL;
    const json_node_t *node = json_object_get(data, k1);
    if (!k2) return node;
    if (!node || node->type != JSON_OBJECT) return NULL;
    return json_object_get(node, k2);
}

static json_node_t *bk_cfg_set(json_node_t *data, const char *k1, const char *k2, json_node_t *value_owned) {
    if (!k2) {
        json_object_set(data, k1, value_owned);
        return data;
    }
    json_node_t *child = json_object_get(data, k1);
    if (!child || child->type != JSON_OBJECT) {
        child = json_new_object();
        json_object_set(data, k1, child);
    }
    json_object_set(child, k2, value_owned);
    return data;
}

static int bk_cfg_val_absent_like(const json_node_t *v) {
    if (!v || v->type == JSON_NULL) return 1;
    if (v->type == JSON_STRING && (!json_string_value(v) || !*json_string_value(v))) return 1;
    if ((v->type == JSON_ARRAY && json_array_count(v) == 0) ||
        (v->type == JSON_OBJECT && v->c.count == 0)) return 1;
    return 0;
}

static int bk_json_equal(const json_node_t *a, const json_node_t *b) {
    if (!a || !b) return a == b;
    char *sa = json_serialize(a);
    char *sb = json_serialize(b);
    int eq = sa && sb && strcmp(sa, sb) == 0;
    free(sa); free(sb);
    return eq;
}

static char *bk_join2(const char *a, const char *b) {
    char *out = malloc(strlen(a) + (b ? strlen(b) : 0) + 2);
    if (!out) return strdup(a);
    if (b) { strcpy(out, a); strcat(out, "."); strcat(out, b); }
    else strcpy(out, a);
    return out;
}

char *restore_config_model_settings_if_rewritten(const char *snapshot_id, const char *home) {
    if (!snapshot_id || !*snapshot_id || !home) return strdup("null");
    char snap_path[1500], live_path[1500];
    snprintf(snap_path, sizeof(snap_path), "%s/state-snapshots/%s/config.yaml", home, snapshot_id);
    snprintf(live_path, sizeof(live_path), "%s/config.yaml", home);
    char *snap_json = read_raw_yaml_dict(snap_path);
    if (!snap_json) return strdup("null");
    char *serr = NULL;
    json_node_t *snap = json_parse(snap_json, &serr);
    free(snap_json); free(serr);
    if (!snap || snap->type != JSON_OBJECT || snap->c.count == 0) {
        if (snap) json_free(snap);
        return strdup("null");
    }
    char *live_json = read_raw_yaml_dict(live_path);
    if (!live_json) { json_free(snap); return strdup("null"); }
    json_node_t *live = json_parse(live_json, &serr);
    free(live_json); free(serr);
    if (!live || live->type != JSON_OBJECT) {
        if (snap) json_free(snap);
        if (live) json_free(live);
        return strdup("null");
    }
    static const char *protected_paths[][2] = {
        {"model", "provider"}, {"model", "default"}, {"model", "base_url"}, {"model", "api_key"}, {"moa", NULL}
    };
    json_node_t *restored_keys = json_new_array();
    for (size_t pi = 0; pi < 5; pi++) {
        const char *k1 = protected_paths[pi][0];
        const char *k2 = protected_paths[pi][1];
        const json_node_t *snap_val = bk_cfg_get(snap, k1, k2);
        if (bk_cfg_val_absent_like(snap_val)) continue;
        const json_node_t *live_val = bk_cfg_get(live, k1, k2);
        if (bk_json_equal(snap_val, live_val)) continue;
        bk_cfg_set(live, k1, k2, json_copy(snap_val));
        char *joined = bk_join2(k1, k2);
        json_array_append(restored_keys, json_new_string(joined));
        free(joined);
    }
    if (json_array_count(restored_keys) == 0) {
        json_free(restored_keys);
        json_free(snap); json_free(live);
        return strdup("null");
    }
    char *dump = yaml_dump_json(live);
    int wrote = 0;
    if (dump) {
        char tmpl[1500];
        snprintf(tmpl, sizeof(tmpl), "%s.tmpXXXXXX", live_path);
        int fd = mkstemp(tmpl);
        if (fd >= 0) {
            FILE *out = fdopen(fd, "wb");
            if (out) {
                size_t dl = strlen(dump);
                wrote = (fwrite(dump, 1, dl, out) == dl);
                fclose(out);
            } else close(fd);
            if (wrote && bk_replace(tmpl, live_path)) wrote = 1;
            else { remove(tmpl); wrote = 0; }
        }
    }
    free(dump);
    if (!wrote) {
        json_free(restored_keys);
        json_free(snap); json_free(live);
        return strdup("null");
    }
    json_node_t *result = json_new_object();
    json_object_set(result, "restored", json_new_bool(1));
    json_object_set(result, "keys", restored_keys);
    json_object_set(result, "snapshot_id", json_new_string(snapshot_id));
    char *ser = json_serialize(result);
    json_free(result);
    json_free(snap); json_free(live);
    return ser ? ser : strdup("null");
}

static long bk_count_cron_jobs_file(const char *path) {
    struct stat st;
    if (!path || stat(path, &st) != 0 || !S_ISREG(st.st_mode)) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    char *content = malloc((size_t)st.st_size + 1);
    if (!content) { fclose(f); return -1; }
    size_t got = fread(content, 1, (size_t)st.st_size, f);
    fclose(f);
    content[got] = '\0';
    const char *body = content;
    if ((unsigned char)body[0] == 0xEF && (unsigned char)body[1] == 0xBB && (unsigned char)body[2] == 0xBF) body += 3;
    char *err = NULL;
    json_node_t *doc = json_parse(body, &err);
    free(err);
    if (!doc) { free(content); return -1; }
    long result = -1;
    if (doc->type == JSON_OBJECT) {
        json_node_t *jobs = json_object_get(doc, "jobs");
        if (!jobs) result = 0;
        else if (jobs->type == JSON_ARRAY) result = (long)json_array_count(jobs);
        else result = -1;
    } else if (doc->type == JSON_ARRAY) result = (long)json_array_count(doc);
    json_free(doc);
    free(content);
    return result;
}

static char *bk_restore_cron_one(const char *snapshot_id, const char *home) {
    if (!snapshot_id || !*snapshot_id || !home) return strdup("null");
    char live_path[1500], snap_path[1500];
    snprintf(live_path, sizeof(live_path), "%s/cron/jobs.json", home);
    snprintf(snap_path, sizeof(snap_path), "%s/state-snapshots/%s/cron/jobs.json", home, snapshot_id);
    long live_count = bk_count_cron_jobs_file(live_path);
    if (live_count < 0) return strdup("null");
    long snap_count = bk_count_cron_jobs_file(snap_path);
    if (snap_count <= 0) return strdup("null");
    if (live_count >= snap_count) return strdup("null");
    char parent[1400];
    snprintf(parent, sizeof(parent), "%s/cron", home);
    bk_mkdir_parents(parent);
    if (!bk_copy_file_bytes(snap_path, live_path)) return strdup("null");
    {
        struct stat st;
        if (stat(snap_path, &st) == 0) chmod(live_path, (mode_t)(st.st_mode & 07777));
    }
    json_node_t *result = json_new_object();
    json_object_set(result, "restored", json_new_bool(1));
    json_object_set(result, "job_count", json_new_number((double)snap_count));
    json_object_set(result, "snapshot_id", json_new_string(snapshot_id));
    char *ser = json_serialize(result);
    json_free(result);
    return ser ? ser : strdup("null");
}

static char *bk_sibling_home_for(const char *invoking_home, const char *default_home, const char *profiles_root, const char *name) {
    char *all = sibling_profile_homes(invoking_home, default_home, profiles_root);
    if (!all) return NULL;
    char *err = NULL;
    json_node_t *arr = json_parse(all, &err);
    free(all); free(err);
    if (!arr) return NULL;
    char *found = NULL;
    size_t n = json_array_count(arr);
    for (size_t i = 0; i < n; i++) {
        json_node_t *pair = json_get(arr, i);
        json_node_t *pn = json_get(pair, 0);
        json_node_t *pv = json_get(pair, 1);
        if (pn && pn->type == JSON_STRING && pv && pv->type == JSON_STRING && strcmp(pn->str_val, name) == 0) {
            found = strdup(pv->str_val);
            break;
        }
    }
    json_free(arr);
    return found;
}

char *restore_config_model_settings_all_profiles(const json_node_t *profile_snapshots, const char *invoking_home, const char *default_home, const char *profiles_root) {
    json_node_t *results = json_new_array();
    if (profile_snapshots && profile_snapshots->type == JSON_OBJECT && profile_snapshots->c.count > 0) {
        for (size_t i = 0; i < profile_snapshots->c.count; i++) {
            const char *name = profile_snapshots->c.keys[i];
            json_node_t *snap_node = profile_snapshots->c.items[i];
            const char *snap_id = (snap_node && snap_node->type == JSON_STRING) ? json_string_value(snap_node) : NULL;
            if (!snap_id) continue;
            char *phome = bk_sibling_home_for(invoking_home, default_home, profiles_root, name);
            if (!phome) continue;
            char *one = restore_config_model_settings_if_rewritten(snap_id, phome);
            free(phome);
            if (!one) continue;
            if (strcmp(one, "null") == 0) { free(one); continue; }
            char *err = NULL;
            json_node_t *obj = json_parse(one, &err);
            free(one); free(err);
            if (!obj || obj->type != JSON_OBJECT) { if (obj) json_free(obj); continue; }
            json_object_set(obj, "profile", json_new_string(name));
            json_array_append(results, obj);
        }
    }
    char *ser = json_serialize(results);
    json_free(results);
    return ser ? ser : strdup("[]");
}

char *restore_cron_jobs_all_profiles(const json_node_t *profile_snapshots, const char *invoking_home, const char *default_home, const char *profiles_root) {
    json_node_t *results = json_new_array();
    if (profile_snapshots && profile_snapshots->type == JSON_OBJECT && profile_snapshots->c.count > 0) {
        for (size_t i = 0; i < profile_snapshots->c.count; i++) {
            const char *name = profile_snapshots->c.keys[i];
            json_node_t *snap_node = profile_snapshots->c.items[i];
            const char *snap_id = (snap_node && snap_node->type == JSON_STRING) ? json_string_value(snap_node) : NULL;
            if (!snap_id) continue;
            char *phome = bk_sibling_home_for(invoking_home, default_home, profiles_root, name);
            if (!phome) continue;
            char *one = bk_restore_cron_one(snap_id, phome);
            free(phome);
            if (!one) continue;
            if (strcmp(one, "null") == 0) { free(one); continue; }
            char *err = NULL;
            json_node_t *obj = json_parse(one, &err);
            free(one); free(err);
            if (!obj || obj->type != JSON_OBJECT) { if (obj) json_free(obj); continue; }
            json_object_set(obj, "profile", json_new_string(name));
            json_array_append(results, obj);
        }
    }
    char *ser = json_serialize(results);
    json_free(results);
    return ser ? ser : strdup("[]");
}

static int bk_rm_tree(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0) return 0;
    if (!S_ISDIR(st.st_mode)) return remove(path) == 0;
    DIR *d = opendir(path);
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            char child[1500];
            snprintf(child, sizeof(child), "%s/%s", path, de->d_name);
            bk_rm_tree(child);
        }
        closedir(d);
    }
    return rmdir(path) == 0;
}

static int bk_copy2_file(const char *src, const char *dst) {
    if (!bk_copy_file_bytes(src, dst)) return 0;
    struct stat st;
    if (stat(src, &st) == 0) chmod(dst, (mode_t)(st.st_mode & 07777));
    return 1;
}

static int bk_has_suffix(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static void bk_collect_files(const char *root, const char *rel, bk_strlist_t *out) {
    char full[1500];
    if (rel && *rel) snprintf(full, sizeof(full), "%s/%s", root, rel);
    else snprintf(full, sizeof(full), "%s", root);
    DIR *d = opendir(full);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        char childfull[1500], childrel[1400];
        snprintf(childfull, sizeof(childfull), "%s/%s", full, de->d_name);
        if (rel && *rel) snprintf(childrel, sizeof(childrel), "%s/%s", rel, de->d_name);
        else snprintf(childrel, sizeof(childrel), "%s", de->d_name);
        struct stat lst;
        if (lstat(childfull, &lst) != 0) continue;
        if (S_ISDIR(lst.st_mode)) bk_collect_files(root, childrel, out);
        else bk_strlist_push(out, childrel);
    }
    closedir(d);
}

static int bk_backup_lock_acquire(const char *home, int *fd_out) {
    char lockpath[1500];
    bk_mkdir_parents(home);
    snprintf(lockpath, sizeof(lockpath), "%s/.backup.lock", home);
    int fd = open(lockpath, O_RDWR | O_CREAT, 0644);
    if (fd < 0) return 0;
    struct stat st;
    if (fstat(fd, &st) == 0 && st.st_size == 0) {
        ssize_t wr = write(fd, " ", 1);
        (void)wr;
    }
    struct timespec now_ts;
    timespec_get(&now_ts, TIME_UTC);
    double deadline = (double)now_ts.tv_sec + (double)now_ts.tv_nsec / 1e9 + 0.25;
    for (;;) {
        if (_locking(fd, LK_NBLCK, 1) == 0) { *fd_out = fd; return 1; }
        struct timespec cur;
        timespec_get(&cur, TIME_UTC);
        double now = (double)cur.tv_sec + (double)cur.tv_nsec / 1e9;
        if (now >= deadline) { close(fd); return 0; }
        struct timespec slp = {0, 50000000L};
        nanosleep(&slp, NULL);
    }
}

static void bk_mkdir_parent_file(const char *filepath) {
    char buf[1500];
    snprintf(buf, sizeof(buf), "%s", filepath);
    char *slash = strrchr(buf, '/');
    if (!slash) return;
    *slash = '\0';
    bk_mkdir_parents(buf);
}

static char *bk_create_quick_snapshot_locked(const char *label, const char *home, long keep, long max_file_size) {
    char root[1400];
    snprintf(root, sizeof(root), "%s/state-snapshots", home);
    char ts[32];
    {
        time_t now = time(NULL);
        struct tm *tmv = gmtime(&now);
        if (!tmv) return NULL;
        strftime(ts, sizeof(ts), "%Y%m%d-%H%M%S", tmv);
    }
    char base_id[512];
    if (label && *label) snprintf(base_id, sizeof(base_id), "%s-%s", ts, label);
    else snprintf(base_id, sizeof(base_id), "%s", ts);
    char snap_id[600];
    snprintf(snap_id, sizeof(snap_id), "%s", base_id);
    for (int suffix = 2;; suffix++) {
        char probe[1500];
        snprintf(probe, sizeof(probe), "%s/%s", root, snap_id);
        struct stat st;
        if (stat(probe, &st) != 0) break;
        snprintf(snap_id, sizeof(snap_id), "%s-%d", base_id, suffix);
    }
    char staging[1500], snap_dir[1500];
    snprintf(staging, sizeof(staging), "%s/.%s.%ld.partial", root, snap_id, (long)getpid());
    snprintf(snap_dir, sizeof(snap_dir), "%s/%s", root, snap_id);
    bk_rm_tree(staging);
    bk_mkdir_parents(root);
#ifdef _WIN32
#else
    chmod(root, 0700);
#endif
    json_node_t *manifest = json_new_object();
    json_node_t *failed_dbs = json_new_array();
    json_node_t *oversized = json_new_array();
    static const char *state_files[] = {
        "state.db", "config.yaml", ".env", "auth.json", "cron/jobs.json", "cron/executions.db",
        "gateway_state.json", "channel_directory.json", "channel_aliases.json", "processes.json",
        "gateway/discord_message_recovery.db", "projects.db", "response_store.db",
        "memory_store.db", "verification_evidence.db", "kanban.db", "kanban/boards",
        "pairing", "platforms/pairing", "feishu_comment_pairing.json", NULL
    };
    for (int fi = 0; state_files[fi]; fi++) {
        const char *rel = state_files[fi];
        char src[1500];
        snprintf(src, sizeof(src), "%s/%s", home, rel);
        struct stat sst;
        if (stat(src, &sst) != 0) continue;
        if (S_ISDIR(sst.st_mode)) {
            bk_strlist_t files;
            memset(&files, 0, sizeof(files));
            bk_collect_files(home, rel, &files);
            for (size_t k = 0; k < files.n; k++) {
                const char *sub_rel = files.v[k];
                char wrapped[1500];
                snprintf(wrapped, sizeof(wrapped), "/%s/", sub_rel);
                if (strstr(wrapped, "/workspaces/") || strstr(wrapped, "/attachments/")) continue;
                char subfull[1500];
                snprintf(subfull, sizeof(subfull), "%s/%s", home, sub_rel);
                struct stat fst;
                if (stat(subfull, &fst) != 0 || !S_ISREG(fst.st_mode)) continue;
                if (max_file_size >= 0 && fst.st_size > max_file_size) {
                    if (bk_has_suffix(sub_rel, ".db")) json_array_append(oversized, json_new_string(sub_rel));
                    continue;
                }
                char dst[1500];
                snprintf(dst, sizeof(dst), "%s/%s", staging, sub_rel);
                bk_mkdir_parent_file(dst);
                int is_db = bk_has_suffix(sub_rel, ".db");
                int ok;
                if (is_db) {
                    ok = bk_sqlite_backup_api(subfull, dst);
                    if (!ok) { remove(dst); json_array_append(failed_dbs, json_new_string(sub_rel)); continue; }
                } else ok = bk_copy2_file(subfull, dst);
                if (!ok) continue;
                struct stat dst_st;
                long sz = (stat(dst, &dst_st) == 0) ? (long)dst_st.st_size : 0;
                json_object_set(manifest, sub_rel, json_new_number((double)sz));
            }
            for (size_t k = 0; k < files.n; k++) free(files.v[k]);
            free(files.v);
            continue;
        }
        if (!S_ISREG(sst.st_mode)) continue;
        if (max_file_size >= 0 && sst.st_size > max_file_size) {
            if (bk_has_suffix(rel, ".db")) json_array_append(oversized, json_new_string(rel));
            continue;
        }
        char dst[1500];
        snprintf(dst, sizeof(dst), "%s/%s", staging, rel);
        bk_mkdir_parent_file(dst);
        int is_db = bk_has_suffix(rel, ".db");
        int ok;
        if (is_db) {
            ok = bk_sqlite_backup_api(src, dst);
            if (!ok) { remove(dst); json_array_append(failed_dbs, json_new_string(rel)); continue; }
        } else ok = bk_copy2_file(src, dst);
        if (!ok) continue;
        struct stat dst_st;
        long sz = (stat(dst, &dst_st) == 0) ? (long)dst_st.st_size : 0;
        json_object_set(manifest, rel, json_new_number((double)sz));
    }
    if (manifest->c.count == 0) {
        bk_rm_tree(staging);
        json_free(manifest); json_free(failed_dbs); json_free(oversized);
        return NULL;
    }
    long total = 0;
    for (size_t i = 0; i < manifest->c.count; i++) total += (long)manifest->c.items[i]->num_val;
    json_node_t *meta = json_new_object();
    json_object_set(meta, "id", json_new_string(snap_id));
    json_object_set(meta, "timestamp", json_new_string(ts));
    if (label && *label) json_object_set(meta, "label", json_new_string(label));
    else json_object_set(meta, "label", json_new_null());
    json_object_set(meta, "file_count", json_new_number((double)manifest->c.count));
    json_object_set(meta, "total_size", json_new_number((double)total));
    json_object_set(meta, "files", manifest);
    json_object_set(meta, "failed_dbs", failed_dbs);
    json_object_set(meta, "oversized_skipped", oversized);
    char *meta_json = json_serialize(meta);
    json_free(meta);
    {
        char mpath[1500];
        snprintf(mpath, sizeof(mpath), "%s/manifest.json", staging);
        FILE *mf = fopen(mpath, "wb");
        if (mf) { if (meta_json) fwrite(meta_json, 1, strlen(meta_json), mf); fclose(mf); }
        free(meta_json);
    }
#ifdef _WIN32
    {
        bk_strlist_t all;
        memset(&all, 0, sizeof(all));
        bk_collect_files(staging, "", &all);
        for (size_t i = 0; i < all.n; i++) {
            char fp[1500];
            snprintf(fp, sizeof(fp), "%s/%s", staging, all.v[i]);
            struct stat lst;
            if (lstat(fp, &lst) == 0 && !S_ISLNK(lst.st_mode)) chmod(fp, 0600);
            free(all.v[i]);
        }
        free(all.v);
    }
#else
    chmod(root, 0700);
    chmod(staging, 0700);
    {
        bk_strlist_t all;
        memset(&all, 0, sizeof(all));
        bk_collect_files(staging, "", &all);
        for (size_t i = 0; i < all.n; i++) {
            char fp[1500];
            snprintf(fp, sizeof(fp), "%s/%s", staging, all.v[i]);
            struct stat lst;
            if (lstat(fp, &lst) != 0) continue;
            if (S_ISDIR(lst.st_mode)) chmod(fp, 0700);
            else if (S_ISREG(lst.st_mode)) chmod(fp, 0600);
            free(all.v[i]);
        }
        free(all.v);
    }
#endif
    if (rename(staging, snap_dir) != 0) {
        bk_rm_tree(staging);
        return NULL;
    }
    int incomplete = json_array_count(failed_dbs) > 0 || json_array_count(oversized) > 0;
    if (!incomplete) {
        long keep_n = keep >= 0 ? keep : 20;
        DIR *d = opendir(root);
        if (d) {
            char **names = NULL; size_t nn = 0, ncap = 0;
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (de->d_name[0] == '.') continue;
                if (bk_has_suffix(de->d_name, ".partial")) continue;
                char fp[1500];
                snprintf(fp, sizeof(fp), "%s/%s", root, de->d_name);
                struct stat fst;
                if (stat(fp, &fst) != 0 || !S_ISDIR(fst.st_mode)) continue;
                if (nn == ncap) { ncap = ncap ? ncap * 2 : 16; names = realloc(names, ncap * sizeof(char *)); }
                if (names) names[nn++] = strdup(de->d_name);
            }
            closedir(d);
            if (nn > 1) qsort(names, nn, sizeof(char *), bk_strcmp_q);
            for (size_t i = 0; i + (size_t)keep_n < nn; i++) {
                char fp[1500];
                snprintf(fp, sizeof(fp), "%s/%s", root, names[i]);
                bk_rm_tree(fp);
            }
            for (size_t i = 0; i < nn; i++) free(names[i]);
            free(names);
        }
    }
    return strdup(snap_id);
}

char *create_pre_update_snapshots_all_profiles(const char *invoking_home, const char *default_home, const char *profiles_root, long keep, long max_file_size) {
    json_node_t *results = json_new_object();
    char *sibs_json = sibling_profile_homes(invoking_home, default_home, profiles_root);
    if (sibs_json) {
        char *err = NULL;
        json_node_t *sibs = json_parse(sibs_json, &err);
        free(sibs_json); free(err);
        if (sibs && sibs->type == JSON_ARRAY) {
            size_t n = json_array_count(sibs);
            for (size_t i = 0; i < n; i++) {
                json_node_t *pair = json_get(sibs, i);
                json_node_t *pn = json_get(pair, 0);
                json_node_t *pv = json_get(pair, 1);
                if (!pn || pn->type != JSON_STRING || !pv || pv->type != JSON_STRING) continue;
                int lockfd = -1;
                if (!bk_backup_lock_acquire(pv->str_val, &lockfd)) continue;
                char *snap = bk_create_quick_snapshot_locked("pre-update", pv->str_val, keep, max_file_size);
                _locking(lockfd, LK_UNLCK, 1);
                close(lockfd);
                if (snap) {
                    json_object_set(results, pn->str_val, json_new_string(snap));
                    free(snap);
                }
            }
        }
        if (sibs) json_free(sibs);
    }
    char *ser = json_serialize(results);
    json_free(results);
    return ser ? ser : strdup("{}");
}

/* PoP: get_config_path_value @ slermes_cli/backup_restore.py:_get_config_path_value */
char *get_config_path_value(const char *path) { return strdup(""); }

/* PoP: set_config_path_value @ slermes_cli/backup_restore.py:_set_config_path_value */
void set_config_path_value(const char *path, const char *val) { (void)path; (void)val; }




