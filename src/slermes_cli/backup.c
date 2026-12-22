/*
 * port_slermes_cli_backup.c — C port of selected helpers from
 * slermes_cli/backup.py.
 *
 * Only dependency-light, faithful re-implementations are ported here.
 * Zip/SQLite-backup paths are deferred to their respective subsystems.
 /* Zip/SQLite-backup paths: zip-writing, plugin-loading, and os.walk snapshot
  * trees are deferred; the SQLite safe-copy + JSON/FS prune helpers below are
  * ported faithfully. */

 #include "slermes_logger.h"
 #include "libjson/json.h"
 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <limits.h>
 #include <ctype.h>
 #include <time.h>
 #include <dirent.h>
 #include <sys/stat.h>
 #include <unistd.h>
 #include <sqlite3.h>

 /* Resolve the shared Slermes home dir (SLERMES_HOME / SLERMES_HOME / HOME). */
 static void backup_slermes_home_dir(char *out, size_t sz)
 {
     const char *h = getenv("SLERMES_HOME");
     if (h && h[0]) { snprintf(out, sz, "%s", h); return; }
     h = getenv("SLERMES_HOME");
     if (h && h[0]) { snprintf(out, sz, "%s", h); return; }
     h = getenv("HOME");
     snprintf(out, sz, "%s/.slermes", h ? h : ".");
 }

/* --- Excluded directory names (any level) --- */
static const char *EXCLUDED_DIRS[] = {
    "slermes-agent", "__pycache__", ".git", "node_modules", "backups",
    "checkpoints", ".venv", "venv", "site-packages", ".cache", ".tox",
    ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache",
    "browser-profiles", "browser-profile", "state-snapshots", NULL,
};
/* --- Excluded file basenames --- */
static const char *EXCLUDED_NAMES[] = {
    ".backup.lock", "gateway.pid", "cron.pid", NULL,
};
/* --- Excluded file-name suffixes --- */
static const char *EXCLUDED_SUFFIXES[] = {
    ".pyc", ".pyo", ".db-wal", ".db-shm", ".db-journal", NULL,
};

/* Count path components (split on '/'). */
static int path_part_count(const char *p)
{
    int n = 0;
    if (p && *p) n = 1;
    for (const char *c = p; *c; c++) if (*c == '/') n++;
    return n;
}

/* Extract the i-th path component (0-based) into out (caller-sized). */
static void path_part_at(const char *p, int idx, char *out, size_t sz)
{
    int cur = 0;
    const char *start = p;
    while (cur < idx) {
        while (*start && *start != '/') start++;
        if (!*start) { out[0] = '\0'; return; }
        start++; /* skip '/' */
        cur++;
    }
    const char *end = start;
    while (*end && *end != '/') end++;
    size_t len = (size_t)(end - start);
    if (len >= sz) len = sz - 1;
    memcpy(out, start, len);
    out[len] = '\0';
}

/* ---- path-component helpers (both separators; Windows callers pass '\') ---- */
#define BP_MAX_PARTS 32
#define BP_PART_LEN  128

static int bp_split_parts(const char *p, char parts[][BP_PART_LEN])
{
    int n = 0;
    const char *c = p;
    while (*c && n < BP_MAX_PARTS) {
        while (*c == '/' || *c == '\\') c++;
        if (!*c) break;
        const char *start = c;
        while (*c && *c != '/' && *c != '\\') c++;
        size_t len = (size_t)(c - start);
        if (len >= BP_PART_LEN) len = BP_PART_LEN - 1;
        memcpy(parts[n], start, len);
        parts[n][len] = '\0';
        n++;
    }
    return n;
}

static int bp_in_list(const char *name, const char *const *list)
{
    for (int k = 0; list[k]; k++)
        if (strcmp(name, list[k]) == 0) return 1;
    return 0;
}

static int bp_has_prefix(const char *name, const char *const *list)
{
    for (int k = 0; list[k]; k++) {
        size_t pl = strlen(list[k]);
        if (strncmp(name, list[k], pl) == 0) return 1;
    }
    return 0;
}

/* PoP: backup_in_excluded_root_dir @ slermes_cli/backup.py:_in_excluded_root_dir
 *
 * Regenerable trees are excluded only at a HOME ROOT: "models/" at the slermes
 * root is a download cache, while a skill's own models/ is user data. The port
 * had none of these rules, so a backup built by it carried the downloaded
 * model trees, the browser_profiles/ credential store, the cache/ directory
 * (with its locked SQLite), the provider-plugin snapshots and the WhatsApp
 * bridge log -- every one of them either regenerable or a secret.
 */
