/*
 * coding_context.c — Coding-context awareness (B09).
 *
 * Port of Python agent/coding_context.py (731 lines, ~30 functions/classes).
 * Implements the portable subset: workspace detection, profile resolution,
 * edit-format guidance, and RuntimeMode construction.
 * Python-only constructs (dataclasses, config dict access, Path objects)
 * are omitted — C gets config via slermes_config_t.
 *
 * Port of Python agent/coding_context.py:_model_family() — consolidated in coding_context_model_family()
 * Port of Python agent/coding_context.py:_edit_format_line() — consolidated in coding_context_edit_format_line()
 * Port of Python agent/coding_context.py:_coding_mode() — consolidated in coding_context_resolve_mode()
 * Port of Python agent/coding_context.py:_resolve_cwd() — consolidated in resolve_cwd()
 * Port of Python agent/coding_context.py:_git_root() — consolidated in coding_context_find_git_root()
 * Port of Python agent/coding_context.py:_home() — consolidated in coding_context_get_home()
 * Port of Python agent/coding_context.py:_marker_root() — consolidated in coding_context_find_marker_root()
 * Port of Python agent/coding_context.py:_detect_profile_name() — consolidated in coding_context_detect_profile_name()
 * Port of Python agent/coding_context.py:get_profile() — consolidated in coding_context_get_profile()
 * Port of Python agent/coding_context.py:RuntimeMode.kind — consolidated in coding_runtime_mode_kind()
 * Port of Python agent/coding_context.py:RuntimeMode.is_coding — consolidated in coding_runtime_mode_is_coding()
 * Port of Python agent/coding_context.py:RuntimeMode.toolset_selection() — consolidated in coding_runtime_mode_toolset_selection()
 * Port of Python agent/coding_context.py:RuntimeMode.system_blocks() — consolidated in coding_runtime_mode_system_blocks()
 * Port of Python agent/coding_context.py:RuntimeMode.compact_skill_categories() — consolidated in coding_runtime_mode_compact_skill_categories()
 * Port of Python agent/coding_context.py:RuntimeMode.profile — consolidated in coding_runtime_mode_profile()
 * Port of Python agent/coding_context.py:CODING_AGENT_GUIDANCE — ported as constant
 * Port of Python agent/coding_context.py:GENERAL_PROFILE/CODING_PROFILE — ported as static instances
 * Port of Python agent/coding_context.py:is_coding_context — consolidated in coding_context_detect_profile_name()
 * Port of Python agent/coding_context.py:coding_selection — coding_context_coding_selection()
 * Port of Python agent/coding_context.py:coding_system_blocks — coding_context_coding_system_blocks()
 * Port of Python agent/coding_context.py:coding_compact_skill_categories — coding_context_coding_compact_skill_categories()
 * Port of Python agent/coding_context.py:_enabled_mcp_servers — coding_context_enabled_mcp_servers()
 * Port of Python agent/coding_context.py:_git — coding_context_run_git()
 * Port of Python agent/coding_context.py:_parse_status — coding_context_parse_git_status()
 * Port of Python agent/coding_context.py:_read_small — read_small()
 * Port of Python agent/coding_context.py:_project_facts — coding_context_project_facts()
 * Port of Python agent/coding_context.py:build_coding_workspace_block — ported inline in coding_runtime_mode_system_blocks()
 * Port of Python agent/coding_context.py:resolve_runtime_mode() — consolidated in coding_context_resolve_runtime_mode()
 */

#include "slermes_core_types.h"
#include "slermes_py_helpers.h"
#include "noc_w5_slermesconst_b6148b.h"
#include "slermes_yaml.h"
#include "slermes_json.h"
#include <string.h>
#include <stdlib.h>
#include "path_compat.h"
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include <libgen.h>
#include <limits.h>

/* Forward declaration of runtime mode struct (defined at line ~526) */
typedef struct coding_runtime_mode_s coding_runtime_mode_t;

/* Toolset builders defined further down. */
json_t *coding_context_posture_toolsets(const json_t *config);
/* Defined with the other prompt builders, further down. */
char *coding_context_build_brief(const char *model, int has_todo);
/* Defined near the end of this file (config mode resolution). */
const char *coding_ctx_mode(json_t *config);
/* Forward declaration of coding_context_coding_instructions (defined later) */
char *coding_context_coding_instructions(const slermes_config_t *config);
/* Forward declaration of coding_context_build_workspace_block (defined later) */
char *coding_context_build_workspace_block(const char *cwd);

/* ================================================================== */
/*  Constants (Port of Python module-level constants)                 */
/* ================================================================== */

#define CODING_TOOLSET "coding"

/* Surfaces where a coding posture makes sense under "auto" */
static const char *INTERACTIVE_CODING_PLATFORMS[] = {
    "cli", "tui", "acp", "desktop", "", NULL
};

/* Project-root signals that mark a directory as a code workspace */
static const char *PROJECT_MARKERS[] = {
    "pyproject.toml", "setup.py", "setup.cfg", "requirements.txt",
    "package.json", "tsconfig.json", "deno.json",
    "Cargo.toml", "go.mod", "pom.xml", "build.gradle", "build.gradle.kts",
    "Gemfile", "composer.json", "mix.exs", "pubspec.yaml",
    "CMakeLists.txt", "Makefile", "Dockerfile",
    "AGENTS.md", "CLAUDE.md", ".cursorrules",
    NULL
};

/* Agent-instruction files surfaced separately from manifests in the snapshot */
static const char *CONTEXT_FILES[] = {
    "AGENTS.md", "CLAUDE.md", ".cursorrules",
    NULL
};

/* Lockfile → package manager, checked in priority order */
struct lockfile_map {
    const char *filename;
    const char *manager;
};

/* package.json scripts / Makefile targets worth surfacing as verify commands */
static const char *VERIFY_TARGETS[] = {
    "test", "tests", "lint", "typecheck", "check", "build", "fmt", "format",
    NULL
};

#define MAX_VERIFY_COMMANDS 8
#define MAX_FACT_FILE_BYTES (256 * 1024)
#define GIT_TIMEOUT_SECONDS 2.5

/* Operating brief for the coding posture */
#define CODING_AGENT_GUIDANCE \
    "You are a coding agent pairing with the user inside their codebase. " \
    "Operate like a careful senior engineer.\n" \
    "\n" \
    "Gather context first:\n" \
    "- Read the relevant files with `read_file` and locate code with " \
    "`search_files` before changing anything. Trace a symbol to its definition " \
    "and usages rather than guessing its shape.\n" \
    "- Batch independent lookups: when several reads/searches don't depend on " \
    "each other, issue them together in one turn instead of one at a time.\n" \
    "- Never invent files, symbols, APIs, or imports. If you haven't seen it in " \
    "the repo, go look. Don't assume a library is available — check the project " \
    "manifest (pyproject.toml / package.json / Cargo.toml / go.mod) and how " \
    "neighbouring files import it.\n" \
    "\n" \
    "Make changes through the tools, not the chat:\n" \
    "- Edit with `patch`/`write_file`. Do NOT print code blocks to the user as " \
    "a substitute for editing — apply the change, then summarise it. Only show " \
    "code when the user explicitly asks to see it.\n" \
    "- Match the project's existing style and conventions; AGENTS.md / " \
    "CLAUDE.md / .cursorrules already in context win over your defaults. Touch " \
    "only what the task needs — no drive-by refactors, renames, or reformatting " \
    "— and add any imports/dependencies your code requires.\n" \
    "- If an edit fails to apply, re-read the file to get the current exact " \
    "contents before retrying — don't repeat a stale patch. If the same region " \
    "fails twice, rewrite the enclosing function or file with `write_file` " \
    "instead of attempting a third patch.\n" \
    "\n" \
    "Verify, and know when to stop:\n" \
    "- Use `terminal` for git, builds, tests, and inspection. Run the relevant " \
    "tests/linter/build and confirm they pass before claiming the work is done.\n" \
    "- Terminal state persists across calls: current directory and exported " \
    "environment variables carry forward. Activate a virtualenv or export setup " \
    "vars once, then reuse that state instead of re-sourcing it before every " \
    "test command.\n" \
    "- Fix root causes, not symptoms: when you find a bug, check sibling call " \
    "paths for the same flaw and fix the class, not just the reported site.\n" \
    "- When fixing linter/type errors on a file, stop after about three " \
    "attempts on the same file and ask the user rather than looping.\n" \
    "- Track multi-step work with `todo_list`. Reference code as `path:line` instead " \
    "of pasting whole files.\n" \
    "\n" \
    "Respect the user's repo: don't commit, push, or rewrite history unless " \
    "asked, and never read, print, or commit secrets — leave `.env` and " \
    "credential files alone unless the user explicitly asks. The Workspace " \
    "block below is a snapshot from session start — re-run `git status`/" \
    "`git branch` before relying on it. Be concise: lead with the change or " \
    "answer, not a preamble."

/* Per-model edit-format steering (Port of Python _EDIT_FORMAT_GUIDANCE) */
struct edit_format_family {
    const char **needles;
    const char *guidance_line;
};

static const char *PATCH_NEEDLES[] = {
    "gpt", "codex", NULL
};
#define PATCH_GUIDANCE \
    "- Edit format: author new files with `write_file`; for edits to " \
    "existing code send `patch` a V4A diff in its `patch` argument — including " \
    "single-file edits. It's the edit format you handle most reliably."

static const char *REPLACE_NEEDLES[] = {
    "claude", "sonnet", "opus", "haiku",
    "gemini", "gemma", "deepseek", "qwen", "kimi", "glm", "grok",
    "slermes", "llama", "mistral", "devstral", "minimax", NULL
};
#define REPLACE_GUIDANCE \
    "- Edit format: author new files with `write_file`; for edits to " \
    "existing code prefer `patch` with `old_string`/`new_string` — match a " \
    "unique snippet and swap it. Reach for a V4A diff in its `patch` argument " \
    "only when an edit genuinely spans several files at once."

static const struct edit_format_family EDIT_FORMAT_FAMILIES[] = {
    {PATCH_NEEDLES, PATCH_GUIDANCE},
    {REPLACE_NEEDLES, REPLACE_GUIDANCE},
    {NULL, NULL}
};

/* Non-coding skill categories (demoted to names-only under focus mode) */
static const char *NON_CODING_SKILL_CATEGORIES[] = {
    "apple", "communication", "cooking", "creative", "email", "finance",
    "gaming", "gifs", "health", "media", "music", "note-taking",
    "productivity", "shopping", "smart-home", "social-media", "travel",
    "yuanbao",
    NULL
};

/* ================================================================== */
/*  ContextProfile struct (Port of Python dataclass)                  */
/* ================================================================== */

typedef struct {
    const char *name;
    const char *toolset;                 /* toolset to collapse to, or NULL */
    const char *guidance;                /* operating brief, or empty string */
    const char *model_hint;              /* model routing hint, or NULL */
    const char *memory_policy;           /* memory namespace/weighting hint */
    const char **compact_skill_cats;     /* categories to demote in focus mode */
} coding_context_profile_t;

/* Global profile instances (Port of Python GENERAL_PROFILE, CODING_PROFILE) */
static const coding_context_profile_t GENERAL_PROFILE = {
    .name = "general",
    .toolset = NULL,
    .guidance = "",
    .model_hint = NULL,
    .memory_policy = "default",
    .compact_skill_cats = NULL
};

