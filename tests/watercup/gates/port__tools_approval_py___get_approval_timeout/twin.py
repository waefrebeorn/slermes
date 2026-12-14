'''twin for tools/approval.py:_get_approval_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/context.py"
    PY_FN = "_get_approval_timeout"
    C_FN = "ac40_get_approval_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.approval_context as _ctx
        import agent.deadline as _dl
        _o1 = getattr(_ctx, "_get_approval_config", None)
        _o2 = getattr(_dl, "MAX_SAFE_TIMEOUT_S", None)
        if _o1 is not None:
            _ctx._get_approval_config = lambda: {"timeout": fx.get("raw")} if "raw" in fx else {}
        if _o2 is not None and not fx.get("cap_fails"):
            _dl.MAX_SAFE_TIMEOUT_S = fx.get("cap") if fx.get("cap") is not None else _o2
        try:
            return str(_ctx._get_approval_timeout())
        finally:
            if _o1 is not None:
                _ctx._get_approval_config = _o1
            if _o2 is not None:
                _dl.MAX_SAFE_TIMEOUT_S = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
