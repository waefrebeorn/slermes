"""twin for hermes_cli/web_server.py:_mcp_server_summary (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_mcp.py"
    PY_FN = "_mcp_server_summary"
    C_FN = "web_mcp_server_summary"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