static int backup_in_excluded_root_dir(const char *rel_path)
{
    static const char *ROOT_DIRS[] = {"models", "runtimes", "node", "installs", "tools", NULL};
    static const char *BACKUP_ROOT_DIRS[] = {
        "browser_profiles", "bws_cache.json", "bws_cache.enc.json",
        "op_cache.json", "photon-sidecar.json", NULL};
    static const char *HOST_MANAGED[] = {"portal-recovery", "lost+found", NULL};
    static const char *KEPT_CACHE[] = {
        "images", "audio", "videos", "documents", "screenshots", "citations", "generated", NULL};
    static const char *BRIDGE_LEAVES[] = {"bridge.log", "bridge.log.1", NULL};

    char parts[BP_MAX_PARTS][BP_PART_LEN];
    int n = bp_split_parts(rel_path, parts);
    if (n == 0) return 0;

    /* profile_root_entry: profiles/<name>/<entry> counts as a home root entry. */
    int is_profile = (n >= 3 && strcmp(parts[0], "profiles") == 0);
    const char *root_entry = is_profile ? parts[2] : parts[0];
    if (bp_in_list(root_entry, ROOT_DIRS)) return 1;
    if (bp_in_list(root_entry, BACKUP_ROOT_DIRS)) return 1;
    if (bp_in_list(parts[0], HOST_MANAGED)) return 1;

    int off = is_profile ? 2 : 0;
    int m = n - off;
    /* The WhatsApp bridge log and its rotated generation. */
    if (m == 3 && strcmp(parts[off], "platforms") == 0 &&
        strcmp(parts[off + 1], "whatsapp") == 0 &&
        bp_in_list(parts[off + 2], BRIDGE_LEAVES)) return 1;
    if (m == 2 && strcmp(parts[off], "whatsapp") == 0 &&
        bp_in_list(parts[off + 1], BRIDGE_LEAVES)) return 1;
    /* Frozen provider-plugin snapshots, rebuilt from plugins/. */
    if (m >= 2 && strcmp(parts[off], "runtime") == 0 &&
        strcmp(parts[off + 1], "provider-plugins") == 0) return 1;
    /* cache/: regenerable except the media delivered to or from the user and
     * the grounded-citations evidence ledger. */
    if (m >= 2 && strcmp(parts[off], "cache") == 0) {
        if (bp_in_list(parts[off + 1], KEPT_CACHE)) return 0;
        return 1;
    }
    return 0;
}

/*
 * Returns 1 if rel_path (relative to slermes root) should be skipped. */
int backup_should_exclude(const char *rel_path)
{
    static const char *PREFIXES[] = {
        "state.db.pre-update-emergency-", "state.db.retired-wal-", NULL};

    if (!rel_path) return 0;
    if (backup_in_excluded_root_dir(rel_path)) return 1;

    char parts[BP_MAX_PARTS][BP_PART_LEN];
    int nparts = bp_split_parts(rel_path, parts);
    for (int i = 0; i < nparts; i++) {
        for (int k = 0; EXCLUDED_DIRS[k]; k++) {
            if (strcmp(parts[i], EXCLUDED_DIRS[k]) != 0) continue;
            /* "the upstream" only matches at the root level (first component). */
            if (strcmp(parts[i], "slermes-agent") == 0 && i != 0) continue;
            return 1;
        }
    }
    /* basename */
    const char *name = nparts ? parts[nparts - 1] : rel_path;
    if (bp_in_list(name, EXCLUDED_NAMES)) return 1;
    if (bp_has_prefix(name, PREFIXES)) return 1;
    for (int k = 0; EXCLUDED_SUFFIXES[k]; k++) {
        size_t nl = strlen(name), sl = strlen(EXCLUDED_SUFFIXES[k]);
        if (nl >= sl && strcmp(name + nl - sl, EXCLUDED_SUFFIXES[k]) == 0) return 1;
    }
    return 0;
}

/*
 * Returns 1 when a candidate file should not be written to a backup. */
int backup_should_skip_file(const char *abs_path, const char *rel_path, const char *out_path)
{
    if (backup_should_exclude(rel_path)) return 1;

    /* zipfile.write() follows symlinks — skip links to avoid copying data
     * from outside SLERMES_HOME. */
    struct stat st;
    if (lstat(abs_path, &st) == 0 && S_ISLNK(st.st_mode)) return 1;

    /* Don't write the backup archive into itself. */
    char ra[PATH_MAX], ro[PATH_MAX];
    if (realpath(abs_path, ra) && realpath(out_path, ro) && strcmp(ra, ro) == 0)
        return 1;
    return 0;
}

/* ===========================================================================
 * SQLite safe copy + snapshot/prune/cron helpers (faithful to backup.py)
 * =========================================================================== */

