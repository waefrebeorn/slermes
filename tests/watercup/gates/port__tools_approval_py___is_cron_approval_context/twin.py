'''twin for tools/approval.py:_is_cron_approval_context.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_is_cron_approval_context"
    C_FN = "ap40_is_cron_approval_context_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = None
        for _m in list(_sys.modules.values()):
            if _m is not None and getattr(_m, "__file__", "") and _m.__file__.replace(chr(92), "/").endswith("tools/approval_context.py"):
                mod = _m
                break
        if mod is None:
            mod = _sys.modules.get("tools.approval_context")
        _orig = getattr(mod, "_session_env", None)
        if _orig is not None:
            mod._session_env = lambda k: fx.get("env")
        try:
            return "true" if mod._is_cron_approval_context() else "false"
        finally:
            if _orig is not None:
                mod._session_env = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
