"""twin for agent/auxiliary_client.py:_is_timeout_error (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/photon/adapter.py"
    PY_FN = "_is_timeout_error"
    C_FN = "is_timeout_error"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