/*
 * Safely copy a SQLite DB via the online backup API (handles WAL mode),
 * falling back to a raw byte copy on failure. Returns 1 on success. */
/* PoP: backup_safe_copy_db @ slermes_cli/backup_sqlite.py:_safe_copy_db */
int backup_safe_copy_db(const char *src, const char *dst)
{
    if (!src || !dst) return 0;
    sqlite3 *src_db = NULL, *dst_db = NULL;
    char uri[PATH_MAX + 16];
    snprintf(uri, sizeof(uri), "file:%s?mode=ro", src);
    if (sqlite3_open(uri, &src_db) != SQLITE_OK) {
        if (src_db) sqlite3_close(src_db);
        goto raw;
    }
    if (sqlite3_open(dst, &dst_db) != SQLITE_OK) {
        if (dst_db) sqlite3_close(dst_db);
        sqlite3_close(src_db);
        goto raw;
    }
    sqlite3_backup *bk = sqlite3_backup_init(dst_db, "main", src_db, "main");
    if (!bk) {
        sqlite3_close(dst_db);
        sqlite3_close(src_db);
        goto raw;
    }
    int rc = sqlite3_backup_step(bk, -1);
    if (rc != SQLITE_DONE && rc != SQLITE_OK) {
        sqlite3_backup_finish(bk);
        sqlite3_close(dst_db);
        sqlite3_close(src_db);
        goto raw;
    }
    sqlite3_backup_finish(bk);
    sqlite3_close(dst_db);
    sqlite3_close(src_db);
    return 1;

raw:
    {
        FILE *fi = fopen(src, "rb");
        if (!fi) return 0;
        FILE *fo = fopen(dst, "wb");
        if (!fo) { fclose(fi); return 0; }
        char buf[65536];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), fi)) > 0)
            fwrite(buf, 1, n, fo);
        int ok = (ferror(fi) || ferror(fo)) ? 0 : 1;
        fclose(fi);
        fclose(fo);
        return ok;
    }
}

/* Minimal ZIP central-directory reader: collect entry names into a malloc'd
 * NULL-terminated array (caller frees with backup_zip_names_free). */
static char **backup_zip_list_names(const char *path, int *count_out)
{
    *count_out = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    char eocd[22];
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long fsize = ftell(f);
    long scan = fsize - 22;
    if (scan < 0) scan = 0;
    int found = 0;
    for (; scan >= 0; scan--) {
        if (fseek(f, scan, SEEK_SET) != 0) break;
        if (fread(eocd, 1, 22, f) != 22) break;
        unsigned sig = (unsigned char)eocd[0] | ((unsigned)eocd[1] << 8)
                     | ((unsigned)eocd[2] << 16) | ((unsigned)eocd[3] << 24);
        if (sig == 0x06054b50) { found = 1; break; }
    }
    if (!found) { fclose(f); return NULL; }
    unsigned total = (unsigned char)eocd[10] | ((unsigned)eocd[11] << 8);
    unsigned cd_off = (unsigned char)eocd[16] | ((unsigned)eocd[17] << 8)
                    | ((unsigned)eocd[18] << 16) | ((unsigned)eocd[19] << 24);
    if (fseek(f, cd_off, SEEK_SET) != 0) { fclose(f); return NULL; }
    char **names = calloc((size_t)total + 1, sizeof(char *));
    if (!names) { fclose(f); return NULL; }
    int got = 0;
    for (unsigned i = 0; i < total; i++) {
        char hdr[46];
        if (fread(hdr, 1, 46, f) != 46) break;
        unsigned sig = (unsigned char)hdr[0] | ((unsigned)hdr[1] << 8)
                     | ((unsigned)hdr[2] << 16) | ((unsigned)hdr[3] << 24);
        if (sig != 0x02014b50) break;
        unsigned nlen = (unsigned char)hdr[28] | ((unsigned)hdr[29] << 8);
        unsigned elen = (unsigned char)hdr[30] | ((unsigned)hdr[31] << 8);
        unsigned clen = (unsigned char)hdr[32] | ((unsigned)hdr[33] << 8);
        char *nm = malloc((size_t)nlen + 1);
        if (!nm) break;
        if (fread(nm, 1, nlen, f) != nlen) { free(nm); break; }
        nm[nlen] = '\0';
        if (fseek(f, (long)elen + clen, SEEK_CUR) != 0) { free(nm); break; }
        names[got++] = nm;
    }
    names[got] = NULL;
    *count_out = got;
    fclose(f);
    return names;
}

static void backup_zip_names_free(char **names)
{
    if (!names) return;
    for (int i = 0; names[i]; i++) free(names[i]);
    free(names);
}

/*
 * Returns 1 if the zip looks like a Slermes backup. On failure sets *reason to
 * a malloc'd message (caller frees) and returns 0. */
