"""twin for tools/environments/docker.py:_container_network_mode."""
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
    PY_MODULE = "tools/environments/docker.py"
    PY_FN = "_container_network_mode"
    C_FN = "_container_network_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_container_network_mode" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._docker_exe = "docker"
        mod = self._mod
        saved_q = getattr(mod, "_docker_query", None)
        try:
            if saved_q is not None:
                mod._docker_query = lambda *a, **kw: types.SimpleNamespace(returncode=0, stdout=fx.get("stdout") or "bridge\n")
            try:
                r = obj._container_network_mode(fx.get("container_id") or "abc123")
                return "None" if r is None else str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved_q is not None:
                mod._docker_query = saved_q

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
