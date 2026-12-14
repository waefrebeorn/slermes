"""twin for gateway/slash_commands_session.py:_gateway_session_origin_for_id -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/slash_commands_session.py"
    PY_FN = "_gateway_session_origin_for_id"
    C_FN = "slash_session_origin_for_id"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
