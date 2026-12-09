'''twin for hermes_cli/console_engine.py:_contains_shell_syntax.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_contains_shell_syntax"
    C_FN = "console_engine_contains_shell_syntax"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.console_engine")
        return "true" if mod._contains_shell_syntax(fx.get("line") or "", fx.get("tokens") or []) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
