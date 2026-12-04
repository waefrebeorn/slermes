"""twin for agent/model_metadata.py:_endpoint_host_key (1 str arg).

Normalisation happens INSIDE call(), not only in norm(): the runner can render a
result without going through norm (it has a direct valstr path), and a None then
became the EMPTY STRING while the C harness wrote "null" -- two different texts
for the same answer. Returning the final text keeps both paths identical.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_endpoint_host_key"
    C_FN = "mm_endpoint_host_key"

    def call(self, inp, inputs, idx=0):
        r = self._mod._endpoint_host_key(inp)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
