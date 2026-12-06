"""twin for cron/scheduler.py:_primary_profile_routes_for_current_home (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_preflight.py"
    PY_FN = "_primary_profile_routes_for_current_home"
    C_FN = "_primary_profile_routes_for_current_home"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


    def call(self, inp, inputs, idx=0):
        # LIVE takes no arguments; the generated fixture string made it raise TypeError and
        # the gate read that as a defect in the function.
        return self._fn()


_t = _Twin()
trace = _t.trace
run = _t.run
