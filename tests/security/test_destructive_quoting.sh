#!/usr/bin/env bash
# Behavioural check: the rm/cp/mv commands the C builds must act on exactly one path.
#
# The string-diff test (test_shell_quoting.sh) proves the rendering matches shlex.quote. This one
# proves the consequence: with a directory whose name contains a space, the built `rm -rf` removes
# that directory and NOT its parent or its sibling. Unquoted, `rm -rf /a/victim dir` means two
# arguments -- /a/victim and ./dir -- which for a real home path can delete unrelated trees.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1

GCC="${GCC:-/c/winlibs/mingw64/bin/gcc}"
BASE=".testbin/rmtest"
mkdir -p .testbin
rm -rf "$BASE"
mkdir -p "$BASE/victim dir/nested" "$BASE/keep"

cat > .testbin/destructive_probe.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
char *hcsstuck_shlex_quote(const char *s);
int main(int argc, char **argv) {
    char *q = hcsstuck_shlex_quote(argv[1]);
    printf("rm -rf %s\n", q ? q : "");
    free(q);
    return 0;
}
EOF

"$GCC" -I include -I lib/libjson -D_GNU_SOURCE -include hermes_win32.h \
    .testbin/destructive_probe.c src/hermes_constants_scratch_stuck.c lib/libjson/json.c \
    -o .testbin/destructive_probe.exe 2>/dev/null || { echo "BUILD FAIL"; exit 2; }

ABS="$(cd "$BASE" && pwd)/victim dir"
CMD="$(./.testbin/destructive_probe.exe "$ABS" | tr -d '\r')"
echo "built: $CMD"
bash -c "$CMD"

fail=0
[ -d "$BASE/victim dir" ] && { echo "FAIL: victim directory still exists"; fail=1; }
[ -d "$BASE/keep" ]       || { echo "FAIL: SIBLING was removed (unquoted word splitting)"; fail=1; }
[ -d "$BASE" ]            || { echo "FAIL: PARENT was removed"; fail=1; }

[ "$fail" -eq 0 ] && echo "OK: removed only the spaced path; sibling and parent intact"
exit $fail
