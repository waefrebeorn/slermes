"""twin for tools/skills_sync_client.py:read_sync_state (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "slermes/tools/skills_sync_client.py"
    PY_FN = "read_sync_state"
    C_FN = "read_sync_state"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
