"""twin for tools/clarify_tool.py:_flatten_choice (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/discord/adapter.py"
    PY_FN = "_flatten_choice"
    C_FN = "_flatten_choice"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
