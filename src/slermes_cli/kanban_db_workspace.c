/*
 * kanban_db_workspace.c — faithful C11 port of slermes_cli/kanban_db_workspace.py
 * (gate w18_kanbandbw_de7a45).
 *
 * PoP: w18_kanbandbw_de7a45_path_key @ slermes_cli/kanban_db_workspace.py:_path_key
 * PoP: w18_kanbandbw_de7a45_constants @ slermes_cli/kanban_db_workspace.py:_TERMINAL_STATUSES_SQL
 */
#include "noc_w18_kanbandbw_de7a45.h"

#include <stdlib.h>
#include <string.h>

/* ---- minimal UTF-8 codec + NFC canonical composition for path identity ---- */

typedef unsigned int cp_t;

static size_t decode_utf8(const char *s, cp_t *out, size_t cap) {
    const unsigned char *p = (const unsigned char *)s;
    size_t n = 0;
    while (*p && n < cap) {
        unsigned char b = *p;
        cp_t cp;
        size_t len;
        if (b < 0x80) { cp = b; len = 1; }
        else if ((b & 0xE0) == 0xC0) { cp = ((cp_t)(b & 0x1F) << 6) | (p[1] & 0x3F); len = 2; }
        else if ((b & 0xF0) == 0xE0) { cp = ((cp_t)(b & 0x0F) << 12) | ((cp_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); len = 3; }
        else if ((b & 0xF8) == 0xF0) { cp = ((cp_t)(b & 0x07) << 18) | ((cp_t)(p[1] & 0x3F) << 12) | ((cp_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F); len = 4; }
        else { cp = b; len = 1; }
        out[n++] = cp;
        p += len;
    }
    return n;
}

static size_t encode_utf8(cp_t cp, unsigned char *out) {
    if (cp < 0x80) { out[0] = (unsigned char)cp; return 1; }
    if (cp < 0x800) {
        out[0] = (unsigned char)(0xC0 | (cp >> 6));
        out[1] = (unsigned char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (unsigned char)(0xE0 | (cp >> 12));
        out[1] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (unsigned char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (unsigned char)(0xF0 | (cp >> 18));
    out[1] = (unsigned char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (unsigned char)(0x80 | (cp & 0x3F));
    return 4;
}

struct compose { cp_t base, mark, out; };
static const struct compose COMPOSE_TABLE[] = {
    /* grave */
    {'A',0x300,0xC0},{'E',0x300,0xC8},{'I',0x300,0xCC},{'O',0x300,0xD2},{'U',0x300,0xD9},
    {'a',0x300,0xE0},{'e',0x300,0xE8},{'i',0x300,0xEC},{'o',0x300,0xF2},{'u',0x300,0xF9},
    /* acute */
    {'A',0x301,0xC1},{'E',0x301,0xC9},{'I',0x301,0xCD},{'O',0x301,0xD3},{'U',0x301,0xDA},{'Y',0x301,0xDD},
    {'a',0x301,0xE1},{'e',0x301,0xE9},{'i',0x301,0xED},{'o',0x301,0xF3},{'u',0x301,0xFA},{'y',0x301,0xFD},
    /* circumflex */
    {'A',0x302,0xC2},{'E',0x302,0xCA},{'I',0x302,0xCE},{'O',0x302,0xD4},{'U',0x302,0xDB},
    {'a',0x302,0xE2},{'e',0x302,0xEA},{'i',0x302,0xEE},{'o',0x302,0xF4},{'u',0x302,0xFB},
    /* tilde */
    {'A',0x303,0xC3},{'N',0x303,0xD1},{'O',0x303,0xD5},
    {'a',0x303,0xE3},{'n',0x303,0xF1},{'o',0x303,0xF5},
    /* diaeresis */
    {'A',0x308,0xC4},{'E',0x308,0xCB},{'I',0x308,0xCF},{'O',0x308,0xD6},{'U',0x308,0xDC},{'Y',0x308,0x178},
    {'a',0x308,0xE4},{'e',0x308,0xEB},{'i',0x308,0xEF},{'o',0x308,0xF6},{'u',0x308,0xFC},{'y',0x308,0xFF},
    /* ring above */
    {'A',0x30A,0xC5},{'a',0x30A,0xE5},
    /* caron (Latin Extended-A) */
    {'C',0x30C,0x10C},{'S',0x30C,0x160},{'Z',0x30C,0x17D},
    {'c',0x30C,0x10D},{'s',0x30C,0x161},{'z',0x30C,0x17E},
    /* cedilla */
    {'C',0x327,0xC7},{'c',0x327,0xE7},
};

static cp_t compose_pair(cp_t base, cp_t mark) {
    size_t i;
    for (i = 0; i < sizeof(COMPOSE_TABLE) / sizeof(COMPOSE_TABLE[0]); i++)
        if (COMPOSE_TABLE[i].base == base && COMPOSE_TABLE[i].mark == mark)
            return COMPOSE_TABLE[i].out;
    return 0;
}

/* str(path) if path is not None; unicodedata.normalize("NFC", ...) on it. */
json_t *w18_kanbandbw_de7a45_path_key(const char *path) {
    cp_t cps[16384], out[16384];
    size_t n, i, m = 0;
    char buf[65536];
    size_t used = 0;
    if (!path) return json_string("");
    n = decode_utf8(path, cps, 16384);
    for (i = 0; i < n; i++) {
        if (m > 0 && cps[i] >= 0x300 && cps[i] <= 0x36F) {
            cp_t composed = compose_pair(out[m - 1], cps[i]);
            if (composed) { out[m - 1] = composed; continue; }
        }
        out[m++] = cps[i];
    }
    for (i = 0; i < m; i++) {
        size_t k = encode_utf8(out[i], (unsigned char *)buf + used);
        used += k;
    }
    buf[used] = '\0';
    { json_t *r = json_string(buf); return r; }
}

json_t *w18_kanbandbw_de7a45_constants(void) {
    json_t *out = json_object();
    json_set(out, "_TERMINAL_STATUSES_SQL", json_string("('done', 'archived', 'failed', 'cancelled')"));
    json_set(out, "_WORKSPACE_ROW_SQL",
             json_string("SELECT workspace_kind, workspace_path, branch_name FROM tasks WHERE id = ?"));
    json_set(out, "_ACTIVE_CHILDREN_SQL",
             json_string("SELECT 1 FROM task_links l JOIN tasks t ON t.id = l.child_id "
                         "WHERE l.parent_id = ? AND t.status NOT IN ('done', 'archived', 'failed', 'cancelled') LIMIT 1"));
    json_set(out, "_TERMINAL_TASK_SQL",
             json_string("SELECT 1 FROM tasks WHERE id = ? AND status IN ('done', 'archived', 'failed', 'cancelled')"));
    json_set(out, "_OTHER_LIVE_PATHS_SQL",
             json_string("SELECT workspace_path FROM tasks WHERE id != ? AND workspace_path IS NOT NULL "
                         "AND status NOT IN ('done', 'archived', 'failed', 'cancelled')"));
    json_set(out, "_ANY_LIVE_PATHS_SQL",
             json_string("SELECT workspace_path FROM tasks WHERE workspace_path IS NOT NULL "
                         "AND status NOT IN ('done', 'archived', 'failed', 'cancelled')"));
    {
        json_t *kinds = json_array();
        json_append(kinds, json_string("scratch"));
        json_append(kinds, json_string("worktree"));
        json_set(out, "_REMOVABLE_KINDS", kinds);
    }
    json_set(out, "_SCRATCH_TIP_SENTINEL_NAME", json_string(".scratch_tip_shown"));
    json_set(out, "_SCRATCH_TIP_MESSAGE",
             json_string("scratch workspaces are ephemeral \xe2\x80\x94 they're deleted when the task "
                         "completes. Use --workspace worktree: (git worktree) or "
                         "--workspace dir:/abs/path (existing dir) to preserve worker output."));
    return out;
}


/* ---- batch84: managed scratch path (fixture seams: resolve/lexical maps) ---- */

static void kd84_norm(char *out, size_t cap, const char *s) {
    size_t len = s ? strlen(s) : 0;
    if (len >= cap) len = cap - 1;
    for (size_t i = 0; i < len; i++) out[i] = (s[i] == 92) ? '/' : s[i];
    out[len] = 0;
    while (len > 1 && out[len - 1] == '/') out[--len] = 0;
}

static const char *kd84_map_get(const json_t *map, const char *key_norm) {
    if (!map || map->type != JSON_OBJECT) return NULL;
    const json_t *v = json_obj_get(map, key_norm);
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return NULL;
}

static void kd84_join(char *out, size_t cap, const char *anchor, const char *parts) {
    char a[1024];
    kd84_norm(a, sizeof a, anchor);
    size_t al = strlen(a);
    if (al > 0 && a[al - 1] == '/') a[--al] = 0;
    snprintf(out, cap, "%s/%s", a, parts);
}

static int kd84_rel_to(const char *p, const char *root) {
    char pn[1024], rn[1024];
    kd84_norm(pn, sizeof pn, p);
    kd84_norm(rn, sizeof rn, root);
    size_t rl = strlen(rn);
    if (strcmp(pn, rn) == 0) return 1;
    if (rl == 1 && rn[0] == '/') return pn[0] == '/';
    return strncmp(pn, rn, rl) == 0 && pn[rl] == '/';
}

typedef struct {
    char resolved[1024];
    char lex1[1024];
    char lex2[1024];
    char board[256];
    int has_board;
} kd84_root_t;

static void kd84_add_root(kd84_root_t *roots, int *nroots, const json_t *fx,
                          const char *anchor, const char *anchor_real,
                          const char *parts, const char *board, int has_board) {
    char root[1024];
    kd84_join(root, sizeof root, anchor, parts);
    const json_t *rmap = json_obj_get(fx, "resolve_map");
    const json_t *lmap = json_obj_get(fx, "lex_map");
    kd84_root_t *r = &roots[*nroots];
    const char *resolved = kd84_map_get(rmap, root);
    kd84_norm(r->resolved, sizeof r->resolved, resolved ? resolved : root);
    const char *lex1 = kd84_map_get(lmap, root);
    kd84_norm(r->lex1, sizeof r->lex1, lex1 ? lex1 : root);
    char root2[1024];
    kd84_join(root2, sizeof root2, anchor_real, parts);
    const char *lex2 = kd84_map_get(lmap, root2);
    kd84_norm(r->lex2, sizeof r->lex2, lex2 ? lex2 : root2);
    snprintf(r->board, sizeof r->board, "%s", board ? board : "");
    r->has_board = has_board;
    (*nroots)++;
}

/* PoP: kd84_is_managed_scratch_json @ slermes_cli/kanban_db_workspace.py:_is_managed_scratch_path
 * fx = {path, resolve_map:{}, lex_map:{}, override:str|null, home:str|null,
 *       home_raises:bool, resolve_raises:bool, boards:[{name,is_dir}]}
 * (maps keyed by forward-slash normalized spellings; twin normalizes identically) */
char *kd84_is_managed_scratch_json(const json_t *fx) {
    const json_t *pv = json_obj_get(fx, "path");
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *rr = json_obj_get(fx, "resolve_raises");
    if (rr && rr->type == JSON_BOOL && rr->bool_val) return strdup("False");
    char path_norm[1024];
    kd84_norm(path_norm, sizeof path_norm, path);
    const json_t *rmap = json_obj_get(fx, "resolve_map");
    const json_t *lmap = json_obj_get(fx, "lex_map");
    char p_abs[1024];
    const char *pa = kd84_map_get(rmap, path_norm);
    kd84_norm(p_abs, sizeof p_abs, pa ? pa : path_norm);
    char p_lex[1024];
    const char *pl = kd84_map_get(lmap, path_norm);
    kd84_norm(p_lex, sizeof p_lex, pl ? pl : path_norm);
    kd84_root_t roots[64];
    int nroots = 0;
    /* override root */
    const json_t *ov = json_obj_get(fx, "override");
    const char *override_raw = (ov && ov->type == JSON_STRING && ov->str_val) ? ov->str_val : "";
    {
        char obuf[1024];
        kd84_norm(obuf, sizeof obuf, override_raw);
        /* strip() semantics already applied by fixture authoring */
        if (obuf[0]) {
            char parent[1024];
            const char *slash = strrchr(obuf, '/');
            const char *name = obuf;
            if (slash) {
                size_t plen = (size_t)(slash - obuf);
                if (plen == 0) plen = 1;
                memcpy(parent, obuf, plen);
                parent[plen] = 0;
                name = slash + 1;
            } else {
                snprintf(parent, sizeof parent, ".");
            }
            char parent_resolved[1024];
            const char *pres = kd84_map_get(rmap, parent);
            kd84_norm(parent_resolved, sizeof parent_resolved, pres ? pres : parent);
            kd84_add_root(roots, &nroots, fx, parent, parent_resolved, name, NULL, 0);
        }
    }
    /* home roots */
    const json_t *hv = json_obj_get(fx, "home");
    const json_t *hr = json_obj_get(fx, "home_raises");
    int home_raises = hr && hr->type == JSON_BOOL && hr->bool_val;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : NULL;
    if (home && !home_raises) {
        char home_norm[1024];
        kd84_norm(home_norm, sizeof home_norm, home);
        char home_real[1024];
        const char *hres = kd84_map_get(rmap, home_norm);
        kd84_norm(home_real, sizeof home_real, hres ? hres : home_norm);
        kd84_add_root(roots, &nroots, fx, home_norm, home_real, "kanban/workspaces", "default", 1);
        const json_t *boards = json_obj_get(fx, "boards");
        if (boards && boards->type == JSON_ARRAY) {
            for (size_t i = 0; i < boards->c.count; i++) {
                const json_t *b = boards->c.items[i];
                if (!b || b->type != JSON_OBJECT) continue;
                const json_t *dv = json_obj_get(b, "is_dir");
                if (!(dv && dv->type == JSON_BOOL && dv->bool_val)) continue;
                const json_t *nv = json_obj_get(b, "name");
                const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
                char parts[512];
                snprintf(parts, sizeof parts, "kanban/boards/%s/workspaces", name);
                kd84_add_root(roots, &nroots, fx, home_norm, home_real, parts, name, 1);
            }
        }
    }
    for (int i = 0; i < nroots; i++) {
        if (strcmp(p_abs, roots[i].resolved) == 0) continue;
        if (!kd84_rel_to(p_abs, roots[i].resolved)) continue;
        int lex_ok = 0;
        const char *lexes[2];
        lexes[0] = roots[i].lex1;
        lexes[1] = roots[i].lex2;
        for (int k = 0; k < 2; k++) {
            if (strcmp(p_lex, lexes[k]) != 0 && kd84_rel_to(p_lex, lexes[k])) lex_ok = 1;
        }
        if (lex_ok) return strdup("True");
    }
    return strdup("False");
}
