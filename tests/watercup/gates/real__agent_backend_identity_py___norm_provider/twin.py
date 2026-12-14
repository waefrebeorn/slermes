"""twin for agent/backend_identity.py:_norm_provider -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/backend_identity.py"
    PY_FN = "_norm_provider"
    C_FN = "agent_backend_identity_norm_provider"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
