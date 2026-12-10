'''twin for hermes_cli/security_advisories.py:_term_supports_color.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/security_advisories.py"
    PY_FN = "_term_supports_color"
    C_FN = "sa36_term_supports_color_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        import types as _types
        mod = _sys.modules.get("hermes_cli.security_advisories")
        _oe = _os.environ.get("NO_COLOR")
        if fx.get("no_color") is None:
            _os.environ.pop("NO_COLOR", None)
        else:
            _os.environ["NO_COLOR"] = fx.get("no_color")
        _osys = _sys.modules.get("sys")
        _orig_out = _sys.stdout
        _sys.stdout = _types.SimpleNamespace(isatty=lambda: bool(fx.get("isatty")))
        try:
            return "true" if mod._term_supports_color() else "false"
        finally:
            _sys.stdout = _orig_out
            if _oe is None:
                _os.environ.pop("NO_COLOR", None)
            else:
                _os.environ["NO_COLOR"] = _oe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
