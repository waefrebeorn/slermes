'''twin for hermes_cli/kanban_decompose.py:_extract_json_blob.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_decompose.py"
    PY_FN = "_extract_json_blob"
    C_FN = "kd31_extract_json_blob_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8")) if "fx_hex" in inp else _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.kanban_decompose")
        r = mod._extract_json_blob(fx.get("raw") or "")
        return "null" if r is None else _json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
