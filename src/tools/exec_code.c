/*
 * exec_code.c — Execute code tool for Slermes C.
 * Runs Python code via subprocess and returns stdout/stderr.
 * Replaces Python's execute_code tool.
 *
 * Port of Python tools/code_execution_tool.py (1831 LOC, 24 functions).
 * C covers the core behavioral surface: subprocess execution,
 * sandbox (bwrap) isolation, sandbox escape checking via
 * sandbox_escape.c, and output capture.
 *
 * NOT ported (Python-only infrastructure):
 *   - _execute_remote, _rpc_poll_loop, _rpc_server_loop (async RPC)
 *   - _get_or_create_env, _ship_file_to_remote (remote env management)
 *   - generate_slermes_tools_module (Python module injection)
 *   - _drain, _drain_head_tail (asyncio pipe helpers)
 *   - build_execute_code_schema (returns schema dict, C has static SCHEMA)
 */

#include "terminal_cmd.h"        /* run_command: the native shell runner */
#include "slermes_core_types.h"
#include "slermes_agent.h"
#include "slermes_json.h"
#include "slermes_sandbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

/* Scratch dir mirroring tempfile.gettempdir() (see slermes_temp_dir in
 * cli/paths.c). Static buffer: use the result immediately. */
static const char *slermes_temp_dir_cached(void) {
    static char buf[1024];
    extern void slermes_temp_dir(char *, size_t);
    slermes_temp_dir(buf, sizeof(buf));
    return buf;
}

#define EXEC_MAX_OUTPUT 65536
#define EXEC_DEFAULT_TIMEOUT 60

static const char *SCHEMA = "{"
    "\"type\":\"object\","
    "\"properties\":{"
      "\"code\":{\"type\":\"string\",\"description\":\"Python code to execute\"},"
      "\"timeout\":{\"type\":\"number\",\"description\":\"Timeout seconds\",\"default\":60},"
      "\"sandbox\":{\"type\":\"boolean\",\"description\":\"F44: Enable sandbox isolation via bwrap (namespace/seccomp)\",\"default\":false}"
    "},"
    "\"required\":[\"code\"]"
"}";

/* Port of Python: check_sandbox_requirements (has_bwrap check) */
static bool has_bwrap(void) {
    FILE *fp = popen("which bwrap 2>/dev/null", "r");
    if (!fp) return false;
    char buf[16] = {0};
    bool found = fgets(buf, sizeof(buf), fp) != NULL;
    pclose(fp);
    return found;
}

#ifdef _WIN32
/* A native process cannot see /tmp: mkstemps("/tmp/...") failed, and the tool answered "Cannot create
 * temp file" for every call. Use the real temp directory, and a name unique per process+counter. */
static int exec_temp_file(char *out, size_t cap) {
    char dir[MAX_PATH];
    if (!GetTempPathA(sizeof(dir), dir)) snprintf(dir, sizeof(dir), ".\\");
    static unsigned counter = 0;
    snprintf(out, cap, "%sslermes_exec_%lu_%u.py", dir,
             (unsigned long)GetCurrentProcessId(), ++counter);
    FILE *f = fopen(out, "wb");
    if (!f) return -1;
    fclose(f);
    return 0;
}

/* Which interpreter? The one the operator named, else whatever the machine actually has. */
static const char *py_exe(void) {
    const char *env = getenv("SLERMES_PYTHON");
    if (!env || !*env) env = getenv("SLERMES_PYTHON");
    if (env && *env) return env;
    static char found[MAX_PATH];
    static int resolved = 0;
    if (!resolved) {
        resolved = 1;
        const char *cands[] = { "python.exe", "python3.exe", "py.exe", NULL };
        for (size_t i = 0; cands[i]; i++) {
            char loc[MAX_PATH];
            if (SearchPathA(NULL, cands[i], NULL, sizeof(loc), loc, NULL)) {
                snprintf(found, sizeof(found), "%s", loc);
                return found;
            }
        }
        snprintf(found, sizeof(found), "python");
    }
    return found;
}
#endif

