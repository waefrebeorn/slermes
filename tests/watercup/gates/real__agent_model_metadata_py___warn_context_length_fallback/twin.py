"""twin for agent/model_metadata.py:_warn_context_length_fallback.

The contextvar flag lives in agent.context_default_record, so the twin sets it there exactly as
records_context_defaults() does -- the reference then flips the REAL flag through the REAL
mark_context_defaulted(), not through a patched stand-in.
"""
import json

import agent.context_default_record as cdr

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_warn_context_length_fallback"
    C_FN = "mm_warn_context_length_fallback"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        self._mod._FALLBACK_WARNED.clear()
        flag = [False]
        token = None
        if spec.get("recording"):
            token = cdr._DEFAULTED.set(flag)
        seq = ""
        try:
            for model, url in spec.get("calls") or []:
                before = len(self._mod._FALLBACK_WARNED)
                self._mod._warn_context_length_fallback(model, url)
                seq += "N" if len(self._mod._FALLBACK_WARNED) > before else "D"
        finally:
            if token is not None:
                cdr._DEFAULTED.reset(token)
            seen = len(self._mod._FALLBACK_WARNED)
            self._mod._FALLBACK_WARNED.clear()
        return f"{seq};seen={seen};flag={1 if flag[0] else 0}"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
