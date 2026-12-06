#!/usr/bin/env python3
"""Oracle for agent/outbound_webhooks.py delivery-shape helpers.

Live import of the quarry module; the runtime facts the port takes as
parameters are pinned per case:

  ser  _serialize_payload  -> profile / timestamp / _payload_fields(kwargs)
  del  _build_delivery      -> the resolved label and the HMAC secret
  par  _parse_single_target -> VALID_HOOKS, the tool-scoped set, env secret

Key ORDER is compared as well as content: the body is HMAC-signed, so wire
order is part of the contract and a dict-equality check would hide a reorder.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    import agent.outbound_webhooks as ow
    import agent.secret_scope as secret_scope
    import hermes_cli.plugins as plugins
    import hermes_cli.profiles as profiles
except ImportError:                                        # pragma: no cover
    import os
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


class _Target:
    """The resolved target shape _build_delivery reads (label already applied)."""

    def __init__(self, url, label, secret, timeout):
        self.url, self.label = url, label
        self.secret, self.timeout = secret, timeout


def _as_obj(raw):
    if isinstance(raw, str):
        return json.loads(raw)
    return raw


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
            if fam == "ser":
                extra = _as_obj(c["extra"]) or {}
                ow._payload_fields = lambda kwargs, _e=extra: _e
                ow._utc_now_iso = lambda _t=c["ts"]: _t
                profiles.get_active_profile_name = lambda _p=c["prof"]: _p
                body = ow._serialize_payload(c["event"], {}, c["did"])
                want = json.loads(body.decode("utf-8"))
                got = _as_obj(c["out"])
                if got != want or list(got) != list(want):
                    mism += 1
                    print(f"MISMATCH ser {c.get('case')}: C={got} PY={want}"
                          f" orderC={list(got)} orderPY={list(want)}"[:400])
                continue
            if fam == "del":
                tgt = _Target(c["url"], c["label"], c["secret"] or None,
                              c["timeout"])
                want = ow._build_delivery(c["event"], tgt,
                                          c["body"].encode("utf-8"), c["did"])
                want["body"] = want["body"].decode("utf-8")
                got = _as_obj(c["out"])
                if got != want:
                    mism += 1
                    print(f"MISMATCH del {c.get('case')}: C={got} PY={want}"[:400])
                continue
            if fam == "par":
                plugins.VALID_HOOKS = set(_as_obj(c["valid"]))
                ow._TOOL_SCOPED_EVENTS = frozenset(_as_obj(c["tscoped"]))
                secret_scope.get_secret = lambda name, default="", _v=c["env"]: _v
                raw = json.loads(c["raw"]) if isinstance(c["raw"], str) else c["raw"]
                tgt = ow._parse_single_target(0, raw)
                if tgt is None:
                    want = None
                else:
                    want = {"url": tgt.url, "events": list(tgt.events),
                            "name": tgt.name, "timeout": tgt.timeout}
                    if tgt.secret is not None:
                        want["secret"] = tgt.secret
                    if tgt.matcher is not None:
                        want["matcher"] = tgt.matcher
                got = _as_obj(c["out"])
                if got != want:
                    mism += 1
                    print(f"MISMATCH par {c.get('case')}: C={got} PY={want}"
                          f" raw={str(c['raw'])[:120]}"[:400])
                continue
        except Exception as exc:                            # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
            mism += 1
            continue
    if total == 0:
        print("ORACLE outbound_webhooks: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE outbound_webhooks: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
