"""twin for hermes_cli/gateway.py:prompt_linux_gateway_install_scope."""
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
    PY_FN = "prompt_linux_gateway_install_scope"
    C_FN = "prompt_linux_gateway_install_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_geteuid = getattr(_os, "geteuid", None)
        saved_choice = mod.prompt_choice
        saved_info = mod.print_info
        calls = {"tip": 0}
        try:
            _os.geteuid = lambda: 0 if fx.get("is_root") else 1000
            mod.prompt_choice = lambda q, options, default=0: int(fx.get("choice") or 0)
            mod.print_info = lambda msg: calls.__setitem__("tip", calls["tip"] + 1)
            r = self._fn()
            return "%s|%d" % (r if r else "none", calls["tip"])
        finally:
            if saved_geteuid is None:
                try:
                    del _os.geteuid
                except AttributeError:
                    pass
            else:
                _os.geteuid = saved_geteuid
            mod.prompt_choice = saved_choice
            mod.print_info = saved_info

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
