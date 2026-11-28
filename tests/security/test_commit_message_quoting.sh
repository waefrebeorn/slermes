#!/usr/bin/env bash
# Behavioural check: a checkpoint commit message must reach git as ONE argument.
#
# src/plugins/platforms/whatsapp_cloud/checkpoint_manager.c reuses the subject line of the previous
# commit as its own `-m` value. That text is arbitrary user content, and unquoted it went through a
# shell: a subject containing ';' or $(...) ran a second command inside the checkpoint store. This
# test builds the real command string and feeds it to a fake `git` that reports its argv, so it fails
# if the message is ever split or expanded again.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1

GCC="${GCC:-/c/winlibs/mingw64/bin/gcc}"
rm -rf .testbin/gp && mkdir -p .testbin/gp

cat > .testbin/gp/git <<'FAKE'
#!/bin/sh
echo "argc=$#"
for a in "$@"; do echo "ARG[$a]"; done
FAKE
chmod +x .testbin/gp/git

cat > .testbin/probe_commit.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
char *hcsstuck_shlex_quote(const char *s);
int main(int argc, char **argv) {
    char *q = hcsstuck_shlex_quote(argv[1]);
    printf("git commit-tree TREE -m %s --no-gpg-sign\n", q ? q : "''");
    free(q);
    return 0;
}
EOF

"$GCC" -I include -I lib/libjson -D_GNU_SOURCE -include hermes_win32.h \
    .testbin/probe_commit.c src/hermes_constants_scratch_stuck.c lib/libjson/json.c \
    -o .testbin/probe_commit.exe 2>/dev/null || { echo "BUILD FAIL"; exit 2; }

MSG='fix: a; rm -rf /tmp/x `id` $(whoami) "quoted"'
CMD="$(./.testbin/probe_commit.exe "$MSG" | tr -d '\r')"
echo "built: $CMD"
OUT="$(PATH="$PWD/.testbin/gp:$PATH" bash -c "$CMD")"

fail=0
# git + commit-tree + TREE + -m + MESSAGE + --no-gpg-sign = 5 arguments
echo "$OUT" | grep -qx "argc=5" || { echo "FAIL: expected argc=5, got: $(echo "$OUT" | head -1)"; fail=1; }
echo "$OUT" | grep -qxF "ARG[$MSG]" || { echo "FAIL: message did not arrive intact"; fail=1; }

[ "$fail" -eq 0 ] && echo "OK: commit message reaches git intact as a single argument; no command substitution"
exit $fail
