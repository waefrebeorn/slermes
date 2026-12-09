"""twin for agent/error_classifier.py:ClassifiedError.is_auth."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "ClassifiedError.is_auth"
    C_FN = "ec_is_auth"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.error_classifier")
        obj = mod.ClassifiedError.__new__(mod.ClassifiedError)
        obj.reason = mod.FailoverReason(fx.get("reason"))
        return "true" if obj.is_auth else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
