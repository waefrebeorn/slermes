/* Focused port of uc_is_fork_origin @ hermes_cli/update_cmd_git.py:_is_fork
 * Single-function port for the water-cup gate (the full update_cmd.c pulls in
 * unrelated subsystems that this gate does not exercise). Keep in sync with
 * src/hermes_cli/update_cmd.c uc_is_fork_origin. */
#include <stddef.h>
#include <string.h>

const char *const UC_OFFICIAL_REPO_URLS[] = {
    "https://github.com/NousResearch/hermes-agent.git",
    "git@github.com:NousResearch/hermes-agent.git",
    "https://github.com/NousResearch/hermes-agent",
    "git@github.com:NousResearch/hermes-agent",
    NULL,
};

bool uc_is_fork_origin(const char *origin_url)
{
    if (!origin_url || !*origin_url) return false;

    const char *norm = origin_url;
    size_t len = strlen(norm);
    while (len > 0 && norm[len - 1] == '/') len--;
    if (len >= 4 && strncmp(norm + len - 4, ".git", 4) == 0) len -= 4;

    for (size_t i = 0; UC_OFFICIAL_REPO_URLS[i] != NULL; i++) {
        const char *official = UC_OFFICIAL_REPO_URLS[i];
        size_t o_len = strlen(official);
        while (o_len > 0 && official[o_len - 1] == '/') o_len--;
        if (o_len >= 4 && strncmp(official + o_len - 4, ".git", 4) == 0) o_len -= 4;
        if (len == o_len && strncmp(norm, official, len) == 0) return false;
    }
    return true;
}