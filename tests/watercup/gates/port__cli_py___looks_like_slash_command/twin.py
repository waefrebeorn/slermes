'''twin for cli.py:_looks_like_slash_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_looks_like_slash_command"
    C_FN = "cli_looks_like_slash_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cli")
        return "true" if mod._looks_like_slash_command(fx.get("text") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
