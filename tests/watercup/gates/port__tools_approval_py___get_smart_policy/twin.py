'''twin for tools/approval.py:_get_smart_policy.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/approval.py"
    PY_FN = "_get_smart_policy"
    C_FN = "as40_get_smart_policy_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.approval_smart as _asm
        import tools.approval_context as _ctx
        _orig = getattr(_ctx, "_get_approval_config", None)
        if _orig is not None:
            _ctx._get_approval_config = lambda: {"smart_policy": fx.get("policy")}
        try:
            return _asm._get_smart_policy()
        finally:
            if _orig is not None:
                _ctx._get_approval_config = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
