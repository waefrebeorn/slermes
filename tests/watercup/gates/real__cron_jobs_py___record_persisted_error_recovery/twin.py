"""twin for cron/jobs.py:_record_persisted_error_recovery (core form)."""
import json
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_record_persisted_error_recovery"
    C_FN = "cronjobs_record_persisted_core"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        job_s, prev, nowiso, recent_s, counter_s = inp.split("|", 4)
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev_cwd = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            job = json.loads(job_s)
            recent = json.loads(recent_s)
            tel = Path("tel")
            tel.mkdir(exist_ok=True)
            out = tel / "persisted_error_recoveries.jsonl"
            try:
                out.unlink()
            except OSError:
                pass
            saved_store = self._mod._current_cron_store
            saved_now = self._mod._hermes_now
            saved_counter = self._mod._persisted_error_recoveries
            saved_recent = self._mod._persisted_error_recoveries_recent
            self._mod._current_cron_store = lambda: type("S", (), {"cron_dir": Path("tel")})()
            from datetime import datetime
            self._mod._hermes_now = lambda: datetime.fromisoformat(nowiso)
            self._mod._persisted_error_recoveries = int(counter_s)
            self._mod._persisted_error_recoveries_recent = recent
            try:
                self._fn(job, prev)
                entry = recent[-1] if recent else None
                counter = self._mod._persisted_error_recoveries
            finally:
                self._mod._current_cron_store = saved_store
                self._mod._hermes_now = saved_now
                self._mod._persisted_error_recoveries = saved_counter
                self._mod._persisted_error_recoveries_recent = saved_recent
            content = out.read_text(encoding="utf-8") if out.exists() else ""
            return "%d|%s|%s|%s" % (counter, json.dumps(recent), json.dumps(entry), content.replace("\n", "|"))
        finally:
            os.chdir(prev_cwd)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
