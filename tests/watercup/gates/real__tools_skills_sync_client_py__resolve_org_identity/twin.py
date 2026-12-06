"""twin for tools/skills_sync_client.py:resolve_org_identity (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "slermes/tools/skills_sync_client.py"
    PY_FN = "resolve_org_identity"
    C_FN = "resolve_org_identity"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
