'''twin for hermes_cli/moa_config.py:_coerce_reference_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/moa_config.py"
    PY_FN = "_coerce_reference_timeout"
    C_FN = "moc_coerce_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.moa_config")
        r = mod._coerce_reference_timeout(fx.get("value"))
        return "null" if r is None else repr(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
