'''twin for hermes_cli/moa_cmd.py:_format_slot.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/moa_cmd.py"
    PY_FN = "_format_slot"
    C_FN = "moac_format_slot_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.moa_cmd")
        return mod._format_slot(fx.get("slot") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
