"""twin for agent/transports/codex_app_server_session.py:_coerce_turn_input_text -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex_app_server_session.py"
    PY_FN = "_coerce_turn_input_text"
    C_FN = "cas2_coerce_turn_input_text"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
