"""twin for tools/skills_hub_clawhub.py:_normalize_tags — real VALUE comparison.

_normalize_tags is a @staticmethod on ClawHubSource; resolve_fn now returns the
unbound staticmethod, so self._fn takes the parsed value directly."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_clawhub.py"
    PY_FN = "_normalize_tags"
    C_FN = "sh_normalize_tags"

    def call(self, inp, inputs, idx=0):
        v = _j.loads(inp)
        r = self._fn(v)
        return _j.dumps(list(r), separators=(",", ":"))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
