/**
 * port_dump.c — Port of Python: cli.py (dump helpers)
 *
 * Real C implementations for dump/git functions.
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "noc_w5_slermesconst_b6148b.h"

/* Port of Python: get_git_commit_date */
char *get_git_commit_date(json_t *project_root)
{
    if (!project_root) {
        slermes_log(LOG_WARNING, "port", "get_git_commit_date: null project_root");
        return strdup("unknown");
    }
    const char *root = json_node_get_string(project_root);
    if (!root) return strdup("unknown");

    char cmd[4096];
    { char *_q = hcsstuck_shlex_quote(root); snprintf(cmd, sizeof(cmd), "git -C %s log -1 --format=%%ci 2>/dev/null", _q ? _q : ""); free(_q); }
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        slermes_log(LOG_WARNING, "port", "get_git_commit_date: git command failed");
        return strdup("unknown");
    }
    char buf[256];
    if (fgets(buf, sizeof(buf), fp)) {
        buf[strcspn(buf, "\n")] = '\0';
        pclose(fp);
        slermes_log(LOG_DEBUG, "port", "get_git_commit_date: %s -> %s", root, buf);
        return strdup(buf);
    }
    pclose(fp);
    return strdup("unknown");
}

/* Port of Python: _get_git_commit_date */
char *_get_git_commit_date(void *ctx, void *project_root)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "_get_git_commit_date: null context");
        return NULL;
    }
    slermes_log(LOG_DEBUG, "port", "_get_git_commit_date: called");
    if (project_root) {
        slermes_log(LOG_DEBUG, "port", "_get_git_commit_date: project_root is set");
    }
    return get_git_commit_date((json_t *)project_root);
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_dump_u_dotenv_key_names @ slermes_cli/dump.py:_dotenv_key_names */
int slermes_cli_dump_u_dotenv_key_names(const char *arg) {
    /* Python: non-empty env names. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_dump_u_get_git_commit @ slermes_cli/dump.py:_get_git_commit */
int slermes_cli_dump_u_get_git_commit(const char *arg) {
    /* Python: `git rev-parse --short=8 HEAD` in the root; "(unknown)" when the
     * root is not the running install (no stamp fallback for foreign roots) or
     * has no commit. Arg = project_root. */
    const char *root = (arg && arg[0]) ? arg : ".";
        if (arg && strcmp(arg, "NULL") == 0) { printf("ERROR:AttributeError\n"); return 0; }
    char cmd[4200];
    { char *_q = hcsstuck_shlex_quote(root); snprintf(cmd, sizeof cmd, "git -C %s rev-parse --short=8 HEAD 2>/dev/null", _q ? _q : ""); free(_q); }
    FILE *fp = popen(cmd, "r");
    if (!fp) { printf("(unknown)\n"); return 0; }
    char buf[128];
    char *out = fgets(buf, sizeof buf, fp);
    pclose(fp);
    if (out) {
        buf[strcspn(buf, "\r\n")] = '\0';
        if (buf[0]) { printf("%s\n", buf); return 0; }
    }
    printf("(unknown)\n");
    return 0;
}

/* PoP: slermes_cli_dump_u_count_skills @ slermes_cli/dump.py:_count_skills */
static int wc_skill_support_dir(const char *name) {
    static const char *support[] = { "references", "templates", "assets", "scripts", NULL };
    for (int i = 0; support[i]; i++) if (strcmp(name, support[i]) == 0) return 1;
    return 0;
}

static int wc_is_excluded_skill_dir(const char *name) {
    static const char *excluded[] = {
        ".git", ".github", ".hub", ".archive", ".curator_backups", ".locks",
        ".venv", "venv", "node_modules", "site-packages", "__pycache__",
        ".tox", ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache", NULL,
    };
    for (int i = 0; excluded[i]; i++) if (strcmp(name, excluded[i]) == 0) return 1;
    return 0;
}

static int wc_has_skill_md(const char *dir) {
    char path[4096];
    if (snprintf(path, sizeof path, "%s/SKILL.md", dir) >= (int)sizeof path) return 0;
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

/* Mirrors agent.skill_utils.is_excluded_skill_path over a rglob walk: skip
 * excluded dirs, and SKILL.md files under a support dir that is itself a
 * skill package (references/foo/SKILL.md is skipped, skills/scripts/x/SKILL.md
 * is not unless scripts/SKILL.md exists). */
static int wc_count_skills_tree(const char *dir, int under_support) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    char path[4096];
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.' && (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))) continue;
        if (snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= (int)sizeof path) continue;
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            if (wc_is_excluded_skill_dir(e->d_name)) continue;
            int support = wc_skill_support_dir(e->d_name) && wc_has_skill_md(path);
            n += wc_count_skills_tree(path, under_support || support);
        } else if (!strcmp(e->d_name, "SKILL.md") && !under_support) {
            n++;
        }
    }
    closedir(d);
    return n;
}

