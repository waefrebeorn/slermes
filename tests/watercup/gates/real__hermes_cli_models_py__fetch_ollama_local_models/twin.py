"""twin for hermes_cli/models.py:fetch_ollama_local_models (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models_local.py"
    PY_FN = "fetch_ollama_local_models"
    C_FN = "fetch_ollama_local_models"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
