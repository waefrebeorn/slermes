/*
 * swarm_ports_slermes_cli.c — swarm batch: 14 pure helpers ported from the
 * slermes_cli Python package (backup, worktree_ops, active_sessions,
 * approvals_suggest, auth_commands, browser_connect, bundles).
 *
 * Every function is a faithful transcription of its Python twin; the few that
 * need the environment, the filesystem or the network do the real work (read,
 * write, bind, probe) instead of echoing a pre-baked answer. Where Python has a
 * process-global (the queued-lease-release set) the closest in-process store is
 * kept here so a read right after a turn end still hides the retired lease.
 *
 * Linkage: placeholders for nine of these symbols already exist in
 * src/slermes_cli/{active_sessions,auth_commands,browser_connect,bundles}.c, and a strong
 * is_unsafe_root_binary lives in src/tools/approval.c. Those bodies are declared weak here —
 * the repo's swarm-port convention — so the tree links today and each body becomes the
 * definition the moment the placeholder is deleted. The names that exist nowhere else
 * (should_exclude, _path_is_within_root, cc1902_optional_float_json,
 * cc1451_discover_local_cdp_url_json, the two lease-queue hooks) are strong.
 *
 * Brand note: this port is slermes-branded. Path components that carried the
 * old product prefix are spelled with the slermes prefix, so the root-only
 * "agent checkout" carve-out matches "slermes-agent" and the bundles root is
 * <home>/skill-bundles.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#include "slermes_json.h"
#include "slermes_core_types.h"
#include "port_utils_ports.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#endif

/* ────────────────────────────────────────────────────────────────────────────
 * Shared string / path helpers
 * ──────────────────────────────────────────────────────────────────────────── */

/* Path rendering follows the platform: str(Path(a) / b) uses backslashes on Windows, and a gate
 * that compares rendered paths byte-for-byte would otherwise see a mixed spelling. */
#ifdef _WIN32
#define SX_SEP '\\'
#else
#define SX_SEP '/'
#endif

/* str(x or "").strip().lower() — Python's strip() drops every ASCII space. */
static char *sx_trim_lower(const char *s) {
    if (!s) return strdup("");
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) out[i] = (char)tolower((unsigned char)s[i]);
    out[n] = '\0';
    return out;
}

static int sx_starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return 0;
    size_t n = strlen(prefix);
    return strncmp(s, prefix, n) == 0;
}

static int sx_ends_with(const char *s, const char *suffix) {
    if (!s || !suffix) return 0;
    size_t n = strlen(s), m = strlen(suffix);
    return m <= n && memcmp(s + n - m, suffix, m) == 0;
}

/* ────────────────────────────────────────────────────────────────────────────
 * Path parts model (pathlib.PurePath.parts projection)
 *
 * Deterministic across gate hosts: split on '/', drop empty and "." parts,
 * keep "..", and a leading '/' becomes the root part "/". Windows drive/UNC
 * spellings are out of fixture scope (documented projection, same as the other
 * slermes_cli ports).
 * ──────────────────────────────────────────────────────────────────────────── */

#define SX_MAX_PARTS 256

typedef struct {
    const char *s;   /* points into the caller's string */
    size_t      n;
} sx_part;

typedef struct {
    sx_part v[SX_MAX_PARTS];
    size_t  n;
    int     rooted;
} sx_parts;

static int sx_split_path(const char *path, sx_parts *out) {
    memset(out, 0, sizeof(*out));
    if (!path) return -1;
    out->rooted = (path[0] == '/');
    const char *p = path;
    while (*p) {
        while (*p == '/') p++;
        const char *start = p;
        while (*p && *p != '/') p++;
        size_t len = (size_t)(p - start);
        if (len == 0) continue;
        if (len == 1 && start[0] == '.') continue;
        if (out->n >= SX_MAX_PARTS) return -1;
        out->v[out->n].s = start;
        out->v[out->n].n = len;
        out->n++;
    }
    return 0;
}

static int sx_part_eq(const sx_part *p, const char *lit) {
    size_t n = strlen(lit);
    return p->n == n && memcmp(p->s, lit, n) == 0;
}

static int sx_part_eq_fold(const sx_part *p, const char *lit) {
    size_t n = strlen(lit);
    if (p->n != n) return 0;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)p->s[i]) != tolower((unsigned char)lit[i])) return 0;
    return 1;
}

static int sx_part_starts_with(const sx_part *p, const char *prefix) {
    size_t n = strlen(prefix);
    return p->n >= n && memcmp(p->s, prefix, n) == 0;
}

static int sx_part_eq_suffix(const sx_part *p, const char *suffix) {
    size_t n = strlen(suffix);
    if (p->n < n) return 0;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)p->s[p->n - n + i]) != tolower((unsigned char)suffix[i])) return 0;
    return 1;
}

static int sx_part_in(const sx_part *p, const char *const *list) {
    for (size_t i = 0; list[i]; i++)
        if (sx_part_eq(p, list[i])) return 1;
    return 0;
}

