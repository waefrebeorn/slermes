"""twin for agent/auxiliary_client.py:create."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "create"
    C_FN = "create"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "create" in vars(_v):
                _f = vars(_v)["create"]
                if getattr(_f, "__code__", None) is not None and _f.__code__.co_firstlineno == 1510:
                    owner_cls = _v
                    break
        stub = types.ModuleType("hermes_cli.providers")
        stub.is_actual_route = lambda provider, base_url: True
        saved_pr = sys.modules.get("hermes_cli.providers")
        obj = object.__new__(owner_cls)
        obj._client = types.SimpleNamespace(_hermes_aux_effective_provider="openai-codex", base_url="https://x")
        try:
            sys.modules["hermes_cli.providers"] = stub
            try:
                obj.create(model="m")
                return "returned"
            except ValueError:
                return "raise:ValueError"
        finally:
            if saved_pr is None:
                sys.modules.pop("hermes_cli.providers", None)
            else:
                sys.modules["hermes_cli.providers"] = saved_pr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
