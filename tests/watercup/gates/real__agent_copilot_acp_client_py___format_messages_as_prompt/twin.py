"""twin for agent/acp_client.py:_format_messages_as_prompt -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/acp_client.py"
    PY_FN = "_format_messages_as_prompt"
    C_FN = "cac_format_messages_as_prompt"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