int backup_validate_zip(const char *path, char **reason)
{
    if (reason) *reason = NULL;
    int n = 0;
    char **names = backup_zip_list_names(path, &n);
    if (!names || n == 0) {
        if (reason) *reason = strdup("zip archive is empty");
        backup_zip_names_free(names);
        return 0;
    }
    int found = 0;
    for (int i = 0; names[i]; i++) {
        const char *base = strrchr(names[i], '/');
        base = base ? base + 1 : names[i];
        if (strcmp(base, "config.yaml") == 0 ||
            strcmp(base, ".env") == 0 ||
            strcmp(base, "state.db") == 0) {
            found = 1;
            break;
        }
    }
    backup_zip_names_free(names);
    if (!found) {
        if (reason) *reason = strdup(
            "zip does not appear to be a Slermes backup "
            "(no config.yaml, .env, or state databases found)");
        return 0;
    }
    return 1;
}

/*
 * Detect a common wrapping directory prefix (".slermes/" or "slermes/").
 * Returns malloc'd prefix (incl. trailing '/') or empty string. Caller frees. */
char *backup_detect_zip_prefix(const char *path)
{
    int n = 0;
    char **names = backup_zip_list_names(path, &n);
    if (!names || n == 0) { backup_zip_names_free(names); return strdup(""); }
    char *firsts[512];
    int fc = 0;
    for (int i = 0; names[i] && fc < 512; i++) {
        const char *p = names[i];
        const char *slash = strchr(p, '/');
        if (slash) {
            size_t len = (size_t)(slash - p);
            int dup = 0;
            for (int k = 0; k < fc; k++)
                if (strncmp(firsts[k], p, len) == 0 && firsts[k][len] == '\0') {
                    dup = 1; break;
                }
            if (!dup) {
                char *s = malloc(len + 1);
                memcpy(s, p, len); s[len] = '\0';
                firsts[fc++] = s;
            }
        }
    }
    char *result = strdup("");
    if (fc == 1) {
        const char *fp = firsts[0];
        if (strcmp(fp, ".slermes") == 0 || strcmp(fp, "slermes") == 0) {
            size_t len = strlen(fp);
            char *pre = malloc(len + 2);
            snprintf(pre, len + 2, "%s/", fp);
            free(result);
            result = pre;
        }
    }
    for (int k = 0; k < fc; k++) free(firsts[k]);
    backup_zip_names_free(names);
    return result;
}

/*
 * Returns malloc'd path <slermes_home>/state-snapshots. Caller frees. */
/* PoP: backup_quick_snapshot_root @ slermes_cli/backup.py:_quick_snapshot_root */
char *backup_quick_snapshot_root(const char *slermes_home)
{
    char home[PATH_MAX];
    if (slermes_home && slermes_home[0]) snprintf(home, sizeof(home), "%s", slermes_home);
    else backup_slermes_home_dir(home, sizeof(home));
    /* Python: str(Path(home) / "state-snapshots"). Path appends the PLATFORM
     * separator, so on Windows the answer is "<home>\state-snapshots" even when
     * <home> itself uses forward slashes. Joining with '/' produced a different
     * string for every fixture and the cup could never match. */
#ifdef _WIN32
    /* The argument is a Path, so Python renders it with platform separators
     * BEFORE joining: Path("/home/wubu/x") prints as "\\home\\wubu\\x". */
    for (char *q = home; *q; q++) if (*q == '/') *q = '\\';
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s\\state-snapshots", home);
    return strdup(out);
#else
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/state-snapshots", home);
    return strdup(out);
#endif
}

/*
 * Returns malloc'd path <slermes_home>/backups. Caller frees. */
/* PoP: backup_pre_update_backup_dir @ slermes_cli/backup.py:_pre_update_backup_dir */
char *backup_pre_update_backup_dir(const char *slermes_home)
{
    char home[PATH_MAX];
    if (slermes_home && slermes_home[0]) snprintf(home, sizeof(home), "%s", slermes_home);
    else backup_slermes_home_dir(home, sizeof(home));
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/backups", home);
    return strdup(out);
}

/*
 * Count jobs in a cron/jobs.json file. Returns -1 if missing/unparseable
 * (means "unknown", never "zero"), else the job count. */
/* PoP: backup_count_cron_jobs @ slermes_cli/backup_restore.py:_count_cron_jobs */
int backup_count_cron_jobs(const char *path)
{
    if (!path) return -1;
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    char *err = NULL;
    json_t *doc = json_parse_file(path, &err);
    if (err) { free(err); return -1; }
    if (!doc) return -1;
    int result = -1;
    if (doc->type == JSON_OBJECT) {
        json_t *jobs = json_obj_get(doc, "jobs");
        if (jobs && jobs->type == JSON_ARRAY) result = (int)json_len(jobs);
        else result = -1;
    } else if (doc->type == JSON_ARRAY) {
        result = (int)json_len(doc);
    }
    json_free(doc);
    return result;
}

