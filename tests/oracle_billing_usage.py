#!/usr/bin/env python3
"""Oracle for agent/billing_usage.py (ported in src/agent/billing_usage.c).

The harness (tests/t_port_billing_usage.c) emits one JSON line per case:
    {"op":"renews","case":<id>,"in":{"value":s|null},"out":s|null}
    {"op":"model","case":<id>,"in":{"account":{...}|null},"out":<projection>}
This recomputes `want` from the LIVE module — format_renews() and
usage_model_from_account() — and grades the port against it.

The account object is the JSON form of NousPortalAccountInfo. `logged_in`,
`paid_service_access_info` and `subscription` are read with getattr by the live function, so they
are rebuilt as attribute objects; `usage_window` is read with `.get`/getattr and is therefore
passed through as the plain dict (exactly how the portal dataclass and the dict form both read).
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    import agent.billing_usage as bu               # noqa: E402
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


class _Attr:
    """Object with arbitrary attributes (mimics the portal dataclass)."""

    def __init__(self, **kw):
        for k, v in kw.items():
            setattr(self, k, v)

    def __repr__(self):
        return f"_Attr({self.__dict__})"


_MISSING = object()


def _account(info):
    if info is None:
        return None
    access = info.get("paid_service_access_info")
    access = _Attr(**access) if isinstance(access, dict) else None
    sub = info.get("subscription")
    sub = _Attr(**sub) if isinstance(sub, dict) else None
    return _Attr(
        logged_in=info.get("logged_in", False),
        # Absent and explicit-null are the same None to getattr(..., None): only a literal JSON
        # false makes `paid is False` true (the "depleted" branch).
        paid_service_access=info.get("paid_service_access"),
        paid_service_access_info=access,
        subscription=sub,
        usage_window=info.get("usage_window"),
    )


def _bar(bar):
    if bar is None:
        return None
    return {
        "kind": bar.kind,
        "remaining_usd": bar.remaining_usd,
        "total_usd": bar.total_usd,
        "spent_usd": bar.spent_usd,
        "pct_used": bar.pct_used,
        "fill_fraction": bar.fill_fraction,
    }


def project(m):
    return {
        "available": m.available,
        "status": m.status,
        "plan_name": m.plan_name,
        "renews_at": m.renews_at,
        "renews_display": m.renews_display,
        "subscription_remaining_usd": m.subscription_remaining_usd,
        "topup_remaining_usd": m.topup_remaining_usd,
        "total_spendable_usd": m.total_spendable_usd,
        "has_topup": m.has_topup,
        "plan_bar": _bar(m.plan_bar),
        "topup_bar": _bar(m.topup_bar),
    }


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
        op = c.get("op") or c.get("func")
        i = c.get("in") or {}
        try:
            if op == "renews":
                want = bu.format_renews(i.get("value"))
            elif op == "model":
                want = project(bu.usage_model_from_account(_account(i.get("account"))))
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({op}): python raised {exc!r}")
            mism += 1
            continue
        raw = c["out"]
        if raw != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({op}): C={str(c['out'])[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE billing_usage: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE billing_usage: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
