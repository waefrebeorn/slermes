'''twin for hermes_cli/setup.py:is_interactive_stdin.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/setup.py"
    PY_FN = "is_interactive_stdin"
    C_FN = "su37_is_interactive_stdin_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.setup")
        _orig = _sys.stdin
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("no stdin")
            _sys.stdin = _types.SimpleNamespace(isatty=_boom)
        else:
            _sys.stdin = _types.SimpleNamespace(isatty=lambda: fx.get("isatty"))
        try:
            return "true" if mod.is_interactive_stdin() else "false"
        finally:
            _sys.stdin = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
