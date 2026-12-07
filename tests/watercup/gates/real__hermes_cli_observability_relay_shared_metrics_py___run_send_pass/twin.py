"""twin for hermes_cli/observability/relay_shared_metrics.py:_run_send_pass."""
import contextlib
import contextvars
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "_run_send_pass"
    C_FN = "_run_send_pass"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_run_send_pass" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        calls = []
        stub_mod = types.ModuleType("hermes_cli.observability.shared_metrics_sender")
        class _Sender:
            def __init__(self, store, endpoint, consent_check=None):
                pass
            def send_pending(self):
                calls.append("sent")
        stub_mod.SharedMetricsSender = _Sender
        saved_mod = sys.modules.get("hermes_cli.observability.shared_metrics_sender")
        obj = object.__new__(owner_cls)
        obj.subscriber = types.SimpleNamespace(store=types.SimpleNamespace())
        obj._guarded = lambda msg, cb, *a, **kw: cb()
        try:
            sys.modules["hermes_cli.observability.shared_metrics_sender"] = stub_mod
            obj._run_send_pass("https://example.invalid")
            return calls[0] if calls else "none"
        finally:
            if saved_mod is None:
                sys.modules.pop("hermes_cli.observability.shared_metrics_sender", None)
            else:
                sys.modules["hermes_cli.observability.shared_metrics_sender"] = saved_mod

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
