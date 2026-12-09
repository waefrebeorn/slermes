'''twin for hermes_cli/browser_connect.py:chrome_debug_data_dir (home patched).'''
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "chrome_debug_data_dir"
    C_FN = "bcd_chrome_debug_data_dir"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.browser_connect")
        orig = getattr(mod, "get_hermes_home", None)
        if orig is not None:
            mod.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            return mod.chrome_debug_data_dir().replace(chr(92), "/")
        finally:
            if orig is not None:
                mod.get_hermes_home = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
