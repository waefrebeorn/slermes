"""twin for agent/portal_tags.py:conversation_tag -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/portal_tags.py"
    PY_FN = "conversation_tag"
    C_FN = "hermes_conversation_tag"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
