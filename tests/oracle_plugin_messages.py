#!/usr/bin/env python3
"""Oracle for the pure helpers of gateway/plugin_messages.py (_err/_fit/_supports_edit).

Each fact the harness passes is turned back into the object the live function
expects: _fit gets an adapter exposing the per-chat limit/measure pair, and
_supports_edit an adapter whose flag and ``edit_message`` binding are the two
facts.  The verdict is then the live function's own.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from gateway.plugin_messages import _err, _fit, _supports_edit
    from gateway.platforms.base import BasePlatformAdapter
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise


def _limited_adapter(limit):
    """A BasePlatformAdapter-shaped adapter whose chat limit is ``limit``."""
    return type("LimitedAdapter", (), {
        "max_message_length_for_chat": lambda self, chat_id: limit,
        "message_len_fn_for_chat": lambda self, chat_id: len,
    })()


def _editing_adapter(flag, has_custom):
    ns = {}
    if not flag:
        ns["SUPPORTS_MESSAGE_EDITING"] = False
    ns["edit_message"] = ((lambda self, *a, **k: None) if has_custom
                          else BasePlatformAdapter.edit_message)
    return type("EditingAdapter", (), ns)()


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
            if fam == "err":
                want = _err(c.get("code") or "", c.get("detail") or "")
            elif fam == "fit":
                want = _fit(_limited_adapter(c["limit"]), "oracle", c["text"])
            elif fam == "supp":
                want = _supports_edit(_editing_adapter(c["flag"], c["custom"]))
            else:
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {c.get('case')} ({fam}): python raised {exc!r}")
            mism += 1
            continue
        if c["out"] != want:
            mism += 1
            print(f"MISMATCH {c.get('case')} ({fam}): C={str(c['out'])[:240]} "
                  f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE plugin_messages: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE plugin_messages: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
