"""twin for agent/codex_runtime.py:_codex_event_has_content -- _event_field reads attributes and
falls back to dict keys, so a nested attribute double covers both spellings the real SDK uses."""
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
    PY_MODULE = "agent/codex_runtime.py"
    PY_FN = "_codex_event_has_content"
    C_FN = "codex_event_has_content"

    def call(self, inp, inputs, idx=0):
        return self._fn(_obj(_json.loads(inp)))

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
