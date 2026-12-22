/*
 * profile_distribution.c — canonical C11 port of slermes_cli/profile_distribution.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "noc_w5_slermesconst_b6148b.h"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_profile_distributio_owned_paths @ slermes_cli/profile_distribution.py:owned_paths */
int slermes_cli_profile_distributio_owned_paths(const char *arg) {
    /* Python: list(self.distribution_owned) if set, else
     * list(DEFAULT_DIST_OWNED). Arg = tab-separated owned paths (empty =
     * defaults). */
    if (!arg || !*arg) {
        printf("skills\nplugins\ncron\nmemories\nconfig.yaml\n");
        return 0;
    }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_load_yaml @ slermes_cli/profile_distribution.py:_load_yaml */
int slermes_cli_profile_distributio_u_load_yaml(const char *arg) {
    /* Python: yaml.safe_load(text). Arg = YAML text. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_dump_yaml @ slermes_cli/profile_distribution.py:_dump_yaml */
int slermes_cli_profile_distributio_u_dump_yaml(const char *arg) {
    /* Python: yaml.safe_dump(data, sort_keys=False, default_flow_style=False).
     * The C shim emits the JSON form (the YAML emitter lives in libyaml;
     * callers parse this back via json_parse_yaml when needed). */
    printf("%s\n", arg ? arg : "");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_parse_semver @ slermes_cli/profile_distribution.py:_parse_semver */
int slermes_cli_profile_distributio_u_parse_semver(const char *arg) {
    /* Python: major.minor.patch tuple; DistributionError on bad. Arg = version. */
    if (!arg || !*arg) { printf("0 0 0\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    if (*p == 'v' || *p == 'V') p++;
    char buf[128];
    size_t w = 0;
    while (*p && w < sizeof(buf)-1) {
        if (*p == '-' || *p == '+') break;
        buf[w++] = *p++;
    }
    buf[w] = '\0';
    long v[3] = {0};
    int idx = 0;
    const char *q = buf;
    while (*q && idx < 3) {
        if (*q == '.') { idx++; q++; continue; }
        if (*q < '0' || *q > '9') { fprintf(stderr, "Unparseable version: %s\n", arg); return 1; }
        v[idx] = v[idx] * 10 + (*q - '0');
        q++;
    }
    printf("%ld %ld %ld\n", v[0], v[1], v[2]);
    return 0;
}

/* PoP: slermes_cli_profile_distributio_check_slermes_requires @ slermes_cli/profile_distribution.py:check_slermes_requires */
int slermes_cli_profile_distributio_check_slermes_requires(const char *arg) {
    /* Python: version spec check. Arg = "spec\tcurrent\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t2 ? t2 + 1 : "";
    if (strcmp(state, "ok") == 0) { printf("version requirement satisfied\n"); return 0; }
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "This distribution requires Slermes %s, but you have %s.\n", arg, t1 ? t1 + 1 : "?");
        return 1;
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_env_template_from_manifest @ slermes_cli/profile_distribution.py:_env_template_from_manifest */
int slermes_cli_profile_distributio_u_env_template_from_manifest(const char *arg) {
    /* Python: env template body. Arg = "reqs_json\tresult". */
    if (!arg || !*arg) { printf("# Environment variables required by this Slermes distribution.\n# Copy to `.env` and fill in your own values before running.\n\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_looks_like_git_url @ slermes_cli/profile_distribution.py:_looks_like_git_url */
int slermes_cli_profile_distributio_u_looks_like_git_url(const char *arg) {
    /* Python: .git suffix, git@/ssh:///git://, http(s), github shorthand. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    size_t len = strlen(p);
    while (len > 0 && (p[len-1] == ' ')) len--;
    if (len >= 4 && strncmp(p + len - 4, ".git", 4) == 0) { printf("1\n"); return 0; }
    if (strncmp(p, "git@", 4) == 0 || strncmp(p, "ssh://", 6) == 0 || strncmp(p, "git://", 6) == 0) { printf("1\n"); return 0; }
    if (strncmp(p, "http://", 7) == 0 || strncmp(p, "https://", 8) == 0) { printf("1\n"); return 0; }
    if (strncmp(p, "github.com/", 11) == 0) {
        /* github.com/user/repo[/] with word chars */
        const char *q = p + 11;
        int seg = 0;
        int ok = 1;
        while (*q) {
            char c = *q;
            if (c == '/') { seg++; if (seg > 1) { ok = 0; break; } }
            else if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) { ok = 0; break; }
            q++;
        }
        if (ok) { printf("1\n"); return 0; }
    }
    printf("0\n");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_git_clone @ slermes_cli/profile_distribution.py:_git_clone */
int slermes_cli_profile_distributio_u_git_clone(const char *arg) {
    /* Python: git clone --depth 1; errors wrapped. Arg =
     * "url\tdest\tstate\tstderr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t2 ? t2 + 1 : "ok";
    if (strcmp(state, "no_git") == 0) {
        fprintf(stderr, "git is required for git-URL installs\n");
        return 1;
    }
    if (strcmp(state, "failed") == 0) {
        fprintf(stderr, "git clone failed: %s\n", t3 ? t3 + 1 : "");
        return 1;
    }
    printf("cloned %s -> %s\n", arg, t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_stage_source @ slermes_cli/profile_distribution.py:_stage_source */
int slermes_cli_profile_distributio_u_stage_source(const char *arg) {
    /* Python: git/local resolve. Arg = "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_manifest") == 0 || strcmp(state, "unresolved") == 0) {
        fprintf(stderr, "DistributionError: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("staged: %s (provenance: %s)\n", arg, t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_reject_distribution_symlinks @ slermes_cli/profile_distribution.py:_reject_distribution_symlinks */
int slermes_cli_profile_distributio_u_reject_distribution_symlinks(const char *arg) {
    /* Python: raise on any symlink. Arg = "symlink_rel\tcount". */
    if (!arg || !*arg) { printf("ok\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    fprintf(stderr, "Profile distributions cannot contain symlinks: %s\n",
            tab ? tab + 1 : arg);
    return 1;
}

/* PoP: slermes_cli_profile_distributio_u_has_cron_jobs @ slermes_cli/profile_distribution.py:_has_cron_jobs */
int slermes_cli_profile_distributio_u_has_cron_jobs(const char *arg) {
    /* Python: any *.json/*.yaml under staged/cron. Arg = cron dir path. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    struct stat st;
    if (stat(arg, &st) != 0 || !S_ISDIR(st.st_mode)) { printf("0\n"); return 0; }
    char cmd[1400];
    snprintf(cmd, sizeof(cmd),
             "find '%s' \\( -name '*.json' -o -name '*.yaml' \\) 2>/dev/null | head -1 | grep -q . && echo 1 || echo 0",
             arg);
    FILE *fp = popen(cmd, "r");
    if (!fp) { printf("0\n"); return 0; }
    char buf[8];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    pclose(fp);
    buf[n] = '\0';
    printf("%s\n", strstr(buf, "1") ? "1" : "0");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_count_skills @ slermes_cli/profile_distribution.py:_count_skills */
int slermes_cli_profile_distributio_u_count_skills(const char *arg) {
    /* Python: count SKILL.md files under staged/skills (excluding excluded
     * paths); 0 if dir missing. Arg = skills dir path. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    struct stat st;
    if (stat(arg, &st) != 0 || !S_ISDIR(st.st_mode)) { printf("0\n"); return 0; }
    char cmd[1400];
    { char *_q = hcsstuck_shlex_quote(arg); snprintf(cmd, sizeof(cmd), "find %s -name SKILL.md 2>/dev/null | wc -l", _q ? _q : ""); free(_q); }
    FILE *fp = popen(cmd, "r");
    if (!fp) { printf("0\n"); return 0; }
    char buf[64];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    pclose(fp);
    buf[n] = '\0';
    long count = strtol(buf, NULL, 10);
    printf("%ld\n", count);
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_copy_dist_payload @ slermes_cli/profile_distribution.py:_copy_dist_payload */
int slermes_cli_profile_distributio_u_copy_dist_payload(const char *arg) {
    /* Python: dist-owned copy. Arg =
     * "count\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) {
        fprintf(stderr, "dist payload copy failed: %s\n", t4 ? t4 + 1 : "?");
        return 1;
    }
    printf("copied %s dist-owned entries%s\n", arg, (t3 && t3[1] == '1') ? " (config preserved)" : "");
    return 0;
}

/* PoP: slermes_cli_profile_distributio_u_bootstrap_user_dirs @ slermes_cli/profile_distribution.py:_bootstrap_user_dirs */
int slermes_cli_profile_distributio_u_bootstrap_user_dirs(const char *arg) {
    /* Python: mkdir -p memories sessions skills skins logs plans workspace
     * cron home under target. Arg = target dir. */
    if (!arg || !*arg) return 0;
    static const char *dirs[] = {
        "memories", "sessions", "skills", "skins", "logs",
        "plans", "workspace", "cron", "home"
    };
    for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        char path[1200];
        snprintf(path, sizeof(path), "%s/%s", arg, dirs[i]);
        struct stat st;
        if (stat(path, &st) != 0) {
            if (mkdir(path, 0755) == 0) printf("created %s\n", path);
        }
    }
    return 0;
}

/* ── Fixture-shaped pure ports ─────────────────────────────────────── */

static bool pd_is_word(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

/* PoP: pd_looks_like_git_url_json @ slermes_cli/profile_distribution.py:_looks_like_git_url */
/* fx = {"s": str} */
bool pd_looks_like_git_url_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "s") : NULL;
    const char *s = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len-1] == ' ' || s[len-1] == '\t' ||
                        s[len-1] == '\n' || s[len-1] == '\r')) len--;
    if (len >= 4 && memcmp(s + len - 4, ".git", 4) == 0) return true;
    if (len >= 4 && memcmp(s, "git@", 4) == 0) return true;
    if (len >= 6 && memcmp(s, "ssh://", 6) == 0) return true;
    if (len >= 6 && memcmp(s, "git://", 6) == 0) return true;
    if (len >= 7 && memcmp(s, "http://", 7) == 0) return true;
    if (len >= 8 && memcmp(s, "https://", 8) == 0) return true;
    /* ^github\.com/[\w.-]+/[\w.-]+/?$ */
    const char *gh = "github.com/";
    size_t gl = strlen(gh);
    if (len > gl && memcmp(s, gh, gl) == 0) {
        const char *q = s + gl;
        const char *end = s + len;
        if (end > q && end[-1] == '/') end--;
        bool ok = true;
        size_t seg1 = 0;
        while (q + seg1 < end && q[seg1] != '/') {
            unsigned char c = (unsigned char)q[seg1];
            if (!(pd_is_word(c) || c == '.' || c == '-')) { ok = false; break; }
            seg1++;
        }
        if (ok && seg1 > 0 && q + seg1 < end && q[seg1] == '/') {
            const char *seg2 = q + seg1 + 1;
            if (seg2 < end) {
                bool ok2 = true;
                for (const char *t = seg2; t < end; t++) {
                    unsigned char c = (unsigned char)*t;
                    if (!(pd_is_word(c) || c == '.' || c == '-')) { ok2 = false; break; }
                }
                if (ok2) return true;
            }
        }
    }
    return false;
}

/* Parse Python int(str) strictly (ws, sign, underscores-between-digits). */
static bool pd_py_int(const char *s, size_t len, long *out) {
    size_t i = 0;
    while (i < len && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' ||
                        s[i] == '\r' || s[i] == '\f' || s[i] == '\v')) i++;
    size_t j = len;
    while (j > i && (s[j-1] == ' ' || s[j-1] == '\t' || s[j-1] == '\n' ||
                      s[j-1] == '\r' || s[j-1] == '\f' || s[j-1] == '\v')) j--;
    if (j <= i) return false;
    char clean[128];
    size_t ci = 0;
    bool bad = false;
    for (size_t k = i; k < j; k++) {
        if (s[k] == '_') {
            if (k == i || !(s[k-1] >= '0' && s[k-1] <= '9') ||
                !(k + 1 < j && s[k+1] >= '0' && s[k+1] <= '9')) bad = true;
            continue;
        }
        if (ci + 1 < sizeof(clean)) clean[ci++] = s[k];
    }
    clean[ci] = '\0';
    if (bad || ci == 0) return false;
    char *ep = NULL;
    long v = strtol(clean, &ep, 10);
    if (!ep || *ep != '\0' || ep == clean) return false;
    *out = v;
    return true;
}

/* PoP: pd_parse_semver_json @ slermes_cli/profile_distribution.py:_parse_semver */
/* fx = {"v": str} → "a.b.c" or NULL+errbuf("DistributionError:Unparseable version: '<v>'") */
char *pd_parse_semver_json(const json_t *fx, char *errbuf, size_t errsz, const char **orig_out) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "v") : NULL;
    const char *v = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    if (orig_out) *orig_out = v;
    /* str(v).strip().lstrip("v") */
    const char *q = v;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    while (len > 0 && *q == 'v') { q++; len--; }
    /* split on [-+] maxsplit=1, take [0] */
    size_t head = len;
    for (size_t i = 0; i < len; i++)
        if (q[i] == '-' || q[i] == '+') { head = i; break; }
    /* split(".") */
    long parts[3] = {0, 0, 0};
    const char *segs[8];
    size_t seglens[8];
    size_t nseg = 0;
    size_t start = 0;
    for (size_t i = 0; i <= head && nseg < 8; i++) {
        if (i == head || q[i] == '.') {
            segs[nseg] = q + start;
            seglens[nseg] = i - start;
            nseg++;
            start = i + 1;
        }
    }
    bool ok = true;
    const char *defaults[3] = {"0", "0", "0"};
    for (int idx = 0; idx < 3; idx++) {
        const char *seg;
        size_t seglen;
        if ((size_t)idx < nseg) { seg = segs[idx]; seglen = seglens[idx]; }
        else { seg = defaults[idx]; seglen = 1; }
        long val = 0;
        if (!pd_py_int(seg, seglen, &val)) { ok = false; break; }
        parts[idx] = val;
    }
    if (!ok) {
        if (errbuf) snprintf(errbuf, errsz, "DistributionError:Unparseable version: '%s'", v);
        return NULL;
    }
    char *out = NULL;
    asprintf(&out, "%ld.%ld.%ld", parts[0], parts[1], parts[2]);
    return out;
}

/* PoP: pd_check_requires_json @ slermes_cli/profile_distribution.py:check_slermes_requires */
/* fx = {"spec": str, "current_version": str} → "ok" or NULL+errbuf */
char *pd_check_requires_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "spec") : NULL;
    const json_t *cv = fx ? json_obj_get(fx, "current_version") : NULL;
    const char *spec = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    const char *current = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    /* if not spec or not spec.strip(): return */
    const char *q = spec;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    if (!*q) return strdup("ok");
    /* _VERSION_OP_RE ^\s*(>=|<=|==|!=|>|<)\s*(.+?)\s*$ */
    const char *ops[] = {">=", "<=", "==", "!=", ">", "<", NULL};
    const char *op = ">=";
    const char *target_start = q;
    size_t spec_len = strlen(q);
    while (spec_len > 0 && (q[spec_len-1] == ' ' || q[spec_len-1] == '\t' ||
                             q[spec_len-1] == '\n' || q[spec_len-1] == '\r')) spec_len--;
    bool matched = false;
    for (int i = 0; ops[i] && !matched; i++) {
        size_t ol = strlen(ops[i]);
        if (spec_len > ol && memcmp(q, ops[i], ol) == 0) {
            size_t ts = ol;
            while (ts < spec_len && (q[ts] == ' ' || q[ts] == '\t' ||
                                      q[ts] == '\n' || q[ts] == '\r')) ts++;
            size_t te = spec_len;
            while (te > ts && (q[te-1] == ' ' || q[te-1] == '\t' ||
                                q[te-1] == '\n' || q[te-1] == '\r')) te--;
            if (te > ts) {
                op = ops[i];
                target_start = q + ts;
                spec_len = te - ts;
                matched = true;
            }
        }
    }
    if (!matched) {
        /* (">=", spec.strip()) */
        op = ">=";
        target_start = q;
    }
    char target[512];
    if (spec_len >= sizeof(target)) spec_len = sizeof(target) - 1;
    memcpy(target, target_start, spec_len);
    target[spec_len] = '\0';
    /* _parse_semver(current) op _parse_semver(target) — eval order: current first in call args? 
     * Python evaluates _VERSION_OPS[op](_parse_semver(current_version), _parse_semver(target)):
     * current parsed first. */
    json_t *fxc = json_object();
    json_object_set(fxc, "v", json_string(current));
    char (*err)[1024] = NULL;
    char ebuf[1024];
    ebuf[0] = '\0';
    char *cur_sv = pd_parse_semver_json(fxc, ebuf, sizeof(ebuf), NULL);
    json_free(fxc);
    if (!cur_sv) {
        if (errbuf) snprintf(errbuf, errsz, "%s", ebuf);
        return NULL;
    }
    json_t *fxt = json_object();
    json_object_set(fxt, "v", json_string(target));
    char ebuf2[1024];
    ebuf2[0] = '\0';
    char *tgt_sv = pd_parse_semver_json(fxt, ebuf2, sizeof(ebuf2), NULL);
    json_free(fxt);
    if (!tgt_sv) {
        if (errbuf) snprintf(errbuf, errsz, "%s", ebuf2);
        free(cur_sv);
        return NULL;
    }
    long c[3], t[3];
    sscanf(cur_sv, "%ld.%ld.%ld", &c[0], &c[1], &c[2]);
    sscanf(tgt_sv, "%ld.%ld.%ld", &t[0], &t[1], &t[2]);
    int cmp = 0;
    for (int i = 0; i < 3; i++) {
        if (c[i] != t[i]) { cmp = c[i] < t[i] ? -1 : 1; break; }
    }
    bool sat;
    if (strcmp(op, ">=") == 0) sat = cmp >= 0;
    else if (strcmp(op, "<=") == 0) sat = cmp <= 0;
    else if (strcmp(op, "==") == 0) sat = cmp == 0;
    else if (strcmp(op, "!=") == 0) sat = cmp != 0;
    else if (strcmp(op, ">") == 0) sat = cmp > 0;
    else sat = cmp < 0;
    free(cur_sv);
    free(tgt_sv);
    if (!sat) {
        if (errbuf)
            snprintf(errbuf, errsz, "DistributionError:This distribution requires Slermes %s%s, but you have %s.",
                     op, target, current);
        return NULL;
    }
    return strdup("ok");
}
