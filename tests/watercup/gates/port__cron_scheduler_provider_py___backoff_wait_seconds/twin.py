"""twin for cron/scheduler_provider.py:_backoff_wait_seconds (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "_backoff_wait_seconds"
    C_FN = "_backoff_wait_seconds"

    # The harness holds the interval at 60.0 and drives the failure count.
    def call(self, inp, inputs, idx=0):
        return self._fn(60.0, int(float(inp)))

    def norm(self, c, result):
        # %g on both sides: C prints 60 for 60.0 and so must the twin, or the cup
        # measures float formatting instead of the backoff.
        c.valstr("%g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
