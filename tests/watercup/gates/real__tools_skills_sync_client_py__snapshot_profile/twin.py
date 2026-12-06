"""twin for tools/skills_sync_client.py:snapshot_profile (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "slermes/tools/skills_sync_client.py"
    PY_FN = "snapshot_profile"
    C_FN = "snapshot_profile"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
