'''twin for hermes_cli/goals.py:_extract_json_object.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "_extract_json_object"
    C_FN = "gl26_extract_json_object_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.goals")
        r = mod._extract_json_object(bytes.fromhex(fx["raw_hex"]).decode("utf-8") if "raw_hex" in fx else (fx.get("raw") or ""))
        return "null" if r is None else _json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
