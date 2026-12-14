#!/usr/bin/env python3
"""Oracle for the `cron_notepad` area: cron/notepad.py vs the C port.

The harness walks a fixed script (set/get/update/other-job, list, delete twice, render for a populated and an
empty job, clear twice, then the three caps and the two validation refusals) against its own SQLite file and
prints one line per step. This replays the identical script against the reference module in a throwaway
HERMES_HOME and compares the answers step by step: the port takes the database path as an argument, the
reference resolves it from the home, so the paths differ by design and only the answers are compared.

updated_at is a clock and is never compared; the list comparison is (key, value) in key order.
"""
import json
import os
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))


def replay():
    """Run the harness's script against the reference; return rows in the harness's emission order."""
    home = Path(tempfile.mkdtemp(prefix="cn_ref_"))
    os.environ["HERMES_HOME"] = str(home)
    try:
        import cron.notepad as N
        # anything cached from a previous home would write to the wrong file
        if hasattr(N, "_current_notepad_file"):
            pass

        rows = []

        def set_case(case, job, key, value):
            try:
                rec = N.set_note(job, key, value)
                rows.append({"family": "set", "case": case, "ok": 1, "err": None,
                             "key": rec.get("key"), "value": rec.get("value")})
            except ValueError as exc:
                rows.append({"family": "set", "case": case, "ok": 0, "err": str(exc),
                             "key": None, "value": None})

        set_case("first", "job1", "cursor", "5")
        rows.append({"family": "get", "case": "present", "value": N.get_note("job1", "cursor")})
        rows.append({"family": "get", "case": "absent", "value": N.get_note("job1", "nope")})
        set_case("update", "job1", "cursor", "9")
        set_case("second_key", "job1", "seen", "alpha")
        set_case("other_job", "job2", "cursor", "1")

        notes = N.list_notes("job1")
        rows.append({"family": "list", "case": "job1",
                     "notes": [{"job_id": n["job_id"], "key": n["key"], "value": n["value"]} for n in notes]})

        rows.append({"family": "delete", "case": "present", "ret": int(N.delete_note("job1", "seen"))})
        rows.append({"family": "delete", "case": "absent", "ret": int(N.delete_note("job1", "seen"))})
        rows.append({"family": "render", "case": "job1", "text": N.render_notepad_section("job1")})
        rows.append({"family": "render", "case": "empty", "text": N.render_notepad_section("empty-job")})
        rows.append({"family": "clear", "case": "job1", "ret": int(N.clear_notepad("job1"))})
        rows.append({"family": "clear", "case": "job1_again", "ret": int(N.clear_notepad("job1"))})

        bigkey = "k" * 199
        set_case("key_too_long", "job1", bigkey, "v")
        big = "v" * (N.MAX_VALUE_BYTES + 99)
        set_case("value_too_large", "job1", "k", big)
        fill = "x" * (13 * 1024 - 1)
        for i in range(5):
            try:
                N.set_note("capjob", f"fill_{i}", fill)
            except ValueError:
                pass
        set_case("job_total_overflow", "capjob", "sixth", fill)
        N.clear_notepad("capjob")
        set_case("empty_job_id", "", "k", "v")
        set_case("empty_key", "job1", "", "v")
        return rows
    finally:
        shutil.rmtree(home, ignore_errors=True)


def main() -> int:
    try:
        want = replay()
    except Exception as exc:
        print(f"MISMATCH cron_notepad: reference replay failed {type(exc).__name__}: {exc}", file=sys.stderr)
        return 1

    got = []
    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            got.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH cron_notepad: unparseable harness line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    for i, w in enumerate(want):
        if i >= len(got):
            mism += 1
            print(f"MISMATCH {w['family']}/{w['case']}: harness emitted no line", file=sys.stderr)
            continue
        g = got[i]
        if (g.get("family"), g.get("case")) != (w["family"], w["case"]):
            mism += 1
            print(f"MISMATCH step {i}: harness printed {g.get('family')}/{g.get('case')}, "
                  f"script expects {w['family']}/{w['case']}", file=sys.stderr)
            continue

        fam = w["family"]
        if fam == "set":
            if bool(g.get("ok")) != bool(w["ok"]):
                mism += 1
                print(f"MISMATCH set/{w['case']}: ok got={g.get('ok')} want={w['ok']} "
                      f"(reference: {w['err']!r})", file=sys.stderr)
            elif w["ok"]:
                if g.get("key") != w["key"] or g.get("value") != w["value"]:
                    mism += 1
                    print(f"MISMATCH set/{w['case']}: got key={g.get('key')!r} value={g.get('value')!r} "
                          f"want key={w['key']!r} value={w['value']!r}", file=sys.stderr)
            elif g.get("err") in (None, ""):
                mism += 1
                print(f"MISMATCH set/{w['case']}: port refused without an error message", file=sys.stderr)
        elif fam == "get":
            if g.get("value") != w["value"]:
                mism += 1
                print(f"MISMATCH get/{w['case']}: got={g.get('value')!r} want={w['value']!r}", file=sys.stderr)
        elif fam == "list":
            gn = g.get("notes") or []
            gw = [(n.get("key"), n.get("value")) for n in gn]
            ww = [(n["key"], n["value"]) for n in w["notes"]]
            if gw != ww:
                mism += 1
                print(f"MISMATCH list/{w['case']}: got={gw!r} want={ww!r}", file=sys.stderr)
            if [n.get("job_id") for n in gn] != [n["job_id"] for n in w["notes"]]:
                mism += 1
                print(f"MISMATCH list/{w['case']}: job_id column drifted", file=sys.stderr)
        elif fam in ("delete", "clear"):
            if int(g.get("ret") or 0) != w["ret"]:
                mism += 1
                print(f"MISMATCH {fam}/{w['case']}: ret got={g.get('ret')} want={w['ret']}", file=sys.stderr)
        elif fam == "render":
            if (g.get("text") or "") != w["text"]:
                mism += 1
                print(f"MISMATCH render/{w['case']}: text differs\n  got={g.get('text')!r}\n  want={w['text']!r}",
                      file=sys.stderr)
        else:
            mism += 1
            print(f"MISMATCH cron_notepad: unknown family {fam!r}", file=sys.stderr)

    if len(got) != len(want):
        mism += 1
        print(f"MISMATCH cron_notepad: harness emitted {len(got)} rows, script has {len(want)}",
              file=sys.stderr)

    print(f"ORACLE cron_notepad: {len(want)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
