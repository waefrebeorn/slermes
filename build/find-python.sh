#!/bin/sh
# Resolve a Python 3 interpreter for this checkout, without hardcoding a machine.
#
# The workflows used to call `python3` directly. On a box where that name is not on PATH every one
# of them fails with "python3: command not found" -- which reads as seven broken workflows rather
# than one unresolved dependency.
#
# Order: explicit override, then a repo-local virtualenv, then the usual names, then the Windows
# launcher. Prints the interpreter path and exits 0, or prints nothing and exits 1.
set -u

# 1. operator override
for var in SLERMES_PYTHON PYTHON; do
    eval "cand=\${$var:-}"
    if [ -n "${cand:-}" ] && command -v "$cand" >/dev/null 2>&1; then
        command -v "$cand"
        exit 0
    fi
done

# 1b. a repo-local pointer written once by the operator (gitignored: build/python.path)
if [ -f build/python.path ]; then
    cand=$(tr -d '\r\n' < build/python.path)
    if [ -n "$cand" ]; then
        if [ -x "$cand" ] || command -v "$cand" >/dev/null 2>&1; then
            printf '%s\n' "$cand"
            exit 0
        fi
    fi
fi

# 2. a virtualenv inside the checkout
for cand in .venv/Scripts/python.exe .venv/bin/python venv/Scripts/python.exe venv/bin/python; do
    if [ -x "$cand" ]; then
        printf '%s\n' "$cand"
        exit 0
    fi
done

# 3. the names people expect, newest first
for cand in python3 python3.13 python3.12 python3.11 python; do
    if command -v "$cand" >/dev/null 2>&1; then
        command -v "$cand"
        exit 0
    fi
done

# 4. the Windows launcher
if command -v py >/dev/null 2>&1; then
    if py -3 -c 'import sys' >/dev/null 2>&1; then
        printf 'py -3\n'
        exit 0
    fi
fi

# 5. standard Windows install locations (a glob probe, not a fixed path)
for base in "${LOCALAPPDATA:-}/Programs/Python" "${USERPROFILE:-}/AppData/Local/Programs/Python" "${PROGRAMFILES:-}/Python" "/c/Python3"*; do
    [ -d "$base" ] || continue
    for cand in "$base"/Python3*/python.exe "$base"/python.exe; do
        if [ -x "$cand" ]; then
            printf '%s
' "$cand"
            exit 0
        fi
    done
done

exit 1
