'''twin for hermes_cli/stdio.py:_default_windows_editor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/stdio.py"
    PY_FN = "_default_windows_editor"
    C_FN = "std_default_editor_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.stdio")
        import shutil as _sh
        _orig = getattr(_sh, "which", None)
        if _orig is not None:
            _sh.which = lambda _name, *_a, **_k: "C:/Windows/system32/notepad.EXE"
        try:
            return mod._default_windows_editor()
        finally:
            if _orig is not None:
                _sh.which = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
