"""twin for hermes_cli/web_server.py:get_learning_graph (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/status.py"
    PY_FN = "get_learning_graph"
    C_FN = "get_learning_graph"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
