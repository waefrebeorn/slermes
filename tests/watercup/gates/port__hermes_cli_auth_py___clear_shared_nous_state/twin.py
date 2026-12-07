"""twin for hermes_cli/auth.py:_clear_shared_nous_state."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_clear_shared_nous_state"
    C_FN = "_clear_shared_nous_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        marker_names = [n for n in sys.modules if "auth_nous" in n]
        mod = None
        for _n in marker_names:
            mod = sys.modules[_n]
            break
        if mod is None:
            import hermes_cli.auth_nous as mod
        td = Path(_tf.mkdtemp())
        shared = td / "nous-shared.json"
        shared.write_text("{}")
        saved_path = getattr(mod, "_nous_shared_store_path", None)
        try:
            if saved_path is not None:
                mod._nous_shared_store_path = lambda: shared
            mod._clear_shared_nous_state(fx.get("reason") or "terminal")
            return "cleared" if not shared.exists() else "kept"
        finally:
            if saved_path is not None:
                mod._nous_shared_store_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
