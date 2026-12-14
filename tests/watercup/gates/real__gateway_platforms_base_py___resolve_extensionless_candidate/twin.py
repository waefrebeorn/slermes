"""twin for gateway/platforms/base.py:_resolve_extensionless_candidate -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_resolve_extensionless_candidate"
    C_FN = "base_platform_resolve_extensionless_candidate"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
