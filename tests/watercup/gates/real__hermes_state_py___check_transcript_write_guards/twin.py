"""twin for hermes_state.py:_check_transcript_write_guards (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/messages.py"
    PY_FN = "_check_transcript_write_guards"
    C_FN = "_check_transcript_write_guards"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
