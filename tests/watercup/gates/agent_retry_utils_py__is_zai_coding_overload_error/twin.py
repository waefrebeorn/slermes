"""twin for agent/retry_utils.py:is_zai_coding_overload_error."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/retry_utils.py"
    PY_FN = "is_zai_coding_overload_error"
    C_FN = "is_zai_coding_overload_error"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.retry_utils")
        exc = Exception(fx.get("err_text")) if fx.get("err_text") is not None else Exception()
        exc.status_code = fx.get("status_code")
        exc.message = fx.get("message")
        exc.body = fx.get("body")
        exc.response = fx.get("response")
        r = mod.is_zai_coding_overload_error(
            base_url=fx.get("base_url"), model=fx.get("model"), error=exc)
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