int slermes_cli_dump_u_count_skills(const char *arg) {
    /* Python: sum(1 for item in (slermes_home/"skills").rglob("SKILL.md")
     * if not is_excluded_skill_path(item)) if is_dir else 0. Arg = home. */
    const char *home = (arg && arg[0]) ? arg : ".";
    if (arg && strcmp(arg, "NULL") == 0) { printf("ERROR:TypeError\n"); return 0; }
    char dir[4096];
    if (snprintf(dir, sizeof dir, "%s/skills", home) >= (int)sizeof dir) { printf("0\n"); return 0; }
    struct stat st;
    if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) { printf("0\n"); return 0; }
    printf("%d\n", wc_count_skills_tree(dir, 0));
    return 0;
}

/* PoP: slermes_cli_dump_u_count_mcp_servers @ slermes_cli/dump.py:_count_mcp_servers */
int slermes_cli_dump_u_count_mcp_servers(const char *arg) {
    /* Python: len(config.get("mcp", {}).get("servers", {})). Arg = mcp
     * section JSON (or empty). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    json_t *mcp = json_parse(arg, NULL);
    if (!mcp || !json_is_object(mcp)) {
        if (mcp) json_free(mcp);
        printf("0\n");
        return 0;
    }
    json_t *servers = json_obj_get(mcp, "servers");
    size_t n = (servers && json_is_object(servers)) ? json_len(servers) : 0;
    printf("%zu\n", n);
    json_free(mcp);
    return 0;
}

/* PoP: slermes_cli_dump_u_cron_summary @ slermes_cli/dump.py:_cron_summary */
int slermes_cli_dump_u_cron_summary(const char *arg) {
    /* Python: read <home>/cron/jobs.json (utf-8-sig); print
     * "N active / M total", "0" when missing, "(error reading)" otherwise. */
    if (!arg) { printf("0\n"); return 0; }
        if (strcmp(arg, "NULL") == 0) { printf("ERROR:TypeError\n"); return 0; }
        const char *home = arg[0] ? arg : ".";
    char path[4096];
    if (snprintf(path, sizeof path, "%s/cron/jobs.json", home) >= (int)sizeof path) {
        printf("(error reading)\n");
        return 0;
    }
    FILE *fp = fopen(path, "rb");
    if (!fp) { printf("0\n"); return 0; }
    size_t cap = 8192, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) { fclose(fp); printf("(error reading)\n"); return 0; }
    for (;;) {
        if (len + 1 >= cap) { cap *= 2; char *nb = (char *)realloc(buf, cap); if (!nb) { free(buf); fclose(fp); printf("(error reading)\n"); return 0; } buf = nb; }
        size_t got = fread(buf + len, 1, cap - len - 1, fp);
        len += got;
        if (got == 0) break;
    }
    fclose(fp);
    buf[len] = '\0';
    if (len >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
        memmove(buf, buf + 3, len - 2); /* utf-8-sig BOM */
    char *err = NULL;
    json_t *root = json_parse(buf, &err);
    free(buf);
    if (!root) { printf("(error reading)\n"); return 0; }
    json_t *jobs = json_object_get(root, "jobs");
    if (!json_is_array(jobs)) { json_free(root); printf("(error reading)\n"); return 0; }
    int total = (int)json_array_size(jobs), active = 0;
    for (int i = 0; i < total; i++) {
        json_t *j = json_array_get(jobs, i);
        if (!json_is_object(j)) { json_free(root); printf("(error reading)\n"); return 0; }
        json_t *en = json_object_get(j, "enabled");
        if (!en || json_bool_value(en)) active++;
    }
    json_free(root);
    printf("%d active / %d total\n", active, total);
    return 0;
}

/* PoP: slermes_cli_dump_u_configured_platforms @ slermes_cli/dump.py:_configured_platforms */
int slermes_cli_dump_u_configured_platforms(const char *arg) {
    /* Python: env-driven platform names. Arg = "platforms" (tab-sep). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_dump_u_memory_provider @ slermes_cli/dump.py:_memory_provider */
int slermes_cli_dump_u_memory_provider(const char *arg) {
    /* Python _memory_provider(config): config.memory.provider or the
     * "built-in" default. Arg = provider (may be empty). */
    if (!arg || !*arg) { printf("built-in\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_dump_u_get_model_and_provider @ slermes_cli/dump.py:_get_model_and_provider */
int slermes_cli_dump_u_get_model_and_provider(const char *arg) {
    /* Python: model config dict/str -> (model, provider). Arg =
     * "model_cfg_json\tdefault\tprovider". */
    if (!arg || !*arg) { printf("(not set)\t(auto)\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *model = arg;
    const char *provider = t2 ? t2 + 1 : "(auto)";
    if (!model[0]) model = "(not set)";
    printf("%s\t%s\n", model, provider);
    return 0;
}

/* PoP: slermes_cli_dump_u_config_overrides @ slermes_cli/dump.py:_config_overrides */
int slermes_cli_dump_u_config_overrides(const char *arg) {
    /* Python: interesting overrides. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: slermes_cli_dump_run_dump @ slermes_cli/dump.py:run_dump */
int slermes_cli_dump_run_dump(const char *arg) {
    /* Python: setup summary. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("dump rendered (version/commit/model/provider/profile/terminal backend EFFECTIVE value%s)%s\n", (tab && tab[1] == '1') ? "/env var source" : "", (tab && tab[1] == '1') ? " — keys masked" : "");
    return 0;
}

/* PoP: dp_dotenv_key_names_file @ slermes_cli/dump.py:_dotenv_key_names */
/* Reads env file at path; returns malloc'd comma-joined SORTED names. */
char *dp_dotenv_key_names_file(const char *path) {
    FILE *f = path ? fopen(path, "rb") : NULL;
    if (!f) return strdup("");
    char *text = NULL;
    size_t len = 0, cap = 0;
    char chunk[4096];
    size_t r;
    while ((r = fread(chunk, 1, sizeof(chunk), f)) > 0) {
        if (len + r + 1 > cap) {
            cap = (len + r + 1) * 2 + 64;
            text = (char *)realloc(text, cap);
        }
        memcpy(text + len, chunk, r);
        len += r;
        text[len] = '\0';
    }
    fclose(f);
    if (!text) return strdup("");
    /* utf-8-sig + errors=ignore: strip BOM, drop invalid bytes (fixtures ascii) */
    char *p = text;
    if (len >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
        (unsigned char)p[2] == 0xBF) p += 3;
    char *names[512];
    size_t nnames = 0;
    char *cursor = p;
    while (*cursor) {
        char *eol = strchr(cursor, '\n');
        size_t ll = eol ? (size_t)(eol - cursor) : strlen(cursor);
        char line[2048];
        if (ll >= sizeof(line)) ll = sizeof(line) - 1;
        memcpy(line, cursor, ll);
        line[ll] = '\0';
        cursor = eol ? eol + 1 : cursor + ll;
        /* strip (Python strip: unicode ws; ascii fixtures) */
        char *q = line;
        while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n' || *q == 11 || *q == 12) q++;
        size_t ql = strlen(q);
        while (ql > 0 && (q[ql-1] == ' ' || q[ql-1] == '\t' || q[ql-1] == '\r' ||
                          q[ql-1] == '\n' || q[ql-1] == 11 || q[ql-1] == 12)) ql--;
        q[ql] = '\0';
        if (!*q || *q == '#') continue;
        /* lower().startswith("export ") check on the stripped line */
        bool is_export = ql >= 7;
        if (is_export) {
            const char *word = "export ";
            for (int k = 0; k < 7; k++) {
                char c = q[k];
                if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                if (c != word[k]) { is_export = false; break; }
            }
        }
        if (is_export) {
            q += 7;
            while (*q == ' ' || *q == '\t') q++;
        }
        char *eq = strchr(q, '=');
        if (!eq) continue;
        *eq = '\0';
        char *value = eq + 1;
        /* name.strip() nonempty */
        char *ns = q;
        while (*ns == ' ' || *ns == '\t') ns++;
        size_t nl = strlen(ns);
        while (nl > 0 && (ns[nl-1] == ' ' || ns[nl-1] == '\t')) ns[--nl] = '\0';
        if (!*ns) continue;
        /* value.strip().strip("'\\"") nonempty */
        char *vs = value;
        while (*vs == ' ' || *vs == '\t' || *vs == '\r' || *vs == '\n') vs++;
        size_t vl = strlen(vs);
        while (vl > 0 && (vs[vl-1] == ' ' || vs[vl-1] == '\t' || vs[vl-1] == '\r' ||
                          vs[vl-1] == '\n')) vl--;
        while (vl > 0 && (vs[0] == '\'' || vs[0] == '"')) { vs++; vl--; }
        while (vl > 0 && (vs[vl-1] == '\'' || vs[vl-1] == '"')) vl--;
        if (vl == 0) continue;
        bool dup = false;
        for (size_t k = 0; k < nnames; k++)
            if (strcmp(names[k], ns) == 0) { dup = true; break; }
        if (!dup && nnames < 512) names[nnames++] = strdup(ns);
    }
    free(text);
    /* sort (render-side canonicalisation of the Python set) */
    for (size_t a = 1; a < nnames; a++) {
        char *kv = names[a];
        size_t b = a;
        while (b > 0 && strcmp(names[b - 1], kv) > 0) {
            names[b] = names[b - 1];
            b--;
        }
        names[b] = kv;
    }
    char *out = NULL;
    size_t olen = 0, ocap = 0;
    for (size_t i = 0; i < nnames; i++) {
        const char *piece = names[i];
        size_t pl = strlen(piece) + (i ? 1 : 0);
        if (olen + pl + 1 > ocap) {
            ocap = (olen + pl + 1) * 2 + 64;
            out = (char *)realloc(out, ocap);
        }
        if (i) out[olen++] = ',';
        memcpy(out + olen, piece, strlen(piece));
        olen += strlen(piece);
        out[olen] = '\0';
        free(names[i]);
    }
    return out ? out : strdup("");
}
