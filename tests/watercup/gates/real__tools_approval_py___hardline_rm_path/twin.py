"""twin for approval/detection/patterns.py:_hardline_rm_path -- fixture object carries path_alt and an optional tail."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_hardline_rm_path"
    C_FN = "_hardline_rm_path"

    def call(self, inp, inputs, idx=0):
        obj = _j.loads(inp)
        if isinstance(obj, dict):
            alt = obj.get("path_alt", "")
            if "tail" in obj:
                return self._fn(alt, obj["tail"])
            return self._fn(alt)
        return self._fn(obj)

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
