"""twin for hermes_cli/auth_codex.py:_codex_pool_rate_limit_status -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_codex.py"
    PY_FN = "_codex_pool_rate_limit_status"
    C_FN = "ath_codex_pool_rate_limit_status"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
