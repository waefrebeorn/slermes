"""twin for agent/error_surface.py::build_error_surface_from_result.

OBSERVABLE = "layer|code|retryable" or "none". The old twin mirrored a hand-written B1..B9 branch ladder of
a traced C COPY and folded the raw error text and reason into the cup ahead of the surface.
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_surface.py"
    PY_FN = "build_error_surface_from_result"
    C_FN = "es_build_error_surface_from_result"

    def call(self, inp, inputs, idx=0):
        raw = "" if inp in (None, "NULL") else inp
        try:
            obj = _j.loads(raw) if isinstance(raw, str) else raw
        except Exception:
            obj = None
        s = self._fn(obj, "", "")
        if not isinstance(s, dict):
            return "none"
        return "%s|%s|%s" % (s.get("layer", ""), s.get("code", ""),
                             "True" if s.get("retryable") else "False")

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "none")


_t = _Twin()
trace = _t.trace
run = _t.run
