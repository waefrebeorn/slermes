"""twin for gateway/run.py:_ensure_windows_gateway_venv_imports."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_ensure_windows_gateway_venv_imports"
    C_FN = "gw_venv_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import pm.environments as _pm
        mod = self._mod
        root = Path(tempfile.mkdtemp(prefix="wc_venv_"))
        venv = root / "venv"
        (venv / "Lib" / "site-packages").mkdir(parents=True)
        saved_committed = _pm.committed_venv
        saved_ver = _pm.venv_python_version
        saved_root = mod.project_root_str
        saved_path = list(sys.path)
        try:
            _pm.committed_venv = lambda p: object() if fx.get("committed") else None
            _pm.venv_python_version = lambda p: sys.version_info[:2] if fx.get("any_match") else (0, 0)
            mod.project_root_str = lambda: str(root)
            venv_str = str(venv)
            if fx.get("project_present"):
                sys.path.insert(0, str(root))
                saved_path = list(sys.path)
            self._fn()
            added = [p for p in sys.path if p not in saved_path]
            return "inserted" if str(root) in added else ""
        finally:
            _pm.committed_venv = saved_committed
            _pm.venv_python_version = saved_ver
            mod.project_root_str = saved_root
            sys.path[:] = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
