"""twin for hermes_state.py:_token_writer_loop (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/_holder.py"
    PY_FN = "_token_writer_loop"
    C_FN = "_token_writer_loop"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
