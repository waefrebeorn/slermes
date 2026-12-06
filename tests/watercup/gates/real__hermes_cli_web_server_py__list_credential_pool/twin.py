"""twin for hermes_cli/web_server.py:list_credential_pool (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/ops.py"
    PY_FN = "list_credential_pool"
    C_FN = "list_credential_pool"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
