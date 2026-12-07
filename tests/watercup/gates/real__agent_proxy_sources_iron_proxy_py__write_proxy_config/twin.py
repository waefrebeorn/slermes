"""twin for agent/proxy_sources/iron_proxy.py:write_proxy_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "write_proxy_config"
    C_FN = "write_proxy_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        state = Path(tempfile.mkdtemp())
        fake_yaml = types.SimpleNamespace(safe_dump=lambda cfg, **kw: "yamltext")
        saved = {}
        for _n in ("_yaml", "_proxy_state_dir", "atomic_write_text"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_yaml" in saved:
                mod._yaml = lambda: fake_yaml
            if "_proxy_state_dir" in saved:
                mod._proxy_state_dir = lambda: state
            if "atomic_write_text" in saved:
                mod.atomic_write_text = lambda path, text, mode=0o600: path.write_text(text)
            r = self._fn({})
            return str(Path(r).name)
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
