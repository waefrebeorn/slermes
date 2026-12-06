"""twin for tools/x_search_tool.py:_http_error_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/web/xai/x_search.py"
    PY_FN = "_http_error_message"
    C_FN = "tools_x_search_tool_u_http_error_message"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
