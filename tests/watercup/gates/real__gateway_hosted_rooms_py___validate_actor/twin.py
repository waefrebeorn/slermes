"""twin for gateway/hosted_rooms.py:_validate_actor."""
import json as _json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_validate_actor"
    C_FN = "_validate_actor"

    def call(self, inp, inputs, idx=0):
        obj = _json.loads(inp)
        return self._fn(obj["value"], kind=obj["kind"])

    def norm(self, c, result):
        # Python returns (actor_dict, canonical_json); the port returns the canonical JSON only.
        c.valstr(result[1] if isinstance(result, (tuple, list)) and len(result) > 1 else _json.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
