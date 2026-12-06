"""twin for tools/mcp_tool.py:_connect_cooldown_active (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/discovery.py"
    PY_FN = "_connect_cooldown_active"
    C_FN = "mcp_connect_cooldown_active"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
