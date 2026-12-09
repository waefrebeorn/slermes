'''twin for hermes_cli/source_check.py:_is_full_sha.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/source_check.py"
    PY_FN = "_is_full_sha"
    C_FN = "banner_is_full_sha"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.source_check")
        return "true" if mod._is_full_sha(fx.get("value")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
