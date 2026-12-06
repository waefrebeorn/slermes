"""twin for hermes_cli/web_server.py:_aux_usage_rows (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_profiles.py"
    PY_FN = "_aux_usage_rows"
    C_FN = "_aux_usage_rows"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
