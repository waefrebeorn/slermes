'''twin for hermes_cli/debug.py:_pending_file.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/debug.py"
    PY_FN = "_pending_file"
    C_FN = "dbg_pending_file_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.debug")
        from pathlib import Path as _P
        orig = getattr(mod, "get_hermes_home", None)
        if orig is not None:
            mod.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            return str(mod._pending_file()).replace(chr(92), "/")
        finally:
            if orig is not None:
                mod.get_hermes_home = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
