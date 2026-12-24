"""twin for tools/builtin/files/operations.py:_refuse_introduced_json_constant."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/builtin/files/operations.py"
    PY_FN = "_refuse_introduced_json_constant"
    C_FN = "fo51_refuse_introduced_json_constant_json"

    def call(self, inp, inputs, idx=0):
        import tools.builtin.files.operations as op
        fx = _json.loads(inp)
        res = op._refuse_introduced_json_constant(
            fx["path"], fx["content"], fx.get("pre_content"))
        # C renders None as ""; a WriteResult carries its .error.
        return getattr(res, "error", None) or ""

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run