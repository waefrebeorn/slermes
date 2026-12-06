"""twin for gateway/platforms/whatsapp_cloud.py:_ext_for_mime (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/whatsapp_cloud/adapter.py"
    PY_FN = "_ext_for_mime"
    C_FN = "whatsapp_cloud_ext_for_mime"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