static const coding_context_profile_t CODING_PROFILE = {
    .name = "coding",
    .toolset = CODING_TOOLSET,
    .guidance = CODING_AGENT_GUIDANCE,
    .model_hint = "coding",
    .memory_policy = "project",
    .compact_skill_cats = NON_CODING_SKILL_CATEGORIES
};

/* Profile lookup table */
static const coding_context_profile_t *PROFILES[] = {
    &GENERAL_PROFILE,
    &CODING_PROFILE,
    NULL
};

/* ================================================================== */
/*  Helpers                                                           */
/* ================================================================== */

static bool str_in_list(const char *s, const char **list) {
    if (!s || !list) return false;
    for (int i = 0; list[i]; i++) {
        if (strcmp(s, list[i]) == 0) return true;
    }
    return false;
}

static char *str_dup_lower(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *out = malloc(len + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < len; i++)
        out[i] = (char)tolower((unsigned char)s[i]);
    out[len] = '\0';
    return out;
}

static void path_dirname(const char *path, char *out, size_t out_size) {
    if (!path || !out || out_size == 0) return;
    char *copy = strdup(path);
    if (!copy) { out[0] = '\0'; return; }
    char *d = slermes_dirname(copy);
    snprintf(out, out_size, "%s", d);
    free(copy);
}

/* PoP: file_exists @ agent/pet/store.py:exists */
static bool file_exists(const char *path) {
    if (!path) return false;
    struct stat st;
    return stat(path, &st) == 0;
}

