"""twin for hermes_cli/main.py:_stepfun_base_url_for_region (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_provider_setup.py"
    PY_FN = "_stepfun_base_url_for_region"
    C_FN = "_stepfun_base_url_for_region"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
