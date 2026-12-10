'''twin for hermes_cli/kanban_db.py:normalize_reasoning_effort.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "normalize_reasoning_effort"
    C_FN = "kb30_normalize_reasoning_effort_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_constants as _hc
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig = getattr(_hc, "VALID_REASONING_EFFORTS", None)
        if _orig is not None:
            _hc.VALID_REASONING_EFFORTS = tuple(fx.get("valid") or [])
        try:
            r = mod.normalize_reasoning_effort(fx.get("effort"))
            return "null" if r is None else r
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)
        finally:
            if _orig is not None:
                _hc.VALID_REASONING_EFFORTS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
