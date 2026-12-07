"""twin for hermes_cli/observability/relay_shared_metrics.py:_send_exported_packages."""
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
    PY_FN = "_send_exported_packages"
    C_FN = "_send_exported_packages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_send_exported_packages" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_cfg = getattr(mod, "_resolved_send_config", None)
        def _boom():
            raise RuntimeError("no config")
        obj = object.__new__(owner_cls)
        try:
            if saved_cfg is not None:
                mod._resolved_send_config = _boom
            r = obj._send_exported_packages()
            return "returned" if r is None else "value"
        finally:
            if saved_cfg is not None:
                mod._resolved_send_config = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
