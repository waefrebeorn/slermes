"""twin for hermes_cli/main.py:_coalesce_session_name_args."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_coalesce_session_name_args"
    C_FN = "_coalesce_session_name_args"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("plugins.memory")
        stub.active_memory_provider_commands = lambda: set()
        saved = sys.modules.get("plugins.memory")
        try:
            sys.modules["plugins.memory"] = stub
            return "|".join(self._fn(list(fx.get("argv") or [])))
        finally:
            if saved is None:
                sys.modules.pop("plugins.memory", None)
            else:
                sys.modules["plugins.memory"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
