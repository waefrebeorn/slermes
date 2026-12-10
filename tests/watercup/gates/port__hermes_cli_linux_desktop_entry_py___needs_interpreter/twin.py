'''twin for hermes_cli/linux_desktop_entry.py:_needs_interpreter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/linux_desktop_entry.py"
    PY_FN = "_needs_interpreter"
    C_FN = "lde32_needs_interpreter_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.linux_desktop_entry")
        _hx = fx.get("head_hex")
        _orig_rh = getattr(mod, "_read_head", None)
        if _orig_rh is not None:
            mod._read_head = lambda p, size=4096: (bytes.fromhex(_hx) if _hx is not None else None)
        _orig_esc = getattr(mod, "_shebang_escapes_running_env", None)
        if _orig_esc is not None:
            mod._shebang_escapes_running_env = lambda s: bool(fx.get("escapes"))
        try:
            return "true" if mod._needs_interpreter(_P("x")) else "false"
        finally:
            if _orig_rh is not None:
                mod._read_head = _orig_rh
            if _orig_esc is not None:
                mod._shebang_escapes_running_env = _orig_esc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
