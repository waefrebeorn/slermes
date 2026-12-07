"""twin for tools/process_registry.py:_env_temp_dir."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_env_temp_dir"
    C_FN = "_env_temp_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        class _Env:
            def get_temp_dir(self):
                return fx.get("temp_dir") or "/tmp/x/"
        return str(cls._env_temp_dir(_Env()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
