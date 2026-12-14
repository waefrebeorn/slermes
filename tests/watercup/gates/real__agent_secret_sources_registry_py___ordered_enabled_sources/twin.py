"""twin for agent/secret_sources/registry.py:_ordered_enabled_sources -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/registry.py"
    PY_FN = "_ordered_enabled_sources"
    C_FN = "ssr_ordered_enabled_sources"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
