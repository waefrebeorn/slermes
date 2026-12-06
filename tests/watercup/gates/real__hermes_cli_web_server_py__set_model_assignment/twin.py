"""twin for hermes_cli/web_server.py:set_model_assignment (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/models.py"
    PY_FN = "set_model_assignment"
    C_FN = "set_model_assignment"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
