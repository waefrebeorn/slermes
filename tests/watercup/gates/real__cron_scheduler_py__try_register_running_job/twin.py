"""twin for cron/scheduler.py:try_register_running_job."""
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
    PY_FN = "try_register_running_job"
    C_FN = "try_register_running_job"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import contextlib as _cl, tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = {k: getattr(mod, k, None) for k in ("_inflight_key", "_get_hermes_home", "_remember_inflight_home")}
        saved_ids = set(getattr(mod, "_running_job_ids", set()) or set())
        stub = types.ModuleType("hermes_cli.backend_retirement")
        class _Retirement:
            def work(self):
                return _cl.contextmanager(lambda: (yield (True, None)))()
        stub.retirement = _Retirement()
        saved_ret = sys.modules.get("hermes_cli.backend_retirement")
        try:
            sys.modules["hermes_cli.backend_retirement"] = stub
            if saved.get("_inflight_key") is not None:
                mod._inflight_key = lambda job_id, home=None: (str(home or "home"), job_id)
            if saved.get("_get_hermes_home") is not None:
                mod._get_hermes_home = lambda: td
            if saved.get("_remember_inflight_home") is not None:
                mod._remember_inflight_home = lambda p: p
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
            r = self._fn(fx.get("job_id") or "j1")
            return str(r)
        finally:
            if saved_ret is None:
                sys.modules.pop("hermes_cli.backend_retirement", None)
            else:
                sys.modules["hermes_cli.backend_retirement"] = saved_ret
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)
            if hasattr(mod, "_running_job_ids"):
                mod._running_job_ids.clear()
                mod._running_job_ids.update(saved_ids)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
