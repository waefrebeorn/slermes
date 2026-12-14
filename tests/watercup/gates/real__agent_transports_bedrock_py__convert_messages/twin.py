"""twin for agent/transports/bedrock.py:convert_messages -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/bedrock.py"
    PY_FN = "convert_messages"
    C_FN = "brt_convert_messages"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