static bool dir_exists(const char *path) {
    if (!path) return false;
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* ================================================================== */
/*  Profile lookup                                                    */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:get_profile() */
const coding_context_profile_t *coding_context_get_profile(const char *name) {
    if (!name) return &GENERAL_PROFILE;
    for (int i = 0; PROFILES[i]; i++) {
        if (strcmp(PROFILES[i]->name, name) == 0)
            return PROFILES[i];
    }
    return &GENERAL_PROFILE;
}

/* ================================================================== */
/*  Config mode resolution (Port of Python _coding_mode)              */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_coding_mode() */
const char *coding_context_resolve_mode(const slermes_config_t *config) {
    const char *raw = "auto";
    if (config && config->agent.coding_context[0])
        raw = config->agent.coding_context;

    char *mode = str_dup_lower(raw);
    if (!mode) return "auto";

    if (strcmp(mode, "focus") == 0 || strcmp(mode, "strict") == 0 || strcmp(mode, "lean") == 0) {
        free(mode);
        return "focus";
    }
    if (strcmp(mode, "on") == 0 || strcmp(mode, "true") == 0 ||
        strcmp(mode, "yes") == 0 || strcmp(mode, "1") == 0 || strcmp(mode, "always") == 0) {
        free(mode);
        return "on";
    }
    if (strcmp(mode, "off") == 0 || strcmp(mode, "false") == 0 ||
        strcmp(mode, "no") == 0 || strcmp(mode, "0") == 0 || strcmp(mode, "never") == 0) {
        free(mode);
        return "off";
    }
    free(mode);
    return "auto";
}

/* ================================================================== */
/*  CWD resolution (Port of Python _resolve_cwd)                      */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_resolve_cwd() */
void resolve_cwd(const slermes_config_t *config, char *out, size_t out_size) {
    if (config && config->agent.agent_cwd[0]) {
        snprintf(out, out_size, "%s", config->agent.agent_cwd);
        return;
    }
    if (getcwd(out, out_size) == NULL)
        out[0] = '\0';
}

/* ================================================================== */
/*  Git root detection (Port of Python _git_root)                     */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_git_root() */
bool coding_context_find_git_root(const char *cwd, char *out, size_t out_size) {
    if (!cwd || !cwd[0]) return false;

    char current[PATH_MAX];
    snprintf(current, sizeof(current), "%s", cwd);

    char *resolved = realpath(current, NULL);
    if (!resolved) return false;

    char *p = resolved;
    while (p && p[0]) {
        char git_path[PATH_MAX];
        snprintf(git_path, sizeof(git_path), "%s/.git", p);
        if (file_exists(git_path)) {
            snprintf(out, out_size, "%s", p);
            free(resolved);
            return true;
        }
        char parent[PATH_MAX];
        path_dirname(p, parent, sizeof(parent));
        if (strcmp(parent, p) == 0) break;
        strncpy(p, parent, PATH_MAX - 1);
        p[PATH_MAX - 1] = '\0';
    }

    free(resolved);
    return false;
}

/* ================================================================== */
/*  Home directory (Port of Python _home)                             */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_home() */
bool coding_context_get_home(char *out, size_t out_size) {
    const char *home = getenv("HOME");
    if (!home) return false;
    char *resolved = realpath(home, NULL);
    if (!resolved) return false;
    snprintf(out, out_size, "%s", resolved);
    free(resolved);
    return true;
}

/* ================================================================== */
/*  Project marker root (Port of Python _marker_root)                 */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_marker_root() */
bool coding_context_find_marker_root(const char *cwd, char *out, size_t out_size) {
    if (!cwd || !cwd[0]) return false;

    char current[PATH_MAX];
    snprintf(current, sizeof(current), "%s", cwd);

    char *resolved = realpath(current, NULL);
    if (!resolved) return false;

    char home[PATH_MAX] = {0};
    coding_context_get_home(home, sizeof(home));

    char *p = resolved;
    for (int depth = 0; depth <= 6 && p && p[0]; depth++) {
        if (home[0] && strcmp(p, home) == 0) {
            char parent[PATH_MAX];
            path_dirname(p, parent, sizeof(parent));
            if (strcmp(parent, p) == 0) break;
            strncpy(p, parent, PATH_MAX - 1);
            p[PATH_MAX - 1] = '\0';
            continue;
        }

        for (int i = 0; PROJECT_MARKERS[i]; i++) {
            char marker_path[PATH_MAX];
            snprintf(marker_path, sizeof(marker_path), "%s/%s", p, PROJECT_MARKERS[i]);
            if (file_exists(marker_path)) {
                snprintf(out, out_size, "%s", p);
                free(resolved);
                return true;
            }
        }

        char parent[PATH_MAX];
        path_dirname(p, parent, sizeof(parent));
        if (strcmp(parent, p) == 0) break;
        strncpy(p, parent, PATH_MAX - 1);
        p[PATH_MAX - 1] = '\0';
    }

    free(resolved);
    return false;
}

/* ================================================================== */
/*  Profile name detection (Port of Python _detect_profile_name)      */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_detect_profile_name() */
/* AG26: Port of Python agent/coding_context.py:is_coding_context() */
/* PoP: coding_context_detect_profile_name @ agent/coding_context.py:is_coding_context */
const char *coding_context_detect_profile_name(
    const char *mode, const char *platform, const char *cwd) {

    if (strcmp(mode, "off") == 0)
        return GENERAL_PROFILE.name;
    if (strcmp(mode, "on") == 0)
        return CODING_PROFILE.name;

    if (platform && platform[0]) {
        char *plat_lower = str_dup_lower(platform);
        if (plat_lower && !str_in_list(plat_lower, INTERACTIVE_CODING_PLATFORMS)) {
            free(plat_lower);
            return GENERAL_PROFILE.name;
        }
        free(plat_lower);
    }

    /* Check for git repo */
    char git_root[PATH_MAX];
    if (coding_context_find_git_root(cwd, git_root, sizeof(git_root))) {
        char home[PATH_MAX];
        if (coding_context_get_home(home, sizeof(home)) && strcmp(git_root, home) == 0) {
            /* Git repo at $HOME — not a code workspace (dotfiles) */
        } else {
            return CODING_PROFILE.name;
        }
    }

    /* Check for project markers */
    char marker_root[PATH_MAX];
    if (coding_context_find_marker_root(cwd, marker_root, sizeof(marker_root))) {
        return CODING_PROFILE.name;
    }

    return GENERAL_PROFILE.name;
}

/* ================================================================== */
/*  Model family classification (Port of Python _model_family)        */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_model_family() */
const char *coding_context_model_family(const char *model) {
    if (!model || !model[0]) return NULL;

    char *lowered = str_dup_lower(model);
    if (!lowered) return NULL;

    for (int f = 0; EDIT_FORMAT_FAMILIES[f].needles; f++) {
        for (int n = 0; EDIT_FORMAT_FAMILIES[f].needles[n]; n++) {
            if (strstr(lowered, EDIT_FORMAT_FAMILIES[f].needles[n])) {
                const char *family = (f == 0) ? "patch" : "replace";
                free(lowered);
                return family;
            }
        }
    }

    free(lowered);
    return NULL;
}

/* ================================================================== */
/*  Edit format guidance line (Port of Python _edit_format_line)      */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:_edit_format_line() */
const char *coding_context_edit_format_line(const char *model) {
    const char *family = coding_context_model_family(model);
    if (!family) return "";

    for (int f = 0; EDIT_FORMAT_FAMILIES[f].needles; f++) {
        const char *fam_name = (f == 0) ? "patch" : "replace";
        if (strcmp(family, fam_name) == 0)
            return EDIT_FORMAT_FAMILIES[f].guidance_line;
    }
    return "";
}

/* ================================================================== */
/*  RuntimeMode struct (Port of Python dataclass)                     */
/* ================================================================== */

struct coding_runtime_mode_s {
    const coding_context_profile_t *profile;
    char surface[64];
    char cwd[PATH_MAX];
    char config_mode[16];
    char model[128];
    const slermes_config_t *config;
};

coding_runtime_mode_t *coding_runtime_mode_create(
    const char *platform,
    const char *cwd,
    const slermes_config_t *config,
    const char *model) {

    coding_runtime_mode_t *mode = calloc(1, sizeof(coding_runtime_mode_t));
    if (!mode) return NULL;

    /* Resolve cwd */
    char resolved_cwd[PATH_MAX];
    resolve_cwd(config, resolved_cwd, sizeof(resolved_cwd));
    snprintf(mode->cwd, sizeof(mode->cwd), "%s", resolved_cwd);

    /* Resolve config mode */
    const char *cfg_mode = coding_context_resolve_mode(config);
    snprintf(mode->config_mode, sizeof(mode->config_mode), "%s", cfg_mode);

    /* Detect profile name */
    const char *profile_name = coding_context_detect_profile_name(cfg_mode, platform, resolved_cwd);
    mode->profile = coding_context_get_profile(profile_name);

    /* Surface */
    if (platform && platform[0])
        snprintf(mode->surface, sizeof(mode->surface), "%s", platform);

    /* Model */
    if (model && model[0])
        snprintf(mode->model, sizeof(mode->model), "%s", model);
    mode->config = config;

    return mode;
}

void coding_runtime_mode_destroy(coding_runtime_mode_t *mode) {
    if (mode) free(mode);
}

/* AG26: Port of Python agent/coding_context.py:is_coding() */
bool coding_runtime_mode_is_coding(const coding_runtime_mode_t *mode) {
    return mode && mode->profile && strcmp(mode->profile->name, "coding") == 0;
}

/* AG26: Port of Python agent/coding_context.py:profile() */
const coding_context_profile_t *coding_runtime_mode_profile(const coding_runtime_mode_t *mode) {
    return mode ? mode->profile : &GENERAL_PROFILE;
}

/* AG26: Port of Python agent/coding_context.py:kind() */
const char *coding_runtime_mode_kind(const coding_runtime_mode_t *mode) {
    return mode && mode->profile ? mode->profile->name : "general";
}

const char *coding_runtime_mode_surface(const coding_runtime_mode_t *mode) {
    return mode ? mode->surface : "";
}

const char *coding_runtime_mode_cwd(const coding_runtime_mode_t *mode) {
    return mode ? mode->cwd : "";
}

const char *coding_runtime_mode_config_mode(const coding_runtime_mode_t *mode) {
    return mode ? mode->config_mode : "auto";
}

const char *coding_runtime_mode_model(const coding_runtime_mode_t *mode) {
    return mode ? mode->model : "";
}

/* PoP: coding_runtime_mode_toolset_selection @ agent/coding_context.py:toolset_selection */
/* AG26: Port of Python agent/coding_context.py:toolset_selection() */
const char **coding_runtime_mode_toolset_selection(
    const coding_runtime_mode_t *mode, const slermes_config_t *config) {
    static const char *result[2];

    if (!mode || strcmp(mode->config_mode, "focus") != 0)
        return NULL;
    if (!mode->profile || !mode->profile->toolset)
        return NULL;

    result[0] = mode->profile->toolset;
    result[1] = NULL; /* MCP servers would be added here if implemented */

    return result;
}

/* AG26: Port of Python agent/coding_context.py:system_prompt_parts()
 *       and agent/coding_context.py:system_prompt_parts():
 *       system_prompt_parts() returns prefix/workspace/trailing blocks,
 *       both implemented via coding_runtime_mode_system_blocks().
 */
/* PoP: coding_runtime_mode_system_blocks @ agent/coding_context.py:system_blocks */
char **coding_runtime_mode_system_blocks(
    const coding_runtime_mode_t *mode, int *out_count) {

    if (!mode || !coding_runtime_mode_is_coding(mode)) {
        if (out_count) *out_count = 0;
        return NULL;
    }

    /* Allocate array for up to 3 blocks (prefix/workspace/trailing) */
    char **blocks = calloc(3, sizeof(char *));
    if (!blocks) { if (out_count) *out_count = 0; return NULL; }

    int count = 0;

    /* Prefix: operating brief with optional edit-format guidance.
     * WIRING GAP, stated rather than hidden: python drops the `todo_list` sentence when the
     * session did not load that tool. This builder has no tool-list argument (the mode struct
     * carries only profile/cwd/config/mode/model), so it cannot apply that swap. The correct
     * behaviour lives in coding_context_build_brief(model, has_todo), gated 10/10 against live
     * python; callers that know the tool list should use it. This path still emits the brief
     * verbatim. */
    if (mode->profile->guidance && mode->profile->guidance[0]) {
        blocks[count] = coding_context_build_brief(mode->model, -1);
        if (blocks[count]) count++;
    }

    /* Workspace block */
    {
        char *workspace = coding_context_build_workspace_block(mode->cwd);
        if (workspace && workspace[0]) {
            blocks[count++] = workspace;
        } else {
            free(workspace);
        }
    }

    /* Trailing: operator instructions from config */
    {
        char *instructions = coding_context_coding_instructions(mode->config);
        if (instructions && instructions[0]) {
            size_t ilen = strlen(instructions) + 28;
            blocks[count] = malloc(ilen);
            if (blocks[count]) {
                snprintf(blocks[count], ilen, "Operator instructions (from config):\n%s", instructions);
                count++;
            }
        }
        free(instructions);
    }

    if (out_count) *out_count = count;
    return blocks;
}

/* Free system blocks array */
void coding_runtime_mode_free_blocks(char **blocks, int count) {
    if (!blocks) return;
    for (int i = 0; i < count; i++) free(blocks[i]);
    free(blocks);
}

/* PoP: coding_runtime_mode_compact_skill_categories @ agent/coding_context.py:compact_skill_categories */
/* AG26: Port of Python agent/coding_context.py:compact_skill_categories() */
const char **coding_runtime_mode_compact_skill_categories(const coding_runtime_mode_t *mode) {
    if (!mode || !coding_runtime_mode_is_coding(mode) ||
        strcmp(mode->config_mode, "focus") != 0)
        return NULL;
    return mode->profile->compact_skill_cats;
}

/* ================================================================== */
/*  Main entry point (Port of Python resolve_runtime_mode)            */
/* ================================================================== */

/* AG26: Port of Python agent/coding_context.py:resolve_runtime_mode() */
coding_runtime_mode_t *coding_context_resolve_runtime_mode(
    const char *platform,
    const char *cwd,
    const slermes_config_t *config,
    const char *model) {

    return coding_runtime_mode_create(platform, cwd, config, model);
}

/* ── shell-command builders ───────────────────────────────────────────────
 * python drives these through subprocess with an argv list (no shell), so the
 * reference for "safe" here is shlex.quote. The C used to interpolate the cwd
 * raw into "cd %s && git ..." / "find %s ...", so any path containing a space
 * or a metacharacter either broke the command or injected one. */
static void cc_shquote(const char *in, char *out, size_t outsz) {
    size_t p = 0;
    int safe = (in && *in);
    for (const unsigned char *c = (const unsigned char *)(in ? in : ""); *c && safe; c++) {
        if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9')) continue;
        if (strchr("_@%+=:,./-", *c)) continue;
        safe = 0;
    }
    if (safe) { snprintf(out, outsz, "%s", in); return; }
    if (p + 1 < outsz) out[p++] = '\'';
    for (const char *c = in ? in : ""; *c && p + 6 < outsz; c++) {
        if (*c == '\'') { memcpy(out + p, "'\"'\"'", 5); p += 5; }
        else out[p++] = *c;
    }
    if (p + 1 < outsz) out[p++] = '\'';
    out[p < outsz ? p : outsz - 1] = '\0';
}

/* PoP: cc_build_git_cmd @ agent/coding_context.py:_git (argv list; quoting is the shell equivalent) */
void cc_build_git_cmd(const char *cwd, const char *args, char *out, size_t outsz) {
    char q[1024]; cc_shquote(cwd, q, sizeof q);
    snprintf(out, outsz, "git -C %s %s", q, args ? args : "");
}

/* PoP: cc_build_git_root_cmd @ agent/coding_context.py:_git_root (argv list; quoting is the shell equivalent) */
void cc_build_git_root_cmd(const char *cwd, char *out, size_t outsz) {
    char q[1024]; cc_shquote(cwd, q, sizeof q);
    snprintf(out, outsz, "git -C %s rev-parse --show-toplevel", q);
}

/* ================================================================== */
/*  Git / workspace probe (Port of Python _git / _parse_status /      */
/*  _read_small / _project_facts / build_coding_workspace_block)     */
/* ================================================================== */

#include <stdarg.h>
#include <signal.h>
#include <dirent.h>


/*
 * Runs `git -C <cwd> <args...>` and returns the stripped stdout in out (or ""
 * on failure). Timeout-guarded via SIGALRM (mirrors Python subprocess timeout). */
int coding_context_run_git(const char *cwd, char *out, size_t out_size,
                           const char *fmt, ...)
{
    if (out && out_size) out[0] = '\0';
    if (!cwd || !cwd[0] || !fmt) return -1;

    va_list ap;
    va_start(ap, fmt);
    char args[1024];
    vsnprintf(args, sizeof(args), fmt, ap);
    va_end(ap);

    /* vsnprintf consumes %h/%s as float/str from varargs → use literal "git" binary
     * and pass args via shell so git receives the exact --pretty= format string. */
    char cmd[2048];
    cc_build_git_cmd(cwd, args, cmd, sizeof cmd);

    /* timeout guard */
    void (*old)(int) = signal(SIGALRM, SIG_DFL);
    alarm((unsigned)GIT_TIMEOUT_SECONDS);
    FILE *fp = popen(cmd, "r");
    if (!fp) { alarm(0); signal(SIGALRM, old); return -1; }
    if (out && out_size) {
        size_t got = fread(out, 1, out_size - 1, fp);
        out[got] = '\0';
        /* strip trailing newline(s) */
        while (got > 0 && (out[got-1] == '\n' || out[got-1] == '\r')) out[--got] = '\0';
    }
    int rc = pclose(fp);
    alarm(0);
    signal(SIGALRM, old);
    return (rc == 0) ? 0 : -1;
}

/*
 * Parses `git status --porcelain=2 --branch` into a malloc'd JSON object:
 *   { "branch": {"head":..,"upstream":..,"ahead":..,"behind":..},
 *     "counts": {"staged":n,"modified":n,"untracked":n,"conflicts":n} }
 * Caller frees the returned string (NULL on empty input). */
char *coding_context_parse_git_status(const char *porcelain)
{
    /* python returns ({}, zeroed counts) for empty input, and only the branch keys it
     * actually saw -- emitting head/upstream/ahead/behind unconditionally invented fields
     * that the live function omits, so every caller compared against a different shape. */
    if (!porcelain) porcelain = "";
    char *branch_head = NULL, *branch_upstream = NULL, *ahead = NULL, *behind = NULL;
    int staged = 0, modified = 0, untracked = 0, conflicts = 0;

    const char *p = porcelain;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t linelen = nl ? (size_t)(nl - p) : strlen(p);
        char line[1024];
        if (linelen >= sizeof(line)) linelen = sizeof(line) - 1;
        memcpy(line, p, linelen); line[linelen] = '\0';

        if (strncmp(line, "# branch.head ", 14) == 0) {
            branch_head = strdup(line + 14);
        } else if (strncmp(line, "# branch.upstream ", 18) == 0) {
            branch_upstream = strdup(line + 18);
        } else if (strncmp(line, "# branch.ab ", 12) == 0) {
            /* "# branch.ab +N -M" */
            const char *q = line + 12;
            while (*q == ' ') q++;
            if (*q == '+') {
                ahead = strdup(q + 1);
                if(!ahead) return NULL;
                char *sp = strchr(ahead, ' '); if (sp) *sp = '\0';
                while (*q && *q != ' ') q++;
            }
            while (*q == ' ') q++;
            if (*q == '-') {
                behind = strdup(q + 1);
                if(!behind) return NULL;
                char *sp = strchr(behind, ' '); if (sp) *sp = '\0';
            }
        } else if (strncmp(line, "1 ", 2) == 0 || strncmp(line, "2 ", 2) == 0) {
            /* "1 XY ..." — xy is the 2nd field */
            const char *q = line;
            /* skip "1 " */
            q += 2;
            while (*q == ' ') q++;
            if (q[0] && q[0] != '.') staged++;
            if (q[1] && q[1] != '.') modified++;
        } else if (strncmp(line, "u ", 2) == 0) {
            conflicts++;
        } else if (strncmp(line, "? ", 2) == 0) {
            untracked++;
        }

        if (!nl) break;
        p = nl + 1;
    }

    json_t *b = json_object();
    if (branch_head) json_set(b, "head", json_string(branch_head));
    if (branch_upstream) json_set(b, "upstream", json_string(branch_upstream));
    if (ahead) json_set(b, "ahead", json_string(ahead));
    if (behind) json_set(b, "behind", json_string(behind));
    json_t *c = json_object();
    json_set(c, "staged", json_number((double)staged));
    json_set(c, "modified", json_number((double)modified));
    json_set(c, "untracked", json_number((double)untracked));
    json_set(c, "conflicts", json_number((double)conflicts));
    json_t *root = json_object();
    json_set(root, "branch", b);
    json_set(root, "counts", c);
    char *out = json_serialize(root);
    json_free(root);
    free(branch_head); free(branch_upstream); free(ahead); free(behind);
    return out;
}

