"""twin for agent/error_classifier.py:_extract_status_code -- builds a real attribute
double from the fixture JSON, because the function reads an Exception (attrs, cause chain),
not text."""
import json as _json
from types import SimpleNamespace
from watercup_twin_runtime import TwinBase


def _as_exc(obj):
    """A JSON object -> an attribute double _status_of/_body_of can read."""
    ns = SimpleNamespace(**{k: v for k, v in obj.items() if k not in ("cause", "context")})
    cause = obj.get("cause") or obj.get("context")
    if isinstance(cause, dict):
        setattr(ns, "__cause__", _as_exc(cause))
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_extract_status_code"
    C_FN = "ec_extract_status_code"
    NORM_NONE = True   # None is a real answer; the harness cups 0 for it

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        return self._fn(_as_exc(obj) if isinstance(obj, dict) else obj)

    def norm(self, c, result):
        c.valstr("0" if result is None else str(int(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
