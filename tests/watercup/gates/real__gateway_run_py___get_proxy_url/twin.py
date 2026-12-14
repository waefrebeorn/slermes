"""twin for gateway/run_turn.py:_get_proxy_url -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn.py"
    PY_FN = "_get_proxy_url"
    C_FN = "gw_get_proxy_url"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
