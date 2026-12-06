"""twin for hermes_cli/main.py:_desktop_macos_local_signing_identity (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_desktop.py"
    PY_FN = "_desktop_macos_local_signing_identity"
    C_FN = "main_g_desktop_macos_local_signing_identity"

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
