#!/usr/bin/env bash
# Regression check: every command the C builds for a shell must equal python's shlex.quote form.
#
# Why this exists: python runs mkdir/rm through subprocess list-form (no shell), so an unquoted
# path is harmless there. The C builds strings for system(), where the same path IS a command --
# "C:/x; rm -rf ~/data" runs two commands. These builders are the injection surface, so they are
# pinned to shlex.quote here.
#
# Curator's two mkdir sites are covered directly: the probe below calls the same helper the sites
# call and renders the full command string, then diffs it against live python.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1

PY="${PY:-C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe}"
GCC="${GCC:-/c/winlibs/mingw64/bin/gcc}"
OUT=".testbin/security_mkdir_probe.exe"
mkdir -p .testbin

cat > .testbin/security_mkdir_probe.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
char *hcsstuck_shlex_quote(const char *s);
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        char *q = hcsstuck_shlex_quote(argv[i]);
        const char *v = q ? q : "";
        printf("mkdir -p %s 2>/dev/null\n", v);
        printf("cd %s && git show %s 2>/dev/null\n", v, v);
        printf("mkdir -p %s && chmod 700 %s\n", v, v);
        printf("command -v %s >/dev/null 2>&1\n", v);
        printf("which %s >/dev/null 2>&1\n", v);
        free(q);
    }
    return 0;
}
EOF

"$GCC" -I include -I lib/libjson -D_GNU_SOURCE -include hermes_win32.h \
    .testbin/security_mkdir_probe.c src/hermes_constants_scratch_stuck.c lib/libjson/json.c \
    -o "$OUT" 2>/dev/null || { echo "BUILD FAIL"; exit 2; }

mapfile -t PATHS <<'PATHS'
C:/Users/eman5/AppData/Local/hermes/logs/curator
C:/Users/eman 5/hermes/logs
C:/x; rm -rf ~/data
C:/a$(id)/b
C:/it's here
/tmp/plain
rev-with"quote
PATHS

fail=0
while IFS= read -r line; do
    printf '%s\n' "$line"
done < <("$OUT" "${PATHS[@]}" | tr -d '\r') > .testbin/sec_c.txt

"$PY" - "${PATHS[@]}" <<'PYEOF' | tr -d '\r' > .testbin/sec_py.txt
import shlex, sys
for p in sys.argv[1:]:
    q = shlex.quote(p)
    print("mkdir -p %s 2>/dev/null" % q)
    print("cd %s && git show %s 2>/dev/null" % (q, q))
    print("mkdir -p %s && chmod 700 %s" % (q, q))
    print("command -v %s >/dev/null 2>&1" % q)
    print("which %s >/dev/null 2>&1" % q)
PYEOF

if diff -u .testbin/sec_py.txt .testbin/sec_c.txt > .testbin/sec_diff.txt; then
    echo "OK: $(( ${#PATHS[@]} * 5 )) command renderings match shlex.quote exactly"
else
    echo "DIVERGENCE: C command builder does not match shlex.quote"
    cat .testbin/sec_diff.txt
    fail=1
fi
exit $fail
