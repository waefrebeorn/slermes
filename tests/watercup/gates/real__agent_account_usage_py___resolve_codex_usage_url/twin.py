"""twin for agent/account_usage.py:_resolve_codex_usage_url -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/account_usage.py"
    PY_FN = "_resolve_codex_usage_url"
    C_FN = "acu_resolve_codex_usage_url"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
