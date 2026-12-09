'''twin for hermes_cli.model_search:model_alias_canonical.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli.model_search"
    PY_FN = "model_alias_canonical"
    C_FN = "ms_alias_canonical_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_search")
        return mod.model_alias_canonical(fx.get("model"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
