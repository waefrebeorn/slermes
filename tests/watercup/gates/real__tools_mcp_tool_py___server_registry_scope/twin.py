"""twin for tools/mcp_tool.py:_server_registry_scope (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/client.py"
    PY_FN = "_server_registry_scope"
    C_FN = "_server_registry_scope"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
