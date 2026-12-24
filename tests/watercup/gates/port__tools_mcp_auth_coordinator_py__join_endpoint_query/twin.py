"""twin for tools/mcp/auth/coordinator.py:_join_authorization_endpoint_query (thin: shared runtime, cross-OS)."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "_join_authorization_endpoint_query"
    C_FN = "ca_join_authorization_endpoint_query_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        return self._mod._join_authorization_endpoint_query(fx["endpoint"], fx["url"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run