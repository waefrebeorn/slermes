"""twin for hermes_cli/gateway.py:_system_scope_wizard_would_need_root."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_system_scope_wizard_would_need_root"
    C_FN = "_system_scope_wizard_would_need_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_geteuid = getattr(_os, "geteuid", None)
        saved_sel = mod._select_systemd_scope
        try:
            _os.geteuid = lambda: 0 if fx.get("is_root") else 1000
            mod._select_systemd_scope = lambda system=False: bool(fx.get("selected_system"))
            return str(self._fn(system=bool(fx.get("system"))))
        finally:
            if saved_geteuid is None:
                try:
                    del _os.geteuid
                except AttributeError:
                    pass
            else:
                _os.geteuid = saved_geteuid
            mod._select_systemd_scope = saved_sel

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