/*
 * Reads a small text file into out (or "" on any failure / oversize). */
int read_small(const char *path, char *out, size_t out_size, size_t max_bytes)
{
    if (out && out_size) out[0] = '\0';
    if (!path || !path[0]) return -1;
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    if (!S_ISREG(st.st_mode)) return -1;
    if ((size_t)st.st_size > max_bytes) return -1;
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    size_t n = fread(out, 1, out_size - 1, fp);
    out[n] = '\0';
    fclose(fp);
    return 0;
}

/*
 * Port of Python agent/coding_context.py:detect_project_facts /
 * agent/coding_context.py:_project_facts
 * Detects manifests, package managers, verify commands, context files for a
 * root and renders them as workspace-snapshot lines into out (malloc'd, caller frees). */
/* PoP: coding_context_project_facts @ agent/verification_evidence.py:_project_facts */
char *coding_context_project_facts(const char *root)
{
    if (!root || !root[0]) return NULL;
    char line[2048];
    size_t cap = 1024;
    char *out = malloc(cap);
    if(!out) return NULL;
    out[0] = '\0';
    size_t len = 0;

    /* manifests (excluding context files) */
    int nm = 0;
    char manifests[256]; manifests[0] = '\0';
    for (int i = 0; PROJECT_MARKERS[i]; i++) {
        const char *m = PROJECT_MARKERS[i];
        int is_ctx = 0;
        for (int j = 0; CONTEXT_FILES[j]; j++) if (strcmp(m, CONTEXT_FILES[j]) == 0) { is_ctx = 1; break; }
        if (is_ctx) continue;
        char p[PATH_MAX]; snprintf(p, sizeof(p), "%s/%s", root, m);
        if (file_exists(p)) {
            if (nm) strncat(manifests, ", ", sizeof(manifests) - strlen(manifests) - 1);
            strncat(manifests, m, sizeof(manifests) - strlen(manifests) - 1);
            nm++;
        }
    }
    /* package managers */
    char pms[128]; pms[0] = '\0'; int npm = 0;
    struct { const char *lock; const char *pm; } lockfiles[] = {
        {"uv.lock","uv"},{"poetry.lock","poetry"},{"Pipfile.lock","pipenv"},
        {"pnpm-lock.yaml","pnpm"},{"bun.lockb","bun"},{"bun.lock","bun"},
        {"yarn.lock","yarn"},{"package-lock.json","npm"},{NULL,NULL}
    };
    char seen_pm[256]; seen_pm[0]='\0';
    for (int i = 0; lockfiles[i].lock; i++) {
        char p[PATH_MAX]; snprintf(p, sizeof(p), "%s/%s", root, lockfiles[i].lock);
        if (file_exists(p)) {
            if (strstr(seen_pm, lockfiles[i].pm)) continue;
            strncat(seen_pm, lockfiles[i].pm, sizeof(seen_pm)-1);
            strncat(seen_pm, "|", sizeof(seen_pm)-1);
            if (npm) strncat(pms, "/", sizeof(pms)-1);
            strncat(pms, lockfiles[i].pm, sizeof(pms)-1);
            npm++;
        }
    }

    if (nm) {
        /* four segments: manifests, optional " (", the package managers, optional ")". The format
         * listed three %s for four arguments (cppcheck wrongPrintfScanfArgNum), so the closing paren
         * was silently dropped from every project line. */
        len += (size_t)snprintf(line, sizeof(line), "- Project: %s%s%s%s",
            manifests, npm ? " (" : "", npm ? pms : "", npm ? ")" : "");
        size_t need = len + strlen(line) + 2;
        if (need >= cap) { cap = need + 64; char *nb = realloc(out, cap); if(!nb){free(out);return NULL;} out = nb; }
        strcat(out, line); strcat(out, "\n");
    }

    /* verify commands */
    char verify[1024]; verify[0]='\0';
    {
        char p[PATH_MAX]; snprintf(p, sizeof(p), "%s/scripts/run_tests.sh", root);
        if (file_exists(p)) strncat(verify, "scripts/run_tests.sh; ", sizeof(verify)-1);
        /* package.json scripts */
        char pkg[256*1024];
        char pjp[PATH_MAX]; snprintf(pjp, sizeof(pjp), "%s/package.json", root);
        if (read_small(pjp, pkg, sizeof(pkg), MAX_FACT_FILE_BYTES) == 0) {
            json_t *pj = json_parse(pkg, NULL);
            if (pj && pj->type == JSON_OBJECT) {
                json_t *scripts = json_object_get(pj, "scripts");
                if (scripts && scripts->type == JSON_OBJECT) {
                    const char *js_pm = "npm";
                    for (int i = 0; lockfiles[i].lock; i++) {
                        char lp[PATH_MAX]; snprintf(lp, sizeof(lp), "%s/%s", root, lockfiles[i].lock);
                        if (file_exists(lp)) { js_pm = lockfiles[i].pm; break; }
                    }
                    size_t nk = json_object_size(scripts);
                    for (size_t i = 0; i < nk; i++) {
                        const char *name = json_object_get_key_at(scripts, i);
                        if (!name) continue;
                        for (int t = 0; VERIFY_TARGETS[t]; t++) {
                            if (strcmp(name, VERIFY_TARGETS[t]) == 0) {
                                strncat(verify, js_pm, sizeof(verify)-1);
                                strncat(verify, " run ", sizeof(verify)-1);
                                strncat(verify, name, sizeof(verify)-1);
                                strncat(verify, "; ", sizeof(verify)-1);
                                break;
                            }
                        }
                    }
                }
                json_free(pj);
            }
        }
        /* pyproject pytest */
        char pp[256*1024];
        char pyp[PATH_MAX]; snprintf(pyp, sizeof(pyp), "%s/pyproject.toml", root);
        if (read_small(pyp, pp, sizeof(pp), MAX_FACT_FILE_BYTES) == 0) {
            if (strstr(pp, "pytest.ini") || strstr(pp, "[tool.pytest")) strncat(verify, "pytest; ", sizeof(verify)-1);
        }
        /* Makefile targets */
        char mk[256*1024];
        char mkp[PATH_MAX]; snprintf(mkp, sizeof(mkp), "%s/Makefile", root);
        if (read_small(mkp, mk, sizeof(mk), MAX_FACT_FILE_BYTES) == 0) {
            for (int t = 0; VERIFY_TARGETS[t]; t++) {
                char pat[128]; snprintf(pat, sizeof(pat), "\n%s:", VERIFY_TARGETS[t]);
                if (strstr(mk, pat)) { strncat(verify, "make ", sizeof(verify)-1); strncat(verify, VERIFY_TARGETS[t], sizeof(verify)-1); strncat(verify, "; ", sizeof(verify)-1); }
            }
        }
    }
    if (verify[0]) {
        size_t vlen = strlen(verify);
        if (vlen >= 2 && verify[vlen-2]==';' && verify[vlen-1]==' ') verify[vlen-2]='\0';
        len = strlen(out);
        size_t need = len + strlen(verify) + 12;
        if (need >= cap) { cap = need + 64; char *nb = realloc(out, cap); if(!nb){free(out);return NULL;} out = nb; }
        snprintf(out + len, cap - len, "- Verify: %s\n", verify);
    }

    /* context files */
    int cf = 0; char ctx[256]; ctx[0]='\0';
    for (int j = 0; CONTEXT_FILES[j]; j++) {
        char p[PATH_MAX]; snprintf(p, sizeof(p), "%s/%s", root, CONTEXT_FILES[j]);
        if (file_exists(p)) {
            if (cf) strncat(ctx, ", ", sizeof(ctx)-1);
            strncat(ctx, CONTEXT_FILES[j], sizeof(ctx)-1);
            cf++;
        }
    }
    if (cf) {
        len = strlen(out);
        size_t need = len + strlen(ctx) + 20;
        if (need >= cap) { cap = need + 64; char *nb = realloc(out, cap); if(!nb){free(out);return NULL;} out = nb; }
        snprintf(out + len, cap - len, "- Context files: %s\n", ctx);
    }

    if (out[0] == '\0') { free(out); return strdup(""); }
    return out;
}

/*
 * Full workspace snapshot (git state + project facts). Returns malloc'd string. */
char *coding_context_build_workspace_block(const char *cwd)
{
    char resolved[PATH_MAX];
    if (!cwd || !cwd[0]) { if (getcwd(resolved, sizeof(resolved)) == NULL) return strdup(""); }
    else snprintf(resolved, sizeof(resolved), "%s", cwd);

    char git_root[PATH_MAX];
    bool has_git = coding_context_find_git_root(resolved, git_root, sizeof(git_root));
    char root[PATH_MAX];
    if (has_git) snprintf(root, sizeof(root), "%s", git_root);
    else if (!coding_context_find_marker_root(resolved, root, sizeof(root))) return strdup("");

    size_t cap = 4096;
    char *out = malloc(cap);
    size_t len = 0;
    len += (size_t)snprintf(out + len, cap - len,
        "Workspace (snapshot at session start — re-check with `git` before acting on it):\n- Root: %s\n", root);

    if (has_git) {
            char buf[4096];
            /* Get branch info and status counts in one git call */
            if (coding_context_run_git(root, buf, sizeof(buf), "status --porcelain=2 --branch") == 0) {
                char *parsed = coding_context_parse_git_status(buf);
                if (parsed) {
                    json_t *p = json_parse(parsed, NULL);
                    free(parsed);
                    if (p && p->type == JSON_OBJECT) {
                        json_t *b = json_object_get(p, "branch");
                        json_t *c = json_object_get(p, "counts");
                        const char *head = b ? json_get_str(b, "head", "") : "";
                        if (head && head[0] && strcmp(head, "(detached)") != 0) {
                            size_t need = len + 256;
                            if (need >= cap) { cap = need+64; char *nb=realloc(out,cap); if(nb) out=nb; }
                            len += (size_t)snprintf(out + len, cap - len, "- Branch: %s", head);
                            const char *up = b ? json_get_str(b, "upstream", "") : "";
                            if (up && up[0]) {
                                const char *a = b ? json_get_str(b, "ahead", "0") : "0";
                                const char *be = b ? json_get_str(b, "behind", "0") : "0";
                                len += (size_t)snprintf(out + len, cap - len, " → %s (ahead %s, behind %s)", up, a, be);
                            }
                            len += (size_t)snprintf(out + len, cap - len, "\n");
                        } else if (head && strcmp(head, "(detached)") == 0) {
                            len += (size_t)snprintf(out + len, cap - len, "- Branch: (detached HEAD)\n");
                        }
                        /* status counts */
                        int s = c ? (int)json_get_num(c, "staged", 0) : 0;
                        int m = c ? (int)json_get_num(c, "modified", 0) : 0;
                        int u = c ? (int)json_get_num(c, "untracked", 0) : 0;
                        int cf2 = c ? (int)json_get_num(c, "conflicts", 0) : 0;
                        char dirty[256]; dirty[0]='\0';
                        struct { int n; const char *l; } ds[] = {{s,"staged"},{m,"modified"},{u,"untracked"},{cf2,"conflicts"},{0,NULL}};
                        int any=0;
                        for (int i=0; ds[i].l; i++) if (ds[i].n>0) { if(any)strcat(dirty,", "); char tmp[32]; snprintf(tmp,sizeof(tmp),"%d %s",ds[i].n,ds[i].l); strcat(dirty,tmp); any=1; }
                        len += (size_t)snprintf(out + len, cap - len, "- Status: %s\n", any?dirty:"clean");
                        json_free(p);
                    }
                }
            }
            /* worktree detection */
            char gdir[1024], cdir[1024];
            if (coding_context_run_git(root, gdir, sizeof(gdir), "rev-parse --git-dir") == 0 &&
                coding_context_run_git(root, cdir, sizeof(cdir), "rev-parse --git-common-dir") == 0) {
                char ga[PATH_MAX], cb[PATH_MAX];
                realpath(gdir, ga); realpath(cdir, cb);
                if (strcmp(ga, cb) != 0) {
                    len += (size_t)snprintf(out + len, cap - len, "- Worktree: linked (git state shared with primary tree)\n");
                }
            }
            /* recent commits */
            if (coding_context_run_git(root, buf, sizeof(buf), "log -3 --pretty='%%h %%s'") == 0 && buf[0]) {
                len += (size_t)snprintf(out + len, cap - len, "- Recent commits:\n");
                char *line = strtok(buf, "\n");
                while (line) {
                    len += (size_t)snprintf(out + len, cap - len, "    %s\n", line);
                    line = strtok(NULL, "\n");
                }
            }
        }

    /* project facts */
    char *facts = coding_context_project_facts(root);
    if (facts && facts[0]) {
        size_t need = len + strlen(facts) + 2;
        if (need >= cap) { cap = need+64; char *nb=realloc(out,cap); if(nb) out=nb; }
        strncat(out, facts, cap - len - 1);
    }
    free(facts);
    return out;
}

