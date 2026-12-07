"""twin for hermes_cli/plugins.py:register_platform_handler."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "register_platform_handler"
    C_FN = "register_platform_handler"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        ctx_cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and "register_platform_handler" in vars(_v):
                ctx_cls = _v
                break
        registry = {}
        manager = types.SimpleNamespace(_platform_handler_factories=registry)
        obj = object.__new__(ctx_cls)
        obj._manager = manager
        obj.manifest = types.SimpleNamespace(name="plug1")
        def _factory(native, adapter):
            return None
        obj.register_platform_handler(fx.get("platform") or "telegram", _factory)
        return ",".join(sorted(registry.keys()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
