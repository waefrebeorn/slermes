"""twin for tools/mcp_tool.py:sdk_httpx (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/client.py"
    PY_FN = "sdk_httpx"
    C_FN = "sdk_httpx"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
