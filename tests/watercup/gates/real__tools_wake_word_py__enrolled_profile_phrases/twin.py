"""twin for speech/wake_word/listener.py:enrolled_profile_phrases."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "enrolled_profile_phrases"
    C_FN = "enrolled_profile_phrases"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.read_user_config_raw = lambda p: {}
        prof_stub = types.ModuleType("hermes_cli.profiles")
        prof_stub.list_profiles = lambda: []
        prof_stub.get_profile_dir = lambda name: "/tmp/p"
        saved = {n: sys.modules.get(n) for n in ("hermes_cli.config", "hermes_cli.profiles")}
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.profiles"] = prof_stub
            r = self._fn()
            return "count:%d" % len(r)
        finally:
            for _n, _v in saved.items():
                if _v is None:
                    sys.modules.pop(_n, None)
                else:
                    sys.modules[_n] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
