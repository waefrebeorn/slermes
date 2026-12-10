'''twin for tools/environments/managed_modal.py:_request_timeout_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/environments/managed_modal.py"
    PY_FN = "_request_timeout_env"
    C_FN = "mm42_request_timeout_env_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("tools.environments.managed_modal")
        _orig_env = _os.environ.get("MM_TIMEOUT_TEST")
        if fx.get("env") is None:
            _os.environ.pop("MM_TIMEOUT_TEST", None)
        else:
            _os.environ["MM_TIMEOUT_TEST"] = fx.get("env")
        _o2 = getattr(mod, "_coerce_number", None)
        if _o2 is not None:
            mod._coerce_number = lambda v, d: fx.get("coerced") if fx.get("coerced") is not None else d
        try:
            return repr(mod._request_timeout_env("MM_TIMEOUT_TEST", fx.get("default") or 0.0))
        finally:
            if _orig_env is None:
                _os.environ.pop("MM_TIMEOUT_TEST", None)
            else:
                _os.environ["MM_TIMEOUT_TEST"] = _orig_env
            if _o2 is not None: mod._coerce_number = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
