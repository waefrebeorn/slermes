"""twin for cron/scheduler.py:_write_usage_audit."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_write_usage_audit"
    C_FN = "_write_usage_audit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        audit = td / "usage_audit.jsonl"
        saved = {k: getattr(mod, k, None) for k in ("_usage_audit_path", "_ensure_cron_dir")}
        try:
            if saved.get("_usage_audit_path") is not None:
                mod._usage_audit_path = lambda: audit
            if saved.get("_ensure_cron_dir") is not None:
                mod._ensure_cron_dir = lambda p: None
            self._fn(fx.get("record") or {})
            lines = audit.read_text().splitlines() if audit.exists() else []
            return "%d|%s" % (len(lines), json.loads(lines[0]).get("job_id") if lines else "none")
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
