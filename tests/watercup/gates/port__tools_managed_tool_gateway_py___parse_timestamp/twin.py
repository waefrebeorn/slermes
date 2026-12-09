"""twin for tools/managed_tool_gateway.py:_parse_timestamp (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/photon/adapter.py"
    PY_FN = "_parse_timestamp"
    C_FN = "cli_tools_managed_tool_gateway__parse_timestamp"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