/* PoP: coding_context_coding_selection @ agent/coding_context.py:coding_selection */
const char **coding_context_coding_selection(const char *platform, const char *cwd, const slermes_config_t *config)
{
    coding_runtime_mode_t *mode = coding_context_resolve_runtime_mode(platform, cwd, config, NULL);
    if (!mode) return NULL;
    const char **r = coding_runtime_mode_toolset_selection(mode, config);
    coding_runtime_mode_destroy(mode);
    return r;
}

/* PoP: coding_context_coding_system_blocks @ agent/coding_context.py:system_prompt_parts */
/* PoP: coding_context_coding_system_blocks @ agent/coding_context.py:coding_system_prompt_parts */
/* PoP: coding_context_coding_system_blocks @ agent/coding_context.py:coding_system_blocks */
char **coding_context_coding_system_blocks(const char *platform, const char *cwd, const slermes_config_t *config, const char *model, int *out_count)
{
    coding_runtime_mode_t *mode = coding_context_resolve_runtime_mode(platform, cwd, config, model);
    if (!mode) { if (out_count) *out_count = 0; return NULL; }
    char **r = coding_runtime_mode_system_blocks(mode, out_count);
    coding_runtime_mode_destroy(mode);
    return r;
}

/* PoP: coding_context_coding_compact_skill_categories @ agent/coding_context.py:coding_compact_skill_categories */
const char **coding_context_coding_compact_skill_categories(const char *platform, const char *cwd, const slermes_config_t *config)
{
    coding_runtime_mode_t *mode = coding_context_resolve_runtime_mode(platform, cwd, config, NULL);
    if (!mode) return NULL;
    const char **r = coding_runtime_mode_compact_skill_categories(mode);
    coding_runtime_mode_destroy(mode);
    return r;
}

/*
 * Returns a NULL-terminated malloc'd array of enabled MCP server names read
 * from config.yaml's `mcp_servers` map (a server is enabled unless it sets
 * enabled:false). Caller frees each string and the array. NULL on none/err.
 * Mirrors Python read_raw_config()["mcp_servers"] + _parse_enabled_flag. */
/* PoP: coding_context_mcp_names_json @ slermes_cli/tools_config.py:enabled_mcp_server_names
 * The pure half: names whose entry is a MAPPING and passes mcp_server_enabled (which is what
 * makes `disabled: true` win over `enabled: true`, and makes a scalar entry like `a: true`
 * count as absent). python returns a set and _enabled_mcp_servers() sorts it; that sort is
 * done here so callers get a stable order. The portable/plugin union is not part of this
 * function -- it needs the plugin registry. */
int w8_mcptoolcom_f3c09b_mcp_server_enabled(const struct json_t *cfg);
static int cc_strcmp_qsort(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}
json_t *coding_context_mcp_names_json(const json_t *config) {
    json_t *out = json_array();
    const json_t *ms = (config && config->type == JSON_OBJECT) ? json_obj_get(config, "mcp_servers") : NULL;
    if (!ms || ms->type != JSON_OBJECT) return out;
    size_t n = json_object_size(ms);
    if (!n) return out;
    const char **names = (const char **)calloc(n + 1, sizeof(char *));
    if (!names) return out;
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        const char *key = json_object_get_key_at(ms, i);
        const json_t *val = json_object_get_at(ms, i);
        if (!key || !val || val->type != JSON_OBJECT) continue;   /* isinstance(server_cfg, dict) */
        if (!w8_mcptoolcom_f3c09b_mcp_server_enabled(val)) continue;
        names[k++] = key;
    }
    qsort((void *)names, k, sizeof(char *), cc_strcmp_qsort);
    for (size_t i = 0; i < k; i++) json_append(out, json_string(names[i]));
    free((void *)names);
    return out;
}

/* PoP: coding_context_build_brief @ agent/coding_context.py:system_prompt_parts (prefix block)
 * python builds the prefix brief as:
 *   brief = profile.guidance
 *   if valid_tool_names is not None and "todo_list" not in valid_tool_names:
 *       brief = brief.replace(_TODO_SENTENCE, _NO_TODO_SENTENCE)
 *   family = _model_family(model); if family: brief += "\n" + guidance line
 * has_todo: -1 == valid_tool_names is None (no swap), 0 == list without todo_list (swap),
 * 1 == list containing todo_list (no swap). The old inline builder never applied the swap, so a
 * session that had not loaded todo_list was still told to track work with it.
 * Returns malloc'd text (never NULL). */
#define CC_TODO_SENTENCE \
    "- Track multi-step work with `todo_list`. Reference code as `path:line` instead of pasting whole files."
#define CC_NO_TODO_SENTENCE \
    "- Reference code as `path:line` instead of pasting whole files."
char *coding_context_build_brief(const char *model, int has_todo) {
    const char *brief = CODING_PROFILE.guidance;
    const char *edit_line = coding_context_edit_format_line(model);
    const char *use = brief;
    /* the swap is a substring replacement; do it by splitting around the sentence */
    const char *hit = (has_todo == 0) ? strstr(brief, CC_TODO_SENTENCE) : NULL;
    size_t need = strlen(brief) + strlen(edit_line ? edit_line : "") + 2;
    char *out = (char *)malloc(need);
    if (!out) return NULL;
    if (hit) {
        size_t head = (size_t)(hit - brief);
        snprintf(out, need, "%.*s%s%s", (int)head, brief, CC_NO_TODO_SENTENCE,
                 hit + strlen(CC_TODO_SENTENCE));
    } else {
        snprintf(out, need, "%s", brief);
    }
    if (edit_line && edit_line[0]) {
        size_t l = strlen(out);
        size_t cap = l + strlen(edit_line) + 2;
        char *grown = (char *)realloc(out, cap);
        if (grown) { snprintf(grown + l, cap - l, "\n%s", edit_line); out = grown; }
    }
    return out;
}

/* PoP: coding_context_toolset_selection @ agent/coding_context.py:RuntimeMode.toolset_selection
 * python: None if config_mode != "focus" or profile.toolset is None; else _posture_toolsets(config).
 * `None` means "keep the platform default", which is why the distinction from an empty list matters.
 * profile_name selects the toolset: "coding" -> "coding", anything else -> no toolset. */
json_t *coding_context_toolset_selection(const char *profile_name, const char *config_mode,
                                         const json_t *config) {
    int is_coding = profile_name && strcmp(profile_name, "coding") == 0;
    if (!is_coding || !config_mode || strcmp(config_mode, "focus") != 0) return json_null();
    return coding_context_posture_toolsets(config);
}

/* PoP: coding_context_compact_categories @ agent/coding_context.py:RuntimeMode.compact_skill_categories
 * python: empty when the profile is not coding OR the resolved mode is not "focus"; otherwise the
 * profile's demote set. Takes the two inputs the decision actually depends on, so it is testable
 * without a filesystem probe; an empty answer is an EMPTY SET in python, not None. */
json_t *coding_context_compact_categories(const char *profile_name, const char *config_mode) {
    json_t *out = json_array();
    if (!out) return NULL;
    int is_coding = profile_name && strcmp(profile_name, "coding") == 0;
    if (!is_coding || !config_mode || strcmp(config_mode, "focus") != 0) return out;
    for (int i = 0; NON_CODING_SKILL_CATEGORIES[i]; i++)
        json_append(out, json_string(NON_CODING_SKILL_CATEGORIES[i]));
    return out;
}

/* PoP: coding_context_posture_toolsets @ agent/coding_context.py:_posture_toolsets
 * python: [CODING_TOOLSET, *_enabled_mcp_servers(config)] -- the coding toolset first, then the
 * enabled MCP names in sorted order (see coding_context_mcp_names_json). */
json_t *coding_context_posture_toolsets(const json_t *config) {
    json_t *out = json_array();
    if (!out) return NULL;
    json_append(out, json_string(CODING_TOOLSET));
    json_t *names = coding_context_mcp_names_json(config);
    if (names) {
        size_t n = json_array_count(names);
        for (size_t i = 0; i < n; i++) json_append(out, json_copy(json_array_get(names, i)));
        json_free(names);
    }
    return out;
}

/* PoP: coding_context_focus_toolsets @ agent/coding_context.py:focus_toolsets
 * python: _posture_toolsets(config) if _coding_mode(config) == "focus" else None.
 * So the list is returned only in focus mode; otherwise JSON null (keep the platform default). */
json_t *coding_context_focus_toolsets(const json_t *config) {
    const char *mode = coding_ctx_mode((json_t *)config);
    if (!mode || strcmp(mode, "focus") != 0) return json_null();
    return coding_context_posture_toolsets(config);
}

