"""twin for agent/transports/types.py:anthropic_content_blocks -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/transports/types.py"
    PY_FN = "anthropic_content_blocks"
    C_FN = "tpt_anthropic_content_blocks"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
