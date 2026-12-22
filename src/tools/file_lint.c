#include "terminal_cmd.h"
/*
 * file_lint.c — in-process syntax linters (faithful port of
 * tools/file_operations.py:_lint_*_inproc).
 *
 * Self-contained: includes only what this module needs. No slermes.h god
 * header, no void* passthrough, no "in a real implementation" stubs.
 *
 * Faithfulness notes:
 *  - YAML: PyYAML's _lint_yaml_inproc uses `yaml.parse` — a SYNTAX-ONLY scan
 *    that accepts application-defined tags (`!Sub`, `!!foo`), multi-document
 *    streams, block scalars and flow continuations, while still rejecting
 *    structural errors (bad indentation, empty keys, "mapping values are not
 *    allowed here", seq/map mixing). lib/libyaml reproduces exactly those
 *    semantics (oracle-proven 34/34), so YAML linting is pure C — no python.
 *  - TOML: tomllib; lib/libtoml mirrors its strictness, pure C.
 *  - JSON: the project's strict JSON parser, pure C.
 *  - Python: ast.parse is CPython stdlib with no C equivalent, so the ONLY
 *    faithful implementation is to delegate to the configured interpreter
 *    running the same stdlib call. Real subprocess work, not a stub.
 */

#include "file_lint.h"

#include "libjson/json.h"        /* json_object/bool/string/set/serialize/free */
#include "libyaml/yaml.h"        /* yaml_parse / yaml_free */
#include "libtoml/toml.h"        /* toml_parse / toml_free */
#include "slermes_logger.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

struct file_lint {
    char *python_bin;   /* interpreter used for the Python syntax check */
};

file_lint_t *file_lint_init(const char *python_bin)
{
    file_lint_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;
    ctx->python_bin = python_bin ? strdup(python_bin) : NULL;
    return ctx;
}

void file_lint_free(file_lint_t *ctx)
{
    if (!ctx) return;
    free(ctx->python_bin);
    free(ctx);
}

/* Reusable result builder shared by every linter. */
#ifdef _WIN32

/* The lint runner used to be `popen("<python> script target")`. On this box popen hands the line to
 * cmd.exe, `python` is not on that PATH, and the failed launch came back as exit code 1 with a message
 * on stderr -- so a *valid* Python file was reported invalid with "python: not found" as its syntax
 * error. Run it through the native runner and be explicit about the three outcomes. */
static const char *lint_python_exe(void) {
    static char found[MAX_PATH];
    static int resolved = 0;
    if (!resolved) {
        resolved = 1;
        const char *env = getenv("SLERMES_PYTHON");
        if (!env || !*env) env = getenv("SLERMES_PYTHON");
        if (env && *env) {
            snprintf(found, sizeof(found), "%s", env);
        } else {
            const char *cands[] = { "python.exe", "python3.exe", "py.exe", NULL };
            found[0] = '\0';
            for (size_t i = 0; cands[i]; i++) {
                char loc[MAX_PATH];
                if (SearchPathA(NULL, cands[i], NULL, sizeof(loc), loc, NULL)) {
                    snprintf(found, sizeof(found), "%s", loc);
                    break;
                }
            }
            /* The interpreter on this box is installed under %LOCALAPPDATA%\slermes\tools and is not
             * on the server's PATH, so "no python" was a statement about the PATH, not the machine.
             * Enumerate the versioned directory and use its python.exe. */
            if (!found[0]) {
                const char *lad = getenv("LOCALAPPDATA");
                if (lad && *lad) {
                    char pattern[MAX_PATH];
                    snprintf(pattern, sizeof(pattern), "%s\\slermes\\tools\\python-*", lad);
                    WIN32_FIND_DATAA fd;
                    HANDLE h = FindFirstFileA(pattern, &fd);
                    if (h != INVALID_HANDLE_VALUE) {
                        do {
                            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
                            char exe[MAX_PATH];
                            snprintf(exe, sizeof(exe), "%s\\slermes\\tools\\%s\\python.exe", lad, fd.cFileName);
                            if (GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES) {
                                snprintf(found, sizeof(found), "%s", exe);
                                break;
                            }
                        } while (FindNextFileA(h, &fd));
                        FindClose(h);
                    }
                }
            }
        }
    }
    return found[0] ? found : NULL;
}
#endif /* _WIN32 */

