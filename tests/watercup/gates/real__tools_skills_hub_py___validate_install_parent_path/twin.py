"""twin for tools/skills_hub_models.py:_validate_install_parent_path -- fixture is the JSON string value."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_models.py"
    PY_FN = "_validate_install_parent_path"
    C_FN = "_validate_install_parent_path"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
