/*
 * port_config_pure.c
 *
 * Pure, portable helper functions ported from slermes_cli/config.py and
 * slermes_cli/models.py. These contain no file I/O, no networking, and no
 * os.* / platform calls - only JSON-tree manipulation and small constant
 * table lookups. Each function is a faithful, self-contained port of its
 * Python counterpart.
 *
 * Functions:
 *   config_deep_merge                       <- config.py:_deep_merge
 *   config_items_by_unique_name             <- config.py:_items_by_unique_name
 *   config_normalize_max_turns              <- config.py:_normalize_max_turns_config
 *   config_strip_non_ascii_credential       <- config.py:_check_non_ascii_credential
 *   provider_group_for_slug                 <- models.py:provider_group_for_slug
 */

#include "slermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <ctype.h>

/* ===========================================================================
 *  _deep_merge  (config.py:_deep_merge)
 *  Recursively merge *override* into a copy of *base*; nested dicts recurse,
 *  scalar/list overrides replace. Returns a NEW json object (caller frees).
 * =========================================================================== */

json_t *config_deep_merge(const json_t *base, const json_t *override);

/* PoP: config_deep_merge @ slermes_cli/config.py:_deep_merge */
json_t *config_deep_merge(const json_t *base, const json_t *override)
{
    /* result = deep copy of base so the caller's trees stay owned by caller */
    json_t *result = json_copy(base);
    if (!result) return NULL;

    if (!override || override->type != JSON_OBJECT) return result;

    size_t n = json_object_size(override);
    for (size_t i = 0; i < n; i++) {
        const char *key = json_object_get_key_at(override, i);
        json_t *val = json_object_get_at(override, i);
        if (!key || !val) continue;

        json_t *existing = json_obj_get(result, key);
        if (existing && existing->type == JSON_OBJECT &&
            val->type == JSON_OBJECT) {
            /* recurse; merged is a NEW object owned by json_set below */
            json_t *merged = config_deep_merge(existing, val);
            json_set(result, key, merged); /* takes ownership of merged */
        } else if (!(existing && existing->type == JSON_OBJECT && val->type == JSON_NULL)) {
            /* LIVE: None over a dict section is IGNORED (#58277). Replace:
             * pass a COPY so override's tree is not consumed */
            json_set(result, key, json_copy(val));
        }
    }
    return result;
}

/* ===========================================================================
 *  _items_by_unique_name  (config.py:_items_by_unique_name)
 *  Return a name-indexed object only when every item is a dict with a unique
 *  string "name". Otherwise return NULL. Caller frees the returned object.
 * ===========================================================================  */
/* PoP: config_items_by_unique_name @ slermes_cli/config.py:_items_by_unique_name */
json_t *config_items_by_unique_name(const json_t *items)
{
    if (!items || items->type != JSON_ARRAY) return NULL;

    json_t *indexed = json_object();
    if (!indexed) return NULL;

    size_t n = json_len(items);
    for (size_t i = 0; i < n; i++) {
        json_t *item = json_get(items, i);
        if (!item || item->type != JSON_OBJECT) {
            json_free(indexed);
            return NULL;
        }
        json_t *name = json_obj_get(item, "name");
        if (!name || name->type != JSON_STRING ||
            !json_string_value(name)) { /* LIVE: "" is a valid unique name */
            json_free(indexed);
            return NULL;
        }
        const char *nm = json_string_value(name);
        if (json_obj_get(indexed, nm)) { /* duplicate name */
            json_free(indexed);
            return NULL;
        }
        json_set(indexed, nm, json_copy(item)); /* takes ownership */
    }
    return indexed;
}

/* ===========================================================================
 *  _normalize_max_turns_config  (config.py:_normalize_max_turns_config)
 *  Migrate legacy root-level max_turns into agent.max_turns. Inject the schema
 *  default (90) only when the user actually set max_turns somewhere; otherwise
 *  leave it absent. Returns a NEW object (caller frees) or NULL on bad input.
 * ===========================================================================  */
/* PoP: config_normalize_max_turns @ slermes_cli/config.py:_normalize_max_turns_config
 * LIVE: config=dict(config); agent=dict(config.get("agent") or {}); move root
 * max_turns only when agent lacks the key; attach agent only when non-empty
 * or already present (sparse saves must not grow agent:{}); pop root key.
 * A non-dict truthy agent raises in LIVE (dict(x)) -> NULL here. Key order
 * preserved in place (json_object_set keeps an existing key's position). */
json_t *config_normalize_max_turns(const json_t *config_in)
{
    if (!config_in || config_in->type != JSON_OBJECT) return NULL;
    json_t *config = json_copy(config_in);
    if (!config) return NULL;

    json_t *agent_in = json_obj_get(config, "agent");
    json_t *agent;
    int agent_present = (agent_in != NULL);
    if (!agent_in || agent_in->type == JSON_NULL) {
        agent = json_object();
    } else if (agent_in->type == JSON_OBJECT) {
        agent = json_copy(agent_in);
    } else {
        /* LIVE section_mapping reads any non-mapping (str/list/number/bool) as {}
         * with a warning (#144067): loading keeps working. dict(non-dict) no longer
         * raises upstream; mirror the ignore-and-continue, attach the empty section
         * because "agent" in config is true. */
        agent = json_object();
    }
    if (!agent) { json_free(config); return NULL; }

    json_t *root_mt = json_obj_get(config, "max_turns");
    if (root_mt && !json_obj_get(agent, "max_turns"))
        json_set(agent, "max_turns", json_copy(root_mt));

    if (json_object_size(agent) > 0 || agent_present) {
        json_object_set(config, "agent", agent); /* owned by config */
    } else {
        json_free(agent);
    }
    json_obj_del(config, "max_turns");
    return config;
}

