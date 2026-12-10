'''twin for agent/error_classifier.py:_model_id_missing_known_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/error_classifier.py'
    PY_FN = '_model_id_missing_known_prefix'
    C_FN = 'ec49_model_id_missing_known_prefix_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import hermes_cli.model_normalize as _mn
        _o = getattr(_mn, "suggest_prefixed_model_id", None)
        def _sp(p, m):
            if fx.get("raises"):
                raise RuntimeError("suggest boom")
            return fx.get("suggested")
        if _o is not None:
            _mn.suggest_prefixed_model_id = _sp
        try:
            r = mod._model_id_missing_known_prefix(fx.get("model"), fx.get("provider"))
        finally:
            if _o is not None:
                _mn.suggest_prefixed_model_id = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
