"""twin for tools/approval.py:_mask_quoted_newlines (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/quoted_newlines.py"
    PY_FN = "_mask_quoted_newlines"
    C_FN = "apr2_mask_quoted_newlines"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