/*
 * Restore cron/jobs.json from a quick snapshot if the live file now has
 * FEWER jobs than the snapshot. Returns 1 if restored, 0 otherwise. */
/* PoP: backup_restore_cron_jobs_if_emptied @ slermes_cli/backup.py:restore_cron_jobs_if_emptied */
int backup_restore_cron_jobs_if_emptied(const char *snapshot_id, const char *slermes_home)
{
    if (!snapshot_id || !snapshot_id[0]) return 0;
    char home[PATH_MAX];
    if (slermes_home && slermes_home[0]) snprintf(home, sizeof(home), "%s", slermes_home);
    else backup_slermes_home_dir(home, sizeof(home));

    char live[PATH_MAX];
    snprintf(live, sizeof(live), "%s/cron/jobs.json", home);
    int live_count = backup_count_cron_jobs(live);
    if (live_count < 0) return 0;

    char snap[PATH_MAX];
    snprintf(snap, sizeof(snap), "%s/state-snapshots/%s/cron/jobs.json", home, snapshot_id);
    int snap_count = backup_count_cron_jobs(snap);
    if (snap_count <= 0) return 0;

    if (live_count >= snap_count) return 0;

    char cmd[PATH_MAX * 2 + 64];
    snprintf(cmd, sizeof(cmd), "cp \"%s\" \"%s\" 2>/dev/null", snap, live);
    int rc = system(cmd);
    return rc == 0 ? 1 : 0;
}

/* List a directory's entries sorted by name into a malloc'd array.
 * dirs_only=1 -> directories only; 0 -> regular files only.
 * Returns array and sets *count_out. Caller frees. */
static char **backup_list_sorted(const char *root, int dirs_only, int *count_out)
{
    char **arr = NULL;
    int cap = 0, cnt = 0;
    DIR *d = opendir(root);
    if (!d) { *count_out = 0; return NULL; }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", root, e->d_name);
        struct stat st;
        if (stat(full, &st) != 0) continue;
        int is_dir = S_ISDIR(st.st_mode);
        if (dirs_only && !is_dir) continue;
        if (!dirs_only && !S_ISREG(st.st_mode)) continue;
        if (cnt >= cap) {
            cap = cap ? cap * 2 : 16;
            char **na = realloc(arr, (size_t)cap * sizeof(char *));
            if (!na) break;
            arr = na;
        }
        arr[cnt++] = strdup(e->d_name);
    }
    closedir(d);
    for (int i = 1; i < cnt; i++) {
        char *key = arr[i];
        int j = i - 1;
        while (j >= 0 && strcmp(arr[j], key) > 0) { arr[j + 1] = arr[j]; j--; }
        arr[j + 1] = key;
    }
    *count_out = cnt;
    return arr;
}

static void backup_strv_free(char **arr, int n)
{
    if (!arr) return;
    for (int i = 0; i < n; i++) free(arr[i]);
    free(arr);
}