/* ===========================================================================
 *  _check_non_ascii_credential  (config.py:_check_non_ascii_credential)
 *  Strip non-ASCII characters from a credential value (API keys must be pure
 *  ASCII). Returns a malloc'd sanitized string (caller frees); when warn is
 *  non-NULL it receives a human-readable warning listing offending characters.
 * =========================================================================== */

static int has_non_ascii(const char *s)
{
    for (const char *p = s; *p; p++)
        if ((unsigned char)*p > 127) return 1;
    return 0;
}

/* PoP: config_strip_non_ascii_credential @ slermes_cli/config.py:_check_non_ascii_credential */
char *config_strip_non_ascii_credential(const char *key, const char *value,
                                        char *warn, size_t warnsz)
{
    if (!value) return NULL;

    if (!has_non_ascii(value))
        return strdup(value); /* all ASCII - nothing to do  */
/* Build the ASCII-only (drop) sanitized copy. */
    char *san = (char *)malloc(strlen(value) + 1);
    if (!san) return NULL;
    size_t j = 0;
    for (const char *p = value; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c <= 127) san[j++] = (char)c;
    }
    san[j] = '\0';

    if (warn && warnsz > 0) {
        warn[0] = '\0';
        snprintf(warn, warnsz,
            "\n  Warning: %s contains non-ASCII characters that will break API requests.\n"
            "  This usually happens when copy-pasting from a PDF, rich-text editor,\n"
            "  or web page that substitutes lookalike Unicode glyphs for ASCII letters.\n",
            key ? key : "credential");
        int shown = 0;
        for (const char *p = value; *p && shown < 5; p++) {
            unsigned char c = (unsigned char)*p;
            if (c > 127) {
                char tmp[64];
                snprintf(tmp, sizeof(tmp),
                         "\n  position %ld: '%c' (U+%04X)",
                         (long)(p - value), c, (unsigned)c);
                size_t cur = strlen(warn);
                if (cur + strlen(tmp) + 1 < warnsz) strcat(warn, tmp);
                shown++;
            }
        }
        int total = 0;
        for (const char *p = value; *p; p++)
            if ((unsigned char)*p > 127) total++;
        if (total > 5) {
            size_t cur = strlen(warn);
            if (cur + strlen("\n  ... and more") + 1 < warnsz)
                strcat(warn, "\n  ... and more");
        }
        const char *tail =
            "\n\n  The non-ASCII characters have been stripped automatically.\n"
            "  If authentication fails, re-copy the key from the provider's dashboard.\n";
        size_t cur = strlen(warn);
        if (cur + strlen(tail) + 1 < warnsz)
            strcat(warn, tail);
    }

    return san;
}

/* ===========================================================================
 *  provider_group_for_slug  (models.py:provider_group_for_slug)
 *  Reverse index member-slug -> group_id, built once from the static
 *  PROVIDER_GROUPS table. Returns "" for ungrouped slugs.
 * ===========================================================================  */
/* member slug -> group_id, expanded from PROVIDER_GROUPS in models.py */
static const char *SLUG_TO_GROUP[][2] = {
    {"kimi-coding",     "kimi"},
    {"kimi-coding-cn",  "kimi"},
    {"minimax",         "minimax"},
    {"minimax-oauth",   "minimax"},
    {"minimax-cn",      "minimax"},
    {"xai",             "xai"},
    {"xai-oauth",       "xai"},
    {"gemini",          "google"},
    {"openai-codex",    "openai"},
    {"openai-api",      "openai"},
    {"opencode-zen",    "opencode"},
    {"opencode-go",     "opencode"},
    {"copilot",         "copilot"},
    {"copilot-acp",     "copilot"},
    {NULL, NULL}
};

/*
 * Return the group_id a provider slug belongs to, or "" if ungrouped.
  */
/* PoP: provider_group_for_slug @ slermes_cli/models_catalog_static.py:provider_group_for_slug */
const char *provider_group_for_slug(const char *slug)
{
    if (!slug) return "";
    char buf[128];
    size_t i;
    for (i = 0; slug[i] && i < sizeof(buf) - 1; i++)
        buf[i] = (char)tolower((unsigned char)slug[i]);
    buf[i] = '\0';
    char *p = buf;
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\t')) p[--n] = '\0';

    for (int k = 0; SLUG_TO_GROUP[k][0]; k++)
        if (strcmp(p, SLUG_TO_GROUP[k][0]) == 0)
            return SLUG_TO_GROUP[k][1];
    return "";
}

/* PoP: config_is_ssh_remote_tilde_cwd @ slermes_cli/config.py:_is_ssh_remote_tilde_cwd */
int config_is_ssh_remote_tilde_cwd(const char *backend, const char *cwd) {
    if (!backend || !cwd) return 0;
    /* Python: (backend or "").strip().lower() == "ssh" (exact, both ends) */
    const char *b = backend;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == 13) b++;
    size_t bl = strlen(b);
    while (bl > 0 && (b[bl-1] == ' ' || b[bl-1] == '\t' || b[bl-1] == '\n' || b[bl-1] == 13)) bl--;
    if (!(bl == 3 && (b[0] == 's' || b[0] == 'S') && (b[1] == 's' || b[1] == 'S') &&
          (b[2] == 'h' || b[2] == 'H'))) return 0;
    if (strcmp(cwd, "~") == 0) return 1;
    if (cwd[0] == '~' && cwd[1] == '/') return 1;
    return 0;
}
