'''twin for hermes_cli/setup.py:is_noninteractive.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup.py"
    PY_FN = "is_noninteractive"
    C_FN = "su37_is_noninteractive_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.setup")
        _orig = _os.environ.get("HERMES_NONINTERACTIVE")
        if fx.get("env") is None:
            _os.environ.pop("HERMES_NONINTERACTIVE", None)
        else:
            _os.environ["HERMES_NONINTERACTIVE"] = fx.get("env")
        try:
            return "true" if mod.is_noninteractive() else "false"
        finally:
            if _orig is None:
                _os.environ.pop("HERMES_NONINTERACTIVE", None)
            else:
                _os.environ["HERMES_NONINTERACTIVE"] = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
