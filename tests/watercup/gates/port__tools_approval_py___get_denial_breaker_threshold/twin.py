'''twin for tools/approval.py:_get_denial_breaker_threshold.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/gate.py"
    PY_FN = "_get_denial_breaker_threshold"
    C_FN = "ap40_get_denial_breaker_threshold_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.approval_context as _ctx
        mod = self._mod   # the module under test is approval/gate.py now; sys.modules["tools.approval"] is not loaded
        _orig = getattr(_ctx, "_get_approval_config", None)
        if _orig is not None:
            _ctx._get_approval_config = lambda: fx.get("config") or {}
        try:
            return str(mod._get_denial_breaker_threshold())
        finally:
            if _orig is not None:
                _ctx._get_approval_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
