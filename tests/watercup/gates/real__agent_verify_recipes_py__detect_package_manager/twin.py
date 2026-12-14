"""twin for agent/verify/recipes.py:detect_package_manager -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/verify/recipes.py"
    PY_FN = "detect_package_manager"
    C_FN = "recipe_detect_package_manager"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
