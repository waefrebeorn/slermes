'''twin for hermes_cli/dashboard_procs.py:_is_desktop_local_serve_cmdline.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_is_desktop_local_serve_cmdline"
    C_FN = "dp26_is_desktop_serve_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.update_cmd_windows as _ucw
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        _orig = getattr(_ucw, "_holder_value_flags", None)
        if _orig is not None:
            _ucw._holder_value_flags = lambda: frozenset(fx.get("value_flags") or [])
        try:
            return "true" if mod._is_desktop_local_serve_cmdline(fx.get("command") or "") else "false"
        finally:
            if _orig is not None:
                _ucw._holder_value_flags = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
