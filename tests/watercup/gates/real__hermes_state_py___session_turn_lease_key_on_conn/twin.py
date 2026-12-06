"""twin for hermes_state.py:_session_turn_lease_key_on_conn (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/compression.py"
    PY_FN = "_session_turn_lease_key_on_conn"
    C_FN = "_session_turn_lease_key_on_conn"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
