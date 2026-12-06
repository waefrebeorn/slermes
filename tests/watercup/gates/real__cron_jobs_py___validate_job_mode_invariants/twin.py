"""twin for cron/jobs_invariants.py:_validate_job_mode_invariants."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase
import hermes_constants as _hc


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs_invariants.py"
    PY_FN = "_validate_job_mode_invariants"
    C_FN = "cronjobs_validate_job_mode_invariants"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tmp = tempfile.mkdtemp(prefix="wc_val_")
        scripts = Path(tmp) / "scripts"
        scripts.mkdir(parents=True, exist_ok=True)
        (scripts / "my script.sh").write_text("echo ok", encoding="utf-8")
        saved_home = _hc.get_hermes_home
        try:
            _hc.get_hermes_home = lambda: Path(tmp)
            try:
                self._fn(fx.get("ms"), fx.get("mu"), bool(fx.get("na")), fx.get("script"))
                return "ok"
            except ValueError as exc:
                msg = str(exc)
                if "mutually exclusive" in msg:
                    return "both"
                if "cannot be combined" in msg:
                    return "combined"
                if "requires a script" in msg:
                    return "noscript"
                if "command line" in msg:
                    return "command-line"
                return "other"
        finally:
            _hc.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