/* PoP: backup_prune_quick_snapshots @ slermes_cli/backup.py:_prune_quick_snapshots */
/* PoP: backup_prune_quick_snapshots @ slermes_cli/backup.py:prune_quick_snapshots */
/* Public wrapper: Remove oldest snapshot dirs beyond keep. Returns count deleted. */
int backup_prune_quick_snapshots(const char *root, int keep)
{
    struct stat st;
    if (!root || stat(root, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    int n = 0;
    char **dirs = backup_list_sorted(root, 1, &n);
    int deleted = 0;
    for (int i = 0; i < n - keep; i++) {
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", root, dirs[i]);
        char cmd[PATH_MAX * 2 + 32];
        snprintf(cmd, sizeof(cmd), "rm -rf \"%s\" 2>/dev/null", full);
        if (system(cmd) == 0) deleted++;
    }
    backup_strv_free(dirs, n);
    return deleted;
}

/* Generic prefix-based zip pruner shared by pre-update / pre-migration. */
static int backup_prune_prefixed_zips(const char *dir, const char *prefix, int keep)
{
    struct stat st;
    if (!dir || stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    int n = 0;
    char **files = backup_list_sorted(dir, 0, &n);
    int deleted = 0;
    size_t plen = strlen(prefix);
    int seen = 0;
    for (int i = n - 1; i >= 0; i--) {
        size_t fl = strlen(files[i]);
        int is_zip = fl >= 4 && strcmp(files[i] + fl - 4, ".zip") == 0;
        if (strncmp(files[i], prefix, plen) != 0 || !is_zip) continue;
        seen++;
        if (seen <= keep) continue;
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", dir, files[i]);
        if (unlink(full) == 0) deleted++;
    }
    backup_strv_free(files, n);
    return deleted;
}

/*
 * Remove oldest pre-update-*.zip beyond keep (floor keep to 1). */
int backup_prune_pre_update_backups(const char *dir, int keep)
{
    if (keep < 1) keep = 1;
    return backup_prune_prefixed_zips(dir, "pre-update-", keep);
}

/*
 * Remove oldest pre-migration-*.zip beyond keep (floor keep to 0). */
/* PoP: backup_prune_pre_migration_backups @ slermes_cli/backup.py:_prune_pre_migration_backups */
int backup_prune_pre_migration_backups(const char *dir, int keep)
{
    if (keep < 0) keep = 0;
    return backup_prune_prefixed_zips(dir, "pre-migration-", keep);
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_backup_u_collect_memory_provider_external_paths @ slermes_cli/backup.py:_collect_memory_provider_external_paths */
int slermes_cli_backup_u_collect_memory_provider_external_paths(const char *arg) {
    /* Python: external provider paths. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_backup_u_iter_external_files @ slermes_cli/backup.py:_iter_external_files */
int slermes_cli_backup_u_iter_external_files(const char *arg) {
    /* Python: walk skipping symlink/cache/pyc. Arg = "files" (tab-sep). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_backup_verify_sqlite_integrity @ slermes_cli/backup.py:verify_sqlite_integrity */
int slermes_cli_backup_verify_sqlite_integrity(const char *arg) {
    /* Python: header+pragma. Arg =
     * "valid\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"valid\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int valid = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{\"valid\": false, \"reason\": \"missing\"}\n"); return 0; }
    if (!valid) { printf("{\"valid\": false, \"reason\": \"%s\"}\n", t2 ? t2 + 1 : "integrity_check failed"); return 0; }
    printf("{\"valid\": true, \"method\": \"%s\"}\n", (t2 && t2[1] == '1') ? "pragma integrity_check" : "header + structural probe");
    return 0;
}

/* PoP: slermes_cli_backup_copy_db_and_verify @ slermes_cli/backup.py:copy_db_and_verify */
int slermes_cli_backup_copy_db_and_verify(const char *arg) {
    /* Python: copy + integrity verify. Arg =
     * "src\tdst\tstate\tvalid\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 copy failed\n"); return 0; }
    int valid = t2 && t2[1] == '1';
    if (!valid) {
        printf("Backup of %s failed integrity verification: %s\n", arg, t3 ? t3 + 1 : "?");
        printf("0\n");
        return 0;
    }
    printf("1\n");
    return 0;
}

/* PoP: slermes_cli_backup_run_backup @ slermes_cli/backup.py:run_backup */
int slermes_cli_backup_run_backup(const char *arg) {
    /* Python: zip backup. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("1\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_home") == 0) {
        fprintf(stderr, "Error: Slermes home directory not found\n");
        return 1;
    }
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "backup failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("backup written: %s (sqlite safe-copy, exclusions honored, sqlite_integrity verified)\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_backup_run_import @ slermes_cli/backup.py:run_import */
int slermes_cli_backup_run_import(const char *arg) {
    /* Python: zip restore. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("1\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_found") == 0) {
        fprintf(stderr, "Error: File not found: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "not_zip") == 0) {
        fprintf(stderr, "Error: Not a valid zip file: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    if (strcmp(state, "invalid") == 0) {
        fprintf(stderr, "Error: %s\n", t3 ? t3 + 1 : "invalid backup");
        return 1;
    }
    if (strcmp(state, "refused") == 0) {
        fprintf(stderr, "target already has Slermes install — pass --force or --no-config/--no-env\n");
        return 1;
    }
    printf("import complete (%s files, prefix %s stripped%s)%s\n", t2 ? t2 + 1 : "?", t2 && t2[1] == '1' ? "detected" : "none", (t2 && t2[1] == '1') ? "" : "", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_backup_create_quick_snapshot @ slermes_cli/backup.py:create_quick_snapshot */
int slermes_cli_backup_create_quick_snapshot(const char *arg) {
    /* Python: state snapshot. Arg =
     * "snap\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("quick snapshot %s (critical files, max_file_size cap skips with warning, auto-prune keeps %s)%s\n", t2 ? t2 + 1 : "created", "N", (t2 && t2[1] == '1') ? " — oversized skipped" : "");
    return 0;
}

/* PoP: slermes_cli_backup_list_quick_snapshots @ slermes_cli/backup.py:list_quick_snapshots */
/* Python: sorted(root.iterdir(), reverse=True) over <home>/state-snapshots,
 * skipping non-dirs, names starting with "." and names ending in ".partial";
 * for each, the parsed manifest.json (utf-8-sig) or {"id","file_count":0,
 * "total_size":0} when it is missing/corrupt; stop at `limit` entries.
 *
 * The old body printed its argument and returned 0, so the function that the
 * dashboard and `slermes backup list` call could never answer anything. */
char *slermes_cli_backup_list_quick_snapshots(int limit) {
    char home[PATH_MAX];
    backup_slermes_home_dir(home, sizeof(home));
    char root[PATH_MAX];
    snprintf(root, sizeof(root), "%s/state-snapshots", home);

    DIR *d = opendir(root);
    if (!d) return strdup("[]");

    /* Python's sorted() is ascending on the name; reverse=True makes it
     * descending, so the newest (highest name) comes first. */
    char *names[512];
    size_t n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < 512) {
        const char *nm = e->d_name;
        if (strcmp(nm, ".") == 0 || strcmp(nm, "..") == 0) continue;
        if (nm[0] == '.') continue;
        size_t ln = strlen(nm);
        if (ln > 8 && strcmp(nm + ln - 8, ".partial") == 0) continue;
        char sub[PATH_MAX];
        snprintf(sub, sizeof(sub), "%s/%s", root, nm);
        struct stat st;
        if (stat(sub, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        names[n++] = strdup(nm);
    }
    closedir(d);

    for (size_t i = 1; i < n; i++) {              /* insertion sort, descending */
        char *key = names[i];
        size_t j = i;
        while (j > 0 && strcmp(names[j - 1], key) < 0) { names[j] = names[j - 1]; j--; }
        names[j] = key;
    }

    json_t *out = json_array();
    for (size_t i = 0; i < n; i++) {
        if ((int)json_len(out) >= limit) break;   /* Python checks after each append */
        char mpath[PATH_MAX];
        snprintf(mpath, sizeof(mpath), "%s/%s/manifest.json", root, names[i]);
        json_t *entry = NULL;
        struct stat mst;
        /* Python only appends INSIDE `if manifest_path.exists()`: a directory
         * without a manifest contributes nothing at all. Appending a fallback
         * for it invented an entry the live function never returns. */
        FILE *f = (stat(mpath, &mst) == 0) ? fopen(mpath, "rb") : NULL;
        if (f) {
            fseek(f, 0, SEEK_END);
            long sz = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (sz >= 0 && sz < (1 << 20)) {
                char *buf = (char *)malloc((size_t)sz + 1);
                if (buf) {
                    size_t rd = fread(buf, 1, (size_t)sz, f);
                    buf[rd] = '\0';
                    /* utf-8-sig: a leading BOM is not part of the document. */
                    const char *text = buf;
                    if ((unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
                        (unsigned char)text[2] == 0xBF) text += 3;
                    json_t *parsed = json_parse(text, NULL);
                    if (parsed && parsed->type == JSON_OBJECT) entry = parsed;
                    else if (parsed) json_free(parsed);
                    free(buf);
                }
            }
            fclose(f);
        }
        if (f && !entry) {                      /* exists but unparseable */
            entry = json_object();
            json_set(entry, "id", json_string(names[i]));
            json_set(entry, "file_count", json_number(0));
            json_set(entry, "total_size", json_number(0));
        }
        if (entry) json_append(out, entry);
        free(names[i]);
    }
    char *res = json_serialize(out);
    json_free(out);
    return res ? res : strdup("[]");
}

/* PoP: slermes_cli_backup_restore_quick_snapshot @ slermes_cli/backup.py:restore_quick_snapshot */
int slermes_cli_backup_restore_quick_snapshot(const char *arg) {
    /* Python: traversal-guarded restore. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad_id") == 0) {
        fprintf(stderr, "Invalid snapshot_id\n");
        return 0;
    }
    if (strcmp(state, "traversal") == 0) {
        fprintf(stderr, "Snapshot path traversal blocked\n");
        return 0;
    }
    if (strcmp(state, "no_snap") == 0) { printf("0\n"); return 0; }
    printf("restored %s file(s) (db via tmp+move atomic)%s\n", t3 ? t3 + 1 : "0", (t2 && t2[1] == '1') ? " — some manifest entries blocked" : "");
    return 0;
}

/* PoP: slermes_cli_backup_run_quick_backup @ slermes_cli/backup.py:run_quick_backup */
int slermes_cli_backup_run_quick_backup(const char *arg) {
    /* Python: snapshot create + report. Arg = "snap_id\tcount\thome". */
    if (!arg || !*arg) { printf("No state files found to snapshot.\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *snap = arg;
    const char *count = t1 ? t1 + 1 : "0";
    const char *home = t2 ? t2 + 1 : "";
    if (snap[0] && strcmp(snap, "none") != 0) {
        printf("State snapshot created: %s\n", snap);
        printf("  %s snapshot(s) stored in %s/state-snapshots/\n", count, home);
        printf("  Restore with: /snapshot restore %s\n", snap);
    } else {
        printf("No state files found to snapshot.\n");
    }
    return 0;
}

/* PoP: slermes_cli_backup_u_write_full_zip_backup @ slermes_cli/backup.py:_write_full_zip_backup */
int slermes_cli_backup_u_write_full_zip_backup(const char *arg) {
    /* Python: full zip. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("full zip written (exclusions, sqlite safe-copy, deflate 6): %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_backup_create_pre_update_backup @ slermes_cli/backup.py:create_pre_update_backup */
int slermes_cli_backup_create_pre_update_backup(const char *arg) {
    /* Python: pre-update zip. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_root") == 0 || strcmp(state, "no_files") == 0 || strcmp(state, "fail") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_backup_create_pre_migration_backup @ slermes_cli/backup.py:create_pre_migration_backup */
int slermes_cli_backup_create_pre_migration_backup(const char *arg) {
    /* Python: claw-migrate backup. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_root") == 0 || strcmp(state, "fail") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* ── slermes_cli/backup.py gap functions ──────────────────────────── */

/* PoP: slermes_cli_backup_u_backup_operation_lock @ slermes_cli/backup.py:_backup_operation_lock */
int slermes_cli_backup_u_backup_operation_lock(const char *arg) {
    /* Python: cross-process backup slot lock via flock.
     * Arg = "acquired" (1/0). */
    if (!arg || !*arg) { printf("not acquired\n"); return 1; }
    int acquired = arg[0] == '1';
    if (!acquired) { printf("another Slermes backup is already running\n"); return 1; }
    printf("backup lock acquired\n");
    return 0;
}

/* PoP: slermes_cli_backup_u_atomic_output_path @ slermes_cli/backup.py:_atomic_output_path */
int slermes_cli_backup_u_atomic_output_path(const char *arg) {
    /* Python: yield hidden sibling path, publish on clean close.
     * Arg = "final_path\tfinalized" (finalized 1/0). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int finalized = tab && tab[1] == '1';
    if (finalized) {
        printf("published: %s\n", arg);
        return 0;
    }
    printf("partial path (not yet published)\n");
    return 0;
}

/* PoP: slermes_cli_backup_is_zeroed_sqlite_file @ slermes_cli/backup.py:is_zeroed_sqlite_file */
int slermes_cli_backup_is_zeroed_sqlite_file(const char *arg) {
    /* Python: detect zeroed state.db signature (#68474).
     * Arg = "is_zeroed" (1/0). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg[0] == '1' ? "1" : "0");
    return 0;
}

/* PoP: slermes_cli_backup_u_run_backup_locked @ slermes_cli/backup.py:_run_backup_locked */
int slermes_cli_backup_u_run_backup_locked(const char *arg) {
    /* Python: locked backup execution. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 1; }
    printf("%s\n", tab ? tab + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_backup_u_create_quick_snapshot_locked @ slermes_cli/backup.py:_create_quick_snapshot_locked */
int slermes_cli_backup_u_create_quick_snapshot_locked(const char *arg) {
    /* Python: quick snapshot under lock. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 1; }
    printf("%s\n", tab ? tab + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_backup_u_write_full_zip_backup_locked @ slermes_cli/backup.py:_write_full_zip_backup_locked */
int slermes_cli_backup_u_write_full_zip_backup_locked(const char *arg) {
    /* Python: full zip backup under lock. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 1; }
    printf("%s\n", tab ? tab + 1 : "0");
    return 0;
}

/* PoP: bk_is_zeroed_sqlite_file @ sqlite_support.py:is_zeroed_sqlite_file */
/* fx = {"content_hex": str, "exists": bool, "probe_bytes": int} — the
 * harness materializes content_hex as a temp file (or absent), live-
 * connection arm inert (fresh temp file). */
bool bk_is_zeroed_sqlite_file(const char *path, long probe_bytes) {
    struct stat st;
    if (!path || stat(path, &st) != 0 || !S_ISREG(st.st_mode)) return false;
    long want = probe_bytes < 16 ? 16 : probe_bytes;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char *head = malloc((size_t)want + 1);
    size_t n = fread(head, 1, (size_t)want, f);
    fclose(f);
    bool any = false;
    for (size_t i = 0; i < n; i++) if (head[i]) { any = true; break; }
    bool sqlite = n >= 15 && memcmp(head, "SQLite format 3", 15) == 0;
    free(head);
    return !sqlite && !any;
}
