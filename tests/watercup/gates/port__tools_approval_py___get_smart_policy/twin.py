"""twin for approval/smart.py:_get_smart_policy.

Re-pointed 2026-12-13: the twin imported tools.approval_smart (which does not exist) and called into
that phantom module. It now uses the module actually loaded for this gate (self._mod) and patches the
approval-context config the function reads.
"""
import json as _json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/smart.py"
    PY_FN = "_get_smart_policy"
    C_FN = "as40_get_smart_policy_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        import approval.smart as _smart
        import approval.context as _ctx
        _orig = getattr(_ctx, "_get_approval_config", None)
        if _orig is not None:
            _ctx._get_approval_config = lambda: {"smart_policy": fx.get("policy")}
        try:
            return _smart._get_smart_policy()
        finally:
            if _orig is not None:
                _ctx._get_approval_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
