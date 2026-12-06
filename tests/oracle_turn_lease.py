#!/usr/bin/env python3
"""Oracle for gateway/turn_lease.py formatting helpers.

tests/t_port_turn_lease.c ports three pure helpers:

  holder  tls_holder_desc(key, gen, present)   <- turn_lease._holder_desc(token)
  repr    tls_token_repr(sid, key, gen, rel)   <- repr(TurnLeaseToken(...))
  tout    tls_timeout_msg(sid, key, gen, wait) <- str(TurnLeaseTimeoutError(...))

_holder_desc answers with a tuple; the harness prints it as the JSON array
``[owner_key, generation]`` (``["?", "?"]`` for no holder), so the oracle
converts the live tuple to a list. The repr case rebuilds a real
TurnLeaseToken (its __init__ takes the concrete lease, which repr never
reads) and sets ``released`` to the flag the case records.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

from gateway import turn_lease as tl                    # noqa: E402
import os


def main() -> int:
    total = mism = 0
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            c = json.loads(line)
        except ValueError:
            continue
        fam = c.get("family")
        if fam not in ("holder", "repr", "tout"):
            continue
        total += 1
        try:
            if fam == "holder":
                token = None
                if c.get("present"):
                    token = tl.TurnLeaseToken(c.get("key") or "",
                                              c.get("key") or "",
                                              int(c.get("gen") or 0), None)
                want = list(tl._holder_desc(token))
            elif fam == "repr":
                token = tl.TurnLeaseToken(c.get("sid") or "", c.get("key") or "",
                                          int(c.get("gen") or 0), None)
                token.released = bool(c.get("rel"))
                want = repr(token)
            else:
                want = str(tl.TurnLeaseTimeoutError(
                    c.get("sid") or "", owner_key=c.get("key") or "",
                    generation=int(c.get("gen") or 0),
                    wait_seconds=float(c.get("wait"))))
        except Exception as exc:                        # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
            mism += 1
            continue
        raw = c.get("out")
        if isinstance(raw, dict) and set(raw) == {"str"}:
            raw = raw["str"]
        if raw != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fam}): C={str(raw)[:200]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE turn_lease: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE turn_lease: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
