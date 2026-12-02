#!/usr/bin/env python3
"""Oracle: cron_scheduler_orchestr — the media-routing decision.

Grades src/cron/scheduler_runtime_impl.c:scheduler_route_media against the reference's own decision:
gateway/platforms/base.py:should_send_media_as_audio plus the dispatch chain in
cron/scheduler_delivery_media.py:41-49 (voice -> video -> image -> document).

The constants and the two functions are lifted out of base.py by AST and executed as written -- this is the
reference function running, not a paraphrase of it. base.py itself is not imported because it pulls the
whole gateway (asyncio, adapters, i18n) in at module scope.

Coverage: the `route_media` op only. `summarize_fail` and `no_agent` in the same harness ask questions whose
reference bodies live in cron/scheduler_failure_copy.py and a script subprocess; they are not measured here
and the line below says so.
"""
from __future__ import annotations

import ast
import json
import os
import sys

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
BASE = os.path.join(Q, "gateway", "platforms", "base.py")

VOICE, VIDEO, IMAGE, DOCUMENT = 0, 1, 2, 3
_WANT = {
    "_VIDEO_EXTS", "_IMAGE_EXTS", "_AUDIO_MIME_TYPES", "_AUDIO_EXTS",
    "_TELEGRAM_AUDIO_ATTACHMENT_EXTS", "_TELEGRAM_VOICE_EXTS",
}


def load_reference():
    tree = ast.parse(open(BASE, encoding="utf-8").read(), BASE)
    ns: dict = {"str": str, "getattr": getattr, "frozenset": frozenset}
    for node in tree.body:
        if isinstance(node, ast.Assign):
            names = [t.id for t in node.targets if isinstance(t, ast.Name)]
            if not any(n in _WANT for n in names):
                continue
            # Executed as written: _AUDIO_EXTS is `frozenset(_AUDIO_MIME_TYPES)`, a call literal_eval cannot
            # take, and evaluating the assignments in file order keeps that dependency satisfied.
            exec(compile(ast.Module(body=[node], type_ignores=[]), BASE, "exec"), ns)  # noqa: S102
        elif isinstance(node, ast.FunctionDef) and node.name in ("should_send_media_as_audio", "_platform_name"):
            mod = ast.Module(body=[node], type_ignores=[])
            exec(compile(mod, BASE, "exec"), ns)  # noqa: S102 -- the reference's own body
    if "_AUDIO_EXTS" not in ns:
        ns["_AUDIO_EXTS"] = frozenset(ns["_AUDIO_MIME_TYPES"])
    return ns


def main() -> int:
    ns = load_reference()
    audio_ok = ns["should_send_media_as_audio"]
    cases = mism = 0
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if not line.startswith("{"):
            continue
        rec = json.loads(line)
        if rec.get("op") != "route_media":
            continue
        case = json.loads(rec["in"])
        platform = case.get("platform", "telegram")
        path = case.get("path", "")
        is_voice = bool(case.get("is_voice", False))
        ext = os.path.splitext(path)[1].lower()
        if audio_ok(platform, ext, is_voice=is_voice):
            want = VOICE
        elif ext in ns["_VIDEO_EXTS"]:
            want = VIDEO
        elif ext in ns["_IMAGE_EXTS"]:
            want = IMAGE
        else:
            want = DOCUMENT
        got = rec.get("kind")
        cases += 1
        if got != want:
            mism += 1
            print(f"MISMATCH platform={platform!r} path={path!r} is_voice={is_voice} "
                  f"got={got} want={want}", file=sys.stderr)
    print(f"NOTE cron_scheduler_orchestr: coverage=route_media only "
          f"(summarize_fail/no_agent unmeasured)", file=sys.stderr)
    print(f"ORACLE cron_scheduler_orchestr: {cases} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
