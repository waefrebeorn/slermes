"""twin for hermes_cli/plugins_cmd.py:_resolve_tool_override_grant (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd_capabilities.py"
    PY_FN = "_resolve_tool_override_grant"
    C_FN = "pcmd_resolve_tool_override_grant"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
