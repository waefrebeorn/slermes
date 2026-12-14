"""twin for agent/bedrock_adapter.py:_converse_stop_reason_to_openai -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "_converse_stop_reason_to_openai"
    C_FN = "brd_converse_stop_reason_to_openai"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
