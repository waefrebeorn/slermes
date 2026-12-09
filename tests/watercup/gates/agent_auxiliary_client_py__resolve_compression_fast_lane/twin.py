"""twin for agent/auxiliary_client.py:resolve_compression_fast_lane (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "resolve_compression_fast_lane"
    C_FN = "resolve_compression_fast_lane"

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(inp)
        lane = self._fn(fx.get("actual_provider"), fx.get("actual_model"),
                        requested_provider=fx.get("requested_provider"),
                        requested_model=fx.get("requested_model"),
                        route_config=fx.get("config") or {})
        return "true" if lane.certified_non_reasoning else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
