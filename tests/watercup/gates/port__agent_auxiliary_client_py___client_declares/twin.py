"""twin for agent/auxiliary_client.py:_client_declares -- reads an attribute off the client
object, so the fixture is an attribute double plus the flag name to look up."""
import json as _json
from types import SimpleNamespace
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_client_declares"
    C_FN = "_client_declares"

    def call(self, inp, inputs, idx=0):
        spec = _json.loads(inp)
        obj = SimpleNamespace()
        if spec.get("declares"):
            setattr(obj, spec.get("flag", ""), True)
        return self._fn(obj, spec.get("flag", ""))

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run
