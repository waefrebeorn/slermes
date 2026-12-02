/* t_port_gateway_launcher_viability.c -- the four launcher-viability decisions over a case list.
 *
 * Reads JSONL cases on stdin (or argv[1]) and prints one JSON object per case. Every dependency of the
 * Python module is answered from the case, so a case describes a whole install: whether it publishes a
 * service launcher, which committed environment its install record names, whether that environment's
 * site-packages exists, and whether the install dir carries facts.json.
 *
 * No libjson here on purpose. The gate baker links one shared json.o built with its own flag set, and
 * against that object this harness died with 0xC0000005 before printing a field, while the identical
 * sources built by hand answered every case. Twelve fixed keys are not worth that coupling, so they are
 * scanned by hand and the harness links nothing but the module under test.
 */
#include "gateway_launcher_viability.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── case-scoped dependency answers ─────────────────────────────────────── */
static struct {
    const char *publishes;
    const char *venv;
    const char *venv_path;
    const char *site_packages;
    bool site_is_dir;
    bool facts;
    const char *named_state;
    const char *root;
    const char *home;
} C;

static char *dup_str(const char *s)
{
    size_t n = strlen(s) + 1;
    char *o = malloc(n);
    if (o)
        memcpy(o, s, n);
    return o;
}

static const char *d_project_root(void) { return C.root; }
static const char *d_get_hermes_home(void) { return C.home; }

static glv_status d_sys_identity(const char *run_as_user, char **username, char **group,
                                 char **home_dir, int *uid, char **err)
{
    if (err)
        *err = NULL;
    *username = NULL;
    *group = NULL;
    *home_dir = NULL;
    *uid = 0;
    if (!run_as_user || !run_as_user[0])
    {   /* pwd.getpwnam(None) raises TypeError in the reference; the harness reports what it raised */
        *err = dup_str("TypeError: getpwnam() argument must be str");
        return GLV_RAISE;
    }
    return GLV_OK;
}

static glv_status d_sys_identity_real(const char *run_as_user, char **username, char **group,
                                      char **home_dir, int *uid, char **err)
{
    glv_status st = d_sys_identity(run_as_user, username, group, home_dir, uid, err);
    if (st != GLV_OK)
        return st;
    *username = dup_str(run_as_user);
    *group = dup_str("users");
    size_t n = strlen(run_as_user) + sizeof("/home/");
    *home_dir = malloc(n);
    if (*home_dir)
        snprintf(*home_dir, n, "/home/%s", run_as_user);
    *uid = 1000;
    return GLV_OK;
}

static char *d_remap(const char *root, const char *home_dir) { (void)root; (void)home_dir; return dup_str("/r"); }
static char *d_target_home(const char *home_dir)
{
    size_t n = strlen(home_dir) + sizeof("/.hermes");
    char *o = malloc(n);
    if (o)
        snprintf(o, n, "%s/.hermes", home_dir);
    return o;
}

static bool d_publishes(const char *root) { (void)root; return strcmp(C.publishes ? C.publishes : "yes", "yes") == 0; }

static glv_status d_committed_venv(const char *root, char **venv, bool *perm, char **err)
{
    (void)root;
    *venv = NULL;
    *perm = false;
    *err = NULL;
    const char *v = C.venv ? C.venv : "ok";
    if (!strcmp(v, "ok")) {
        *venv = dup_str(C.venv_path ? C.venv_path : "/v");
        return GLV_OK;
    }
    if (!strcmp(v, "none"))
        return GLV_NONE;
    if (!strcmp(v, "raise_perm")) {
        *perm = true;
        *err = dup_str("cannot read install record");
        return GLV_RAISE;
    }
    *err = dup_str("install record is not a readable file");   /* str(exc) of the RuntimeError the reference catches */
    return GLV_RAISE;
}

