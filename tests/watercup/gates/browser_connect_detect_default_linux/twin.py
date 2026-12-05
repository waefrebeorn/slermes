"""twin for the table scan in hermes_cli/browser_connect.py:_detect_default_linux.

Measured directly through the reference's classifier so the live tables and ordering are what gets
compared, not a copy: (_classify_default over the stripped/lowered xdg output).
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_classify_default"
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        out = (inp or "").strip().lower()
        return mod._classify_default(out, mod._LINUX_CHANNEL_FRAGMENTS, mod._LINUX_DESKTOP_MAP,
                                     str.__contains__)

    def norm(self, c, result):
        c.valstr("<none>" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
