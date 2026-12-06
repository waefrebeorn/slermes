#!/usr/bin/env python3
"""Oracle for gateway/drain_control.py: the marker contract (write/read/clear).

The harness works against its own HOME and prints the payload it wrote, the
marker text it read and the clear() verdicts.  This oracle puts the SAME facts
into a throwaway HOME and calls the live functions:

  * write*  -> an independent write_drain_request(); every field must match and
               ``requested_at`` must be a real ISO-8601 instant (wall clock, so
               its value is not comparable).
  * read_*  -> the harness's exact marker BYTES go into the oracle's HOME, so
               the live parser decides what they mean: absent -> None,
               malformed -> {}, non-object -> {}.
  * clear*  -> a marker present/absent decides True/False.
"""
import json
import os
import shutil
import sys
import tempfile
from datetime import datetime
from pathlib import Path

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
sys.stdin.reconfigure(encoding="utf-8")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

try:
    from gateway import drain_control as dc
except ImportError:
    _venv = os.path.expanduser("~/hermes-agent/.venv/Scripts/python.exe")
    if not os.path.isfile(_venv):
        _venv = os.path.expanduser("~/hermes-agent/.venv/bin/python")
    if os.path.isfile(_venv) and \
            os.path.abspath(sys.executable) != os.path.abspath(_venv):
        os.execv(_venv, [_venv, os.path.abspath(__file__)] + sys.argv[1:])
    raise

_MARKER = ".drain_request.json"


def _fresh_home():
    return Path(tempfile.mkdtemp(prefix="drainoracle_"))


def _install(home, text):
    (home / _MARKER).write_text(text, encoding="utf-8")


def _parsed(out):
    """The harness prints marker TEXT; a payload must at least parse."""
    return json.loads(out)


def _same_payload(got, want):
    """Compare payloads ignoring the wall-clock stamp, which must still parse."""
    got = dict(got)
    want = dict(want)
    raw = got.pop("requested_at", None)
    want.pop("requested_at", None)
    if not isinstance(raw, str) or not raw.strip():
        return False, "payload carries no requested_at"
    try:
        datetime.fromisoformat(raw.replace("Z", "+00:00"))
    except ValueError:
        return False, f"requested_at is not ISO-8601: {raw!r}"
    if got != want:
        return False, None
    return True, None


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
        case = c.get("case")
        i = c.get("in") or {}
        home = _fresh_home()
        try:
            if case == "read_absent":
                want = dc.read_drain_request(home=home)
                ok = c["out"] == want
                note = ""
            elif case in ("write", "write_suppress"):
                want = dc.write_drain_request(
                    principal=i["principal"],
                    suppress_notification=bool(i.get("suppress")), home=home)
                ok, note = _same_payload(_parsed(c["out"]), want)
            elif case in ("read_present", "read_refreshed"):
                _install(home, i["marker"])
                want = dc.read_drain_request(home=home)
                ok = _parsed(c["out"]) == want
                note = ""
            elif case in ("read_malformed", "read_nonobject"):
                _install(home, i["marker"])
                want = dc.read_drain_request(home=home)
                try:
                    got = _parsed(c["out"])
                except ValueError as exc:
                    print(f"MISMATCH {case} (read): C emitted unparseable "
                          f"{c['out']!r} ({exc})")
                    mism += 1
                    continue
                ok = got == want
                note = ""
            elif case == "clear":
                _install(home, json.dumps(dc.write_drain_request(home=home),
                                          ensure_ascii=False))
                want = dc.clear_drain_request(home=home)
                ok = bool(c["out"]) == bool(want)
                note = ""
            elif case == "clear_again":
                want = dc.clear_drain_request(home=home)
                ok = bool(c["out"]) == bool(want)
                note = ""
            else:
                total -= 1
                continue
        except Exception as exc:                       # noqa: BLE001
            print(f"MISMATCH {case} (drain): python raised {exc!r}")
            mism += 1
            continue
        finally:
            shutil.rmtree(home, ignore_errors=True)
        if not ok:
            mism += 1
            if note:
                print(f"MISMATCH {case} (drain): {note}"[:400])
            else:
                print(f"MISMATCH {case} (drain): C={str(c['out'])[:240]} "
                      f"PY={want!r}"[:400])
    if total == 0:
        print("ORACLE gateway_drain_control: 0 cases (link failure in disguise)")
        return 1
    print(f"ORACLE gateway_drain_control: {total} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
