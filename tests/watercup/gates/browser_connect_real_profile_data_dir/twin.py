"""twin for hermes_cli/browser_connect.py:real_profile_data_dir.

(browser, system) -> path | None. Unknown browser is None -- the fail-closed answer the stub invented a
path for. Environment prefixes are normalised to <APPDATA>/<HOME> on both sides.
"""
import json
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "real_profile_data_dir"
    NORM_NONE = True     # None is a real answer here (unknown browser), not an absent one

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        self._b = obj.get("browser", "")
        self._s = obj.get("system", "Windows")
        return self._fn(self._b, self._s)

    def norm(self, c, result):
        text = "<NULL>" if result is None else str(result)
        c.valstr("b=%s;sys=%s;p=%s" % (getattr(self, "_b", ""), getattr(self, "_s", ""), text))


_t = _Twin()
trace = _t.trace
run = _t.run
