"""twin for agent/model_metadata.py:_model_id_matches (2 str args)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_model_id_matches"
    C_FN = "model_id_matches"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        r = self._mod._model_id_matches(case.get("candidate_id", ""), case.get("lookup_model", ""))
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