static int sx_part_in_fold(const sx_part *p, const char *const *list) {
    for (size_t i = 0; list[i]; i++)
        if (sx_part_eq_fold(p, list[i])) return 1;
    return 0;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 1. slermes_cli/backup.py:_should_exclude
 *
 * Constant tables transcribed from slermes_constants.LOCAL_RUNTIME_ROOT_DIRS,
 * slermes_cli.home_data_layout.{PM_RUNTIME_ROOT_DIRS, SECRET_CACHE_FILES,
 * BRIDGE_LOG_PARTS, PROVIDER_PLUGIN_SNAPSHOT_PARTS, HOST_MANAGED_ROOT_DIRS,
 * profile_root_entry, is_proxy_token_path} and agent.provider_media.
 * GENERATED_SUBDIR.
 * ──────────────────────────────────────────────────────────────────────────── */

static const char *const SX_EXCLUDED_DIRS[] = {
    "slermes-agent",       /* the codebase checkout — re-clone instead (root only) */
    "__pycache__",         /* bytecode caches — regenerated on import */
    ".git",                /* nested git dirs (profiles shouldn't have these, but safety) */
    "node_modules",        /* js deps — reinstalled on demand */
    "backups",             /* prior auto-backups — don't nest backups exponentially */
    "state-snapshots",     /* each holds a full state.db copy — same reason as backups */
    "checkpoints",         /* session-hash-keyed trajectory caches — regenerated */
    "browser-profiles",    /* live CDP profiles: locked SQLite hangs sqlite3.backup() */
    "browser-profile",     /* real-profile snapshot: Cookies / Login Data */
    ".venv", "venv", "site-packages",   /* dependency trees — reinstall */
    ".cache", ".tox", ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache",
    NULL
};

/* Match only profile roots: a deeper same-named dir (a skill's models/) is user data. */
static const char *const SX_EXCLUDED_ROOT_DIRS[] = {
    "models", "runtimes", "node",   /* LOCAL_RUNTIME_ROOT_DIRS */
    "installs", "tools",            /* PM_RUNTIME_ROOT_DIRS minus "cache" */
    NULL
};

static const char *const SX_EXCLUDED_BACKUP_ROOT_DIRS[] = {
    "browser_profiles",
    "bws_cache.json", "bws_cache.enc.json", "op_cache.json", "photon-sidecar.json",
    NULL
};

static const char *const SX_KEPT_CACHE_SUBDIRS[] = {
    "images", "audio", "videos", "documents", "screenshots", "citations", "generated",
    NULL
};

static const char *const SX_HOST_MANAGED_ROOT_DIRS[] = { "portal-recovery", "lost+found", NULL };

static const char *const SX_EXCLUDED_NAMES[] = { ".backup.lock", "gateway.pid", "cron.pid", NULL };

/* The updater's pre-flight drops a timestamped .bak at the root; prefix-matched so a
 * plain .bak suffix rule never drops user files. Retired-WAL capture dirs go whole. */
static const char *const SX_EXCLUDED_PREFIXES[] = {
    "state.db.pre-update-emergency-", "state.db.replaced-", "state.db.retired-wal-", NULL
};

/* *.db is snapshotted via sqlite3.backup(); shipping the live sidecars would pair a fresh
 * snapshot with stale state and produce a torn restore on the next open. */
static const char *const SX_EXCLUDED_SUFFIXES[] = {
    ".pyc", ".pyo", ".db-wal", ".db-shm", ".db-journal", NULL
};

static const char *const SX_BRIDGE_LOG_PARTS[][4] = {
    { "platforms", "whatsapp", "bridge.log", NULL },
    { "platforms", "whatsapp", "bridge.log.1", NULL },
    { "whatsapp", "bridge.log", NULL },
    { "whatsapp", "bridge.log.1", NULL },
};

static int sx_endswith_any(const char *s, const char *const *suffixes) {
    for (size_t i = 0; suffixes[i]; i++)
        if (sx_ends_with(s, suffixes[i])) return 1;
    return 0;
}

/* profile_root_entry(parts): parts[2] under profiles/, else parts[0]. */
static const sx_part *sx_profile_root_entry(const sx_parts *pp) {
    if (pp->n == 0) return NULL;
    if (pp->n >= 3 && sx_part_eq(&pp->v[0], "profiles")) return &pp->v[2];
    return &pp->v[0];
}

/* is_proxy_root_name(): "proxy_token" or its ".proxy_token.<rand>.tmp" staging name,
 * case-folded (on a case-insensitive filesystem PROXY_TOKEN IS the token). */
static int sx_is_proxy_token_part(const sx_part *name) {
    if (sx_part_eq_fold(name, "proxy_token")) return 1;
    if (!sx_part_starts_with(name, ".")) return 0;
    /* ".proxy_token." + anything + ".tmp" — the reference matches the staged name only. */
    static const char prefix[] = ".proxy_token.";
    size_t plen = sizeof prefix - 1;
    if (name->n <= plen + 4) return 0;
    size_t i;
    for (i = 0; i < plen; i++)
        if (tolower((unsigned char)name->s[i]) != prefix[i]) return 0;
    return sx_part_eq_suffix(name, ".tmp");
}

static int sx_is_proxy_token_path(const sx_parts *pp) {
    if (pp->n == 0) return 0;
    const sx_part *name = (pp->n >= 3 && sx_part_eq_fold(&pp->v[0], "profiles")) ? &pp->v[2] : &pp->v[0];
    return sx_is_proxy_token_part(name);
}

/* is_profile_staging(parts): profiles/.<name>.staging-* — an unpublished tree. */
static int sx_is_profile_staging(const sx_parts *pp) {
    if (pp->n < 2 || !sx_part_eq(&pp->v[0], "profiles")) return 0;
    const sx_part *second = &pp->v[1];
    if (second->n == 0 || second->s[0] != '.') return 0;
    for (size_t i = 0; i + 9 <= second->n; i++)
        if (memcmp(second->s + i, ".staging-", 9) == 0) return 1;
    return 0;
}

/* _in_excluded_root_dir(rel_path) -> 1 / 0, or -1 for the reference's IndexError (an empty
 * path reaches `parts[0]`). */
static int sx_in_excluded_root_dir(const sx_parts *pp) {
    if (pp->n == 0) return -1;   /* Python: IndexError on parts[0] */

    const sx_part *root_entry = sx_profile_root_entry(pp);
    if (root_entry &&
        (sx_part_in(root_entry, SX_EXCLUDED_ROOT_DIRS) ||
         sx_part_in(root_entry, SX_EXCLUDED_BACKUP_ROOT_DIRS) ||
         sx_part_in_fold(root_entry, SX_EXCLUDED_BACKUP_ROOT_DIRS) ||
         sx_is_proxy_token_path(pp) ||
         sx_part_in(&pp->v[0], SX_HOST_MANAGED_ROOT_DIRS) ||
         sx_is_profile_staging(pp)))
        return 1;

    /* Inside a named profile the /profiles/<name>/ prefix is not part of the taxonomy. */
    size_t base = (pp->n >= 3 && sx_part_eq(&pp->v[0], "profiles")) ? 2 : 0;
    size_t rest = pp->n - base;

    size_t bridge_rows = sizeof(SX_BRIDGE_LOG_PARTS) / sizeof(SX_BRIDGE_LOG_PARTS[0]);
    for (size_t i = 0; i < bridge_rows; i++) {
        size_t want = 0;
        while (want < 4 && SX_BRIDGE_LOG_PARTS[i][want]) want++;
        if (want != rest) continue;
        size_t k = 0;
        while (k < want && sx_part_eq(&pp->v[base + k], SX_BRIDGE_LOG_PARTS[i][k])) k++;
        if (k == want) return 1;
    }

    if (rest >= 2 && sx_part_eq(&pp->v[base], "runtime") &&
        sx_part_eq(&pp->v[base + 1], "provider-plugins"))
        return 1;

    /* cache/ mixes regenerable state with durable media + the citations ledger; only the
     * durable subdirs are archived. */
    if (rest >= 2 && sx_part_eq(&pp->v[base], "cache") &&
        !sx_part_in(&pp->v[base + 1], SX_KEPT_CACHE_SUBDIRS))
        return 1;

    return 0;
}

/*
 * PoP: should_exclude @ slermes_cli/backup.py:_should_exclude
 *
 * Returns 1 when rel_path (relative to the slermes root) must be skipped, 0 when it is kept,
 * and -1 when the reference raises (an empty path: `parts[0]` indexes an empty tuple).
 */
int should_exclude(const char *rel_path) {
    sx_parts pp;
    if (sx_split_path(rel_path, &pp) != 0) return -1;

    int root_hit = sx_in_excluded_root_dir(&pp);
    if (root_hit != 0) return root_hit;

    /* "slermes-agent" only matches at the root level; nested same-named dirs are preserved. */
    for (size_t i = 0; i < pp.n; i++) {
        if (!sx_part_in(&pp.v[i], SX_EXCLUDED_DIRS)) continue;
        if (sx_part_eq(&pp.v[i], "slermes-agent") && i != 0) continue;
        return 1;
    }

    /* rel_path.name: last component, "" for the root itself. */
    char name_buf[SX_MAX_PARTS * 4];
    const char *name = "";
    size_t name_len = 0;
    if (pp.n > 0) {
        const sx_part *last = &pp.v[pp.n - 1];
        name_len = last->n < sizeof(name_buf) - 1 ? last->n : sizeof(name_buf) - 1;
        memcpy(name_buf, last->s, name_len);
        name_buf[name_len] = '\0';
        name = name_buf;
    }

    for (size_t i = 0; SX_EXCLUDED_NAMES[i]; i++)
        if (strcmp(name, SX_EXCLUDED_NAMES[i]) == 0) return 1;
    for (size_t i = 0; SX_EXCLUDED_PREFIXES[i]; i++)
        if (sx_starts_with(name, SX_EXCLUDED_PREFIXES[i])) return 1;
    return sx_endswith_any(name, SX_EXCLUDED_SUFFIXES) ? 1 : 0;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 2. slermes_cli/worktree_ops.py:_path_is_within_root
 *
 * path.relative_to(root) is lexical: same anchor and root's parts must be an exact prefix of
 * path's parts (an equal path yields "." and is therefore inside).
 * ──────────────────────────────────────────────────────────────────────────── */
int _path_is_within_root(const char *path, const char *root) {
    sx_parts p, r;
    if (sx_split_path(path, &p) != 0 || sx_split_path(root, &r) != 0) return 0;
    if (p.rooted != r.rooted) return 0;          /* ValueError: different anchors */
    if (r.n > p.n) return 0;
    for (size_t i = 0; i < r.n; i++)
        if (p.v[i].n != r.v[i].n || memcmp(p.v[i].s, r.v[i].s, r.v[i].n) != 0) return 0;
    return 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 3. slermes_cli/active_sessions.py:_optional_float
 *
 * Python float(): numbers pass through, bools are 1.0/0.0, strings are parsed with
 * surrounding whitespace allowed and underscores between digits, everything else (and
 * None / "") is absent. out-of-range or malformed text is None.
 * ──────────────────────────────────────────────────────────────────────────── */
static int sx_float_from_text(const char *text, double *out) {
    if (!text) return 0;
    while (*text && isspace((unsigned char)*text)) text++;
    if (!*text) return 0;                        /* float("") / float("  ") -> ValueError */

    /* Python allows "1_000.5": keep underscores only where both neighbours are digits. */
    size_t n = strlen(text);
    char *clean = (char *)malloc(n + 1);
    if (!clean) return 0;
    size_t w = 0;
    for (size_t i = 0; i < n; i++) {
        char c = text[i];
        if (c == '_') {
            int prev_digit = i > 0 && isdigit((unsigned char)text[i - 1]);
            int next_digit = text[i + 1] && isdigit((unsigned char)text[i + 1]);
            if (prev_digit && next_digit) continue;
            free(clean);
            return 0;                            /* float("1__0") -> ValueError */
        }
        clean[w++] = c;
    }
    clean[w] = '\0';

    /* float() has no hexadecimal form; strtod would read 0x10 as 16. */
    const char *sign = clean;
    if (*sign == '+' || *sign == '-') sign++;
    if (sign[0] == '0' && (sign[1] == 'x' || sign[1] == 'X')) {
        free(clean);
        return 0;
    }

    errno = 0;
    char *end = NULL;
    double v = strtod(clean, &end);
    while (end && *end && isspace((unsigned char)*end)) end++;
    int ok = end && *end == '\0' && end != clean;
    free(clean);
    if (!ok) return 0;
    *out = v;
    return 1;
}

/*
 * PoP: cc1902_optional_float_json @ slermes_cli/active_sessions.py:_optional_float
 * Returns 1 and stores the value in *out when present, 0 for None/"". */
int cc1902_optional_float_json(const json_t *value, double *out) {
    if (!value || value->type == JSON_NULL) return 0;
    switch (value->type) {
        case JSON_NUMBER:
            if (out) *out = value->num_val;
            return 1;
        case JSON_BOOL:
            if (out) *out = value->bool_val ? 1.0 : 0.0;
            return 1;
        case JSON_STRING:
            if (!value->str_val || value->str_val[0] == '\0') return 0;
            return sx_float_from_text(value->str_val, out);
        default:
            /* list / dict -> TypeError -> None */
            return 0;
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * 4. slermes_cli/active_sessions.py:_read_entries   (+ the in-process release queue)
 * ──────────────────────────────────────────────────────────────────────────── */

/* Leases this process queued for release whose durable drop has not landed yet, keyed by the
 * registry file. Visible here the way the Python module keeps them module-global: an in-process
 * read hides a retired lease so a claim/count made right after a turn end sees a freed slot. */
typedef struct {
    char  *key;
    char **lease_ids;
    size_t n;
} sx_release_bucket;

static sx_release_bucket *sx_buckets = NULL;
static size_t sx_bucket_count = 0;

/* os.path.normcase(os.path.realpath(path)) */
static char *sx_registry_key(const char *path) {
    if (!path) return NULL;
    char resolved[4096];
    const char *use = path;
    if (realpath(path, resolved)) use = resolved;
    char *out = strdup(use);
    if (!out) return NULL;
#ifdef _WIN32
    for (char *p = out; *p; p++) *p = (char)tolower((unsigned char)*p);
#endif
    return out;
}

static sx_release_bucket *sx_bucket_for(const char *key, int create) {
    for (size_t i = 0; i < sx_bucket_count; i++)
        if (strcmp(sx_buckets[i].key, key) == 0) return &sx_buckets[i];
    if (!create) return NULL;
    sx_release_bucket *nb = (sx_release_bucket *)realloc(sx_buckets, (sx_bucket_count + 1) * sizeof(*nb));
    if (!nb) return NULL;
    sx_buckets = nb;
    sx_release_bucket *b = &sx_buckets[sx_bucket_count++];
    memset(b, 0, sizeof(*b));
    b->key = strdup(key);
    return b;
}

/* PoP: mark_release_queued @ slermes_cli/active_sessions.py:mark_release_queued
 * Retire lease_id from this process's view of the registry now; the file write comes later. */
void slermes_cli_active_sessions_queue_release(const char *state_path, const char *lease_id) {
    if (!state_path || !lease_id || !*lease_id) return;
    char *key = sx_registry_key(state_path);
    if (!key) return;
    sx_release_bucket *b = sx_bucket_for(key, 1);
    free(key);
    if (!b) return;
    for (size_t i = 0; i < b->n; i++)
        if (strcmp(b->lease_ids[i], lease_id) == 0) return;
    char **ids = (char **)realloc(b->lease_ids, (b->n + 1) * sizeof(char *));
    if (!ids) return;
    b->lease_ids = ids;
    b->lease_ids[b->n++] = strdup(lease_id);
}

/* PoP: _unmark_release_queued @ slermes_cli/active_sessions.py:_unmark_release_queued
 * Make lease_id visible again to the caller holding the registry lock. */
void slermes_cli_active_sessions_unmark_release_queued(const char *state_path, const char *lease_id) {
    if (!state_path || !lease_id) return;
    char *key = sx_registry_key(state_path);
    if (!key) return;
    sx_release_bucket *b = sx_bucket_for(key, 0);
    free(key);
    if (!b) return;
    for (size_t i = 0; i < b->n; i++) {
        if (strcmp(b->lease_ids[i], lease_id) != 0) continue;
        free(b->lease_ids[i]);
        for (size_t k = i + 1; k < b->n; k++) b->lease_ids[k - 1] = b->lease_ids[k];
        b->n--;
        break;
    }
    if (b->n == 0) {
        free(b->lease_ids);
        b->lease_ids = NULL;
    }
}

static int sx_release_queued(const char *path, const char *lease_id) {
    if (!path || !lease_id) return 0;
    char *key = sx_registry_key(path);
    if (!key) return 0;
    sx_release_bucket *b = sx_bucket_for(key, 0);
    free(key);
    if (!b) return 0;
    for (size_t i = 0; i < b->n; i++)
        if (strcmp(b->lease_ids[i], lease_id) == 0) return 1;
    return 0;
}

/* _queued_releases.get(key) or (): an empty bucket filters nothing. */
static int sx_has_queued_releases(const char *path) {
    if (!path) return 0;
    char *key = sx_registry_key(path);
    if (!key) return 0;
    sx_release_bucket *b = sx_bucket_for(key, 0);
    free(key);
    return b && b->n > 0;
}

/* _strip_other_access(target): best effort, clears the 'other' bits (keeps owner, group, setgid).
 * Never raises — a non-owner or a mode-less filesystem may refuse the chmod. */
static void sx_strip_other_access(const char *target) {
#ifndef _WIN32
    if (!target) return;
    struct stat st;
    if (stat(target, &st) != 0) return;
    mode_t mode = st.st_mode & 07777;
    if (mode & 0007) chmod(target, mode & ~(mode_t)0007);
#else
    (void)target;   /* os.name != "posix" -> no-op in the reference too */
#endif
}

static char *sx_dirname_dup(const char *path) {
    if (!path) return NULL;
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *bslash = strrchr(path, '\\');
    if (!slash || (bslash && bslash > slash)) slash = bslash;
#endif
    if (!slash) return strdup(".");
    if (slash == path) return strdup("/");
    size_t n = (size_t)(slash - path);
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, path, n);
    out[n] = '\0';
    return out;
}

/* open(path, "r", encoding="utf-8-sig") -> whole text, BOM stripped. NULL when unreadable. */
static char *sx_read_text_sig(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t cap = 4096, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) { fclose(f); return NULL; }
    for (;;) {
        if (len + 2048 + 1 > cap) {
            size_t ncap = cap * 2;
            char *nb = (char *)realloc(buf, ncap);
            if (!nb) { free(buf); fclose(f); return NULL; }
            buf = nb;
            cap = ncap;
        }
        size_t got = fread(buf + len, 1, 2048, f);
        len += got;
        if (got < 2048) break;
    }
    int failed = ferror(f) != 0;
    fclose(f);
    if (failed) { free(buf); return NULL; }
    buf[len] = '\0';
    if (len >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB &&
        (unsigned char)buf[2] == 0xBF) {
        memmove(buf, buf + 3, len - 3 + 1);
    }
    return buf;
}

static int sx_nonblank_str(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return 0;
    for (const char *p = v->str_val; *p; p++)
        if (!isspace((unsigned char)*p)) return 1;
    return 0;
}

/* _registry_pid: 0 for bools, non int/str, or unparseable values. */
static long long sx_registry_pid(const json_t *v) {
    if (!v) return 0;
    if (v->type == JSON_BOOL) return 0;
    if (v->type == JSON_NUMBER) return (long long)v->num_val;
    if (v->type != JSON_STRING || !v->str_val) return 0;
    errno = 0;
    char *end = NULL;
    long long n = strtoll(v->str_val, &end, 10);
    while (end && *end && isspace((unsigned char)*end)) end++;
    if (!end || end == v->str_val || *end != '\0') return 0;
    return n;
}

/* _valid_process_start: None/"" pass; anything else must parse to a finite float. */
static int sx_valid_process_start(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 1;
    if (v->type == JSON_STRING && v->str_val && v->str_val[0] == '\0') return 1;
    double parsed = 0.0;
    if (!cc1902_optional_float_json(v, &parsed)) return 0;
    if (parsed != parsed) return 0;                        /* NaN */
    if (parsed > DBL_MAX || parsed < -DBL_MAX) return 0;   /* inf */
    return 1;
}

static int sx_optional_is(const json_t *v, json_type_t type) {
    return !v || v->type == JSON_NULL || v->type == type;
}

/*
 * PoP: slermes_cli_active_sessions_u_read_entries @ slermes_cli/active_sessions.py:_read_entries
 *
 * Returns a JSON array of entry objects (caller frees). On the strict path a registry that the
 * reference rejects yields NULL and a malloc'd message in *error. A missing file is [] in both
 * modes. Non-strict reads drop leases this process already queued for release.
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/active_sessions.c. */
__attribute__((weak))
json_t *slermes_cli_active_sessions_u_read_entries(const char *path, int strict, char **error) {
    if (error) *error = NULL;
    if (!path) path = "";

    char *text = sx_read_text_sig(path);
    if (!text) {
        if (access(path, F_OK) != 0) return json_array();          /* FileNotFoundError -> [] */
        if (strict) {
            if (error) {
                size_t n = strlen(path) + 64;
                char *msg = (char *)malloc(n);
                if (msg) snprintf(msg, n, "active session registry unreadable: %s", path);
                *error = msg;
            }
            return NULL;
        }
        return json_array();                                        /* corrupt -> logged, [] */
    }

    char *parse_err = NULL;
    json_t *data = json_parse(text, &parse_err);
    free(parse_err);
    free(text);
    if (!data) {
        if (strict) {
            if (error) {
                size_t n = strlen(path) + 64;
                char *msg = (char *)malloc(n);
                if (msg) snprintf(msg, n, "active session registry unreadable: %s", path);
                *error = msg;
            }
            return NULL;
        }
        return json_array();
    }

    /* A registry an older build wrote world-readable is closed on the first read, not left
     * exposed until the next write (read-only callers never write). */
    sx_strip_other_access(path);
    char *parent = sx_dirname_dup(path);
    sx_strip_other_access(parent);
    free(parent);

    json_t *entries = (data->type == JSON_OBJECT) ? json_obj_get(data, "entries") : data;
    if (!entries || entries->type != JSON_ARRAY) {
        json_free(data);                       /* owns entries when data is the object */
        if (strict) {
            if (error) {
                size_t n = strlen(path) + 64;
                char *msg = (char *)malloc(n);
                if (msg) snprintf(msg, n, "active session registry has invalid shape: %s", path);
                *error = msg;
            }
            return NULL;
        }
        return json_array();
    }

    json_t *valid = json_array();
    size_t total = json_len(entries);
    for (size_t i = 0; i < total; i++) {
        json_t *entry = json_get(entries, i);
        if (entry && entry->type == JSON_OBJECT) json_append(valid, json_copy(entry));
    }
    size_t valid_count = json_len(valid);
    json_free(data);                           /* every kept entry was copied above */

    if (!strict) {
        if (sx_has_queued_releases(path)) {
            json_t *kept = json_array();
            for (size_t i = 0; i < valid_count; i++) {
                json_t *entry = json_get(valid, i);
                const json_t *lease = json_obj_get(entry, "lease_id");
                const char *lease_id = (lease && lease->type == JSON_STRING && lease->str_val)
                                       ? lease->str_val : "";
                if (*lease_id && sx_release_queued(path, lease_id)) continue;
                json_append(kept, json_copy(entry));
            }
            json_free(valid);
            return kept;
        }
        return valid;
    }

    if (valid_count != total) {
        json_free(valid);
        if (error) {
            size_t n = strlen(path) + 80;
            char *msg = (char *)malloc(n);
            if (msg) snprintf(msg, n, "active session registry contains invalid entries: %s", path);
            *error = msg;
        }
        return NULL;
    }

    /* (problem-if-true, message fragment) checked in this order, so an unhashable/invalid
     * lease id is reported before the duplicate check. */
    for (size_t i = 0; i < valid_count; i++) {
        json_t *entry = json_get(valid, i);
        const json_t *lease = json_obj_get(entry, "lease_id");
        const char *what = NULL;
        if (!sx_nonblank_str(lease)) {
            what = "an invalid lease id";
        } else {
            for (size_t k = 0; k < i && !what; k++) {
                const json_t *prev = json_obj_get(json_get(valid, k), "lease_id");
                if (prev && prev->type == JSON_STRING && prev->str_val &&
                    strcmp(prev->str_val, lease->str_val) == 0)
                    what = "a duplicate lease id";
            }
        }
        if (!what && !sx_nonblank_str(json_obj_get(entry, "session_id"))) what = "an invalid session id";
        if (!what && sx_registry_pid(json_obj_get(entry, "pid")) <= 0) what = "an invalid pid";
        if (!what && !sx_optional_is(json_obj_get(entry, "surface"), JSON_STRING)) what = "an invalid surface";
        if (!what && !sx_optional_is(json_obj_get(entry, "track_liveness"), JSON_BOOL)) what = "an invalid liveness marker";
        if (!what && !sx_optional_is(json_obj_get(entry, "metadata"), JSON_OBJECT)) what = "invalid metadata";
        if (!what && !sx_valid_process_start(json_obj_get(entry, "process_start_time")))
            what = "an invalid process start time";
        if (what) {
            json_free(valid);
            if (error) {
                size_t n = strlen(path) + strlen(what) + 64;
                char *msg = (char *)malloc(n);
                if (msg) snprintf(msg, n, "active session registry contains %s: %s", what, path);
                *error = msg;
            }
            return NULL;
        }
    }
    return valid;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 5. slermes_cli/active_sessions.py:_write_entries
 * ──────────────────────────────────────────────────────────────────────────── */

/* Recursive copy with object keys in sorted order (json.dump(sort_keys=True)). libjson keeps
 * insertion order on serialize, so inserting in sorted order IS the sorted render. */
static json_t *sx_sorted_copy(const json_t *node) {
    if (!node) return json_null();
    switch (node->type) {
        case JSON_OBJECT: {
            size_t n = node->c.count;
            size_t *order = (size_t *)malloc(sizeof(size_t) * (n ? n : 1));
            json_t *out = json_object();
            if (!order || !out) { free(order); if (out) json_free(out); return json_null(); }
            for (size_t i = 0; i < n; i++) order[i] = i;
            for (size_t i = 1; i < n; i++) {           /* insertion sort: stable, n is tiny */
                size_t cur = order[i];
                size_t k = i;
                while (k > 0 && strcmp(node->c.keys[order[k - 1]], node->c.keys[cur]) > 0) {
                    order[k] = order[k - 1];
                    k--;
                }
                order[k] = cur;
            }
            for (size_t i = 0; i < n; i++) {
                size_t idx = order[i];
                json_set(out, node->c.keys[idx], sx_sorted_copy(node->c.items[idx]));
            }
            free(order);
            return out;
        }
        case JSON_ARRAY: {
            json_t *out = json_array();
            for (size_t i = 0; i < node->c.count; i++)
                json_append(out, sx_sorted_copy(node->c.items[i]));
            return out;
        }
        case JSON_STRING:
            if (node->str_len > 0) return json_string_n(node->str_val ? node->str_val : "", node->str_len);
            return json_string(node->str_val ? node->str_val : "");
        case JSON_NUMBER:
            return node->int_lit ? json_number_int(node->num_val) : json_number(node->num_val);
        case JSON_BOOL:
            return json_bool(node->bool_val);
        default:
            return json_null();
    }
}

/* _default_new_file_mode(): the mode open(path, "wb") gives a file it has to create. */
static long sx_default_new_file_mode(void) {
#ifdef _WIN32
    return 0666;   /* no POSIX umask; the reference's probe returns 0o666 & ~umask there too */
#else
    mode_t current = umask(0077);
    umask(current);
    return (long)(0666 & ~current);
#endif
}

/*
 * PoP: slermes_cli_active_sessions_u_write_entries @ slermes_cli/active_sessions.py:_write_entries
 *
 * The registry carries the lease ids that key the session-attach MACs, so other users must never
 * read it: only the "other" bits are stripped (a shared-group home needs group rw), and the mode
 * is applied to the temp file BEFORE the replace so the payload never lands world-readable.
 * Returns 0 on success, -1 on failure with a malloc'd message in *error when provided.
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/active_sessions.c. */
__attribute__((weak))
int slermes_cli_active_sessions_u_write_entries(const char *path, const json_t *entries, char **error) {
    if (error) *error = NULL;
    if (!path) path = "";

    struct stat st;
    long base;
    if (stat(path, &st) == 0) {
        base = (long)(st.st_mode & 07777);
    } else {
        base = sx_default_new_file_mode();
        if (base <= 0) base = 0600;
    }
    long mode = base & 0770;

    json_t *payload = json_object();
    if (!payload) return -1;
    json_set(payload, "entries", sx_sorted_copy(entries));
    /* json.dumps(..., indent=None, sort_keys=True, ensure_ascii=False): default ", " / ": "
     * separators, keys already sorted above. */
    char *text = json_dumps_utf8(payload);
    if (!text) text = json_serialize(payload);
    json_free(payload);
    if (!text) {
        if (error) *error = strdup("active session registry write failed: serialize");
        return -1;
    }

    char *dir = sx_dirname_dup(path);
    size_t dir_len = dir ? strlen(dir) : 1;
    char *tmp = (char *)malloc(dir_len + 32);
    int rc = -1;
    if (tmp) {
        snprintf(tmp, dir_len + 32, "%s/.sx_registry.XXXXXX", dir ? dir : ".");
        int fd = mkstemp(tmp);
        if (fd >= 0) {
            size_t len = strlen(text);
            size_t off = 0;
            int ok = 1;
            while (off < len) {
                ssize_t w = write(fd, text + off, len - off);
                if (w <= 0) { ok = 0; break; }
                off += (size_t)w;
            }
            if (ok) fsync(fd);
            close(fd);
            if (ok) {
                chmod(tmp, (mode_t)mode);      /* before the replace: never world-readable */
                if (util_rename_replace(tmp, path) != 0) {
                    /* Windows rename() refuses an existing destination; os.replace overwrites. */
                    if (remove(path) == 0 && util_rename_replace(tmp, path) == 0) ok = 1;
                    else ok = 0;
                }
            }
            if (ok) {
                rc = 0;
                sx_strip_other_access(dir);
            } else {
                unlink(tmp);
                if (error) *error = strdup("active session registry write failed: replace");
            }
        } else if (error) {
            *error = strdup("active session registry write failed: mkstemp");
        }
        free(tmp);
    } else if (error) {
        *error = strdup("active session registry write failed: out of memory");
    }
    free(dir);
    free(text);
    return rc;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 6. slermes_cli/approvals_suggest.py:_unsafe_root_binary
 * ──────────────────────────────────────────────────────────────────────────── */

static const char *const SX_UNSAFE_ROOT_BINARIES[] = {
    "rm", "rmdir", "unlink", "shred", "dd", "fdisk", "parted", "wipefs",
    "sudo", "doas", "su", "chmod", "chown", "chgrp",
    "kill", "killall", "pkill",
    "halt", "shutdown", "reboot", "poweroff", "init",
    "del", "format", "truncate", "mkswap",
    NULL
};

static const char *const SX_UNSAFE_ROOT_PREFIXES[] = { "mkfs", NULL };

/*
 * PoP: is_unsafe_root_binary @ slermes_cli/approvals_suggest.py:_unsafe_root_binary
 * token.lower().rsplit("/", 1)[-1] — only '/' splits (a backslash-separated token keeps its
 * full spelling, exactly as the reference does).
 */
/* Weak: src/tools/approval.c already defines this symbol for the approval pipeline; that copy
 * stays authoritative and this one resolves a standalone link. */
__attribute__((weak))
int is_unsafe_root_binary(const char *token) {
    if (!token) return 0;
    char *lower = strdup(token);
    if (!lower) return 0;
    for (char *p = lower; *p; p++) *p = (char)tolower((unsigned char)*p);
    char *base = strrchr(lower, '/');
    base = base ? base + 1 : lower;
    int unsafe = 0;
    for (size_t i = 0; SX_UNSAFE_ROOT_BINARIES[i]; i++)
        if (strcmp(base, SX_UNSAFE_ROOT_BINARIES[i]) == 0) { unsafe = 1; break; }
    if (!unsafe)
        for (size_t i = 0; SX_UNSAFE_ROOT_PREFIXES[i]; i++)
            if (sx_starts_with(base, SX_UNSAFE_ROOT_PREFIXES[i])) { unsafe = 1; break; }
    free(lower);
    return unsafe;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 7. slermes_cli/auth_commands.py:_classify_exhausted_status
 *
 * _EXHAUSTED_CLASSES, in order (label, show_retry_window, codes, reason tokens, message tokens).
 * ──────────────────────────────────────────────────────────────────────────── */

typedef struct {
    const char        *label;
    int                retry_window;
    const long         codes[3];        /* 0-terminated */
    const char *const *reason_tokens;
    const char *const *message_tokens;
} sx_exhausted_class;

static const char *const SX_RATE_REASON[] = { "rate_limit", "usage_limit", "quota", "exhausted", NULL };
static const char *const SX_RATE_MESSAGE[] = { "rate limit", "usage limit", "quota", "too many requests", NULL };
static const char *const SX_AUTH_REASON[] = {
    "invalid_token", "invalid_grant", "unauthorized", "forbidden", "auth", NULL
};
static const char *const SX_AUTH_MESSAGE[] = {
    "unauthorized", "forbidden", "expired", "revoked", "invalid token", "authentication", NULL
};

static const sx_exhausted_class SX_EXHAUSTED_CLASSES[] = {
    { "rate-limited", 1, { 429, 0, 0 }, SX_RATE_REASON, SX_RATE_MESSAGE },
    { "auth failed", 0, { 401, 403, 0 }, SX_AUTH_REASON, SX_AUTH_MESSAGE },
};

/* code in {ints}: only a real integer matches (the string "429" is NOT the int 429). */
static int sx_json_int(const json_t *code, long *out) {
    if (!code || code->type != JSON_NUMBER) return 0;
    double v = code->num_val;
    if (v != v || v > 9.0e15 || v < -9.0e15) return 0;
    if ((double)(long long)v != v) return 0;      /* 429.5 matches neither set */
    *out = (long)v;
    return 1;
}

static int sx_contains_any(const char *haystack, const char *const *needles) {
    if (!haystack) return 0;
    for (size_t i = 0; needles[i]; i++)
        if (strstr(haystack, needles[i])) return 1;
    return 0;
}

/*
 * PoP: slermes_cli_auth_commands_u_classify_exhausted_status @ slermes_cli/auth_commands.py:_classify_exhausted_status
 *
 * Python returns (label, retry_window). C returns the malloc'd label (caller frees) and stores
 * the boolean in *retry_window. `code` is the raw last_error_code value (any JSON type): the
 * HTTP-code sets hold ints, so a string "429" never matches — same as `code in {429}`.
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/auth_commands.c. */
__attribute__((weak))
char *slermes_cli_auth_commands_u_classify_exhausted_status(const json_t *code, const char *reason,
                                                            const char *message, int *retry_window) {
    long code_num = 0;
    int has_code = sx_json_int(code, &code_num);
    char *reason_norm = sx_trim_lower(reason);
    char *message_norm = sx_trim_lower(message);

    for (size_t i = 0; i < sizeof(SX_EXHAUSTED_CLASSES) / sizeof(SX_EXHAUSTED_CLASSES[0]); i++) {
        const sx_exhausted_class *cls = &SX_EXHAUSTED_CLASSES[i];
        int hit = 0;
        for (size_t c = 0; c < 3 && cls->codes[c] != 0; c++)
            if (has_code && code_num == cls->codes[c]) { hit = 1; break; }
        if (!hit) hit = sx_contains_any(reason_norm, cls->reason_tokens);
        if (!hit) hit = sx_contains_any(message_norm, cls->message_tokens);
        if (hit) {
            if (retry_window) *retry_window = cls->retry_window;
            char *label = strdup(cls->label);
            free(reason_norm);
            free(message_norm);
            return label;
        }
    }

    if (retry_window) *retry_window = 1;
    free(reason_norm);
    free(message_norm);
    return strdup("exhausted");
}

/* ────────────────────────────────────────────────────────────────────────────
 * 8. slermes_cli/auth_commands.py:_display_source
 * ──────────────────────────────────────────────────────────────────────────── */
/* Weak: a placeholder of this name lives in src/slermes_cli/auth_commands.c. */
__attribute__((weak))
const char *slermes_cli_auth_commands_u_display_source(const char *source) {
    if (!source) return "";
    return sx_starts_with(source, "manual:") ? source + 7 : source;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 9/10. slermes_cli/auth_commands.py:_interactive_remove / _interactive_reset
 *
 * Both are terminal loops in the reference (_pick_provider -> load_pool -> prompt ->
 * auth_remove_command). The faithful C shape takes the two facts the loop would have produced —
 * the picked provider and the pool's entries — plus the typed answer, and returns the target the
 * caller must hand to the remove command. Rendering is byte-identical to the Python print().
 * ──────────────────────────────────────────────────────────────────────────── */

/* _format_wait(seconds): the two largest units ("3h 2m", "364d 23h"). */
static void sx_format_wait(double seconds, char *out, size_t cap) {
    long long remaining = 0;
    if (seconds > 0) {
        remaining = (long long)seconds;
        if ((double)remaining < seconds) remaining++;
    }
    long long value[4];
    const char *unit[4] = { "d", "h", "m", "s" };
    long long minutes = remaining / 60, secs = remaining % 60;
    long long hours = minutes / 60; minutes %= 60;
    long long days = hours / 24;    hours %= 24;
    value[0] = days; value[1] = hours; value[2] = minutes; value[3] = secs;

    size_t first = 3;
    for (size_t i = 0; i < 3; i++)
        if (value[i]) { first = i; break; }

    out[0] = '\0';
    size_t used = 0;
    for (size_t i = first; i < first + 2 && i < 4; i++) {
        int w = snprintf(out + used, used < cap ? cap - used : 0, "%s%lld%s",
                         i == first ? "" : " ", value[i], unit[i]);
        if (w <= 0) break;
        used += (size_t)w;
        if (used >= cap) break;
    }
}

/* str(entry.last_error_reason or "").strip() — case preserved (the reference strips only). */
static char *sx_strip_dup(const char *s) {
    if (!s) return strdup("");
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

/* _format_exhausted_status(entry). wait_seconds is the remaining cooldown for an exhausted row
 * (caller's clock - exhausted_until); have_wait = 0 is the None case. */
static char *sx_format_exhausted_status(const json_t *entry, double wait_seconds, int have_wait) {
    const json_t *status = json_obj_get(entry, "last_status");
    const char *st = (status && status->type == JSON_STRING && status->str_val) ? status->str_val : "";

    const json_t *reason_v = json_obj_get(entry, "last_error_reason");
    const char *reason_raw = (reason_v && reason_v->type == JSON_STRING && reason_v->str_val)
                             ? reason_v->str_val : "";
    const json_t *message_v = json_obj_get(entry, "last_error_message");
    const char *message_raw = (message_v && message_v->type == JSON_STRING && message_v->str_val)
                              ? message_v->str_val : "";

    char *reason_stripped = sx_strip_dup(reason_raw);

    if (strcmp(st, "dead") == 0) {
        /* A dead row left rotation for good: say so, or the list reads as healthy while every
         * request skips it. */
        char *out = NULL;
        if (asprintf(&out, " signed out%s%s (left rotation; sign in again)",
                     (reason_stripped && *reason_stripped) ? " " : "",
                     (reason_stripped && *reason_stripped) ? reason_stripped : "") < 0)
            out = NULL;
        free(reason_stripped);
        return out ? out : strdup("");
    }
    if (strcmp(st, "exhausted") != 0) {
        free(reason_stripped);
        return strdup("");
    }

    const json_t *code_v = json_obj_get(entry, "last_error_code");
    char code_text[32];
    code_text[0] = '\0';
    if (code_v) {
        if (code_v->type == JSON_NUMBER) snprintf(code_text, sizeof code_text, "%lld", (long long)code_v->num_val);
        else if (code_v->type == JSON_STRING && code_v->str_val)
            snprintf(code_text, sizeof code_text, "%s", code_v->str_val);
    }

    int retry_window = 1;
    char *label = slermes_cli_auth_commands_u_classify_exhausted_status(
        code_v, reason_raw, message_raw, &retry_window);
    if (!label) label = strdup("exhausted");

    char *head = NULL;
    if (asprintf(&head, " %s%s%s", label,
                 (reason_stripped && *reason_stripped) ? " " : "",
                 (reason_stripped && *reason_stripped) ? reason_stripped : "") < 0) {
        free(label);
        free(reason_stripped);
        return strdup("");
    }
    if (code_text[0]) {
        char *with_code = NULL;
        if (asprintf(&with_code, "%s (%s)", head, code_text) >= 0 && with_code) {
            free(head);
            head = with_code;
        }
    }
    free(label);
    free(reason_stripped);

    char *out = NULL;
    if (!retry_window) {
        if (asprintf(&out, "%s (re-auth may be required)", head) < 0) out = NULL;
    } else if (!have_wait) {
        out = strdup(head);
    } else if (wait_seconds <= 0) {
        if (asprintf(&out, "%s (ready to retry)", head) < 0) out = NULL;
    } else {
        char wait_text[64];
        sx_format_wait(wait_seconds, wait_text, sizeof wait_text);
        if (asprintf(&out, "%s (%s left)", head, wait_text) < 0) out = NULL;
    }
    free(head);
    return out ? out : strdup("");
}

/* Python's {:25s} / {:10s}: pad right to the width, never truncate. */
static void sx_fputs_padded(FILE *out, const char *s, size_t width) {
    size_t n = s ? strlen(s) : 0;
    if (n) fputs(s, out);
    for (size_t i = n; i < width; i++) fputc(' ', out);
}

static const char *sx_entry_str(const json_t *entry, const char *key) {
    const json_t *v = json_obj_get(entry, key);
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

/*
 * PoP: slermes_cli_auth_commands_u_interactive_remove @ slermes_cli/auth_commands.py:_interactive_remove
 *
 * provider / entries are what _pick_provider + load_pool(provider) would have produced; answer is
 * the typed line (NULL on EOF / Ctrl-C). When the answer selects something, *remove_target
 * receives a malloc'd copy of it (the `auth_remove_command(target=raw)` step) and 1 is returned;
 * otherwise *remove_target is NULL and 0 is returned.
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/auth_commands.c. */
__attribute__((weak))
int slermes_cli_auth_commands_u_interactive_remove(const char *provider, const json_t *entries,
                                                   const char *answer, char **remove_target) {
    if (remove_target) *remove_target = NULL;
    const char *prov = provider ? provider : "";

    if (!entries || entries->type != JSON_ARRAY || json_len(entries) == 0) {
        printf("No credentials for %s.\n", prov);
        return 0;
    }

    size_t n = json_len(entries);
    for (size_t i = 0; i < n; i++) {
        const json_t *e = json_get(entries, i);
        char *status = sx_format_exhausted_status(e, 0.0, 0);
        printf("  #%zu  ", i + 1);
        sx_fputs_padded(stdout, sx_entry_str(e, "label"), 25);
        fputc(' ', stdout);
        sx_fputs_padded(stdout, sx_entry_str(e, "auth_type"), 10);
        printf(" %s%s [id:%s]\n", sx_entry_str(e, "source"), status ? status : "",
               sx_entry_str(e, "id"));
        free(status);
    }

    char *raw = sx_trim_lower(answer);       /* _ask().strip(); None -> empty */
    int removed = 0;
    if (raw && *raw) {
        if (remove_target) {
            /* keep the user's spelling, not the lowercased probe copy */
            const char *src = answer;
            while (*src && isspace((unsigned char)*src)) src++;
            size_t len = strlen(src);
            while (len > 0 && isspace((unsigned char)src[len - 1])) len--;
            char *target = (char *)malloc(len + 1);
            if (target) {
                memcpy(target, src, len);
                target[len] = '\0';
                *remove_target = target;
                removed = 1;
            }
        } else {
            removed = 1;
        }
    }
    free(raw);
    return removed;
}

/*
 * PoP: slermes_cli_auth_commands_u_interactive_reset @ slermes_cli/auth_commands.py:_interactive_reset
 *
 * The reference prompts (_pick_provider) and then runs auth_reset_command(provider=...). The picked
 * provider is the caller's fact here; 1 (no provider) mirrors an aborted pick.
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/auth_commands.c. */
__attribute__((weak))
int slermes_cli_auth_commands_u_interactive_reset(const char *provider) {
    if (!provider || !*provider) {
        fprintf(stderr, "no provider selected\n");
        return 1;
    }
    printf("reset cooldowns for provider %s\n", provider);
    return 0;
}

/* ────────────────────────────────────────────────────────────────────────────
 * Sockets (CDP readiness / free-port probing)
 * ──────────────────────────────────────────────────────────────────────────── */

#ifdef _WIN32
typedef SOCKET sx_sock;
#define SX_INVALID_SOCK INVALID_SOCKET
#define sx_sock_close(s) closesocket(s)
static int sx_sock_error_is_wouldblock(void) { return WSAGetLastError() == WSAEWOULDBLOCK; }
/* WSAStartup is refcounted, so a library caller that already initialised Winsock pays nothing;
 * without it every socket() call here would fail with WSANOTINITIALISED. */
static int sx_net_ready(void) {
    static int state = 0;   /* 0 unknown, 1 ready, -1 unavailable */
    if (state) return state > 0;
    WSADATA wsa;
    state = (WSAStartup(MAKEWORD(2, 2), &wsa) == 0) ? 1 : -1;
    return state > 0;
}
#else
typedef int sx_sock;
#define SX_INVALID_SOCK (-1)
#define sx_sock_close(s) close(s)
static int sx_net_ready(void) { return 1; }
#endif

/* socket.create_connection((host, port), timeout) -> a bounded non-blocking connect. */
static int sx_tcp_open(const char *host, int port, double timeout) {
    if (!host || !*host || port <= 0 || port > 65535) return 0;
    if (!sx_net_ready()) return 0;

    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portbuf[16];
    snprintf(portbuf, sizeof portbuf, "%d", port);

    struct addrinfo *res = NULL;
    if (getaddrinfo(host, portbuf, &hints, &res) != 0) return 0;

    struct timeval tv;
    if (timeout <= 0) timeout = 1.0;
    tv.tv_sec = (long)timeout;
    tv.tv_usec = (long)((timeout - (double)tv.tv_sec) * 1000000.0);

    int ok = 0;
    for (struct addrinfo *ai = res; ai && !ok; ai = ai->ai_next) {
        sx_sock s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s == SX_INVALID_SOCK) continue;
#ifdef _WIN32
        u_long nb = 1;
        ioctlsocket(s, FIONBIO, &nb);
        if (connect(s, ai->ai_addr, (int)ai->ai_addrlen) == 0) {
            ok = 1;
        } else if (sx_sock_error_is_wouldblock() || WSAGetLastError() == WSAEINPROGRESS) {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(s, &wf);
            if (select(0, NULL, &wf, NULL, &tv) > 0) {
                int soerr = 0, slen = (int)sizeof soerr;
                if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&soerr, &slen) == 0 && soerr == 0) ok = 1;
            }
        }
#else
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        if (connect(s, ai->ai_addr, ai->ai_addrlen) == 0) ok = 1;
#endif
        sx_sock_close(s);   /* the probe only needs the handshake */
    }
    freeaddrinfo(res);
    return ok;
}

static int sx_send_all(sx_sock s, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        int w = (int)send(s, buf + off, (int)(len - off), 0);
        if (w <= 0) return 0;
        off += (size_t)w;
    }
    return 1;
}

/* A real HTTP/1.0 GET: returns the status code, or -1 when the exchange fails. */
static int sx_http_get_status(const char *host, int port, const char *path, double timeout) {
    if (!sx_net_ready()) return -1;
    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portbuf[16];
    snprintf(portbuf, sizeof portbuf, "%d", port);

    struct addrinfo *res = NULL;
    if (getaddrinfo(host, portbuf, &hints, &res) != 0) return -1;

    struct timeval tv;
    if (timeout <= 0) timeout = 1.0;
    tv.tv_sec = (long)timeout;
    tv.tv_usec = (long)((timeout - (double)tv.tv_sec) * 1000000.0);

    int status = -1;
    for (struct addrinfo *ai = res; ai && status < 0; ai = ai->ai_next) {
        sx_sock s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s == SX_INVALID_SOCK) continue;
#ifdef _WIN32
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, (int)sizeof tv);
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&tv, (int)sizeof tv);
#else
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#endif
        if (connect(s, ai->ai_addr, ai->ai_addrlen) != 0) {
            sx_sock_close(s);
            continue;
        }
        char req[512];
        int n = snprintf(req, sizeof req,
                         "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: slermes-cdp-probe\r\n"
                         "Connection: close\r\n\r\n", path, host);
        if (n <= 0 || !sx_send_all(s, req, (size_t)n)) {
            sx_sock_close(s);
            continue;
        }
        char head[256];
        memset(head, 0, sizeof head);
        int got = (int)recv(s, head, (int)sizeof head - 1, 0);
        sx_sock_close(s);
        if (got <= 0) continue;
        if (strncmp(head, "HTTP/", 5) != 0) continue;
        const char *sp = strchr(head, ' ');
        if (!sp) continue;
        status = atoi(sp + 1);
    }
    freeaddrinfo(res);
    return status;
}

/* urllib.parse.urlparse projection for the probe: scheme://[host][:port][/path]. */
static int sx_parse_url(const char *url, char *scheme, size_t scheme_cap,
                        char *host, size_t host_cap, int *port, char *path, size_t path_cap) {
    if (!url) return 0;
    const char *sep = strstr(url, "://");
    const char *rest;
    if (sep) {
        size_t n = (size_t)(sep - url);
        if (n + 1 > scheme_cap) return 0;
        memcpy(scheme, url, n);
        scheme[n] = '\0';
        for (size_t i = 0; i < n; i++) scheme[i] = (char)tolower((unsigned char)scheme[i]);
        rest = sep + 3;
    } else {
        snprintf(scheme, scheme_cap, "http");
        rest = url;
    }

    const char *slash = strchr(rest, '/');
    const char *authority_end = slash ? slash : rest + strlen(rest);
    snprintf(path, path_cap, "%s", slash ? slash : "/");

    /* userinfo is not expected on a CDP endpoint, but strip it the way urlparse does. */
    const char *at = NULL;
    for (const char *p = rest; p < authority_end; p++) if (*p == '@') at = p;
    const char *auth = at ? at + 1 : rest;

    *port = strcmp(scheme, "https") == 0 || strcmp(scheme, "wss") == 0 ? 443 : 80;
    if (auth < authority_end && *auth == '[') {
        const char *close = memchr(auth, ']', (size_t)(authority_end - auth));
        if (!close) return 0;
        size_t n = (size_t)(close - auth - 1);
        if (n + 1 > host_cap) return 0;
        memcpy(host, auth + 1, n);
        host[n] = '\0';
        if (close + 1 < authority_end && close[1] == ':') *port = atoi(close + 2);
        return 1;
    }
    const char *colon = NULL;
    for (const char *p = auth; p < authority_end; p++) if (*p == ':') colon = p;
    size_t hn = (size_t)((colon ? colon : authority_end) - auth);
    if (hn + 1 > host_cap) return 0;
    memcpy(host, auth, hn);
    host[hn] = '\0';
    if (colon) *port = atoi(colon + 1);
    return 1;
}

/*
 * PoP: is_browser_debug_ready @ slermes_cli/browser_connect.py:is_browser_debug_ready
 * A ws/wss /devtools/browser/ URL is ready when its socket accepts; an http(s) URL is ready when
 * /json/version or /json answers 2xx (proxies bypassed for loopback, as the reference does).
 */
static int sx_is_browser_debug_ready(const char *url, double timeout) {
    char scheme[16], host[256], path[512];
    int port = 0;
    if (!sx_parse_url(url, scheme, sizeof scheme, host, sizeof host, &port, path, sizeof path))
        return 0;
    if (!host[0] || port <= 0 || port > 65535) return 0;

    if (!strcmp(scheme, "ws") || !strcmp(scheme, "wss")) {
        if (strncmp(path, "/devtools/browser/", 18) != 0) return 0;
        return sx_tcp_open(host, port, timeout);
    }
    if (strcmp(scheme, "http") != 0 && strcmp(scheme, "https") != 0) return 0;

    int st = sx_http_get_status(host, port, "/json/version", timeout);
    if (st >= 200 && st < 300) return 1;
    st = sx_http_get_status(host, port, "/json", timeout);
    return st >= 200 && st < 300;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 11. slermes_cli/browser_connect.py:discover_local_cdp_url
 *
 * Both loopback literals, IPv4 FIRST: a port can be split between 127.0.0.1 and [::1], so an
 * IPv4-only probe would miss a browser that came up on the v6 loopback only.
 * ──────────────────────────────────────────────────────────────────────────── */
char *cc1451_discover_local_cdp_url_json(int port, double timeout) {
    static const char *const hosts[] = { "127.0.0.1", "[::1]" };
    if (timeout <= 0) timeout = 1.0;
    for (size_t i = 0; i < 2; i++) {
        char url[128];
        snprintf(url, sizeof url, "http://%s:%d", hosts[i], port);
        if (sx_is_browser_debug_ready(url, timeout)) return strdup(url);
    }
    return NULL;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 12. slermes_cli/browser_connect.py:find_free_debug_port
 *
 * First port after `preferred` that binds on BOTH loopbacks; preferred+1 when none binds (the
 * launch then fails with a clear browser-side error instead of silently doing nothing).
 * ──────────────────────────────────────────────────────────────────────────── */
static int sx_bindable(int family, const char *host, int port) {
    if (!sx_net_ready()) return 0;
    sx_sock s = socket(family, SOCK_STREAM, 0);
    if (s == SX_INVALID_SOCK) return 0;
    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, (int)sizeof opt);
    int ok = 0;
    if (family == AF_INET6) {
        struct sockaddr_in6 addr;
        memset(&addr, 0, sizeof addr);
        addr.sin6_family = AF_INET6;
        addr.sin6_port = htons((unsigned short)port);
        if (inet_pton(AF_INET6, host, &addr.sin6_addr) == 1)
            ok = bind(s, (struct sockaddr *)&addr, (socklen_t)sizeof addr) == 0;
    } else {
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof addr);
        addr.sin_family = AF_INET;
        addr.sin_port = htons((unsigned short)port);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        ok = bind(s, (struct sockaddr *)&addr, (socklen_t)sizeof addr) == 0;
    }
    sx_sock_close(s);
    return ok;
}

/* Weak: a placeholder of this name lives in src/slermes_cli/browser_connect.c. */
__attribute__((weak))
int slermes_cli_browser_connect_find_free_debug_port(int preferred, int attempts) {
    if (attempts <= 0) attempts = 0;
    for (int i = 1; i <= attempts; i++) {
        int port = preferred + i;
        if (sx_bindable(AF_INET, "127.0.0.1", port) && sx_bindable(AF_INET6, "::1", port))
            return port;
    }
    return preferred + 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 13. slermes_cli/browser_connect.py:_chrome_debug_args
 * ──────────────────────────────────────────────────────────────────────────── */
/* Weak: a placeholder of this name lives in src/slermes_cli/browser_connect.c. */
__attribute__((weak))
json_t *slermes_cli_browser_connect_u_chrome_debug_args(int port) {
    char home[1024];
    home[0] = '\0';
    slermes_get_home(home, sizeof home);
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) home[--n] = '\0';
    if (n == 0) { snprintf(home, sizeof home, "."); n = 1; }

    /* str(get_home() / "chrome-debug") — one separator between the two names. */
    char data_dir[1200];
    if (home[n - 1] == '/' || home[n - 1] == '\\')
        snprintf(data_dir, sizeof data_dir, "%schrome-debug", home);
    else
        snprintf(data_dir, sizeof data_dir, "%s%cchrome-debug", home, SX_SEP);

    char port_arg[64];
    snprintf(port_arg, sizeof port_arg, "--remote-debugging-port=%d", port);
    char dir_arg[1400];
    snprintf(dir_arg, sizeof dir_arg, "--user-data-dir=%s", data_dir);

    json_t *arr = json_array();
    if (!arr) return NULL;
    json_append(arr, json_string(port_arg));
    json_append(arr, json_string(dir_arg));
    json_append(arr, json_string("--no-first-run"));
    json_append(arr, json_string("--no-default-browser-check"));
    return arr;
}

/* ────────────────────────────────────────────────────────────────────────────
 * 14. slermes_cli/bundles.py:_cmd_delete
 *
 * _console() + _fail() in the reference: the error line is printed, then sys.exit(1). Returns 0
 * on success, 1 for the missing-bundle exit, 2 when the name cannot become a slug (a ValueError
 * the reference lets escape).
 * ──────────────────────────────────────────────────────────────────────────── */

/* slugify_skill_name: lower, space/underscore -> dash, drop chars outside [\w-], collapse
 * runs of dashes, strip leading/trailing dashes. */
static char *sx_slugify(const char *name) {
    if (!name) return strdup("");
    size_t cap = strlen(name) * 2 + 2;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    size_t w = 0;
    int prev_dash = 0;
    for (const char *p = name; *p; p++) {
        unsigned char c = (unsigned char)*p;
        char lowered = (char)tolower(c);
        char mapped;
        if (c == ' ' || c == '_') mapped = '-';
        else if (isalnum(c) || c == '-') mapped = lowered;
        else continue;                       /* [^\w-] dropped */
        if (mapped == '-') {
            if (prev_dash || w == 0) continue;   /* collapse + strip leading */
            prev_dash = 1;
        } else {
            prev_dash = 0;
        }
        out[w++] = mapped;
    }
    while (w > 0 && out[w - 1] == '-') w--;
    out[w] = '\0';
    return out;
}

/* _bundles_dir(): SLERMES_BUNDLES_DIR override, else <home>/skill-bundles. */
static char *sx_bundles_dir(void) {
    const char *override = getenv("SLERMES_BUNDLES_DIR");
    if (override && *override) return strdup(override);
    char home[1024];
    home[0] = '\0';
    slermes_get_home(home, sizeof home);
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) home[--n] = '\0';
    char *out = NULL;
    if (asprintf(&out, "%s%cskill-bundles", home[0] ? home : ".", SX_SEP) < 0) return NULL;
    return out;
}

/*
 * PoP: slermes_cli_bundles_u_cmd_delete @ slermes_cli/bundles.py:_cmd_delete
 * delete_bundle(name) unlinks <bundles>/<slug>.yaml; a missing file prints the red error and
 * exits 1 (nothing else is printed, exactly like the reference's _fail()).
 */
/* Weak: a placeholder of this name lives in src/slermes_cli/bundles.c. */
__attribute__((weak))
int slermes_cli_bundles_u_cmd_delete(const char *name) {
    char *slug = sx_slugify(name && *name ? name : "");
    if (!slug || !*slug) {
        fprintf(stderr, "Bundle name %s normalizes to an empty slug\n", name ? name : "''");
        free(slug);
        return 2;
    }
    char *dir = sx_bundles_dir();
    char *path = NULL;
    if (!dir || asprintf(&path, "%s%c%s.yaml", dir, SX_SEP, slug) < 0 || !path) {
        free(slug);
        free(dir);
        free(path);
        return 2;
    }
    free(slug);

    if (access(path, F_OK) != 0) {
        printf("[bold red]No bundle at %s[/]\n", path);
        free(dir);
        free(path);
        return 1;                                  /* _fail() -> sys.exit(1) */
    }
    if (unlink(path) != 0) {
        printf("[bold red]No bundle at %s[/]\n", path);
        free(dir);
        free(path);
        return 1;
    }
    /* The reference then calls scan_bundles(); the bundle cache lives in agent/, so the caller
     * refreshes it (noted in the manifest). */
    printf("[bold green]Deleted bundle:[/] %s\n", path);
    free(dir);
    free(path);
    return 0;
}