static char *d_named_state(void)
{
    return (C.named_state && C.named_state[0]) ? dup_str(C.named_state) : NULL;
}
static char *d_own_state(const char *root) { (void)root; return dup_str("/state"); }
static char *d_site_packages(const char *env)
{
    (void)env;
    return dup_str(C.site_packages ? C.site_packages : "/v/lib/site-packages");
}
static bool d_is_dir(const char *p) { (void)p; return C.site_is_dir; }
static bool d_is_file(const char *p) { return C.facts && strstr(p, "facts.json") != NULL; }

static void *d_set_override(const char *home) { return (void *)(size_t)home; }
static void d_reset_override(void *tok) { (void)tok; }

/* The three guidance lines belong to the answer: kept in the case's JSON so one case stays one line and
 * the message itself is measured rather than merely counted (three NOTE lines made bake see 17 cases
 * for 14). */
static char PRINTBUF[2048];
static size_t PRINTLEN;
static void d_print(const char *line)
{
    size_t n = strlen(line);
    if (PRINTLEN && PRINTLEN + 2 < sizeof(PRINTBUF)) {
        PRINTBUF[PRINTLEN++] = '\\';
        PRINTBUF[PRINTLEN++] = 'n';
        PRINTBUF[PRINTLEN] = '\0';
    }
    size_t room = sizeof(PRINTBUF) - PRINTLEN - 1;
    if (n > room)
        n = room;
    memcpy(PRINTBUF + PRINTLEN, line, n);
    PRINTLEN += n;
    PRINTBUF[PRINTLEN] = '\0';
}

static const glv_deps_t DEPS = {
    d_project_root, d_get_hermes_home, d_sys_identity_real, d_remap, d_target_home,
    d_publishes, d_committed_venv, d_named_state, d_own_state, d_site_packages,
    d_is_dir, d_is_file, d_set_override, d_reset_override, d_print,
};

/* ── field scan: "key": value, value being a quoted string, a bare token, or null ───────────── */
static char BUF[16][256];

static const char *field(const char *line, const char *key, const char *def, int slot)
{
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\":", key);
    const char *p = strstr(line, pat);
    if (!p)
        return def;
    p += strlen(pat);
    while (*p == ' ')
        p++;
    if (!strncmp(p, "null", 4))
        return def;
    char *out = BUF[slot & 15];
    size_t i = 0;
    if (*p == '"') {
        p++;
        while (*p && *p != '"' && i < sizeof(BUF[0]) - 1)
            out[i++] = *p++;
    } else {
        while (*p && *p != ',' && *p != '}' && *p != '\n' && *p != '\r' && i < sizeof(BUF[0]) - 1)
            out[i++] = *p++;
    }
    out[i] = '\0';
    return out;
}

static bool bfield(const char *line, const char *key, bool def, int slot)
{
    return strcmp(field(line, key, def ? "true" : "false", slot), "true") == 0;
}

