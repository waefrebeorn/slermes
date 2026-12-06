"""twin for hermes_state.py:set_message_reaction (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/messages.py"
    PY_FN = "set_message_reaction"
    C_FN = "set_message_reaction"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
