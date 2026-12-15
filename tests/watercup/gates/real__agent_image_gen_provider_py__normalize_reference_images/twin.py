"""twin for agent/image_gen_provider.py::normalize_reference_images.

The input is a JSON value (a JSON string, or an array of mixed values); the reference wraps a str,
drops non-strings and blanks, strips the rest and answers None when nothing is left. The C port renders
the same thing as a JSON array or the literal null, so the twin renders it the same way (the old
str(result) was a Python list repr with single quotes and a None -> "" mapping).
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/image_gen_provider.py"
    PY_FN = "normalize_reference_images"
    C_FN = "igp_normalize_reference_images"
    # result None is rendered as the JSON literal null by norm(); TwinBase would otherwise fold it to ""
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        s = "" if inp is None else str(inp)
        try:
            v = _json.loads(s)
        except Exception:
            v = s
        return self._fn(v)

    def norm(self, c, result):
        if result is None:
            c.valstr("null")
        else:
            c.valstr(_json.dumps(list(result), separators=(",", ":"), ensure_ascii=False))


_t = _Twin()
trace = _t.trace
run = _t.run
