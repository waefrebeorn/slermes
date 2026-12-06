"""twin for tools/mcp_tool.py:_resolve_client_cert (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/errors.py"
    PY_FN = "_resolve_client_cert"
    C_FN = "_resolve_client_cert"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
