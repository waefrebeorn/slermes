"""twin for agent/auxiliary_client.py:_anthropic_event_has_content -- the argument is an
event object (_field reads attributes), so the fixture is decoded into nested attribute doubles."""
import json as _json
from types import SimpleNamespace
from watercup_twin_runtime import TwinBase


def _obj(v):
    if isinstance(v, dict):
        return SimpleNamespace(**{k: _obj(x) for k, x in v.items()})
    if isinstance(v, list):
        return [_obj(x) for x in v]
    return v


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_anthropic_event_has_content"
    C_FN = "ac_anthropic_event_has_content"

    def call(self, inp, inputs, idx=0):
        return self._fn(_obj(_json.loads(inp)))

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