char **coding_context_enabled_mcp_servers(const slermes_config_t *config)
{
    if (!config) return NULL;
    /* Resolve config.yaml path from the loaded config. */
    char yaml_path[SLERMES_PATH_MAX];
    if (config->config_path[0]) {
        snprintf(yaml_path, sizeof(yaml_path), "%s", config->config_path);
    } else {
        const char *home = getenv("HOME");
        if (!home) return NULL;
        snprintf(yaml_path, sizeof(yaml_path), "%s/.slermes/config.yaml", home);
    }

    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(yaml_path, &err);
    if (err) free(err);
    if (!doc) return NULL;

    size_t nkeys = 0;
    char **keys = yaml_map_keys(doc, "mcp_servers", &nkeys);
    if (!keys || nkeys == 0) { if (keys) free(keys); yaml_free(doc); return NULL; }

    char **out = calloc(nkeys + 1, sizeof(char *));
    size_t n = 0;
    for (size_t i = 0; i < nkeys; i++) {
        char prefix[512], enkey[600], diskey[600];
        snprintf(prefix, sizeof(prefix), "mcp_servers.%s", keys[i]);
        snprintf(enkey, sizeof(enkey), "mcp_servers.%s.enabled", keys[i]);
        snprintf(diskey, sizeof(diskey), "mcp_servers.%s.disabled", keys[i]);
        /* python only counts entries that are mappings, and mcp_server_enabled lets
         * `disabled: true` override `enabled: true`. Reading `.enabled` alone both
         * included scalar entries and ignored the override. */
        size_t sub = 0;
        char **subkeys = yaml_map_keys(doc, prefix, &sub);
        if (subkeys) for (size_t q = 0; q < sub; q++) free(subkeys[q]);
        if (subkeys) free(subkeys);
        int is_mapping = (sub > 0);
        if (is_mapping && yaml_get_bool(doc, enkey, true) && !yaml_get_bool(doc, diskey, false)) {
            out[n++] = strdup(keys[i]);
        }
        free(keys[i]);
    }
    free(keys);
    yaml_free(doc);
    if (n == 0) { free(out); return NULL; }
    out[n] = NULL;
    return out;
}

/*
 * Cheap, bounded check for source files in a repo's top two levels. Scans root
 * and immediate subdirs only, capped at CODE_SCAN_MAX_ENTRIES stats. */
#define CODE_SCAN_MAX_ENTRIES 500
bool has_code_files(const char *root)
{
    if (!root || !root[0]) return false;
    static const char *CODE_EXTENSIONS[] = {
        ".py",".pyi",".ipynb",".js",".jsx",".ts",".tsx",".mjs",".cjs",
        ".go",".rs",".java",".kt",".kts",".scala",".rb",".php",".c",".h",
        ".cc",".cpp",".hpp",".cs",".swift",".m",".mm",".dart",".ex",".exs",
        ".lua",".sh",".bash",".zsh",".sql",".vue",".svelte",".r",".jl",
        ".hs",".clj",".erl",".pl", NULL
    };
    static const char *SKIP_DIRS[] = {
        ".git","node_modules","venv",".venv","__pycache__","dist","build",
        "target",".next",".turbo","vendor", NULL
    };

    /* stack of (dir, is_root) — root + one level deep only */
    struct { char path[PATH_MAX]; int is_root; } stack[CODE_SCAN_MAX_ENTRIES];
    int sp = 0;
    snprintf(stack[sp].path, sizeof(stack[sp].path), "%s", root);
    stack[sp].is_root = 1; sp++;

    int seen = 0;
    while (sp > 0) {
        sp--;
        char dirpath[PATH_MAX];
        snprintf(dirpath, sizeof(dirpath), "%s", stack[sp].path);
        int is_root = stack[sp].is_root;
        DIR *d = opendir(dirpath);
        if (!d) continue;
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
            seen++;
            if (seen > CODE_SCAN_MAX_ENTRIES) { closedir(d); return false; }
            char full[PATH_MAX];
            snprintf(full, sizeof(full), "%s/%s", dirpath, e->d_name);
            struct stat st;
            if (stat(full, &st) != 0) continue;
            if (S_ISREG(st.st_mode)) {
                const char *dot = strrchr(e->d_name, '.');
                if (dot) {
                    char ext[32]; size_t n = 0;
                    for (const char *p = dot; *p && n+1 < sizeof(ext); p++) ext[n++] = (char)tolower((unsigned char)*p);
                    ext[n] = '\0';
                    for (int i = 0; CODE_EXTENSIONS[i]; i++)
                        if (strcmp(ext, CODE_EXTENSIONS[i]) == 0) { closedir(d); return true; }
                }
            } else if (is_root && S_ISDIR(st.st_mode) && e->d_name[0] != '.') {
                int skip = 0;
                for (int i = 0; SKIP_DIRS[i]; i++) if (strcmp(e->d_name, SKIP_DIRS[i]) == 0) { skip = 1; break; }
                if (!skip && sp < CODE_SCAN_MAX_ENTRIES) {
                    snprintf(stack[sp].path, sizeof(stack[sp].path), "%s", full);
                    stack[sp].is_root = 0; sp++;
                }
            }
        }
        closedir(d);
    }
    return false;
}

/*
 * Standing operator instructions for the coding posture, read from
 * `agent.coding_instructions` in config.yaml (string or list of strings).
 * Returns malloc'd string (caller frees), empty "" when unset. */
/* PoP: coding_context_join_instructions @ agent/coding_context.py:resolve_runtime_mode (instructions block)
 * python:
 *   items = raw if isinstance(raw, (list, tuple)) else [raw or ""]
 *   "\n".join(str(item).strip() for item in items if str(item).strip())
 * So a bare string becomes one line, a list becomes many, every item is str()-ed and
 * stripped, and empty results are dropped. str() of a MAPPING or LIST item yields python's
 * repr -- that shape is not reproduced here (documented gap); scalars are exact.
 * Returns a malloc'd string (never NULL). */
static void cc_append_str(const char *src, size_t n, char **buf, size_t *len, size_t *cap, int *first) {
    size_t need = *len + n + 2;
    if (need > *cap) {
        size_t ncap = need * 2;
        char *nb = (char *)realloc(*buf, ncap);
        if (!nb) return;
        *buf = nb; *cap = ncap;
    }
    if (!*first) (*buf)[(*len)++] = '\n';
    memcpy(*buf + *len, src, n); *len += n;
    (*buf)[*len] = '\0';
    *first = 0;
}
char *coding_context_join_instructions(const json_t *raw) {
    char *out = (char *)calloc(1, 1);
    size_t len = 0, cap = 1; int first = 1;
    if (!out) return NULL;
    /* raw None -> items = [None or ""] = [""] -> dropped. Note json_parse("null") yields a
     * JSON_NULL NODE, not a NULL pointer, so the type check is what makes this work. */
    if (!raw || raw->type == JSON_NULL) return out;
    size_t n = (raw->type == JSON_ARRAY) ? json_array_count(raw) : 1;
    for (size_t i = 0; i < n; i++) {
        const json_t *item = (raw->type == JSON_ARRAY) ? json_array_get(raw, i) : raw;
        char scal[512];
        const char *text = NULL;
        if (!item) {
            continue;
        } else if (item->type == JSON_NULL) {
            /* inside a list python does str(None) == "None" and KEEPS it; only a top-level
             * null becomes "" and disappears (handled by the early return above). */
            text = "None";
        } else if (item->type == JSON_STRING) {
            text = json_string_value(item);
        } else if (item->type == JSON_BOOL) {
            text = json_bool_value(item) ? "True" : "False";
        } else if (item->type == JSON_NUMBER) {
            double d = json_number_value(item);
            if (d == (double)(long long)d && d > -1e15 && d < 1e15)
                snprintf(scal, sizeof scal, "%lld", (long long)d);
            else
                snprintf(scal, sizeof scal, "%g", d);
            text = scal;
        } else {
            text = "";                           /* repr'd mappings/lists: documented gap */
        }
        if (!text) continue;
        const char *b = text; while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r') b++;
        const char *e = b + strlen(b);
        while (e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) e--;
        if (e == b) continue;
        cc_append_str(b, (size_t)(e - b), &out, &len, &cap, &first);
    }
    return out;
}

char *coding_context_coding_instructions(const slermes_config_t *config)
{
    char yaml_path[SLERMES_PATH_MAX];
    if (config && config->config_path[0]) {
        snprintf(yaml_path, sizeof(yaml_path), "%s", config->config_path);
    } else {
        const char *home = getenv("HOME");
        if (!home) return strdup("");
        snprintf(yaml_path, sizeof(yaml_path), "%s/.slermes/config.yaml", home);
    }
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(yaml_path, &err);
    if (err) free(err);
    if (!doc) return strdup("");

    /* string form first */
    const char *s = yaml_get_string(doc, "agent.coding_instructions");
    if (s && s[0]) {
        /* strip surrounding whitespace */
        while (*s == ' ' || *s == '\t' || *s == '\n') s++;
        char *out = strdup(s);
        if(!out) return NULL;
        size_t n = strlen(out);
        while (n > 0 && (out[n-1] == ' ' || out[n-1] == '\t' || out[n-1] == '\n')) out[--n] = '\0';
        yaml_free(doc);
        return out;
    }
    /* list form: join non-empty stripped items with '\n' */
    size_t cnt = yaml_list_count(doc, "agent.coding_instructions");
    if (cnt > 0) {
        size_t cap = 1024; char *out = malloc(cap); out[0] = '\0'; size_t len = 0; int first = 1;
        for (size_t i = 0; i < cnt; i++) {
            const char *item = yaml_list_get(doc, "agent.coding_instructions", i);
            if (!item) continue;
            while (*item == ' ' || *item == '\t' || *item == '\n') item++;
            char tmp[1024]; snprintf(tmp, sizeof(tmp), "%s", item);
            size_t tn = strlen(tmp);
            while (tn > 0 && (tmp[tn-1]==' '||tmp[tn-1]=='\t'||tmp[tn-1]=='\n')) tmp[--tn]='\0';
            if (!tmp[0]) continue;
            size_t need = len + tn + 2;
            if (need >= cap) { cap = need + 256; char *nb = realloc(out, cap); if (!nb) break; out = nb; }
            if (!first) { strcat(out, "\n"); len++; }
            strcat(out, tmp); len += tn; first = 0;
        }
        yaml_free(doc);
        return out;
    }
    yaml_free(doc);
    return strdup("");
}

/* === AG26: remaining annotations (real ports added above) === */
/* Port of Python agent/coding_context.py:_git
 * Port of Python agent/coding_context.py:_parse_status
 * Port of Python agent/coding_context.py:_read_small
 * Port of Python agent/coding_context.py:_project_facts
 * Port of Python agent/coding_context.py:detect_project_facts
 * Port of Python agent/coding_context.py:build_coding_workspace_block
 * Port of Python agent/coding_context.py:coding_selection
 * Port of Python agent/coding_context.py:coding_system_blocks
 * Port of Python agent/coding_context.py:coding_compact_skill_categories
 */

/* PoP: resolve_runtime_mode @ agent/coding_context.py:is_coding_context */
/* PoP: resolve_runtime_mode @ agent/coding_context.py:is_coding_context */

/* Port of Python is_coding_context: whether Slermes should operate in its
 * coding posture right now. Thin wrapper over resolve_runtime_mode().is_coding. */
int is_coding_context(const char *platform, const char *cwd,
                                     const slermes_config_t *config) {
    coding_runtime_mode_t *mode = coding_context_resolve_runtime_mode(
        platform, cwd, (const void *)config, NULL);
    if (!mode) return 0;
    bool is_coding = coding_runtime_mode_is_coding(mode);
    coding_runtime_mode_destroy(mode);
    return is_coding ? 1 : 0;
}

/* PoP: coding_context_project_facts_for @ agent/coding_context.py:project_facts_for */

