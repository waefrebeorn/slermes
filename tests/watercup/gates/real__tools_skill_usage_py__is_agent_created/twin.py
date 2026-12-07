"""twin for tools/skill_usage.py:is_agent_created."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "is_agent_created"
    C_FN = "is_agent_created"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = {k: getattr(mod, k, None) for k in ("is_bundled", "is_hub_installed", "_find_skill_dir")}
        try:
            if saved.get("is_bundled") is not None:
                mod.is_bundled = lambda name: False
            if saved.get("is_hub_installed") is not None:
                mod.is_hub_installed = lambda name: False
            if saved.get("_find_skill_dir") is not None:
                mod._find_skill_dir = lambda name: td
            return str(self._fn(fx.get("skill_name") or "s1"))
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
