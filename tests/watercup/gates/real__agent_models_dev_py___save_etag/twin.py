"""twin for agent/models_dev.py:_save_etag."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_save_etag"
    C_FN = "_save_etag"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "etag.txt"
        calls = []
        const_stub = types.ModuleType("hermes_constants")
        const_stub.mkdir_under_hermes_home = lambda p: None
        saved_const = sys.modules.get("hermes_constants")
        had_mkdir = saved_const is not None and hasattr(saved_const, "mkdir_under_hermes_home")
        saved_mkdir = getattr(saved_const, "mkdir_under_hermes_home", None) if had_mkdir else None
        saved_ep = getattr(mod, "_get_etag_path", None)
        saved_aw = getattr(mod, "atomic_write_text", None)
        try:
            if saved_const is None:
                sys.modules["hermes_constants"] = const_stub
            elif had_mkdir:
                saved_const.mkdir_under_hermes_home = const_stub.mkdir_under_hermes_home
            if saved_ep is not None:
                mod._get_etag_path = lambda: td
            if saved_aw is not None:
                mod.atomic_write_text = lambda path, text: calls.append(str(text))
            self._fn(fx.get("etag") or "etag123")
            return "saved" if calls and calls[0] == "etag123" else "other:%s" % calls
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            elif had_mkdir:
                saved_const.mkdir_under_hermes_home = saved_mkdir
            if saved_ep is not None:
                mod._get_etag_path = saved_ep
            if saved_aw is not None:
                mod.atomic_write_text = saved_aw

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
