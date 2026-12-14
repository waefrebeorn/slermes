"""twin for hermes_cli/web_server_boundary.py:_gateway_ws_ticket_from_subprotocol -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_boundary.py"
    PY_FN = "_gateway_ws_ticket_from_subprotocol"
    C_FN = "gateway_ws_ticket_from_subprotocol"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
