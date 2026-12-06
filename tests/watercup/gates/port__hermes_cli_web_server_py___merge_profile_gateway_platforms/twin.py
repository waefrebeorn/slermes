"""twin for hermes_cli/web_server.py:_merge_profile_gateway_platforms (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/status.py"
    PY_FN = "_merge_profile_gateway_platforms"
    C_FN = "_merge_profile_gateway_platforms"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
