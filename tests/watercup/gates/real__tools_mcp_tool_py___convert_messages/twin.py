"""twin for tools/mcp_tool.py:_convert_messages (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/sampling.py"
    PY_FN = "_convert_messages"
    C_FN = "_convert_messages"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
