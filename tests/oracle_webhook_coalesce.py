#!/usr/bin/env python3
"""Oracle for the pure core of gateway/platforms/webhook_coalesce.py.

Recomputes every case from the LIVE module (executed straight from the quarry
file, so no gateway package import can drag in aiohttp). The three ported
surfaces are:

  pn  PendingEvent.prompt_with_note()      -> prompt text with/without the note
  gk  WebhookCoalescer.group_key() tail    -> "{route}|{rendered}" or None
  vc  validate_coalesce_config()           -> ValueError text (or none)

gk takes `rendered` as its input because the site's render callback is runtime
IO and stays unported; the coalescer is built with a render that returns that
already-rendered key, so the LIVE placeholder/prefix logic runs unchanged.
"""
import importlib.util
import json
import sys
import os

SRC = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "gateway/platforms/webhook_coalesce.py")
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    _spec = importlib.util.spec_from_file_location("wc_live", SRC)
    wc = importlib.util.module_from_spec(_spec)
    sys.modules["wc_live"] = wc
    _spec.loader.exec_module(wc)
except Exception as exc:                                   # pragma: no cover
    print(f"ORACLE webhook_coalesce: 0 cases (live module unimportable: {exc!r})")
    sys.exit(1)


def _coalescer(rendered):
    return wc.WebhookCoalescer(lambda *a, **k: None, lambda *a, **k: rendered)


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
        total += 1
        fam = c.get("family")
        try:
            if fam == "pn":
                ev = wc.PendingEvent(payload={}, prompt=c["prompt"], delivery_id="d",
                                     first_at=0.0, count=c["count"],
                                     dispatch_kwargs={})
                want = ev.prompt_with_note()
            elif fam == "gk":
                want = _coalescer(c["rendered"]).group_key(
                    c["route"], "{key}", {}, "evt")
            elif fam == "vc":
                try:
                    wc.validate_coalesce_config(c["route_name"],
                                                json.loads(c["route"]))
                    want, err = None, None
                except ValueError as exc:
                    want = err = str(exc)
                want_code_none = err is None
            else:
                continue
        except Exception as exc:                           # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
            mism += 1
            continue
        if fam == "vc":
            if c["err"] != want:
                mism += 1
                print(f"MISMATCH {c.get('case')} (vc): C={c['err']!r} PY={want!r}")
            elif (c["code"] == 0) != want_code_none:
                mism += 1
                print(f"MISMATCH {c.get('case')} (vc): C code={c['code']} but "
                      f"err present={not want_code_none}")
            continue
        if c["out"] != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fam}): C={c['out']!r} PY={want!r}"[:400])
    if total == 0:
        print("ORACLE webhook_coalesce: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE webhook_coalesce: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
