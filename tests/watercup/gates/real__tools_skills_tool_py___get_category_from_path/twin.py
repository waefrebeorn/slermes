"""twin for tools/skills_tool.py:_get_category_from_path -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_tool.py"
    PY_FN = "_get_category_from_path"
    C_FN = "skills_tool_category_from_path"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
