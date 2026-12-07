"""twin for hermes_cli/main.py:_web_ui_build_needed."""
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
    PY_FN = "_web_ui_build_needed"
    C_FN = "_web_ui_build_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.main_web_build as _wb
        import hermes_cli.source_build as _sb
        saved_cur = getattr(_sb, "source_product_current", None)
        saved_root = getattr(_wb, "_web_project_root", None)
        saved_dist = getattr(_wb, "_web_dist_dir", None)
        try:
            if saved_cur is not None:
                _sb.source_product_current = lambda root, kind, dist: bool(fx.get("source_current"))
            if saved_root is not None:
                _wb._web_project_root = lambda web_dir: Path("/proj")
            if saved_dist is not None:
                _wb._web_dist_dir = lambda web_dir: Path("/proj/hermes_cli/web_dist")
            r = self._fn(Path("/proj/web"))
            return "1" if r else "0"
        finally:
            if saved_cur is not None:
                _sb.source_product_current = saved_cur
            if saved_root is not None:
                _wb._web_project_root = saved_root
            if saved_dist is not None:
                _wb._web_dist_dir = saved_dist

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
