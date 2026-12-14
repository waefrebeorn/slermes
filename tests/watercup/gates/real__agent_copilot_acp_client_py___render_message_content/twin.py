"""twin for agent/acp_client.py:_render_message_content -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/acp_client.py"
    PY_FN = "_render_message_content"
    C_FN = "cac_render_message_content"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
