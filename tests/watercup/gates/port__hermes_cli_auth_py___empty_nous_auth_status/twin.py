"""twin for hermes_cli/auth.py:_empty_nous_auth_status (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_nous.py"
    PY_FN = "_empty_nous_auth_status"
    C_FN = "auth_empty_nous_auth_status"

    # The port returns json_null(), so null is a VALUE: do not let TwinBase render None as "".
    NORM_NONE = True

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
