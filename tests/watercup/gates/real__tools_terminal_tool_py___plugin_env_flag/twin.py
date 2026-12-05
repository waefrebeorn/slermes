"""twin for tools/terminal_tool.py:_plugin_env_flag (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool_config.py"
    PY_FN = "_plugin_env_flag"
    C_FN = "_plugin_env_flag"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
