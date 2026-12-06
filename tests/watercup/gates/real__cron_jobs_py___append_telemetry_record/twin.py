"""twin for cron/jobs.py:_append_telemetry_record (core form).

Fixtures "ENTRY_JSON|RECENT_JSON|PREEXISTING" (\\n = newline).
Patches _current_cron_store to the sandbox; packs recent dump + file.
"""
import json
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_append_telemetry_record"
    C_FN = "cronjobs_append_telemetry_core"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            return self._inner(inp)
        finally:
            os.chdir(prev)

    def _inner(self, inp):
        entry_s, recent_s, pre = inp.split("|", 2)
        entry = json.loads(entry_s)
        recent = json.loads(recent_s)
        tel = Path("tel")
        tel.mkdir(exist_ok=True)
        out = tel / "out.jsonl"
        try:
            out.unlink()
        except OSError:
            pass
        pre = pre.replace("\\n", "\n")
        if pre:
            out.write_text(pre, encoding="utf-8")
        saved = self._mod._current_cron_store
        self._mod._current_cron_store = lambda: type("S", (), {"cron_dir": Path("tel")})()
        try:
            self._fn("out.jsonl", entry, recent)
        finally:
            self._mod._current_cron_store = saved
        content = out.read_text(encoding="utf-8") if out.exists() else ""
        return json.dumps(recent) + "|" + content.replace("\n", "|")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
