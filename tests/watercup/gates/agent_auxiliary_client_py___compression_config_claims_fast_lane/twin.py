'''twin for agent/auxiliary_client.py:_compression_config_claims_fast_lane.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_compression_config_claims_fast_lane'
    C_FN = 'aux49_compression_config_claims_fast_lane_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod._compression_config_claims_fast_lane.__globals__
        _o = _g.get("_fast_lane_config_fields")
        if _o is not None:
            _g["_fast_lane_config_fields"] = lambda cfg: (fx.get("provider") or "", fx.get("model") or "", fx.get("non_reasoning"))
        try:
            r = mod._compression_config_claims_fast_lane({})
        finally:
            if _o is not None:
                _g["_fast_lane_config_fields"] = _o
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