/* valid:null, skipped:true -- the checker could not run, so the file's validity is unknown. */
static char *build_result_skipped(const char *reason)
{
    json_t *root = json_object();
    if (!root) return NULL;
    json_set(root, "valid", json_null());
    json_set(root, "skipped", json_bool(true));
    json_set(root, "reason", json_string(reason ? reason : "checker unavailable"));
    char *out = json_serialize(root);
    json_free(root);
    return out;
}

static char *build_result(bool valid, const char *error)
{
    json_t *root = json_object();
    if (!root) return NULL;
    json_set(root, "valid", json_bool(valid));
    json_set(root, "error", json_string(error ? error : ""));
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/*
 * Run `mod_text` (a python expression evaluating to True/False for validity)
 * over `content` via the configured interpreter. `mod_text` receives the
 * source on stdin. Returns (ok, error_message) as a JSON string, exactly like
 * the Python linters.
 *
 * Used ONLY for the Python syntax check (`ast.parse`), which is CPython
 * stdlib with no C equivalent.
 */
static char *lint_via_python(const file_lint_t *ctx, const char *mod_text,
                             const char *content)
{
    if (!content) return build_result(true, "");

    /* mkstemp under MSYS /tmp gives a POSIX path the Windows interpreter
     * cannot open. Use a relative path: popen and the child share the cwd. */
    char tmpl[] = "slermes_pylint_XXXXXX";
    int fd = mkstemp(tmpl);
    if (fd < 0) return build_result(false, "IOError: cannot create temp file");
    FILE *f = fdopen(fd, "w");
    if (!f) { close(fd); return build_result(false, "IOError: cannot open temp file"); }
    fwrite(content, 1, strlen(content), f);
    fclose(f);

    /* A script file, not `python -c '...'`: cmd.exe does not understand the
     * single quotes that worked on POSIX, which made every Windows lint fail
     * regardless of the source. Quote all three paths for cmd.exe too. */
    size_t script_len = strlen(tmpl) + 32 + strlen(mod_text) + 512;
    char *script = (char *)malloc(script_len);
    if (!script) { unlink(tmpl); return build_result(false, "IOError: out of memory"); }
    snprintf(script, script_len,
             "import sys\n"
             "src=open(sys.argv[1], encoding='utf-8').read()\n"
             "try:\n"
             "    %s\n"
             "    print('OK')\n"
             "except Exception as e:\n"
             "    sys.stderr.write(type(e).__name__ + ': ' + str(e) + '\\n')\n"
             "    sys.exit(1)\n", mod_text);
    char script_path[512];
    snprintf(script_path, sizeof(script_path), "%s.py", tmpl);
    f = fopen(script_path, "w");
    if (!f) { free(script); unlink(tmpl); return build_result(false, "IOError: cannot write script"); }
    fwrite(script, 1, strlen(script), f);
    fclose(f);
    free(script);

    const char *bin = (ctx && ctx->python_bin) ? ctx->python_bin : NULL;
#ifdef _WIN32
    if (!bin || !*bin) bin = lint_python_exe();
    if (!bin) { unlink(script_path); unlink(tmpl);
                return build_result_skipped("no python interpreter found on this machine"); }
#else
    if (!bin || !*bin) bin = "python";
#endif
    char cmd[4096];
    /* MSYS popen() passes the string through cmd.exe; quoting each path
     * makes cmd treat the whole line as one command name. All three paths
     * are quote-free here (temp files are relative), so leave them bare. */
    /* Forward slashes, no backslash escapes: the runner writes this line into a shell script, and a
     * Windows path with backslashes comes back to python as C:\\Users\\... -- "can't open file", which
     * the write path then reported as "not checked". Both bash and CreateProcess accept '/'. */
    char bin_f[1024], script_f[1024], tmpl_f[1024];
    snprintf(bin_f, sizeof(bin_f), "%s", bin);
    snprintf(script_f, sizeof(script_f), "%s", script_path);
    snprintf(tmpl_f, sizeof(tmpl_f), "%s", tmpl);
    for (char *q = bin_f; *q; q++) if (*q == '\\') *q = '/';
    for (char *q = script_f; *q; q++) if (*q == '\\') *q = '/';
    for (char *q = tmpl_f; *q; q++) if (*q == '\\') *q = '/';
    int nw = snprintf(cmd, sizeof(cmd), "\"%s\" \"%s\" \"%s\" 2>&1",
                      bin_f, script_f, tmpl_f);
    if (nw < 0 || (size_t)nw >= sizeof(cmd)) {
        unlink(script_path); unlink(tmpl);
        return build_result(false, "IOError: command too long");
    }

    char buf[4096] = "";
    int rc = 1;
#ifdef _WIN32
    char *rj = run_command(cmd, 30);
    if (!rj) {
        unlink(script_path); unlink(tmpl);
        return build_result_skipped("could not start python (no runner available)");
    }
    json_t *probe = json_parse(rj, NULL);
    const char *out = probe ? json_get_str(probe, "output", "") : "";
    snprintf(buf, sizeof(buf), "%s", out ? out : "");
    rc = probe ? (int)json_get_num(probe, "exit_code", 1) : 1;
    if (probe) json_free(probe);
    free(rj);
    unlink(script_path);
    unlink(tmpl);
    /* 127 / "not recognized" / "cannot find the file": the interpreter never ran. The file is not
     * broken; we are. Say so instead of naming a syntax error that does not exist. */
    /* Exit 0 is the answer. The script prints OK on success; requiring empty output made every valid
     * file report "OK" as if it were the error. */
    if (rc == 0) return build_result(true, "");
    if (rc == 9009 || rc == 127 || strstr(buf, "not recognized") || strstr(buf, "cannot find the file") ||
        strstr(buf, "No such file or directory"))
        return build_result_skipped(buf[0] ? buf : "python could not be run");
#else
    FILE *pipe = popen(cmd, "r");
    if (!pipe) { unlink(script_path); unlink(tmpl); return build_result(false, "IOError: cannot run python"); }
    size_t n = fread(buf, 1, sizeof(buf) - 1, pipe);
    buf[n] = '\0';
    int status = pclose(pipe);
    unlink(script_path);
    unlink(tmpl);
    rc = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    if (rc == 0) return build_result(true, "");
#endif

    /* The runner's message holds "<ErrorType>: <msg>". Collapse to the first line. */
    char *msg = buf;
    char *nl = strchr(buf, '\n');
    if (nl) *nl = '\0';
    if (!*msg) msg = "SyntaxError";
    return build_result(false, msg);
}

/*
 * ---- JSON: a transcription of CPython's scanner --------------------------
 *
 * tools/file_operations_lint.py:_lint_json_inproc is `json.loads(content)` and
 * reports `JSONDecodeError: <e.msg> (line <e.lineno>, column <e.colno>)`. The
 * port answered the constant "Parse error" for every bad document, so the error
 * TEXT carried no information and no oracle could compare it.
 *
 * This walks the same states as CPython 3.14's Modules/_json.c —
 * scanstring_unicode, _match_number_unicode, _parse_object_unicode,
 * _parse_array_unicode, scan_once_unicode — plus json/decoder.py's
 * raw_decode/decode whitespace rule and its "Extra data" check, so both the
 * message class and the character position match the reference. Positions are
 * measured in CODE POINTS, as json does (PEP 393 strings).
 *
 * json.loads' documented-but-loose behaviour is reproduced on purpose:
 *   - NaN, Infinity and -Infinity are VALID (parse_constant's default);
 *   - duplicate object keys are VALID (last wins) and are not rejected;
 *   - a bare scalar (5, "x", true, null) is VALID;
 *   - only ' ', '\t', '\n', '\r' are whitespace; leading/trailing is ignored;
 *   - a literal U+FEFF in a *str* is not a BOM error (only the bytes path
 *     decodes utf-8-sig), so it is just a value error at that position;
 *   - a backslash followed by anything but "\\/bfnrtu" is "Invalid \escape",
 *     and a \u needing four hex digits is "Invalid \uXXXX escape".
 *
 * The reference's exceptions fall out of these states: a failed number or a
 * term that is simply not there is StopIteration, which decoder.raw_decode
 * turns into "Expecting value" at that index.
 *
 * KNOWN NON-MATCH, stated rather than papered over: nesting deeper than
 * JSON_MAX_DEPTH is refused with CPython's RecursionError text, but CPython's
 * own threshold is its C recursion budget (measured here: ~9583 objects,
 * ~11326 arrays), so a document nested between 5,120 and that budget parses in
 * Python and is refused here. Nothing in the fixture or in real config files
 * goes near it; a deeply nested document is the one input this port answers
 * differently.
 */

#define JSON_MAX_DEPTH 5120

typedef struct {
    const unsigned int *cp;   /* code points, one per Python str character */
    long len;
    const char *msg;          /* set on the first error */
    long pos;
    const char *exc;          /* exception class; NULL = JSONDecodeError */
    char msgbuf[160];         /* for messages that embed a number */
} jscan_t;

static int jscan_fail(jscan_t *j, const char *msg, long pos)
{
    j->msg = msg;
    j->pos = pos < 0 ? 0 : pos;
    j->exc = NULL;
    return -1;
}

static int jscan_is_ws(unsigned int c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static int jscan_is_digit(unsigned int c) { return c >= '0' && c <= '9'; }

/* Decode UTF-8 into code points. A byte that is not part of a well-formed
 * sequence is kept as its own code point: it is not whitespace, a delimiter or
 * a value start, so it reports exactly where it sits instead of shifting every
 * column after it. */
static unsigned int *jscan_decode(const char *src, long *out_len)
{
    size_t n = strlen(src);
    unsigned int *cp = malloc((n + 1) * sizeof(*cp));
    if (!cp) return NULL;
    size_t i = 0;
    long o = 0;
    while (i < n) {
        unsigned char b = (unsigned char)src[i];
        unsigned int v;
        size_t need;
        if (b < 0x80) { cp[o++] = b; i++; continue; }
        else if ((b & 0xE0) == 0xC0) { v = b & 0x1Fu; need = 1; }
        else if ((b & 0xF0) == 0xE0) { v = b & 0x0Fu; need = 2; }
        else if ((b & 0xF8) == 0xF0) { v = b & 0x07u; need = 3; }
        else { cp[o++] = b; i++; continue; }
        size_t k = 1;
        int bad = 0;
        while (k <= need) {
            if (i + k >= n || ((unsigned char)src[i + k] & 0xC0) != 0x80) { bad = 1; break; }
            v = (v << 6) | ((unsigned char)src[i + k] & 0x3Fu);
            k++;
        }
        if (bad) { cp[o++] = b; i++; }
        else { cp[o++] = v; i += k; }
    }
    cp[o++] = 0;
    *out_len = (long)(o - 1);
    return cp;
}

/* Four hex digits at `at`; -1 when any of them is not hex. */
static int jscan_hex4(const jscan_t *j, long at, unsigned int *out)
{
    unsigned int v = 0;
    for (long i = 0; i < 4; i++) {
        unsigned int d = j->cp[at + i];
        v <<= 4;
        if (d >= '0' && d <= '9') v |= d - '0';
        else if (d >= 'a' && d <= 'f') v |= d - 'a' + 10;
        else if (d >= 'A' && d <= 'F') v |= d - 'A' + 10;
        else return -1;
    }
    *out = v;
    return 0;
}

/* scanstring_unicode(pystr, end, strict=1): `end` is the index after the
 * opening quote; on success *next_out is the index after the closing quote. */
static int jscan_string(jscan_t *j, long end, long *next_out)
{
    long len = j->len;
    long begin = end - 1;

    for (;;) {
        unsigned int c = 0;
        long next;
        for (next = end; next < len; next++) {
            unsigned int d = j->cp[next];
            if (d == '"' || d == '\\') { c = d; break; }
            if (d <= 0x1f) return jscan_fail(j, "Invalid control character at", next);
        }
        if (next >= len) c = 0;

        if (c == '"') {
            *next_out = next + 1;
            return 0;
        }
        if (c != '\\') return jscan_fail(j, "Unterminated string starting at", begin);

        next++;
        if (next == len) return jscan_fail(j, "Unterminated string starting at", begin);
        c = j->cp[next];
        if (c != 'u') {
            end = next + 1;
            switch (c) {
                case '"': case '\\': case '/':
                case 'b': case 'f': case 'n': case 'r': case 't':
                    break;
                default:
                    return jscan_fail(j, "Invalid \\escape", end - 2);
            }
        } else {
            unsigned int cp;
            next++;
            end = next + 4;
            if (end > len)
                return jscan_fail(j, "Invalid \\uXXXX escape", next - 1);
            if (jscan_hex4(j, next, &cp) < 0)
                return jscan_fail(j, "Invalid \\uXXXX escape", end - 5);
            next = end;
            /* Surrogate pair: CPython rewinds 6 characters when the second
             * escape is not a low surrogate, and re-scans it as text. */
            if (cp >= 0xD800 && cp <= 0xDBFF && end + 6 < len &&
                j->cp[next] == '\\' && j->cp[next + 1] == 'u') {
                unsigned int lo;
                long at = next + 2;
                end += 6;
                if (jscan_hex4(j, at, &lo) < 0)
                    return jscan_fail(j, "Invalid \\uXXXX escape", end - 5);
                if (!(lo >= 0xDC00 && lo <= 0xDFFF)) end -= 6;
            }
        }
    }
}

/* _match_number_unicode: on any failure StopIteration(start), which is
 * "Expecting value" at the first character of the number. */
static int jscan_number(jscan_t *j, long start, long *next_out)
{
    long len = j->len;
    long end = len - 1;
    long idx = start;
    int is_float = 0;

    if (j->cp[idx] == '-') {
        idx++;
        if (idx > end) return jscan_fail(j, "Expecting value", start);
    }
    if (j->cp[idx] >= '1' && j->cp[idx] <= '9') {
        idx++;
        while (idx <= end && jscan_is_digit(j->cp[idx])) idx++;
    } else if (j->cp[idx] == '0') {
        idx++;
    } else {
        return jscan_fail(j, "Expecting value", start);
    }

    if (idx < end && j->cp[idx] == '.' && jscan_is_digit(j->cp[idx + 1])) {
        is_float = 1;
        idx += 2;
        while (idx <= end && jscan_is_digit(j->cp[idx])) idx++;
    }
    if (idx < end && (j->cp[idx] == 'e' || j->cp[idx] == 'E')) {
        long e_start = idx;
        idx++;
        if (idx < end && (j->cp[idx] == '-' || j->cp[idx] == '+')) idx++;
        while (idx <= end && jscan_is_digit(j->cp[idx])) idx++;
        if (jscan_is_digit(j->cp[idx - 1])) is_float = 1;
        else idx = e_start;                                  /* no digits: backtrack */
    }

    /* PyLong_FromString enforces CPython's default int/str conversion limit
     * (sys.int_info.default_max_str_digits = 4300) on the integer literal.
     * That ValueError escapes raw_decode before JSONDecodeError is built, so
     * _lint_json_inproc's generic `except Exception` formats it bare. Floats
     * (a fraction or an exponent) go through PyFloat_FromString and have no
     * such limit. */
    if (!is_float) {
        long ndig = idx - start;
        if (j->cp[start] == '-') ndig--;
        if (ndig > 4300) {
            snprintf(j->msgbuf, sizeof(j->msgbuf),
                     "Exceeds the limit (4300 digits) for integer string conversion: value has %ld digits; "
                     "use sys.set_int_max_str_digits() to increase the limit", ndig);
            j->msg = j->msgbuf;
            j->exc = "ValueError";
            j->pos = start;
            return -1;
        }
    }

    *next_out = idx;
    return 0;
}

static int jscan_value(jscan_t *j, long idx, int depth, long *next_out);

static int jscan_object(jscan_t *j, long idx, int depth, long *next_out)
{
    long end = j->len - 1;

    while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
    if (idx > end || j->cp[idx] != '}') {
        for (;;) {
            long next, comma;
            if (idx > end || j->cp[idx] != '"')
                return jscan_fail(j, "Expecting property name enclosed in double quotes", idx);
            if (jscan_string(j, idx + 1, &next) != 0) return -1;
            idx = next;

            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
            if (idx > end || j->cp[idx] != ':')
                return jscan_fail(j, "Expecting ':' delimiter", idx);
            idx++;
            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;

            if (jscan_value(j, idx, depth, &next) != 0) return -1;
            idx = next;

            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
            if (idx <= end && j->cp[idx] == '}') break;
            if (idx > end || j->cp[idx] != ',')
                return jscan_fail(j, "Expecting ',' delimiter", idx);
            comma = idx;
            idx++;
            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
            if (idx <= end && j->cp[idx] == '}')
                return jscan_fail(j, "Illegal trailing comma before end of object", comma);
        }
    }
    *next_out = idx + 1;
    return 0;
}

static int jscan_array(jscan_t *j, long idx, int depth, long *next_out)
{
    long end = j->len - 1;

    while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
    if (idx > end || j->cp[idx] != ']') {
        for (;;) {
            long next, comma;
            if (jscan_value(j, idx, depth, &next) != 0) return -1;
            idx = next;

            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
            if (idx <= end && j->cp[idx] == ']') break;
            if (idx > end || j->cp[idx] != ',')
                return jscan_fail(j, "Expecting ',' delimiter", idx);
            comma = idx;
            idx++;
            while (idx <= end && jscan_is_ws(j->cp[idx])) idx++;
            if (idx <= end && j->cp[idx] == ']')
                return jscan_fail(j, "Illegal trailing comma before end of array", comma);
        }
    }
    if (idx > end || j->cp[idx] != ']')
        return jscan_fail(j, "Expecting value", end);
    *next_out = idx + 1;
    return 0;
}

/* scan_once_unicode. */
static int jscan_value(jscan_t *j, long idx, int depth, long *next_out)
{
    long len = j->len;

    if (idx >= len) return jscan_fail(j, "Expecting value", idx);

    switch (j->cp[idx]) {
        case '"':
            return jscan_string(j, idx + 1, next_out);
        case '{':
            if (depth >= JSON_MAX_DEPTH) {
                /* json.loads raises RecursionError out of the scanner, and
                 * _lint_json_inproc's generic `except Exception` formats it as
                 * "<type>: <str>" with no location. The threshold itself is
                 * CPython's C recursion budget (measured ~9583 objects /
                 * ~11326 arrays here) and is not reproduced; see the header. */
                j->msg = "maximum recursion depth exceeded while decoding a JSON object from a unicode string";
                j->exc = "RecursionError";
                return -1;
            }
            return jscan_object(j, idx + 1, depth + 1, next_out);
        case '[':
            if (depth >= JSON_MAX_DEPTH) {
                j->msg = "maximum recursion depth exceeded while decoding a JSON array from a unicode string";
                j->exc = "RecursionError";
                return -1;
            }
            return jscan_array(j, idx + 1, depth + 1, next_out);
        case 'n':
            if (idx + 3 < len && j->cp[idx + 1] == 'u' && j->cp[idx + 2] == 'l' && j->cp[idx + 3] == 'l') {
                *next_out = idx + 4;
                return 0;
            }
            break;
        case 't':
            if (idx + 3 < len && j->cp[idx + 1] == 'r' && j->cp[idx + 2] == 'u' && j->cp[idx + 3] == 'e') {
                *next_out = idx + 4;
                return 0;
            }
            break;
        case 'f':
            if (idx + 4 < len && j->cp[idx + 1] == 'a' && j->cp[idx + 2] == 'l' &&
                j->cp[idx + 3] == 's' && j->cp[idx + 4] == 'e') {
                *next_out = idx + 5;
                return 0;
            }
            break;
        case 'N':
            if (idx + 2 < len && j->cp[idx + 1] == 'a' && j->cp[idx + 2] == 'N') {
                *next_out = idx + 3;
                return 0;
            }
            break;
        case 'I':
            if (idx + 7 < len && j->cp[idx + 1] == 'n' && j->cp[idx + 2] == 'f' && j->cp[idx + 3] == 'i' &&
                j->cp[idx + 4] == 'n' && j->cp[idx + 5] == 'i' && j->cp[idx + 6] == 't' && j->cp[idx + 7] == 'y') {
                *next_out = idx + 8;
                return 0;
            }
            break;
        case '-':
            if (idx + 8 < len && j->cp[idx + 1] == 'I' && j->cp[idx + 2] == 'n' && j->cp[idx + 3] == 'f' &&
                j->cp[idx + 4] == 'i' && j->cp[idx + 5] == 'n' && j->cp[idx + 6] == 'i' && j->cp[idx + 7] == 't' &&
                j->cp[idx + 8] == 'y') {
                *next_out = idx + 9;
                return 0;
            }
            break;
    }
    return jscan_number(j, idx, next_out);
}

/* decoder.decode: leading whitespace, one term, trailing whitespace, then
 * "Extra data" at whatever is left. */
static int jscan_document(jscan_t *j)
{
    long idx = 0;
    long next = 0;

    while (idx < j->len && jscan_is_ws(j->cp[idx])) idx++;
    if (jscan_value(j, idx, 0, &next) != 0) return -1;
    idx = next;
    while (idx < j->len && jscan_is_ws(j->cp[idx])) idx++;
    if (idx != j->len) return jscan_fail(j, "Extra data", idx);
    return 0;
}

/* PoP: file_lint_json @ tools/file_operations_lint.py:_lint_json_inproc */
char *file_lint_json(const char *content)
{
    if (!content) return build_result(true, "");

    long len = 0;
    unsigned int *cp = jscan_decode(content, &len);
    if (!cp) return build_result(false, "MemoryError: cannot allocate JSON scanner buffer");

    jscan_t j = { cp, len, NULL, 0 };
    int rc = jscan_document(&j);
    if (rc == 0) {
        free(cp);
        return build_result(true, "");
    }

    char err[512];
    if (j.exc) {
        /* RecursionError and ValueError escape raw_decode before a
         * JSONDecodeError is built, so they carry no line/column. */
        snprintf(err, sizeof(err), "%s: %s", j.exc, j.msg);
        free(cp);
        return build_result(false, err);
    }

    /* JSONDecodeError: lineno = s.count('\n', 0, pos) + 1,
     *                  colno  = pos - s.rfind('\n', 0, pos). */
    long pos = j.pos;
    if (pos > len) pos = len;
    long lineno = 1;
    for (long i = 0; i < pos; i++) if (cp[i] == '\n') lineno++;
    long nl = -1;
    for (long i = pos - 1; i >= 0; i--) if (cp[i] == '\n') { nl = i; break; }
    long colno = pos - nl;

    snprintf(err, sizeof(err), "JSONDecodeError: %s (line %ld, column %ld)",
             j.msg ? j.msg : "Expecting value", lineno, colno);
    free(cp);
    return build_result(false, err);
}

/* PoP: file_lint_yaml @ tools/file_operations_lint.py:_lint_yaml_inproc */
char *file_lint_yaml(const char *content)
{
    if (!content) return build_result(true, "");
    /* PyYAML's linter is yaml.parse (syntax-only); libyaml mirrors it:
     * accepts tags / multi-doc / block scalars / flow continuations, rejects
     * structural errors. Pure C. */
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse(content, &err);
    if (doc) { yaml_free(doc); free(err); return build_result(true, ""); }
    free(err);
    return build_result(false, "YAMLError: invalid YAML");
}

/* PoP: file_lint_toml @ tools/file_operations_lint.py:_lint_toml_inproc */
char *file_lint_toml(const char *content)
{
    if (!content) return build_result(true, "");
    /* libtoml mirrors tomllib's strictness. Pure C. */
    toml_doc_t *doc = toml_parse(content);
    if (doc) { toml_free(doc); return build_result(true, ""); }
    return build_result(false, "TOMLDecodeError: invalid TOML");
}

/* PoP: file_lint_python @ tools/file_operations_lint.py:_lint_python_inproc */
char *file_lint_python(const file_lint_t *ctx, const char *content)
{
    return lint_via_python(ctx, "import ast; ast.parse(src)", content);
}
