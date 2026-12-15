"""twin for agent/model_metadata.py::is_local_endpoint.

OBSERVABLE = "true"/"false" for the URL, with no branch instrumentation: the old twin mirrored a hand-written
B1..B5 rung ladder of a second C implementation instead of the reference's behaviour.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "is_local_endpoint"
    C_FN = "mm_is_local_endpoint"

    def call(self, inp, inputs, idx=0):
        url = "" if inp in (None, "NULL") else str(inp)
        return "true" if self._fn(url) else "false"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
