"""twin for tools/skills_tool_plugin.py:_plugin_skill_linked_files -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_tool_plugin.py"
    PY_FN = "_plugin_skill_linked_files"
    C_FN = "skillstool_plugin_skill_linked_files"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
