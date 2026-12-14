"""twin for agent/secret_sources/_cache.py:resolve_cache_home -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/_cache.py"
    PY_FN = "resolve_cache_home"
    C_FN = "scc_resolve_cache_home"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
