"""twin for utils/files.py:fast_safe_load -- rewired 2026-12-13; the harness was a gap sentinel."""
import json as _json
import yaml as _yaml

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "utils/files.py"
    PY_FN = "fast_safe_load"
    C_FN = "util_fast_safe_load"
    # the C returns the JSON text "null" for a null document; TwinBase folds None as "" by default
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        text = "" if inp is None else str(inp)
        text = text.replace("\\n", "\n").replace("\\t", "\t")
        return self._fn(text)

    def norm(self, c, result):
        c.valstr(_json.dumps(result, ensure_ascii=False, separators=(",", ":"), default=str))


_t = _Twin()
trace = _t.trace
run = _t.run
