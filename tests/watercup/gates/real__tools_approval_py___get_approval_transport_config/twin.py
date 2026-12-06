"""twin for tools/approval.py:_get_approval_transport_config (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_context.py"
    PY_FN = "_get_approval_transport_config"
    C_FN = "_get_approval_transport_config"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
