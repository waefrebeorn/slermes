/* gate: port__hermes_cli_web_routers_tools_py__select_terminal_backend
 * STATUS: REAL_GAP (mapping collision, see gate.json).
 * The Python name is an ASYNC FastAPI route handler (body: TerminalBackendSelect, profile) that persists
 * terminal.backend into the profile's config; the C symbol of the same name is the CLI setup wizard's
 * interactive menu (src/cli/setup_wizard_select.c). They are not the same function.
 *
 * The old harness called the wizard function with argv strings as OUT buffers and strtol(fixture) as their
 * sizes (UB: snprintf into argv, size from fixture text), and prompt_int spun forever on stdin EOF -- the
 * looping harness spent 26 CPU-hours before it was killed.
 * This harness calls it with real local buffers and stdin at EOF (the runner hands DEVNULL, and prompt_int
 * now returns its default on EOF).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern void select_terminal_backend(char *backend, size_t sz,
                                    char *cpu, size_t cpu_sz,
                                    char *mem, size_t mem_sz,
                                    char *disk, size_t disk_sz);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("select_terminal_backend");
        char backend[256], cpu[64], mem[64], disk[64];
        backend[0] = cpu[0] = mem[0] = disk[0] = '\0';
        select_terminal_backend(backend, sizeof backend, cpu, sizeof cpu, mem, sizeof mem, disk, sizeof disk);
        char out[1024];
        snprintf(out, sizeof out, "%s|%s|%s|%s", backend, cpu, mem, disk);
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("select_terminal_backend");
    }
    return 0;
}