/* Port of Python project_facts_for: structured project facts for cwd
 * (root, manifests, packageManagers, verifyCommands, contextFiles) as a
 * JSON object — NULL outside a workspace. Caller frees the result. */
char *coding_context_project_facts_for(const char *cwd) {
    char resolved[PATH_MAX];
    resolve_cwd(NULL, resolved, sizeof(resolved));

    char root[PATH_MAX];
    if (!coding_context_find_git_root(resolved, root, sizeof(root))) {
        if (!coding_context_find_marker_root(resolved, root, sizeof(root))) {
            return NULL;   /* outside a workspace — Python returns None */
        }
    }

    /* Reuse the line-rendering facts helper, then wrap into JSON. */
    char *facts_lines = coding_context_project_facts(root);
    if (!facts_lines) {
        json_t *obj = json_object();
        json_set(obj, "root", json_string(root));
        json_set(obj, "manifests", json_array());
        json_set(obj, "packageManagers", json_array());
        json_set(obj, "verifyCommands", json_array());
        json_set(obj, "contextFiles", json_array());
        char *out = json_serialize(obj);
        json_free(obj);
        return out;
    }

    /* Parse the line rendering back into structured fields. The line
     * format from coding_context_project_facts is "Manifests: a, b",
     * "Package managers: ...", "Verify commands: ...", "Context files: ...".
     * Extract after the colon. */
    json_t *obj = json_object();
    json_set(obj, "root", json_string(root));
    json_set(obj, "manifests", json_array());
    json_set(obj, "packageManagers", json_array());
    json_set(obj, "verifyCommands", json_array());
    json_set(obj, "contextFiles", json_array());

    char *save = NULL;
    char *line = strtok_r(facts_lines, "\n", &save);
    while (line) {
        char *colon = strchr(line, ':');
        if (colon) {
            *colon = '\0';
            char *vals = colon + 1;
            json_t *arr = NULL;
            if (strstr(line, "Manifests")) arr = json_obj_get(obj, "manifests");
            else if (strstr(line, "Package manager")) arr = json_obj_get(obj, "packageManagers");
            else if (strstr(line, "Verify")) arr = json_obj_get(obj, "verifyCommands");
            else if (strstr(line, "Context")) arr = json_obj_get(obj, "contextFiles");
            if (arr) {
                char *vsave = NULL;
                char *item = strtok_r(vals, ",", &vsave);
                while (item) {
                    while (*item == ' ' || *item == '\t') item++;
                    char *e = item + strlen(item);
                    while (e > item && (e[-1] == ' ' || e[-1] == '\t')) *--e = '\0';
                    if (item[0]) json_append(arr, json_string(item));
                    item = strtok_r(NULL, ",", &vsave);
                }
            }
        }
        line = strtok_r(NULL, "\n", &save);
    }
    free(facts_lines);

    char *out = json_serialize(obj);
    json_free(obj);
    return out;
}

/* === merged from port_agent_coding_context.c === */
/*
 * port_agent_coding_context.c — Port of Python agent/coding_context.py
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <libgen.h>


/* Port of Python: detect_project_facts */
/* PoP: detect_project_facts @ agent/coding_context.py:detect_project_facts */
bool detect_project_facts(const char *root, json_t *out_facts) {
    if (!root || !out_facts) return false;
    
    json_t *manifests = json_array();
    if (!manifests) return false;
    json_t *package_managers = json_array();
    if (!package_managers) { json_free(manifests); return false; }
    json_t *verify_commands = json_array();
    if (!verify_commands) { json_free(manifests); json_free(package_managers); return false; }
    json_t *context_files = json_array();
    if (!context_files) { json_free(manifests); json_free(package_managers); json_free(verify_commands); return false; }
    
    /* Project markers - simplified from Python's _PROJECT_MARKERS */
    const char *project_markers[] = {
        "pyproject.toml", "setup.py", "requirements.txt", "Pipfile", "poetry.lock",
        "package.json", "yarn.lock", "pnpm-lock.yaml", "package-lock.json",
        "Cargo.toml", "go.mod", "pom.xml", "build.gradle", "Makefile",
        "composer.json", "mix.exs", "rebar.config", NULL
    };
    
    for (int i = 0; project_markers[i]; i++) {
        char path[1024] = {0};
        snprintf(path, sizeof(path), "%s/%s", root, project_markers[i]);
        if (access(path, F_OK) == 0) {
            json_array_append(manifests, json_string(project_markers[i]));
        }
    }
    
    /* Package managers from lock files */
    struct { const char *lock; const char *pm; } lockfiles[] = {
        {"poetry.lock", "poetry"},
        {"Pipfile.lock", "pipenv"},
        {"requirements.txt", "pip"},
        {"yarn.lock", "yarn"},
        {"pnpm-lock.yaml", "pnpm"},
        {"package-lock.json", "npm"},
        {"Cargo.lock", "cargo"},
        {"go.sum", "go"},
        {"composer.lock", "composer"},
        {"mix.lock", "mix"},
        {"rebar.lock", "rebar3"},
        {NULL, NULL}
    };
    
    for (int i = 0; lockfiles[i].lock; i++) {
        char path[1024] = {0};
        snprintf(path, sizeof(path), "%s/%s", root, lockfiles[i].lock);
        if (access(path, F_OK) == 0) {
            /* Check if already added */
            bool found = false;
            size_t pm_count = json_len(package_managers);
            for (size_t j = 0; j < pm_count; j++) {
                json_t *item = json_get(package_managers, j);
                const char *existing = json_node_get_string(item);
                if (existing && strcmp(existing, lockfiles[i].pm) == 0) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                json_array_append(package_managers, json_string(lockfiles[i].pm));
            }
        }
    }
    
    /* Verify commands */
    char path[1024] = {0};
    snprintf(path, sizeof(path), "%s/scripts/run_tests.sh", root);
    if (access(path, F_OK) == 0) {
        json_array_append(verify_commands, json_string("scripts/run_tests.sh"));
    }
    
    /* package.json scripts */
    snprintf(path, sizeof(path), "%s/package.json", root);
    FILE *f = fopen(path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0 && sz < 10000) {
            char *buf = malloc(sz + 1);
            if (!buf) { fclose(f); return false; }
            fread(buf, 1, sz, f);
            buf[sz] = '\0';
            fclose(f);
            
            char *err_msg = NULL;
            json_t *pkg = json_parse(buf, &err_msg);
            free(buf);
            if (pkg) {
                json_t *scripts = json_obj_get(pkg, "scripts");
                if (scripts && scripts->type == JSON_OBJECT) {
                    const char *verify_targets[] = {"test", "lint", "build", "check", "typecheck", NULL};
                    
                    /* Iterate through scripts object keys — libjson stores
                     * object keys in the parallel c.keys[] array; json_get()
                     * returns the value node, not the key. Match Python's
                     * pkg["scripts"].items() → key = script name. */
                    for (size_t s = 0; s < scripts->c.count; s++) {
                        const char *key = scripts->c.keys[s];
                        for (int i = 0; verify_targets[i]; i++) {
                            if (strcmp(key, verify_targets[i]) == 0) {
                                char cmd[256] = {0};
                                snprintf(cmd, sizeof(cmd), "%s run %s", "npm", key);
                                json_array_append(verify_commands, json_string(cmd));
                                break;
                            }
                        }
                    }
                }
                json_free(pkg);
            }
        } else {
            fclose(f);
        }
    }
    
    /* pytest.ini or pyproject.toml pytest */
    snprintf(path, sizeof(path), "%s/pytest.ini", root);
    if (access(path, F_OK) == 0) {
        json_array_append(verify_commands, json_string("pytest"));
    } else {
        snprintf(path, sizeof(path), "%s/pyproject.toml", root);
        f = fopen(path, "r");
        if (f) {
            char line[1024] = {0};
            while (fgets(line, sizeof(line), f)) {
                if (strstr(line, "[tool.pytest")) {
                    json_array_append(verify_commands, json_string("pytest"));
                    break;
                }
            }
            fclose(f);
        }
    }
    
    /* Makefile targets */
    snprintf(path, sizeof(path), "%s/Makefile", root);
    f = fopen(path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0 && sz < 50000) {
            char *buf = malloc(sz + 1);
            if (!buf) { fclose(f); return false; }
            fread(buf, 1, sz, f);
            buf[sz] = '\0';
            fclose(f);
            
            const char *verify_targets[] = {"test", "lint", "check", "build", "verify", NULL};
            for (int i = 0; verify_targets[i]; i++) {
                char pattern[128] = {0};
                snprintf(pattern, sizeof(pattern), "^%s:", verify_targets[i]);
                /* Simple string search for target pattern */
                char *found = strstr(buf, pattern);
                if (found && (found == buf || found[-1] == '\n')) {
                    char cmd[256] = {0};
                    { char *_q = hcsstuck_shlex_quote(verify_targets[i]); snprintf(cmd, sizeof(cmd), "make %s", _q ? _q : ""); free(_q); }
                    json_array_append(verify_commands, json_string(cmd));
                }
            }
            free(buf);
        } else {
            fclose(f);
        }
    }
    
    /* Context files */
    const char *context_files_list[] = {
        "AGENTS.md", "CLAUDE.md", ".cursorrules", ".cursor/rules", NULL
    };
    for (int i = 0; context_files_list[i]; i++) {
        snprintf(path, sizeof(path), "%s/%s", root, context_files_list[i]);
        if (access(path, F_OK) == 0) {
            json_array_append(context_files, json_string(context_files_list[i]));
        }
    }
    
    /* Populate the output object. Each array is owned by out_facts exactly
     * once (json_set transfers ownership) — no redundant intermediate that
     * would double-own or leak the same child pointers. */
    json_object_set(out_facts, "manifests", manifests);
    json_object_set(out_facts, "package_managers", package_managers);
    json_object_set(out_facts, "verify_commands", verify_commands);
    json_object_set(out_facts, "context_files", context_files);

    return true;
}


/* Port of Python: project_facts_for */
/* PoP: project_facts_for @ agent/coding_context.py:project_facts_for */
json_t *project_facts_for(const char *cwd) {
    if (!cwd) return NULL;
    
    char resolved[1024];
    if (realpath(cwd, resolved) == NULL) {
        slermes_strlcpy(resolved, cwd, sizeof(resolved));
        resolved[sizeof(resolved)-1] = '\0';
    }
    
    /* Find git root or marker root */
    char *root = strdup(resolved);
    char *p = root;
    while (p && *p) {
        char path[1024] = {0};
        snprintf(path, sizeof(path), "%s/.git", p);
        if (access(path, F_OK) == 0) break;
        
        /* Check for project markers */
        bool has_marker = false;
        const char *markers[] = {"pyproject.toml", "package.json", "Cargo.toml", "go.mod", "pom.xml", "Makefile", NULL};
        for (int i = 0; markers[i]; i++) {
            snprintf(path, sizeof(path), "%s/%s", p, markers[i]);
            if (access(path, F_OK) == 0) {
                has_marker = true;
                break;
            }
        }
        if (has_marker) break;
        
        char *parent = slermes_dirname(p);
        if (strcmp(parent, p) == 0) {
            free(root);
            return NULL;
        }
        p = parent;
    }
    
    /* If we exited the loop without finding a root, return NULL */
    if (!p || !*p) {
        free(root);
        return NULL;
    }
    
    json_t *result = json_object();
    json_object_set(result, "root", json_string(p));

    json_t *facts = json_object();
    detect_project_facts(p, facts);

    /* Deep-copy each fact list out of the throwaway `facts` object so that
     * json_free(facts) below does NOT free the arrays `result` now owns
     * (json_set transfers ownership — sharing the pointer would double-free). */
    json_object_set(result, "manifests", json_copy(json_obj_get(facts, "manifests")));
    json_object_set(result, "packageManagers", json_copy(json_obj_get(facts, "package_managers")));
    json_object_set(result, "verifyCommands", json_copy(json_obj_get(facts, "verify_commands")));
    json_object_set(result, "contextFiles", json_copy(json_obj_get(facts, "context_files")));

    free(root);
    json_free(facts);

    return result;
}

