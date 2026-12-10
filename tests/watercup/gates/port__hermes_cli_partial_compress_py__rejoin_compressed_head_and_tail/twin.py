'''twin for hermes_cli/partial_compress.py:rejoin_compressed_head_and_tail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/partial_compress.py"
    PY_FN = "rejoin_compressed_head_and_tail"
    C_FN = "pc35_rejoin_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.partial_compress")
        return _json.dumps(mod.rejoin_compressed_head_and_tail(fx.get("head") or [], fx.get("tail") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
