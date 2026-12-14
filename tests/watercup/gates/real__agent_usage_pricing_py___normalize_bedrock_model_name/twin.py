"""twin for agent/usage_pricing.py:_normalize_bedrock_model_name -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/usage_pricing.py"
    PY_FN = "_normalize_bedrock_model_name"
    C_FN = "upr_normalize_bedrock_model_name"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