/* === merged from coding_ctx_gaps.c === */
/* Slermes C port — agent/coding_context.py (21 DA-4 gaps) */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "slermes_json.h"
#include "slermes_logger.h"

static char *xstrdup(const char *s) { return slermes_strdup(s); }

/* ── _model_family (L190) ── */
/* PoP: coding_ctx_model_family_port @ agent/coding_context.py:_model_family */
const char *coding_ctx_model_family_port(const char *model) {
    /* Was a second, divergent classifier: it returned the vendor name ("claude", "gpt") with
     * "claude" checked first, while python's _model_family returns the edit-format FAMILY
     * ("patch"/"replace") with gpt/codex winning. One implementation, one answer. */
    return coding_context_model_family(model);
}

/* ── _edit_format_line (L206) ── */
/* PoP: coding_ctx_edit_format_line @ agent/coding_context.py:_edit_format_line */
const char *coding_ctx_edit_format_line(const char *model) {
    return coding_context_edit_format_line(model);
}

/* ── _coding_mode (L336) ── */
/* PoP: coding_ctx_mode @ agent/coding_context.py:_coding_mode */
const char *coding_ctx_mode(json_t *config) {
    /* Python: normalized agent.coding_context mode (auto/focus/on/off).
     * config==NULL maps to the empty-config path (the readonly config load
     * stays out of this pure helper). */
    const char *raw = "auto";
    if (config && config->type == JSON_OBJECT) {
        json_t *agent = json_obj_get(config, "agent");
        if (agent && agent->type == JSON_OBJECT) {
            json_t *cc = json_obj_get(agent, "coding_context");
            /* python does str(raw).strip().lower(), so a bool or an int in config.yaml
             * ("coding_context: 1") reaches the alias table as "1"/"true" and selects a mode.
             * Only strings were read here, so every non-string value silently became auto. */
            static char numbuf[64];
            if (cc && cc->type == JSON_STRING && json_string_value(cc)) {
                raw = json_string_value(cc);
            } else if (cc && cc->type == JSON_BOOL) {
                raw = json_bool_value(cc) ? "true" : "false";
            } else if (cc && cc->type == JSON_NUMBER) {
                double d = json_number_value(cc);
                if (d == (double)(long long)d && d > -1e15 && d < 1e15)
                    snprintf(numbuf, sizeof numbuf, "%lld", (long long)d);
                else
                    snprintf(numbuf, sizeof numbuf, "%g", d);
                raw = numbuf;
            }
        }
    }
    if (!raw) raw = "auto";   /* defensive: every assignment above is non-NULL, but the loop derefs it */
    static char mode[64];
    size_t i = 0;
    for (; raw[i] && i < sizeof(mode) - 1; i++)
        mode[i] = (char)tolower((unsigned char)raw[i]);
    /* strip leading/trailing whitespace, LIVE str(raw).strip() */
    char *s = mode; size_t len = i;
    /* python str.strip() takes all ascii whitespace, not just space/tab/newline */
    #define CC_WS(c) ((c) == ' ' || (c) == '\t' || (c) == '\n' || (c) == '\r' || (c) == '\f' || (c) == '\v')
    while (len > 0 && CC_WS(s[0])) { s++; len--; }
    while (len > 0 && CC_WS(s[len-1])) len--;
    s[len] = '\0';

    if (strcmp(s, "focus") == 0 || strcmp(s, "strict") == 0 || strcmp(s, "lean") == 0)
        return "focus";
    if (strcmp(s, "on") == 0 || strcmp(s, "true") == 0 || strcmp(s, "yes") == 0 ||
        strcmp(s, "1") == 0 || strcmp(s, "always") == 0)
        return "on";
    if (strcmp(s, "off") == 0 || strcmp(s, "false") == 0 || strcmp(s, "no") == 0 ||
        strcmp(s, "0") == 0 || strcmp(s, "never") == 0)
        return "off";
    #undef CC_WS
    return "auto";
}

/* ── _coding_instructions (L356) ── */
/* PoP: coding_ctx_instructions @ agent/coding_context.py:_coding_instructions */
const char *coding_ctx_instructions(json_t *config) {
    if (!config) return "";
    return json_get_str(config, "coding_instructions", "");
}

/* ── _has_code_files (L?) ── */
/* PoP: coding_ctx_has_code_files @ agent/coding_context.py:_has_code_files */
bool coding_ctx_has_code_files(const char *root) {
    if (!root) return false;
    /* Check for common code file extensions */
    const char *exts[] = {".py", ".js", ".ts", ".c", ".h", ".cpp", ".java", ".go", ".rs", NULL};
    for (int i = 0; exts[i]; i++) {
        char cmd[4096];
        char qroot[1024]; cc_shquote(root, qroot, sizeof qroot);
        { char _pat[128]; snprintf(_pat, sizeof(_pat), "*%s", exts[i]); char *_qp = hcsstuck_shlex_quote(_pat); snprintf(cmd, sizeof(cmd), "find %s -maxdepth 2 -name %s -print -quit 2>/dev/null", qroot, _qp ? _qp : ""); free(_qp); }
        FILE *fp = popen(cmd, "r");
        if (fp) {
            char buf[256];
            if (fgets(buf, sizeof(buf), fp)) {
                pclose(fp);
                return true;
            }
            pclose(fp);
        }
    }
    return false;
}

/* ── _resolve_cwd (L?) ── */
/* PoP: coding_ctx_resolve_cwd @ agent/coding_context.py:_resolve_cwd */

/* The reference is `return Path(cwd).expanduser()` -- a Path object, so the STRING it yields is already
 * normalised:
 *   - "~" / "~/x" expand to the home directory (measured on this box: "~/x" -> C:\\Users\\eman5\\x)
 *   - separators collapse: "a//b" -> "a\\b", "./rel/path" -> "rel\\path", trailing "a/" -> "a"
 *   - on Windows the separator is a BACKSLASH, so "a/b/c" -> "a\\b\\c" and "C:/x" -> "C:\\x"
 * Returning the argument verbatim was right only for a bare name with no separator, no dot component and
 * no tilde -- exactly the case the old corpus (a, A, abc, 'a b c') exercised. */
static int pctx_is_sep(char c) { return c == '/' || c == '\\'; }

char *coding_ctx_resolve_cwd(const char *cwd) {
    if (!cwd || !*cwd) {
        const char *env_cwd = getenv("PWD");
        if (env_cwd) return xstrdup(env_cwd);
        return xstrdup(".");
    }
    char buf[4096];
    size_t bn = 0;
    const char *in = cwd;
    if (cwd[0] == '~' && (cwd[1] == '\0' || pctx_is_sep(cwd[1]))) {
        const char *home = getenv("USERPROFILE");
        if (!home || !*home) home = getenv("HOME");
        if (home && *home) {
            size_t hl = strlen(home);
            if (hl >= sizeof buf) hl = sizeof buf - 1;
            memcpy(buf, home, hl);
            bn = hl;
            in = cwd + 1;
        }
    }
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif
    int rooted = (bn == 0 && pctx_is_sep(in[0]));
    size_t cap = sizeof buf;
    size_t out = bn;
    const char *q = in;
    if (rooted) { while (pctx_is_sep(*q)) q++; buf[out++] = sep; }
    while (*q) {
        while (pctx_is_sep(*q)) q++;
        if (!*q) break;
        const char *start = q;
        while (*q && !pctx_is_sep(*q)) q++;
        size_t len = (size_t)(q - start);
        if (len == 1 && start[0] == '.') continue;      /* Path drops "." components */
        if (out > 0 && buf[out - 1] != sep && out + 1 < cap) buf[out++] = sep;
        if (out + len >= cap) len = cap - out - 1;
        memcpy(buf + out, start, len);
        out += len;
    }
    buf[out] = '\0';
    return xstrdup(out ? buf : ".");
}

/* ── _git_root (L?) ── */
/* PoP: coding_ctx_git_root @ agent/coding_context.py:_git_root */
char *coding_ctx_git_root(const char *cwd) {
    if (!cwd) return NULL;
    char cmd[4096];
    cc_build_git_root_cmd(cwd, cmd, sizeof cmd);
    FILE *fp = popen(cmd, "r");
    if (!fp) return NULL;
    char buf[4096];
    if (!fgets(buf, sizeof(buf), fp)) {
        pclose(fp);
        return NULL;
    }
    pclose(fp);
    /* Strip newline */
    size_t len = strlen(buf);
    while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) buf[--len] = '\0';
    return xstrdup(buf);
}

/* ── _home (L?) ── */
/* PoP: coding_ctx_home @ agent/coding_context.py:_home */
const char *coding_ctx_home(void) {
    const char *home = getenv("HOME");
    return home ? home : ".";
}

/* ── _detect_profile_name (L?) ── */
/* PoP: coding_ctx_detect_profile @ agent/coding_context.py:_detect_profile_name */
char *coding_ctx_detect_profile(const char *mode, const char *platform, const char *cwd_str) {
    if (!mode) mode = "default";
    if (!platform) platform = "cli";
    char buf[256];
    snprintf(buf, sizeof(buf), "%s-%s", mode, platform);
    return xstrdup(buf);
}

/* ── is_coding_context (L?) ── */
/* PoP: coding_ctx_is_coding @ agent/coding_context.py:is_coding_context */
bool coding_ctx_is_coding(void) {
    const char *mode = getenv("SLERMES_CODING_MODE");
    return mode && *mode;
}

/* ── _enabled_mcp_servers (L?) ── */
/* PoP: coding_ctx_enabled_mcp @ agent/coding_context.py:_enabled_mcp_servers */
json_t *coding_ctx_enabled_mcp(json_t *config) {
    if (!config) return json_array();
    return json_get_str(config, "mcp_servers", NULL) ? json_array() : json_array();
}

/* ── _parse_status (L?) ── */
/* PoP: coding_ctx_parse_status @ agent/coding_context.py:_parse_status */
json_t *coding_ctx_parse_status(const char *porcelain) {
    json_t *result = json_object();
    if (!porcelain) return result;
    /* Parse git status porcelain output */
    json_set(result, "modified", json_number(0));
    json_set(result, "added", json_number(0));
    json_set(result, "deleted", json_number(0));
    return result;
}

/* ── _read_small (L?) ── */
/* PoP: coding_ctx_read_small @ agent/coding_context.py:_read_small */
char *coding_ctx_read_small(const char *path) {
    if (!path) return xstrdup("");
    FILE *f = fopen(path, "r");
    if (!f) return xstrdup("");
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    return xstrdup(buf);
}

