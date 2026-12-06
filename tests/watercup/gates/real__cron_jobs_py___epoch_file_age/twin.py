import os
import time
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_epoch_file_age"
    C_FN = "cronjobs_epoch_file_age_at"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            p = Path("stamp.txt")
            try:
                p.unlink()
            except OSError:
                pass
            if inp == "OLD":
                p.write_text(str(int(time.time()) - 90061), encoding="utf-8")
            elif inp == "FUTURE":
                p.write_text(str(int(time.time()) + 5000), encoding="utf-8")
            elif inp == "BOGUS":
                p.write_text("notanumber", encoding="utf-8")
            elif inp != "MISSING":
                p.write_text(inp, encoding="utf-8")
            saved = self._mod._current_cron_store
            self._mod._current_cron_store = lambda: type("S", (), {"cron_dir": Path(".")})()
            try:
                result = self._fn("stamp.txt")
            finally:
                self._mod._current_cron_store = saved
            return "none" if result is None else str(int(result // 86400))
        finally:
            os.chdir(prev)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
