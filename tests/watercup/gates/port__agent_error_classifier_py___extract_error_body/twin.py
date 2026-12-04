"""twin for agent/error_classifier.py:_extract_error_body -- the function reads an
Exception's attrs (and its cause chain), so the fixture is an attribute double, and the
answer is a dict that must cup as canonical JSON, not as a Python repr."""
import json as _json
from types import SimpleNamespace
from watercup_twin_runtime import TwinBase


def _as_exc(obj):
    ns = SimpleNamespace(**{k: v for k, v in obj.items() if k not in ("cause", "context")})
    cause = obj.get("cause") or obj.get("context")
    if isinstance(cause, dict):
        setattr(ns, "__cause__", _as_exc(cause))
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_extract_error_body"
    C_FN = "ec_extract_error_body"
    _cup_label = "_extract_error_body"   # must match the harness WCUP_BEGIN label

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        return self._fn(_as_exc(obj) if isinstance(obj, dict) else obj)

    def norm(self, c, result):
        c.valstr(_json.dumps(result))   # json_dumps_default on the C side uses the same ", " / ": " separators


_t = _Twin()
trace = _t.trace
run = _t.run
