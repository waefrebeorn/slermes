"""twin for agent/proxy_sources/iron_proxy.py:_read_http_listen_from_config -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "_read_http_listen_from_config"
    C_FN = "ipx_read_http_listen_from_config"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
