'''twin for hermes_cli/debug.py:_missing_log_note.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/debug.py"
    PY_FN = "_missing_log_note"
    C_FN = "dbg_missing_log_note_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.debug")
        orig = getattr(mod, "_primary_log_path", None)
        if orig is not None:
            from pathlib import Path as _P
            prim = fx.get("primary")
            mod._primary_log_path = (lambda _n, _p=prim: _P(_p) if _p else None)
        try:
            return mod._missing_log_note(fx.get("log_name") or "").replace(chr(92), "/")
        finally:
            if orig is not None:
                mod._primary_log_path = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
