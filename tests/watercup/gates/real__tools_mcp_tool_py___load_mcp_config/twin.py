"""twin for tools/mcp_tool.py:_load_mcp_config (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/config.py"
    PY_FN = "_load_mcp_config"
    C_FN = "credential_store_save"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
