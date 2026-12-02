"""twin for agent/credential_pool.py:_exhausted_ttl.

The reference signature is `_exhausted_ttl(error_code, *, sole_credential=False,
failure_reason=None)` -- the two policy inputs are KEYWORD-ONLY. The generic
positional walk therefore only ever exercised the default branch, which is why
the old fixture (0/1/42/1024/-7) produced one cup on the Python side. This twin
parses the SAME "code|sole|reason" string the harness parses.
"""
import watercup_twin_runtime as _rt
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_exhausted_ttl"
    C_FN = "cp_exhausted_ttl"

    def call(self, inp, inputs, idx=0):
        code, sole, reason = 0, False, None
        parts = str(inp).split("|")
        try:
            code = int(parts[0])
        except Exception:
            code = 0
        if len(parts) > 1:
            try:
                sole = bool(int(parts[1]))
            except Exception:
                sole = False
        if len(parts) > 2 and parts[2]:
            reason = parts[2]
        return self._fn(code, sole_credential=sole, failure_reason=reason)

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(str(int(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
