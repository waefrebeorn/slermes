'''twin for hermes_cli/models.py:_cache_entry_valid.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_cache_entry_valid"
    C_FN = "ml_cache_entry_valid_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        return "true" if mod._cache_entry_valid(fx.get("entry"), fx.get("fp") or "", allow_empty=bool(fx.get("allow_empty"))) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
