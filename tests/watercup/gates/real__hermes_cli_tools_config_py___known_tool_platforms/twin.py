"""twin for hermes_cli/tools_config.py:_known_tool_platforms (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config_mcp.py"
    PY_FN = "_known_tool_platforms"
    C_FN = "_known_tool_platforms"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
