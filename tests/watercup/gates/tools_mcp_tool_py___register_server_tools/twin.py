"""twin for tools/mcp_tool.py:_register_server_tools (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/registration.py"
    PY_FN = "_register_server_tools"
    C_FN = "mcp_tool_register_server_tools"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
