/*
 * port_cli_process_dock.c — pure helpers from slermes_cli/cli_process_dock.py.
 *
 * _STATUS_BY_REASON = {"killed":"killed","lost":"lost"} (live 2026-11-18)
 * _GLYPH = {"running":"⚙","done":"✔","failed":"✘","killed":"✘","lost":"?"}
 */

#include "port_cli_process_dock.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* Python's str.splitlines() breaks on ALL of these, not just '\n'. Splitting only on '\n' made this port answer
 * "d e" where Python answers "e" for the buffer "a  b\tc\n  \nd\re": Python sees four lines and the last non-blank one
 * is "e", while the C saw three and then collapsed the '\r' INTO a space, inventing a line that never existed.
 * That divergence was unmeasurable until the harness stopped writing raw control bytes into its JSON. */
static int cpa_is_break(unsigned char c)
{
    return c == '\n' || c == '\r' || c == '\v' || c == '\f' || c == 0x1c || c == 0x1d || c == 0x1e;
}

char *cpa_last_output_line(const char *buffer)
{
    /* Last line (by splitlines) that has non-space content, its tokens collapsed to single spaces. */
    const char *b = buffer ? buffer : "";
    size_t len = strlen(b), i = 0;
    char *winner = NULL;
    while (i <= len) {
        size_t ls = i;
        while (i < len && !cpa_is_break((unsigned char)b[i])) i++;
        size_t le = i; /* line = b[ls..le), terminator excluded */
        if (i < len) {
            /* "\r\n" is ONE break, exactly as in str.splitlines(). */
            if (b[i] == '\r' && i + 1 < len && b[i + 1] == '\n') i += 2;
            else i++;
        } else {
            i = len + 1; /* sentinel: this was the final segment */
        }
        {
            char *tmp = (char *)malloc(le - ls + 1);
            size_t tl = 0;
            int in = 0;
            if (tmp) {
                for (size_t k = ls; k < le; k++) {
                    if (isspace((unsigned char)b[k])) {
                        if (in && tl) tmp[tl++] = ' ';
                        in = 0;
                    } else {
                        tmp[tl++] = b[k];
                        in = 1;
                    }
                }
                while (tl > 0 && tmp[tl - 1] == ' ') tl--;
                tmp[tl] = '\0';
                if (tl > 0) {
                    free(winner);
                    winner = tmp;
                } else {
                    free(tmp);
                }
            }
        }
        /* The advance already happened above (terminators are consumed there, and the sentinel len+1 ends the loop). */
        if (i > len) break;
    }
    if (!winner) {
        winner = (char *)malloc(1);
        if (winner) winner[0] = '\0';
    }
    return winner;
}

const char *cpa_process_status(int exited, const char *completion_reason,
                               int has_exit_code)
{
    static const char *const KILLED = "killed";
    static const char *const LOST = "lost";
    static const char *const FAILED = "failed";
    static const char *const DONE = "done";
    static const char *const RUNNING = "running";
    const char *reason = completion_reason ? completion_reason : "";
    if (!exited)
        return RUNNING;
    if (strcmp(reason, "killed") == 0) return KILLED;
    if (strcmp(reason, "lost") == 0) return LOST;
    /* Upstream 2026-11-18: "failed_start" was REMOVED from _STATUS_BY_REASON
     * (live map is {"killed","lost"} only) — a failed start with no exit code
     * now reads "done", not "failed". */
    return has_exit_code ? FAILED : DONE;
}

const char *cpa_process_glyph(const char *status)
{
    const char *s = status ? status : "";
    if (strcmp(s, "running") == 0) return "\xE2\x9A\x99"; /* ⚙ */
    if (strcmp(s, "done") == 0) return "\xE2\x9C\x94";     /* ✔ */
    if (strcmp(s, "failed") == 0) return "\xE2\x9C\x98";   /* ✘ */
    if (strcmp(s, "killed") == 0) return "\xE2\x9C\x98";
    if (strcmp(s, "lost") == 0) return "?";
    return "?";
}
