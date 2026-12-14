"""twin for agent/learning_graph.py:_memory_cards -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/learning_graph.py"
    PY_FN = "_memory_cards"
    C_FN = "learning_graph_memory_cards"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
