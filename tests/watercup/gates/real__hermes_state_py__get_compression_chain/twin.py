"""twin for hermes_state.py:get_compression_chain (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "persistence/sqlite/conversation/_store/compression.py"
    PY_FN = "get_compression_chain"
    C_FN = "get_compression_chain"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
