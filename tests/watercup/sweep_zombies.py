#!/usr/bin/env python3
"""Find and clear stray processes left by the measurement pipeline -- safely.

A gate wave that is interrupted, a build killed mid-link, or a harness that loops on stdin leaves processes behind:
`.testbin/bake_all/*.exe` still resident, `make`/`cc1`/`ld` hung on a locked object, an oracle waiting on input that will
never arrive. Those pin CPU, hold locks (`pipeline.lock` behaves differently) and make the next wave look slower than it
is. This finds them and, with --kill, removes them.

THE RULE THIS TOOL EXISTS TO RESPECT: never kill by image name. The Hermes gateway, this very agent and the user's
editor are all `python.exe`. Killing by name has taken the session down before. Every candidate is therefore judged on
its COMMAND LINE, its age, and its ancestry, and these are never touched:

  * this process and all of its ancestors
  * python processes are only ever KILLED with an explicit --kill-python. By default they are reported, never touched,
    whatever their classification: python.exe is the agent's own image name, and a path under .testbin does not make a
    python process safe to kill.
  * any command line carrying AGENT identity -- gateway, telegram, --profile, the agent's own module path -- is never
    touched. Deliberately NOT the word "hermes": every pipeline script runs from a venv under hermes-agent, so that
    filter excluded exactly the strays this tool exists to find (proven by a stray that reported as "no strays").
  * the shell, cmd, powershell, sshd, explorer and other host processes are never touched
  * anything younger than --min-age (a live wave looks exactly like strays for its first minutes)

  python tests/watercup/sweep_zombies.py             # report only
  python tests/watercup/sweep_zombies.py --kill      # remove what it found
  python tests/watercup/sweep_zombies.py --min-age 300 --kill

Exit code 1 when strays were found (dry) so it can gate a "clean before you start" step.
"""
import argparse
import os
import sys
import time

try:
    import psutil
except ImportError:
    print("psutil is required: python -m pip install psutil")
    sys.exit(2)

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace("\\", "/")
# Identity tokens of the AGENT/gateway itself. Deliberately NOT "hermes": every pipeline script runs from a venv whose
# path contains hermes-agent, so filtering on that word excluded exactly the strays this tool exists to find.
AGENT_TOKENS = ("gateway", "telegram", "--profile", "hermes-agent/agent", "hermes_agent", "sweep_zombies")
NEVER_TOKENS = AGENT_TOKENS
NEVER_NAMES = {"cmd.exe", "powershell.exe", "pwsh.exe", "bash.exe", "sh.exe", "mintty.exe", "windowsterminal.exe",
               "explorer.exe", "sshd.exe", "conhost.exe", "wininit.exe", "services.exe", "lsass.exe"}
BUILD_TOOLS = {"make.exe", "cc1.exe", "cc1plus.exe", "as.exe", "ld.exe", "collect2.exe", "ccache.exe"}


def ancestors():
    me = psutil.Process()
    chain = [me]
    for parent in me.parents():
        chain.append(parent)
    return {p.pid for p in chain}


def classify(p, min_age):
    """Return (kind, reason) for a stray, or (None, why-not)."""
    try:
        info = p.as_dict(attrs=["pid", "name", "cmdline", "create_time", "status"])
    except (psutil.NoSuchProcess, psutil.AccessDenied):
        return None, "gone"
    name = (info["name"] or "").lower()
    cmd = " ".join(info["cmdline"] or []).replace("\\", "/")
    low = cmd.lower()
    age = time.time() - (info["create_time"] or 0)

    if name in NEVER_NAMES or any(t in low for t in NEVER_TOKENS):
        return None, "excluded"
    if age < min_age:
        return None, f"too young ({age:.0f}s)"

    if "/.testbin/" in low or "\\.testbin\\" in low:
        return "ORPHAN_HARNESS", f"gate binary resident {age/60:.0f}m"
    if name in BUILD_TOOLS:
        return "STUCK_BUILD", f"{name} {age/60:.0f}m"
    if "python" in name and ("tests/oracle_" in low or "tests/watercup/" in low):
        return "STALE_ORACLE", f"oracle/runner {age/60:.0f}m"
    return None, "unrelated"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--kill", action="store_true")
    ap.add_argument("--kill-python", action="store_true", help="also kill stray python oracles/runners")
    ap.add_argument("--min-age", type=int, default=180, help="seconds before a process counts as stray")
    args = ap.parse_args()

    keep = ancestors() | {os.getpid()}
    found = []
    for p in psutil.process_iter():
        if p.pid in keep:
            continue
        kind, reason = classify(p, args.min_age)
        if not kind:
            continue
        try:
            cmd = " ".join(p.cmdline())[:120]
        except (psutil.NoSuchProcess, psutil.AccessDenied):
            cmd = "?"
        found.append((kind, p, reason, cmd))

    for kind, p, reason, cmd in sorted(found, key=lambda x: x[0]):
        print(f"{kind:15s} pid={p.pid:<7d} {reason:22s} {cmd}")

    if not found:
        print("no strays")
        return 0

    if not args.kill:
        print(f"\n{len(found)} stray(s) found. --kill removes build tools and gate binaries; --kill-python adds oracles.")
        return 1

    killed = skipped = 0
    for kind, p, reason, cmd in found:
        try:
            is_python = "python" in (p.name() or "").lower()
        except (psutil.NoSuchProcess, psutil.AccessDenied):
            is_python = True
        if is_python and not args.kill_python:
            # python.exe is the agent's own image name. Never removed unless the operator asked for it explicitly,
            # whatever the classification says -- a path under .testbin does not make a python process safe to kill.
            print(f"kept    pid={p.pid} ({kind}) -- pass --kill-python to remove")
            skipped += 1
            continue
        try:
            for child in p.children(recursive=True):
                child.kill()
            p.kill()
            killed += 1
            print(f"killed  pid={p.pid} ({kind})")
        except (psutil.NoSuchProcess, psutil.AccessDenied) as exc:
            print(f"could not kill pid={p.pid}: {exc}")
    print(f"\nkilled {killed}, kept {skipped}, of {len(found)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
