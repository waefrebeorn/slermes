"""twin for cron/scheduler.py:_consume_interrupted_flag."""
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
    PY_FN = "_consume_interrupted_flag"
    C_FN = "_consume_interrupted_flag"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_key = getattr(mod, "_inflight_key", None)
        saved_set = set(getattr(mod, "_interrupted_job_ids", set()) or set())
        try:
            if saved_key is not None:
                mod._inflight_key = lambda job_id: job_id + ":k"
            if hasattr(mod, "_interrupted_job_ids"):
                mod._interrupted_job_ids.clear()
                if fx.get("present"):
                    mod._interrupted_job_ids.add("j1:k")
            hit = self._fn("j1")
            remaining = "j1:k" in mod._interrupted_job_ids if hasattr(mod, "_interrupted_job_ids") else False
            return "%s|%s" % (hit, remaining)
        finally:
            if saved_key is not None:
                mod._inflight_key = saved_key
            if hasattr(mod, "_interrupted_job_ids"):
                mod._interrupted_job_ids.clear()
                mod._interrupted_job_ids.update(saved_set)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
