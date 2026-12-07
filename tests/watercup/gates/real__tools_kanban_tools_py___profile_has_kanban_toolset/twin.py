"""twin for tools/kanban_tools.py:_profile_has_kanban_toolset."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/kanban_tools.py"
    PY_FN = "_profile_has_kanban_toolset"
    C_FN = "_profile_has_kanban_toolset"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_req = None
        req_mod = None
        try:
            import tools.kanban_toolset_context as _ktc
            req_mod = _ktc
            saved_req = getattr(_ktc, "kanban_toolset_requested", None)
            if saved_req is not None:
                _ktc.kanban_toolset_requested = lambda: False
        except Exception:
            pass
        saved_cfg = getattr(self._mod, "load_config", None)
        if saved_cfg is not None:
            self._mod.load_config = lambda: {}
        try:
            r = self._fn()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if req_mod is not None and saved_req is not None:
                req_mod.kanban_toolset_requested = saved_req
            if saved_cfg is not None:
                self._mod.load_config = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
