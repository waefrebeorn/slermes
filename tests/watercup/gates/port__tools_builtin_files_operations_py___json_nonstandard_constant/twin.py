"""twin for tools/builtin/files/operations.py:_json_nonstandard_constant."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/builtin/files/operations.py"
    PY_FN = "_json_nonstandard_constant"
    C_FN = "fo51_json_nonstandard_constant_json"

    def call(self, inp, inputs, idx=0):
        import tools.builtin.files.operations as op
        text = _json.loads(inp)["text"]
        # C renders None as "" (the harness prints the string result).
        return op._json_nonstandard_constant(text) or ""

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run