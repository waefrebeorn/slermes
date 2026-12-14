"""twin for agent/error_surface.py:build_error_surface_from_result.

The C harness is a traced copy: it folds the raw error text, the stripped failure_reason and then the
surface ("layer|code|retryable", or "none") into the cup, in that order. A twin that simply renders
str(result) puts a Python dict repr in the cup and can never agree, whatever the port answers -- which
is why this gate read CONSTANT DIVERGENCE on blind fixtures and TWIN BLIND on real ones.
"""
import json as _j

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/error_surface.py"
    PY_FN = "build_error_surface_from_result"
    C_FN = "build_error_surface_from_result"

    def call(self, inp, inputs, idx=0):
        raw = _j.loads(inp) if isinstance(inp, str) else inp
        result = self._fn(raw)
        # Mirror the harness's trace: error text and stripped reason are folded even when the
        # function answers None.
        if isinstance(raw, dict):
            error_text = str(raw.get("error") or "")
            reason = str(raw.get("failure_reason") or "").strip()
        else:
            error_text, reason = "", ""
        return (error_text, reason, result)

    def norm(self, c, result):
        error_text, reason, surface = result
        c.valstr(error_text)
        c.valstr(reason)
        if surface is None:
            c.valstr("none")
            return
        if isinstance(surface, dict):
            c.valstr("%s|%s|%s" % (surface.get("layer", ""), surface.get("code", ""),
                                   "True" if surface.get("retryable") else "False"))
            return
        c.valstr(str(surface))


_t = _Twin()
trace = _t.trace
run = _t.run
