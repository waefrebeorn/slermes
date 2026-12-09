'''twin for hermes_cli/checkpoints.py:_confirm (input patched).'''
import builtins as _bi

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/checkpoints.py"
    PY_FN = "_confirm"
    C_FN = "ck_confirm_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.checkpoints")
        orig = _bi.input
        if fx.get("eof"):
            def _eof(_prompt=""):
                raise EOFError()
            _bi.input = _eof
        else:
            ans = fx.get("answer")
            _bi.input = lambda _prompt="": ans if ans is not None else ""
        try:
            return "true" if mod._confirm("Proceed?") else "false"
        finally:
            _bi.input = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
