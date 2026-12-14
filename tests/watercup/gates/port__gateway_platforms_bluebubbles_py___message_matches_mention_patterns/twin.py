"""twin for gateway/platforms/bluebubbles.py:_message_matches_mention_patterns (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/bluebubbles/adapter.py"
    PY_FN = "_message_matches_mention_patterns"
    C_FN = "bb_u_message_matches_mention_patterns"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