/* Port of Python: execute_code (simplified — local subprocess, no RPC) */
static char *run_python(const char *code, int timeout_sec, bool sandbox_mode) {
    if (!code) return strdup("{\"error\":\"No code provided\"}");

    /* Write code to temp file */
#ifdef _WIN32
    char tmp_path[MAX_PATH + 40];
    if (exec_temp_file(tmp_path, sizeof(tmp_path)) != 0)
        return strdup("{\"error\":\"Cannot create temp file\"}");
    int fd = -1;
#else
    char tmp_path[1024]; snprintf(tmp_path, sizeof(tmp_path), "%s/slermes_exec_XXXXXX.py", slermes_temp_dir_cached());
    int fd = mkstemps(tmp_path, 3);
    if (fd < 0) return strdup("{\"error\":\"Cannot create temp file\"}");
#endif
#ifdef _WIN32
    FILE *f = fopen(tmp_path, "wb");
    if (!f) return strdup("{\"error\":\"Cannot write temp file\"}");
#else
    FILE *f = fdopen(fd, "w");
    if (!f) { close(fd); return strdup("{\"error\":\"Cannot write temp file\"}"); }
#endif
    fputs(code, f);
    fclose(f);

#ifdef _WIN32
    /* One native runner for both tools: it owns the timeout and the merged output. */
    {
        char cmd[2048];
        snprintf(cmd, sizeof(cmd), "\"%s\" \"%s\"", py_exe(), tmp_path);
        char *res = run_command(cmd, timeout_sec > 0 ? timeout_sec : EXEC_DEFAULT_TIMEOUT);
        DeleteFileA(tmp_path);
        if (res) return res;
        return strdup("{\"error\":\"could not start python\"}");
    }
#endif

    /* Build command with timeout and optional sandbox */
    char cmd[65536];
    char cmd_prefix[1024] = {0};

    if (sandbox_mode && has_bwrap()) {
        /* F44: Use bubblewrap for namespace/seccomp isolation */
        snprintf(cmd_prefix, sizeof(cmd_prefix),
                 "bwrap --seccomp 10 --unshare-all --die-with-parent "
                 "--ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /lib64 /lib64 "
                 "--ro-bind /etc/alternatives /etc/alternatives "
                 "--tmpfs /tmp --proc /proc --dev /dev "
                 "--ro-bind /bin /bin ");
    } else if (sandbox_mode) {
        /* Sandbox requested but bwrap not available */
        /* Use a note that sandbox isn't available, but still run */
        fprintf(stderr, "[exec_code] Sandbox requested but bwrap not found, running unsandboxed\n");
    }

    if (cmd_prefix[0]) {
        snprintf(cmd, sizeof(cmd),
                 "timeout %d %spython3 %s 2>&1; echo __EXIT__$?__",
                 timeout_sec > 0 ? timeout_sec : EXEC_DEFAULT_TIMEOUT,
                 cmd_prefix, tmp_path);
    } else {
        snprintf(cmd, sizeof(cmd),
                 "timeout %d python3 %s 2>&1; echo __EXIT__$?__",
                 timeout_sec > 0 ? timeout_sec : EXEC_DEFAULT_TIMEOUT, tmp_path);
    }

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        unlink(tmp_path);
        return strdup("{\"error\":\"popen failed\"}");
    }

    /* Read output */
    size_t cap = 4096, len = 0;
    char *output = (char *)malloc(cap);
    if (!output) { pclose(fp); unlink(tmp_path); return strdup("{\"error\":\"OOM\"}"); }
    output[0] = '\0';

    char line[4096];
    while (fgets(line, sizeof(line), fp)) {
        size_t line_len = strlen(line);
        if (len + line_len >= EXEC_MAX_OUTPUT) {
            memcpy(output + len, "\n...[truncated]", 15);
            len += 15;
            output[len] = '\0';
            break;
        }
        if (len + line_len + 1 > cap) {
            cap *= 2;
            char *new_out = (char *)realloc(output, cap);
            if (!new_out) { free(output); pclose(fp); unlink(tmp_path); return strdup("{\"error\":\"OOM\"}"); }
            output = new_out;
        }
        memcpy(output + len, line, line_len + 1);
        len += line_len;
    }

    int exit_code = 0;

    /* Strip __EXIT__ marker from end of output and parse real exit code */
    if (len >= 12) {
        char *marker = strstr(output, "__EXIT__");
        if (marker && marker >= output + len - 16) {
            *marker = '\0';
            len = (size_t)(marker - output);
            int parsed = atoi(marker + 8);
            if (parsed >= 0 && parsed <= 255)
                exit_code = parsed;
        }
    }

    pclose(fp);
    unlink(tmp_path);

    json_node_t *result = json_new_object();
    json_object_set(result, "exit_code", json_new_number((double)exit_code));
    json_object_set(result, "output", json_new_string(output));
    json_object_set(result, "truncated", json_new_bool(len >= EXEC_MAX_OUTPUT - 20));

    char *json_out = json_serialize(result);
    json_free(result);
    free(output);
    return json_out;
}

/* Port of Python: execute_code (handler entry point) */
char *exec_code_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    if (!args_json) return strdup("{\"error\":\"No args\"}");

    char *err = NULL;
    json_node_t *args = json_parse(args_json, &err);
    if (!args) { free(err); return strdup("{\"error\":\"JSON parse\"}"); }

    const char *code_raw = json_object_get_string(args, "code", NULL);
    int timeout = (int)json_object_get_number(args, "timeout", EXEC_DEFAULT_TIMEOUT);
    bool sandbox = json_object_get_bool(args, "sandbox", false);

    /* strdup code before freeing args — json_object_get_string returns pointer into tree */
    char *code = code_raw ? strdup(code_raw) : NULL;

    json_free(args);

    if (!code) return strdup("{\"error\":\"Missing required 'code'\"}");

    /* O14: Check code for sandbox escape patterns before execution */
    sandbox_escape_result_t esc = sandbox_escape_check(code, -1, "exec_code");
    if (esc.blocked) {
        char err[512];
        snprintf(err, sizeof(err),
                 "{\"error\":\"%s\"}", esc.reason);
        free(code);
        return strdup(err);
    }

    char *result = run_python(code, timeout, sandbox);
    free(code);
    return result;
}

/* Port of Python: tool registration */
void registry_init_exec_code(void) {
    registry_register("execute_code",
        "Execute Python code in a subprocess. Returns stdout, stderr, and exit code. "
        "Supports 'sandbox' mode for namespace/seccomp isolation via bwrap. "
        "Use for running calculations, data processing, and automation.",
        SCHEMA, exec_code_handler);
}
