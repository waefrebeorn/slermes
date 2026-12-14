"""twin for tools/tool_backend_helpers.py:coerce_modal_mode -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/tool_backend_helpers.py"
    PY_FN = "coerce_modal_mode"
    C_FN = "tools_tool_backend_helpers_coerce_modal_mode"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