int main(int argc, char **argv)
{
    FILE *in = stdin;
    if (argc >= 2) {
        in = fopen(argv[1], "rb");
        if (!in) {
            fprintf(stderr, "usage: t_port_gateway_launcher_viability <cases.in>\n");
            return 1;
        }
    }
    char line[8192];
    while (fgets(line, sizeof(line), in)) {
        if (line[0] != '{')
            continue;

        const char *c_case = field(line, "case", "?", 0);
        char case_copy[128];
        snprintf(case_copy, sizeof(case_copy), "%s", c_case);
        const char *fn = field(line, "fn", "scope", 1);
        char fn_copy[32];
        snprintf(fn_copy, sizeof(fn_copy), "%s", fn);
        const bool system = bfield(line, "system", false, 2);
        const char *run_as = field(line, "run_as_user", "", 3);
        char run_copy[128];
        snprintf(run_copy, sizeof(run_copy), "%s", run_as);
        const char *definition = field(line, "definition", "", 4);
        char def_copy[512];
        snprintf(def_copy, sizeof(def_copy), "%s", definition);
        const char *kind = field(line, "kind", "unit", 5);
        char kind_copy[64];
        snprintf(kind_copy, sizeof(kind_copy), "%s", kind);
        const char *publishes = field(line, "publishes", "yes", 6);
        char pub_copy[16];
        snprintf(pub_copy, sizeof(pub_copy), "%s", publishes);
        const char *venv = field(line, "venv", "ok", 7);
        char venv_copy[32];
        snprintf(venv_copy, sizeof(venv_copy), "%s", venv);
        const char *venv_path = field(line, "venv_path", "/v", 8);
        char vp_copy[256];
        snprintf(vp_copy, sizeof(vp_copy), "%s", venv_path);
        const char *site_packages = field(line, "site_packages", "/v/lib/site-packages", 9);
        char sp_copy[256];
        snprintf(sp_copy, sizeof(sp_copy), "%s", site_packages);
        const bool site_is_dir = bfield(line, "site_is_dir", true, 10);
        const bool facts = bfield(line, "facts", false, 11);
        const char *named_state = field(line, "named_state", "", 12);
        char ns_copy[256];
        snprintf(ns_copy, sizeof(ns_copy), "%s", named_state);

        PRINTLEN = 0;
        PRINTBUF[0] = '\0';
        C.root = "proj-root";
        C.home = "/h";
        C.publishes = pub_copy;
        C.venv = venv_copy;
        C.venv_path = vp_copy;
        C.site_packages = sp_copy;
        C.site_is_dir = site_is_dir;
        C.facts = facts;
        C.named_state = ns_copy;

        printf("{\"case\":\"%s\",\"fn\":\"%s\",\"system\":%s,\"run_as_user\":", case_copy, fn_copy,
               system ? "true" : "false");
        if (run_copy[0])
            printf("\"%s\"", run_copy);
        else
            printf("null");
        printf(",\"definition\":\"%s\",\"kind\":\"%s\",\"publishes\":\"%s\",\"venv\":\"%s\",\"venv_path\":\"%s\","
               "\"site_packages\":\"%s\",\"site_is_dir\":%s,\"facts\":%s,\"named_state\":\"%s\"",
               def_copy, kind_copy, pub_copy, venv_copy, vp_copy, sp_copy,
               site_is_dir ? "true" : "false", facts ? "true" : "false", ns_copy);

        if (!strcmp(fn_copy, "scope")) {
            glv_scope_t s;
            char *e = NULL;
            glv_status st = glv_service_launcher_scope(&DEPS, system, run_copy[0] ? run_copy : NULL, &s, &e);
            if (st == GLV_OK) {
                printf(",\"root\":\"%s\",\"home\":\"%s\",\"owner\":", s.root ? s.root : "", s.home ? s.home : "");
                if (s.has_owner)
                    printf("[\"%s\",%d]", s.owner_username ? s.owner_username : "", s.owner_uid);
                else
                    printf("null");
                glv_scope_free(&s);
            } else {
                printf(",\"raise\":\"%s\"", e ? e : "");
            }
            free(e);
        } else if (!strcmp(fn_copy, "activation")) {
            char *reason = glv_launcher_activation_failure(&DEPS, C.root);
            if (reason)
                printf(",\"reason\":\"%s\"", reason);
            else
                printf(",\"reason\":null");
            free(reason);
        } else if (!strcmp(fn_copy, "definition")) {
            char *root = NULL, *reason = NULL;
            bool bad = glv_definition_launcher_failure(&DEPS, def_copy, system,
                                                      run_copy[0] ? run_copy : NULL, &root, &reason);
            if (bad)
                printf(",\"out_root\":\"%s\",\"reason\":\"%s\"", root ? root : "", reason ? reason : "");
            else
                printf(",\"out_root\":null,\"reason\":null");
            free(root);
            free(reason);
        } else {
            bool refused = glv_refuse_unbootable_launcher_write(&DEPS, def_copy, kind_copy, system,
                                                               run_copy[0] ? run_copy : NULL);
            printf(",\"refused\":%s,\"printed\":\"%s\"", refused ? "true" : "false", PRINTBUF);
        }
        printf("}\n");
    }
    if (in != stdin)
        fclose(in);
    return 0;
}
