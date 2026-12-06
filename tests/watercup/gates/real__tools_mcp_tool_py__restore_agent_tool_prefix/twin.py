"""twin for tools/mcp_tool.py:restore_agent_tool_prefix (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp_tool_agent.py"
    PY_FN = "restore_agent_tool_prefix"
    C_FN = "restore_agent_tool_prefix"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
