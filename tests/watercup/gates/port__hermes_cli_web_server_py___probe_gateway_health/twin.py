"""twin for hermes_cli/web_server_gateway.py:_probe_gateway_health -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_gateway.py"
    PY_FN = "_probe_gateway_health"
    C_FN = "ws_probe_gateway_health"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
