"""twin for approval/detection/quoted_newlines.py::_mask_quoted_newlines.

OBSERVABLE = the returned string, decoded from the JSON-encoded fixture the same way the harness decodes it.
No branch instrumentation: the old harness recorded the C control ladder, which Python cannot mirror, so every
fixture mismatched for structural reasons instead of behavioural ones.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "approval/detection/quoted_newlines.py"
    PY_FN = "_mask_quoted_newlines"
    C_FN = "apr2_mask_quoted_newlines"

    def call(self, inp, inputs, idx=0):
        text = inp
        if isinstance(text, str) and text.startswith('"'):
            try:
                text = _json.loads(text)
            except Exception:
                pass
        return self._fn("" if text is None else str(text))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
