"""twin for hermes_state.py:_scrub_surrogates (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/messages_sql.py"
    PY_FN = "_scrub_surrogates"
    C_FN = "_scrub_surrogates"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
