"""twin for cli.py:_worktree_merge_cache_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/worktree_ops.py"
    PY_FN = "_worktree_merge_cache_path"
    C_FN = "_worktree_merge_cache_path"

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
