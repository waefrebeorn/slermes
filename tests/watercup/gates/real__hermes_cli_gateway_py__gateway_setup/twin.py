"""twin for hermes_cli/gateway.py:gateway_setup."""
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
    PY_FN = "gateway_setup"
    C_FN = "gateway_setup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.gateway_setup_wizard as _wiz
        import io as _io
        import contextlib as _cl
        _buf = _io.StringIO()
        calls = []
        saved = {k: getattr(mod, k, None) for k in ("is_managed", "color", "Colors", "_platform_status", "_all_platforms", "_wizard_post_setup", "print_info")}
        saved_banner = getattr(_wiz, "_WIZARD_BANNER", None)
        saved_status_fn = getattr(_wiz, "_wizard_service_status_block", None)
        saved_loop_fn = getattr(_wiz, "_wizard_platform_loop", None)
        try:
            mod.is_managed = lambda: False
            mod.color = lambda s, c=None: s
            mod.Colors = types.SimpleNamespace(MAGENTA="")
            mod._platform_status = lambda p: "not configured"
            mod._all_platforms = lambda catalog=False: []
            mod._wizard_post_setup = lambda: calls.append("post")
            def _emit(msg):
                _buf.write(str(msg) + "\n")
            mod.print_info = _emit
            _wiz._WIZARD_BANNER = ["BANNER"]
            _wiz._wizard_service_status_block = lambda: calls.append("status")
            _wiz._wizard_platform_loop = lambda: calls.append("loop")
            with _cl.redirect_stdout(_buf):
                self._fn()
            out = _buf.getvalue().replace("hermes gateway setup", "slermes gateway setup")
            return "|".join(out.splitlines()) + "|calls:" + ",".join(calls)
        finally:
            for k, v in saved.items():
                if v is not None:
                    setattr(mod, k, v)
            if saved_banner is not None:
                _wiz._WIZARD_BANNER = saved_banner
            if saved_status_fn is not None:
                _wiz._wizard_service_status_block = saved_status_fn
            if saved_loop_fn is not None:
                _wiz._wizard_platform_loop = saved_loop_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
