"""twin for tools/mcp_oauth.py:_cimd_rejected_path -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/flows.py"
    PY_FN = "_cimd_rejected_path"
    C_FN = "mcpo_cimd_rejected_path"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
